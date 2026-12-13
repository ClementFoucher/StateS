/*
 * Copyright © 2014-2026 Clément Foucher
 *
 * Distributed under the GNU GPL v2. For full terms see the file LICENSE.txt.
 *
 *
 * This file is part of StateS.
 *
 * StateS is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, version 2 of the License.
 *
 * StateS is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with StateS. If not, see <http://www.gnu.org/licenses/>.
 */

// Current class header
#include "states.h"

// Qt
#include <QApplication>
#include <QScreen>
#include <QTranslator>
#include <QMessageBox>
#include <QTimer>

// StateS
#include "machinemanager.h"
#include "machinestatus.h"
#include "statesexception.h"
#include "statesui.h"
#include "langselectiondialog.h"
#include "errordisplaydialog.h"
#include "fsm.h"
#include "machinexmlwriter.h"
#include "machinexmlparser.h"
#include "xmlimportexportbuilder.h"
#include "graphicattributes.h"


/////
// Static functions

QString StateS::getVersion()
{
	return QString(STATES_VERSION_MAJOR) + "." + QString(STATES_VERSION_MINOR) + "." + QString(STATES_VERSION_PATCH);
}

QString StateS::getCopyrightYears()
{
	return STATES_DATE;
}

void StateS::storeSetting(const QString& setting, const QVariant& value)
{
	QSettings statesSettings("DoubleUnderscore", "StateS");
	statesSettings.setValue(setting, value);
}

void StateS::removeSetting(const QString& setting)
{
	QSettings statesSettings("DoubleUnderscore", "StateS");
	statesSettings.remove(setting);
}

bool StateS::hasSetting(const QString& setting)
{
	QSettings statesSettings("DoubleUnderscore", "StateS");
	return statesSettings.value(setting).isValid();
}

QVariant StateS::retrieveSetting(const QString& setting)
{
	QSettings statesSettings("DoubleUnderscore", "StateS");
	return statesSettings.value(setting);
}

/////
// Constructors/destructors

/**
 * @brief Constructor for the main StateS object.
 *        Displays a language selection window, builds
 *        the timer and connects to the machine manager.
 */
StateS::StateS()
{
	/////
	// Build and display a language selection dialog

	auto languageSelectionWindow = new LangSelectionDialog{};
	connect(languageSelectionWindow, &LangSelectionDialog::languageSelected, this, &StateS::languageSelected);

	// Set default position: screen center
	auto screenSize = QGuiApplication::primaryScreen()->size();
	auto windowSize = languageSelectionWindow->sizeHint();
	languageSelectionWindow->move((screenSize.width()  - windowSize.width() )/2,
	                              (screenSize.height() - windowSize.height())/2
	                             );

	// Show the window then forget about it:
	// it auto-deletes on close.
	languageSelectionWindow->show();

	/////
	// Build timer

	this->autoSaveTimer = new QTimer{this};
	this->autoSaveTimer->setInterval(60000); // 60 000 ms = 1 min
	this->autoSaveTimer->setTimerType(Qt::VeryCoarseTimer); // No need for precision at all

	/////
	// Connect signals

	connect(machineManager.get(), &MachineManager::machineEditedEvent,   this, &StateS::machineEditedEventHandler);
	connect(machineManager.get(), &MachineManager::machineUneditedEvent, this, &StateS::machineUneditedEventHandler);

	connect(this->autoSaveTimer, &QTimer::timeout, this, &StateS::autoSaveNowEventHandler);
}

/**
 * @brief Destructor.
 */
StateS::~StateS()
{
	// Save main window geometry
	StateS::storeSetting("MainWindowGeometry", this->statesUi->saveGeometry());

	// Delete UI as it is a QWidget thus we aren't its parent
	delete this->statesUi;
}

/////
// Slots

/**
 * @brief This function is called when the language
 *        has been chosen by the user and the language
 *        selection window is about to close.
 *
 * @param translator Pointer to the chosen translator object,
 *        or nullptr if English is chosen.
 */
void StateS::languageSelected(QTranslator* translator)
{
	if (translator != nullptr)
	{
		// Become parent of translator, so that its
		// lifespan is linked to the StateS object.
		translator->setParent(this);
	}

	// Launch UI
	this->launchUi();
	this->provideInitialMachine();
}

/**
 * @brief Replaces the existing machine
 *        with a newly created FSM.
*         This is the user-called 'Clean' action.
 */
void StateS::generateNewFsm()
{
	// Clear auto-save
	this->discardAutoSaveFile();

	// Replace current machine by new FSM
	machineManager->clearMachine();
	machineManager->setMachine(std::make_shared<Fsm>(), std::make_shared<GraphicAttributes>());

	// Update status
	auto machineStatus = machineManager->getMachineStatus();
	machineStatus->markAsNew();
}

/**
 * @brief Clears the currently existing machine.
 *        This is the user-called 'Close' action.
 */
void StateS::clearMachine()
{
	// Clear auto-save
	this->discardAutoSaveFile();

	// Clear machine
	machineManager->clearMachine();

	// Update status
	auto machineStatus = machineManager->getMachineStatus();
	machineStatus->markAsNew();
}

/**
 * @brief Loads a machine from a saved file.
 *        This is the user-called 'Load' action.
 *
 * @param path Path of file to load from.
 */
void StateS::loadMachine(const QString& path)
{
	// Load machine
	bool success = this->loadMachineFromFileAndDisplayMessages(path);
	if (success == false) return;


	// Clear auto-save
	this->discardAutoSaveFile();

	// Update status
	auto machineStatus = machineManager->getMachineStatus();
	machineStatus->setSaveFilePath(path);
	machineStatus->markAsSaved();
}

/**
 * @brief Saves the current machine to a specified file.
 *        This is the user-called 'Save as' action.
 *
 * @param path Path of file to save to.
 */
void StateS::saveCurrentMachine(const QString& path)
{
	if (machineManager->getMachine() == nullptr) return;


	QFileInfo newSaveFile{path};
	if (newSaveFile.exists() == true)
	{
		if ( (newSaveFile.permissions() & QFileDevice::WriteUser) == 0 )
		{
			this->displayErrorMessage(tr("Unable to save file."), tr("You don't have the rights for overwriting this file."));
			return;
		}
	}
	else // (newSaveFile.exists() == false)
	{
		if (newSaveFile.absoluteDir().exists() == false)
		{
			bool result = newSaveFile.absoluteDir().mkpath(".");
			if (result == false)
			{
				this->displayErrorMessage(tr("Unable to save file."), tr("Unable to create the directorie(s) required for the provided path."));
				return;
			}
		}
	}

	// Register new file path as current save
	auto machineStatus = machineManager->getMachineStatus();
	machineStatus->setSaveFilePath(newSaveFile.absoluteFilePath());
	machineStatus->markAsEdited();

	// Do save
	this->saveCurrentMachineInCurrentFile();
}

/**
 * @brief Saves the current machine to the
 *        currently registered save file.
 *        This is the user-called 'Save' action.
 */
void StateS::saveCurrentMachineInCurrentFile()
{
	if (machineManager->getMachine() == nullptr) return;


	auto machineStatus = machineManager->getMachineStatus();

	try
	{
		auto saveManager = XmlImportExportBuilder::buildMachineWriterForSaveFile(this->statesUi->getView());
		saveManager->writeMachineToFile(machineStatus->getSaveFilePath()); // Throws StatesException
	}
	catch (const StatesException& e)
	{
		if (e.getCause() == StatesException::Cause_t::file_error) throw;


		this->displayErrorMessage(tr("Unable to save file."), QString{e.what()});
		return;
	}

	// Save was successful: clear auto-save and update status
	this->discardAutoSaveFile();
	machineStatus->markAsSaved();
}

/**
 * @brief This function is called when the
 *        auto-save timer times out.
 *        This is the automatic 'auto-save' action.
 */
void StateS::autoSaveNowEventHandler()
{
	if (machineManager->getMachine() == nullptr) return;


	auto machineStatus = machineManager->getMachineStatus();

	try
	{
		auto saveManager = XmlImportExportBuilder::buildMachineWriterForSaveFile(this->statesUi->getView());
		saveManager->writeMachineToFile(machineStatus->getAutoSaveFilePath()); // Throws StatesException
	}
	catch (const StatesException& e)
	{
		if (e.getCause() != StatesException::Cause_t::file_error) throw;

		// Ignore file errors.
		// We just won't have an auto-save.
		return;
	}

	// It worked: update status and stop timer
	machineStatus->markAsAutoSaved();
	this->autoSaveTimer->stop();
}

/**
 * @brief This function is called when the machine is
 *        edited, either as the result of a user
 *        change or when an undo or redo is applied.
 */
void StateS::machineEditedEventHandler()
{
	if (this->autoSaveTimer->isActive() == false)
	{
		this->autoSaveTimer->start();
	}

	auto machineStatus = machineManager->getMachineStatus();
	machineStatus->markAsEdited();
}

/**
 * @brief This function is called when an undo or redo
 *        is applied that results in putting the machine
 *        back in the exact same state as it was saved.
 */
void StateS::machineUneditedEventHandler()
{
	this->discardAutoSaveFile();

	auto machineStatus = machineManager->getMachineStatus();
	machineStatus->markAsSaved();
}

/////
/// Private functions

/**
 * @brief Build and display the main UI.
 */
void StateS::launchUi()
{
	// Build main UI
	this->statesUi = new StatesUi();
	connect(this->statesUi, &StatesUi::newFsmRequestEvent,                   this, &StateS::generateNewFsm);
	connect(this->statesUi, &StatesUi::clearMachineRequestEvent,             this, &StateS::clearMachine);
	connect(this->statesUi, &StatesUi::loadMachineRequestEvent,              this, &StateS::loadMachine);
	connect(this->statesUi, &StatesUi::saveMachineRequestEvent,              this, &StateS::saveCurrentMachine);
	connect(this->statesUi, &StatesUi::saveMachineInCurrentFileRequestEvent, this, &StateS::saveCurrentMachineInCurrentFile);

	// Set UI geometry
	if (StateS::hasSetting("MainWindowGeometry") == true)
	{
		this->statesUi->restoreGeometry(StateS::retrieveSetting("MainWindowGeometry").toByteArray());
	}
	else
	{
		// Set main window default size and position
		auto screenSize = QGuiApplication::primaryScreen()->size();

		// Set the window to cover 85% of the screen
		this->statesUi->resize(85*screenSize/100);

		// Center window (does not work on Wayland)
		this->statesUi->move((screenSize.width()  - this->statesUi->width() )/2,
		                     (screenSize.height() - this->statesUi->height())/2
		                    );
	}

	// Display UI
	this->statesUi->show();
}

/**
 * @brief Provide an initial machine.
 *        The provided initial machine will be the first of:
 *        - Restore an available auto-save, if any,
 *        - Load a machine provided as parameter, if a path
 *          is detected as a parameter,
 *        - An empty FSM.
 */
void StateS::provideInitialMachine()
{
	auto machineStatus = machineManager->getMachineStatus();

	// First check if we have a pending auto-save
	if (machineStatus->getHasAutoSaveFile() == true)
	{
		QFileInfo autoSaveFile{machineStatus->getAutoSaveFilePath()};
		if (autoSaveFile.isFile() == true)
		{
			// Try loading auto-save file
			bool success = this->loadMachineFromFileAndDisplayMessages(autoSaveFile.absoluteFilePath());

			// Clear auto-save anyway
			this->discardAutoSaveFile();

			if (success == true)
			{
				// Update status
				auto machineStatus = machineManager->getMachineStatus();
				machineStatus->markAsEdited();

				// Inform user
				QString dialogText = tr("StateS detected it crashed the last time it was used.");
				dialogText += "<br><br>";
				dialogText += tr("The file that was being edited at that time has been restored.");
				dialogText += "<br><br>";
				dialogText += tr("Warning: if you want to keep the restored file, you have to save it, otherwise it will be definitively lost.");

				auto autoSaveDialog = new QMessageBox{QMessageBox::Warning,
				                                      tr("Recovering from a crash"),
				                                      dialogText,
				                                      QMessageBox::Ok,
				                                      this->statesUi
				                                     };
				autoSaveDialog->exec();

				return;
			}
		}
	}

	// Otherwise, check if the application was given a file as argument
	auto args = QApplication::arguments();
	if (args.count() > 1)
	{
		QFileInfo file{args.at(1)};

		// Only try to load if the argument actually refers to an existing file
		if (file.isFile() == true)
		{
			QString initialFilePath = file.absoluteFilePath();

			// Try to load file
			bool success = this->loadMachineFromFileAndDisplayMessages(initialFilePath);

			if (success == true)
			{
				// Update status
				auto machineStatus = machineManager->getMachineStatus();
				machineStatus->setSaveFilePath(initialFilePath);
				machineStatus->markAsSaved();

				return;
			}
		}
	}

	// If no file was loaded at all, generate a new FSM
	this->generateNewFsm();
}

/**
 * @brief Displays a list of error messages in a modal window.
 *
 * @param errorTitle Title to display above errors list.
 * @param errorList  List of error messages to display.
 */
void StateS::displayErrorMessages(const QString& errorTitle, const QList<QString>& errorList)
{
	auto errorDialog = new ErrorDisplayDialog{errorTitle, errorList, this->statesUi};
	connect(errorDialog, &ErrorDisplayDialog::accepted, errorDialog, &ErrorDisplayDialog::deleteLater);

	errorDialog->open();
}

/**
 * @brief Displays a single error message in a modal window.
 *
 * @param errorTitle Title to display above error message.
 * @param error      Error message to display.
 */
void StateS::displayErrorMessage(const QString& errorTitle, const QString& error)
{
	auto errorDialog = new ErrorDisplayDialog{errorTitle, error, this->statesUi};
	connect(errorDialog, &ErrorDisplayDialog::accepted, errorDialog, &ErrorDisplayDialog::deleteLater);

	errorDialog->open();
}

/**
 * @brief Loads the machine whose path is provided, and
 *        displays error and warning messages if any.
 *
 * @param path Path of the file to load.
 *
 * @return true if the function was able to load a machine
 *         (even if there were errors), false if the file
 *         couldn't be read or wasn't a valid StateS machine.
 */
bool StateS::loadMachineFromFileAndDisplayMessages(const QString& path)
{
	QFileInfo fileInfo{path};
	QList<QString> issues;

	if (fileInfo.exists() == false)
	{
		issues.append(tr("Error!") + " " + tr("StateS couldn't find the selected file."));
		this->displayErrorMessages(tr("Issues occured reading the file. StateS was unable to load machine."), issues);
		return false;
	}

	if ( (fileInfo.permissions() & QFileDevice::ReadUser) == 0)
	{
		issues.append(tr("Error!") + " " + tr("StateS couldn't read the selected file."));
		issues.append("    " + tr("Please check file permissions and make sure you have enough privileges to read it."));
		this->displayErrorMessages(tr("Issues occured reading the file. StateS was unable to load machine."), issues);
		return false;
	}

	if ( (fileInfo.permissions() & QFileDevice::WriteUser) == 0)
	{
		issues.append(tr("Warning!") + " " + tr("This file seems to be read only. You may not be able to save your changes."));
		issues.append("    " + tr("If you encounter an error when saving, try using \"save as\" instead of \"save\"."));
	}

	// Build file parser
	QFile file{path};
	std::shared_ptr<StateSXmlAnalyzer> analyzer;
	try
	{
		analyzer = std::make_shared<StateSXmlAnalyzer>(&file); // Throws StatesException
	}
	catch (const StatesException& e)
	{
		if (e.getCause() != StatesException::Cause_t::file_error) throw;

		// In case of file exception, just do nothing.
		// The error handling will be done below.
	}

	std::shared_ptr<MachineXmlParser> parser;
	if (analyzer != nullptr)
	{
		parser = XmlImportExportBuilder::buildFileParser(&file, analyzer->getMachineType());
	}

	if (parser == nullptr)
	{
		issues.append(tr("Error!") + " " + tr("StateS couldn't read the selected file."));

		if (analyzer->getHasVersion() == true)
		{
			issues.append("    " + tr("While this file seems to be a valid StateS save, StateS was unable to read the file content."));
			auto versionCompatibility = analyzer->getVersionCompatibility();
			switch (versionCompatibility)
			{
			case StateSXmlAnalyzer::VersionCompatibility_t::same_version:
				issues.append("    " + tr("The file may have been altered or is not a StateS save."));
				break;
			case StateSXmlAnalyzer::VersionCompatibility_t::major_newer:
			case StateSXmlAnalyzer::VersionCompatibility_t::minor_newer:
			case StateSXmlAnalyzer::VersionCompatibility_t::patch_newer:
				issues.append("    " + tr("This file has been created with a newer version of StateS and is probably incompatible with this version."));
				issues.append("    " + tr("Please use a newer version of StateS to open this file."));
				issues.append("    " + tr("File version:") + " " + analyzer->getStateSVersion() + " - " + tr("StateS version:") + " " + StateS::getVersion());
				break;
			case StateSXmlAnalyzer::VersionCompatibility_t::major_older:
			case StateSXmlAnalyzer::VersionCompatibility_t::minor_older:
			case StateSXmlAnalyzer::VersionCompatibility_t::patch_older:
				issues.append("    " + tr("This file has been created with an ancient version of StateS and is probably incompatible with this version."));
				issues.append("    " + tr("File version:") + " " + analyzer->getStateSVersion() + " - " + tr("StateS version:") + " " + StateS::getVersion());
				break;
			}
		}
		else // (analyzer->getHasVersion() == false)
		{
			issues.append("    " + tr("This file does not seems to be a StateS save."));
		}

		this->displayErrorMessages(tr("Issues occured reading the file. StateS was unable to load machine."), issues);
		return false;
	}

	// Parse and check for warnings
	parser->doParse();
	issues += parser->getIssues();
	if (issues.isEmpty() == false)
	{
		if (analyzer->getHasVersion() == true)
		{
			QList<QString> versionInfo;
			switch (analyzer->getVersionCompatibility())
			{
			case StateSXmlAnalyzer::VersionCompatibility_t::major_newer:
			case StateSXmlAnalyzer::VersionCompatibility_t::minor_newer:
			case StateSXmlAnalyzer::VersionCompatibility_t::patch_newer:
				versionInfo.append(tr("Warning:") + " " + tr("version mismatch."));
				versionInfo.append("    " + tr("This file has been created with a newer version of StateS."));
				versionInfo.append("    " + tr("The issues below may be due to features that were not yet implemented in your version."));
				versionInfo.append("    " + tr("Please use a newer version of StateS to open this file."));
				versionInfo.append("    " + tr("File version:") + " " + analyzer->getStateSVersion() + " - " + tr("StateS version:") + " " + StateS::getVersion());
				break;
			case StateSXmlAnalyzer::VersionCompatibility_t::major_older:
			case StateSXmlAnalyzer::VersionCompatibility_t::minor_older:
			case StateSXmlAnalyzer::VersionCompatibility_t::patch_older:
				versionInfo.append(tr("Warning:") + " " + tr("version mismatch."));
				versionInfo.append("    " + tr("This file has been created with an ancient version of StateS."));
				versionInfo.append("    " + tr("The issues below may be due to old features that were changed or removed in your version."));
				versionInfo.append("    " + tr("File version:") + " " + analyzer->getStateSVersion() + " - " + tr("StateS version:") + " " + StateS::getVersion());
				break;
			case StateSXmlAnalyzer::VersionCompatibility_t::same_version:
				break;
			}
			if (versionInfo.isEmpty() == false)
			{
				issues =  versionInfo + issues;
			}
		}
		this->displayErrorMessages(tr("Issues occured reading the file. StateS still managed to load machine."), issues);
	}

	// Load new machine
	if (machineManager->getMachine() != nullptr)
	{
		machineManager->clearMachine();
	}
	machineManager->setMachine(parser->getMachine(), parser->getGraphicMachineConfiguration());
	this->statesUi->setView(parser->getViewConfiguration());

	return true;
}

/**
 * @brief This function is called when the auto-save is
 *        no longer required: stop the auto-save timer,
 *        delete the auto-save file and clear the
 *        auto-save memory in the status.
 */
void StateS::discardAutoSaveFile()
{
	this->autoSaveTimer->stop();

	auto machineStatus = machineManager->getMachineStatus();
	if (machineStatus->getHasAutoSaveFile() == true)
	{
		QFile oldSave{machineStatus->getAutoSaveFilePath()};
		oldSave.remove();

		machineStatus->clearAutoSave();
	}
}

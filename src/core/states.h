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

#ifndef STATES_H
#define STATES_H

// Parent
#include <QObject>

// Qt
#include <QSettings>
class QApplication;
class QTranslator;
class QTimer;

// StateS
class StatesUi;
class LangSelectionDialog;


/**
 * @brief The StateS class is the root object of this application.
 *
 * At application launch, it builds and displays the
 * language selection dialog before building the UI.
 *
 * During application run, it is in charge of machine replacements
 * (clear, new) and save files (load, save).
 * It is also in charge of displaying errors related to file parsing.
 *
 * This class also gives access to static functions providing
 * information about the application and to access persistent storage.
 */
class StateS : public QObject
{
	Q_OBJECT

	/////
	// Static functions
public:
	static QString getVersion();
	static QString getCopyrightYears();

	static void     storeSetting   (const QString& setting, const QVariant& value);
	static void     removeSetting  (const QString& setting);
	static bool     hasSetting     (const QString& setting);
	static QVariant retrieveSetting(const QString& setting);

	/////
	// Constructors/destructors
public:
	explicit StateS();
	virtual ~StateS();

	/////
	// Object functions
private slots:
	// Handle signal from language selection dialog
	void languageSelected(QTranslator* translator);

	// Handle signals from main UI
	void generateNewFsm();
	void clearMachine();

	void loadMachine(const QString& path);

	void saveCurrentMachine(const QString& path);
	void saveCurrentMachineInCurrentFile();

	// Handle signal from timer
	void autoSaveNowEventHandler();

	// Handle signals from machine manager
	void machineEditedEventHandler();
	void machineUneditedEventHandler();

private:
	void launchUi();
	void provideInitialMachine();

	void displayErrorMessages(const QString& errorTitle, const QList<QString>& errorList);
	void displayErrorMessage(const QString& errorTitle, const QString& error);

	bool loadMachineFromFileAndDisplayMessages(const QString& path);
	void discardAutoSaveFile();

	/////
	// Object variables
private:
	StatesUi* statesUi     {nullptr};
	QTimer*   autoSaveTimer{nullptr};

};

#endif // STATES_H

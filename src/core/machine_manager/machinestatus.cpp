/*
 * Copyright © 2020-2026 Clément Foucher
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
 * along with this software. If not, see <http://www.gnu.org/licenses/>.
 */

// Current class header
#include "machinestatus.h"

// Qt
#include <QStandardPaths>

// StateS
#include "states.h"


/////
// Constructors/destructors

MachineStatus::MachineStatus()
{
	/////
	// Retrieve folder paths from stored settings

	if (StateS::hasSetting("SaveFolderPath") == true)
	{
		this->saveFolderPath = QFileInfo{StateS::retrieveSetting("SaveFolderPath").toString()};
	}

	if (StateS::hasSetting("ImageExportFolderPath") == true)
	{
		this->imageExportFolderPath = QFileInfo{StateS::retrieveSetting("ImageExportFolderPath").toString()};
	}

	/////
	// Check if there is an auto-save pending

	if (StateS::hasSetting("AutoSaveFilePath") == true)
	{
		this->autoSaveFilePath = QFileInfo{StateS::retrieveSetting("AutoSaveFilePath").toString()};
	}

	/////
	// Use a default path for auto-save file if no (or an incorrect) path was retrieved

	if (this->autoSaveFilePath.isFile() == false)
	{
		this->autoSaveFilePath = QFileInfo{QStandardPaths::writableLocation(QStandardPaths::StateLocation) + "/" + "UnsavedMachine.SfsmS"};
	}
}

/////
// Mutators

void MachineStatus::markAsNew()
{
	this->saveFilePath = QFileInfo{};

	this->autoSaveFilePath = QFileInfo{QStandardPaths::writableLocation(QStandardPaths::StateLocation) + "/" + "UnsavedMachine.SfsmS"};
	this->autoSaveSettingStored = false;

	if (this->unsavedFlag == true)
	{
		this->unsavedFlag = false;
		emit this->unsavedFlagChangedEvent();
	}
}

void MachineStatus::markAsSaved()
{
	if (this->unsavedFlag == false) return;


	this->unsavedFlag = false;
	emit this->unsavedFlagChangedEvent();
}

void MachineStatus::markAsEdited()
{
	if (this->unsavedFlag == true) return;


	this->unsavedFlag = true;
	emit this->unsavedFlagChangedEvent();
}

void MachineStatus::markAsAutoSaved()
{
	if (autoSaveSettingStored == true) return;

	if (this->autoSaveFilePath.isFile() == false) return;


	StateS::storeSetting("AutoSaveFilePath", this->autoSaveFilePath.absoluteFilePath());
	this->autoSaveSettingStored = true;
}

void MachineStatus::clearAutoSave()
{
	StateS::removeSetting("AutoSaveFilePath");
	this->autoSaveSettingStored = false;
}

void MachineStatus::setSaveFilePath(const QString& newPath)
{
	QFileInfo newSavefile{newPath};
	if (newSavefile.absoluteFilePath() == this->saveFilePath.absoluteFilePath()) return;


	// Update file path
	this->saveFilePath = newSavefile;

	// Update folder path, if different
	if (this->saveFilePath.absolutePath() != this->saveFolderPath.absoluteFilePath())
	{
		this->saveFolderPath = QFileInfo{this->saveFilePath.absolutePath()};

		StateS::storeSetting("SaveFolderPath", this->saveFolderPath.absoluteFilePath());
	}

	// Update auto-save file name
	this->autoSaveFilePath = QFileInfo{QStandardPaths::writableLocation(QStandardPaths::StateLocation) + "/" + this->saveFilePath.fileName()};
	this->autoSaveSettingStored = false;

	// Notify that save file path changed
	emit this->saveFilePathChangedEvent();
}

void MachineStatus::setImageExportFolderPath(const QString& newPath)
{
	QFileInfo newExportPath{newPath};
	if (newExportPath.absoluteFilePath() == this->imageExportFolderPath.absoluteFilePath()) return;


	this->imageExportFolderPath = newExportPath;

	StateS::storeSetting("ImageExportFolderPath", this->imageExportFolderPath.absoluteFilePath());
}

/////
// Accessors

bool MachineStatus::getUnsavedFlag() const
{
	return this->unsavedFlag;
}

bool MachineStatus::getHasSaveFile() const
{
	return this->saveFilePath.isFile();
}

bool MachineStatus::getHasAutoSaveFile() const
{
	return this->autoSaveFilePath.isFile();
}

QString MachineStatus::getSaveFilePath() const
{
	return this->saveFilePath.absoluteFilePath();
}

QString MachineStatus::getSaveFolderPath() const
{
	return this->saveFolderPath.absoluteFilePath();
}

QString MachineStatus::getSaveFileName() const
{
	auto fullFileName = this->saveFilePath.fileName();
	return fullFileName.remove(".SfsmS");
}

QString MachineStatus::getAutoSaveFilePath() const
{
	return this->autoSaveFilePath.absoluteFilePath();
}

QString MachineStatus::getImageExportFolderPath() const
{
	return this->imageExportFolderPath.absoluteFilePath();
}

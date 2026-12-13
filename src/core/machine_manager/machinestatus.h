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

#ifndef MACHINESTATUS_H
#define MACHINESTATUS_H

// Parent
#include <QObject>

// Qt
#include <QFileInfo>
#include <QDir>


/**
 * @brief The MachineStatus class stores meta-information required
 * during the application life, such as save status and paths.
 * Its mutators must only be used by the StateS class, with the exception
 * of export paths that are only used by StatesUI, thus managed by it.
 * It also ensures paths are persistent settings by managing their
 * storage and retrieval.
 */
class MachineStatus : public QObject
{
	Q_OBJECT

	/////
	// Constructors/destructors
public:
	explicit MachineStatus();

	/////
	// Object functions
public:
	// Mutators
	void markAsNew();
	void markAsSaved();
	void markAsEdited();
	void markAsAutoSaved();
	void clearAutoSave();

	void setSaveFilePath         (const QString& newPath);
	void setImageExportFolderPath(const QString& newPath);

	// Accessors
	bool getUnsavedFlag()     const;
	bool getHasSaveFile()     const;
	bool getHasAutoSaveFile() const;

	QString getSaveFilePath()          const;
	QString getSaveFolderPath()        const;
	QString getSaveFileName()          const;
	QString getAutoSaveFilePath()      const;
	QString getImageExportFolderPath() const;

	/////
	// Signals
signals:
	void saveFilePathChangedEvent();
	void unsavedFlagChangedEvent();

	/////
	// Object variables
private:
	// Status flag
	bool unsavedFlag          {false};
	bool autoSaveSettingStored{false};

	// File paths
	QFileInfo saveFilePath    {};
	QFileInfo autoSaveFilePath{};

	// Folder paths
	QFileInfo saveFolderPath       {QDir::currentPath()};
	QFileInfo imageExportFolderPath{QDir::currentPath()};

};

#endif // MACHINESTATUS_H

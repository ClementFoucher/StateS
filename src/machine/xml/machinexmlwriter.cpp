/*
 * Copyright © 2017-2026 Clément Foucher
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
#include "machinexmlwriter.h"

// Qt
#include <QXmlStreamWriter>
#include <QFileInfo>
#include <QDir>

// StateS
#include "states.h"
#include "machinemanager.h"
#include "machine.h"
#include "viewconfiguration.h"
#include "machineactuatorcomponent.h"
#include "variable.h"
#include "equation.h"
#include "operand.h"
#include "actiononvariable.h"
#include "statesexception.h"


MachineXmlWriter::MachineXmlWriter(WriteMode_t mode, std::shared_ptr<const ViewConfiguration> viewConfiguration)
{
	this->mode = mode;
	this->viewConfiguration = viewConfiguration;
}

void MachineXmlWriter::writeMachineToFile(const QString& saveFileFullPath) // Throws StatesException
{
	this->createSaveFile(saveFileFullPath); // Throws StatesException
	this->writeMachineToStream();
	this->finalizeSaveFile();
}

QString MachineXmlWriter::getMachineXml()
{
	this->createSaveString();
	this->writeMachineToStream();
	return this->xmlString;
}

void MachineXmlWriter::writeMachineToStream()
{
	auto machine = machineManager->getMachine();
	if (machine == nullptr) return;


	if (this->mode == WriteMode_t::writeToFile)
	{
		this->stream->writeStartElement("StateS");
		this->stream->writeAttribute("Version", StateS::getVersion());

		this->writeUiConfiguration();
	}

	this->stream->writeStartElement("Machine");
	this->stream->writeAttribute("Name", machine->getName());
	this->writeMachineType();

	this->writeMachineVariables();
	this->writeSubmachineToStream();

	this->stream->writeEndElement(); // End Machine tag

	if (this->mode == WriteMode_t::writeToFile)
	{
		this->stream->writeEndElement(); // End StateS tag
	}
}

void MachineXmlWriter::writeActuatorActions(std::shared_ptr<const MachineActuatorComponent> component)
{
	auto machine = machineManager->getMachine();
	if (machine == nullptr) return;


	auto actions = component->getActions();

	if (actions.count() != 0)
	{
		this->stream->writeStartElement("Actions");
		for (auto& action : actions)
		{
			auto targetVariableId = action->getTargetVariableId();

			auto targetVariable = machine->getVariable(targetVariableId);
			if (targetVariable == nullptr) continue;


			this->stream->writeStartElement("Action");

			this->stream->writeAttribute("TargetVariable", targetVariable->getName());

			switch(action->getBehavior())
			{
			case ActionOnVariable::Behavior_t::continuous:
				this->stream->writeAttribute("Behavior", "ActiveOnState");
				break;
			case ActionOnVariable::Behavior_t::pulse:
				this->stream->writeAttribute("Behavior", "Pulse");
				break;
			case ActionOnVariable::Behavior_t::assign:
				this->stream->writeAttribute("Behavior", "Assign");
				break;
			case ActionOnVariable::Behavior_t::none:
				break;
			}

			if (action->getRangeL() != -1)
			{
				this->stream->writeAttribute("RangeL", QString::number(action->getRangeL()));
			}
			if (action->getRangeR() != -1)
			{
				this->stream->writeAttribute("RangeR", QString::number(action->getRangeR()));
			}

			this->stream->writeStartElement("ValueProvider");

			auto valueProvider = action->getValueProvider();
			bool valueWritten = false;
			if (valueProvider != nullptr) // Should not happen: the action enforces an action value equation, but anyway...
			{
				if (valueProvider->getOperator() == Equation::Operator_t::identity)
				{
					auto operand = valueProvider->getOperand(0);
					if (operand != nullptr)
					{
						// Identity operand can mean either a constant or a single variable
						if (operand->getSource() == Operand::Source_t::constant)
						{
							auto constantValue = operand->getInitialValue();
							if (constantValue.isNull() == false)
							{
								this->stream->writeAttribute("Source", "Constant");

								switch (constantValue.getType())
								{
								case MachineValue::Type_t::boolean:
									this->stream->writeAttribute("ConstantType", "Boolean");
									break;
								case MachineValue::Type_t::bitVector:
									this->stream->writeAttribute("ConstantType", "BitVector");
									break;
								case MachineValue::Type_t::natural:
									this->stream->writeAttribute("ConstantType", "Natural");
									break;
								case MachineValue::Type_t::relative:
									this->stream->writeAttribute("ConstantType", "Relative");
									break;
								case MachineValue::Type_t::nullType:
									// Value is not null (checked before): should not happen
									break;
								}

								this->stream->writeAttribute("ConstantValue", constantValue.toRawString());
								valueWritten = true;
							}
						}
						else // (operand->getSource() == Operand::Source_t::variable)
						{
							auto providerVariableId = operand->getVariableId();
							auto providerVariable = machine->getVariable(providerVariableId);

							if (providerVariable != nullptr)
							{
								this->stream->writeAttribute("Source", "Variable");
								this->stream->writeAttribute("VariableName", providerVariable->getName());
								valueWritten = true;
							}
						}
					}
				}
				else // (actionValue->getOperator() != Equation::Operator_t::identity)
				{
					this->stream->writeAttribute("Source", "Equation");
					this->writeEquation(valueProvider);
					valueWritten = true;
				}
			}

			if (valueWritten == false)
			{
				this->stream->writeAttribute("Source", "Null");
			}

			this->stream->writeEndElement(); // Value

			auto condition = action->getCondition();
			if (condition != nullptr)
			{
				this->stream->writeStartElement("Condition");
				this->writeEquation(condition);
				this->stream->writeEndElement(); // Condition
			}

			this->stream->writeEndElement(); // Action
		}
		this->stream->writeEndElement(); // Actions
	}
}

void MachineXmlWriter::writeEquation(std::shared_ptr<const Equation> equation)
{
	if (equation == nullptr) return;

	auto machine = machineManager->getMachine();
	if (machine == nullptr) return;


	this->stream->writeStartElement("Equation");

	bool writeOperandCount = false;
	switch (equation->getOperator())
	{
	case Equation::Operator_t::andOp:
		this->stream->writeAttribute("Operator", "and");
		writeOperandCount = true;
		break;
	case Equation::Operator_t::nandOp:
		this->stream->writeAttribute("Operator", "nand");
		writeOperandCount = true;
		break;
	case Equation::Operator_t::norOp:
		this->stream->writeAttribute("Operator", "nor");
		writeOperandCount = true;
		break;
	case Equation::Operator_t::notOp:
		this->stream->writeAttribute("Operator", "not");
		break;
	case Equation::Operator_t::orOp:
		this->stream->writeAttribute("Operator", "or");
		writeOperandCount = true;
		break;
	case Equation::Operator_t::xnorOp:
		this->stream->writeAttribute("Operator", "xnor");
		writeOperandCount = true;
		break;
	case Equation::Operator_t::xorOp:
		this->stream->writeAttribute("Operator", "xor");
		writeOperandCount = true;
		break;
	case Equation::Operator_t::equalOp:
		this->stream->writeAttribute("Operator", "equals");
		break;
	case Equation::Operator_t::diffOp:
		this->stream->writeAttribute("Operator", "differs");
		break;
	case Equation::Operator_t::greaterThanOp:
		this->stream->writeAttribute("Operator", "greater");
		break;
	case Equation::Operator_t::greaterThanOrEqualToOp:
		this->stream->writeAttribute("Operator", "greaterOrEqual");
		break;
	case Equation::Operator_t::lessThanOp:
		this->stream->writeAttribute("Operator", "less");
		break;
	case Equation::Operator_t::lessThanOrEqualToOp:
		this->stream->writeAttribute("Operator", "lessOrEqual");
		break;
	case Equation::Operator_t::plusOp:
		this->stream->writeAttribute("Operator", "plus");
		break;
	case Equation::Operator_t::minusOp:
		this->stream->writeAttribute("Operator", "minus");
		break;
	case Equation::Operator_t::extractOp:
		this->stream->writeAttribute("Operator", "extract");
		writeOperandCount = true;
		break;
	case Equation::Operator_t::concatOp:
		this->stream->writeAttribute("Operator", "concatenate");
		writeOperandCount = true;
		break;
	case Equation::Operator_t::identity:
		this->stream->writeAttribute("Operator", "identity");
		break;
	}

	if (writeOperandCount == true)
	{
		this->stream->writeAttribute("OperandCount", QString::number(equation->getOperandCount()));
	}

	for (uint i = 0 ; i < equation->getOperandCount() ; i++)
	{
		auto operand = equation->getOperand(i);
		if (operand == nullptr) continue;


		this->stream->writeStartElement("Operand");
		this->stream->writeAttribute("Rank", QString::number(i));

		switch (operand->getSource())
		{
		case Operand::Source_t::equation:
			this->stream->writeAttribute("Source", "Equation");
			this->writeEquation(operand->getEquation());
			break;
		case Operand::Source_t::variable:
		{
			auto variableId = operand->getVariableId();
			auto variable = machine->getVariable(variableId);
			if (variable != nullptr)
			{
				this->stream->writeAttribute("Source", "Variable");
				this->stream->writeAttribute("Name", variable->getName());
			}
			break;
		}
		case Operand::Source_t::constant:
		{
			auto constantValue = operand->getConstant();
			if (constantValue.isNull() == false)
			{
				this->stream->writeAttribute("Source", "Constant");

				switch (constantValue.getType())
				{
				case MachineValue::Type_t::boolean:
					this->stream->writeAttribute("Type", "Boolean");
					break;
				case MachineValue::Type_t::bitVector:
					this->stream->writeAttribute("Type", "BitVector");
					break;
				case MachineValue::Type_t::natural:
					this->stream->writeAttribute("Type", "Natural");
					break;
				case MachineValue::Type_t::relative:
					this->stream->writeAttribute("Type", "Relative");
					break;
				case MachineValue::Type_t::nullType:
					// Constant is not null (checked before): should not happen
					break;
				}

				this->stream->writeAttribute("Value", constantValue.toRawString());
			}

			break;
		}
		}

		this->stream->writeEndElement(); // Operand
	}

	this->stream->writeEndElement(); // Equation
}

void MachineXmlWriter::createSaveFile(const QString& saveFileFullPath) // Throws StatesException
{
	QFileInfo fileInfo{saveFileFullPath};
	if ( (fileInfo.exists() == true) && (fileInfo.isWritable() == false) ) // Replace existing file
	{
		throw StatesException{"MachineXmlWriter", StatesException::Cause_t::file_error, tr("Unable to replace the existing file: permission denied. Check if the file is writable and that you have appropriate rights.")};
	}
	else if (fileInfo.absoluteDir().exists() == false)
	{
		bool result = fileInfo.absoluteDir().mkpath(".");
		if (result == false)
		{
			throw StatesException{"MachineXmlWriter", StatesException::Cause_t::file_error, tr("The specified directory doesn't exist and StateS was unable to create it.")};
		}
	}

	this->file = std::make_unique<QFile>(saveFileFullPath);
	bool fileOpened = file->open(QIODevice::WriteOnly);
	if (fileOpened == false)
	{
		throw StatesException{"MachineXmlWriter", StatesException::Cause_t::file_error, tr("Unable to open the file in write mode.")};
	}

	this->stream = std::make_shared<QXmlStreamWriter>(this->file.get());

	this->stream->setAutoFormatting(true);
	this->stream->writeStartDocument();
}

void MachineXmlWriter::createSaveString()
{
	this->xmlString = QString();
	this->stream = std::make_shared<QXmlStreamWriter>(&this->xmlString);
	this->stream->setAutoFormatting(true);
	this->stream->setAutoFormattingIndent(0);
}

void MachineXmlWriter::finalizeSaveFile()
{
	this->file->close();
	this->file = nullptr;
}

void MachineXmlWriter::writeUiConfiguration()
{
	if (this->viewConfiguration == nullptr) return;


	this->stream->writeStartElement("Configuration");

	this->stream->writeStartElement("ViewScale");
	this->stream->writeAttribute("Value", QString::number(this->viewConfiguration->zoomLevel));
	this->stream->writeEndElement();

	this->stream->writeStartElement("ViewCentralPoint");
	this->stream->writeAttribute("X", QString::number(this->viewConfiguration->viewCenter.x() + this->viewConfiguration->sceneTranslation.x()));
	this->stream->writeAttribute("Y", QString::number(this->viewConfiguration->viewCenter.y() + this->viewConfiguration->sceneTranslation.y()));
	this->stream->writeEndElement();

	this->stream->writeEndElement();
}

void MachineXmlWriter::writeMachineVariables()
{
	auto machine = machineManager->getMachine();
	if (machine == nullptr) return;


	this->stream->writeStartElement("Variables");

	for (auto& variableId : machine->getInputVariablesIds())
	{
		this->writeMachineVariable(Machine::VariableNature_t::input, variableId);
	}

	for (auto& variableId : machine->getInternalVariablesIds())
	{
		this->writeMachineVariable(Machine::VariableNature_t::internal, variableId);
	}

	for (auto& variableId : machine->getOutputVariablesIds())
	{
		this->writeMachineVariable(Machine::VariableNature_t::output, variableId);
	}

	for (auto& variableId : machine->getConstantsIds())
	{
		this->writeMachineVariable(Machine::VariableNature_t::constant, variableId);
	}

	this->stream->writeEndElement();
}

void MachineXmlWriter::writeMachineVariable(Machine::VariableNature_t nature, ComponentId variableId)
{
	auto machine = machineManager->getMachine();
	if (machine == nullptr) return;

	auto variable = machine->getVariable(variableId);
	if (variable == nullptr) return;

	auto variableValue = variable->getInitialValue();
	if (variableValue.isNull()) return;


	switch (nature)
	{
	case Machine::VariableNature_t::input:
		this->stream->writeStartElement("Input");
		break;
	case Machine::VariableNature_t::internal:
		this->stream->writeStartElement("Internal");
		break;
	case Machine::VariableNature_t::output:
		this->stream->writeStartElement("Output");
		break;
	case Machine::VariableNature_t::constant:
		this->stream->writeStartElement("Constant");
		break;
	}

	// Name
	this->stream->writeAttribute("Name", variable->getName());

	// Type
	switch (variable->getType())
	{
	case MachineValue::Type_t::boolean:
		this->stream->writeAttribute("Type", "Boolean");
		break;
	case MachineValue::Type_t::bitVector:
		this->stream->writeAttribute("Type", "BitVector");
		break;
	case MachineValue::Type_t::natural:
		this->stream->writeAttribute("Type", "Natural");
		break;
	case MachineValue::Type_t::relative:
		this->stream->writeAttribute("Type", "Relative");
		break;
	case MachineValue::Type_t::nullType:
		// Variable is not null (checked before): should not happen
		break;
	}

	// Value
	this->stream->writeAttribute("Value", variable->getInitialValue().toRawString());

	// Memorized
	if (variable->getMemorized() == true)
	{
		this->stream->writeAttribute("Memorized", "true");
	}

	// Id
	if (this->mode == WriteMode_t::writeToUndo)
	{
		this->stream->writeAttribute("Id", QString::number(static_cast<uint32_t>(variableId)));
	}

	this->stream->writeEndElement();
}

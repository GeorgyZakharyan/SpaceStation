#include <stdexcept>
#include "Commands.h"
#include "StationSaver.h"
#include "StationLoader.h"

ActivateModuleCommand::ActivateModuleCommand(const std::shared_ptr<StationMediator>& mediator, int moduleIndex)
    : Command(mediator), moduleIndex_(moduleIndex) {}

void ActivateModuleCommand::execute()
{
    finish(mediator_->activateModule(moduleIndex_));
}

std::string ActivateModuleCommand::getName() const
{
    return "activate " + std::to_string(moduleIndex_);
}

bool ActivateModuleCommand::canUndo() const
{
    return true;
}

bool ActivateModuleCommand::undo()
{
    bool result = mediator_->deactivateModule(moduleIndex_);
    result_ = mediator_->getLastMessage();
    return result;
}

DeactivateModuleCommand::DeactivateModuleCommand(const std::shared_ptr<StationMediator>& mediator, int moduleIndex)
    : Command(mediator), moduleIndex_(moduleIndex) {}

void DeactivateModuleCommand::execute()
{
    finish(mediator_->deactivateModule(moduleIndex_));
}

std::string DeactivateModuleCommand::getName() const
{
    return "deactivate " + std::to_string(moduleIndex_);
}

bool DeactivateModuleCommand::canUndo() const
{
    return true;
}

bool DeactivateModuleCommand::undo()
{
    bool result = mediator_->activateModule(moduleIndex_);
    result_ = mediator_->getLastMessage();
    return result;
}

MoveModuleCommand::MoveModuleCommand(const std::shared_ptr<StationMediator>& mediator, int fromIndex, int toIndex)
    : Command(mediator), fromIndex_(fromIndex), toIndex_(toIndex) {}

void MoveModuleCommand::execute()
{
    finish(mediator_->moveModule(fromIndex_, toIndex_));
}

std::string MoveModuleCommand::getName() const
{
    return "move " + std::to_string(fromIndex_) + " " + std::to_string(toIndex_);
}

bool MoveModuleCommand::canUndo() const
{
    return true;
}

bool MoveModuleCommand::undo()
{
    bool result = mediator_->moveModule(toIndex_, fromIndex_);
    result_ = mediator_->getLastMessage();
    return result;
}

RepairModuleCommand::RepairModuleCommand(const std::shared_ptr<StationMediator>& mediator, int moduleIndex)
    : Command(mediator), moduleIndex_(moduleIndex), oldDurability_(0), spentEnergy_(0) {}

void RepairModuleCommand::execute()
{
    oldDurability_ = mediator_->getModuleDurability(moduleIndex_);
    int energyBefore = mediator_->getCenter().getEnergy();
    bool success = mediator_->repairModule(moduleIndex_);
    spentEnergy_ = energyBefore - mediator_->getCenter().getEnergy();
    finish(success);
}

std::string RepairModuleCommand::getName() const
{
    return "repair " + std::to_string(moduleIndex_);
}

bool RepairModuleCommand::canUndo() const
{
    return true;
}

bool RepairModuleCommand::undo()
{
    bool result = mediator_->undoRepair(moduleIndex_, oldDurability_, spentEnergy_);
    result_ = mediator_->getLastMessage();
    return result;
}

DistributeEnergyCommand::DistributeEnergyCommand(const std::shared_ptr<StationMediator>& mediator, int moduleIndex, int percent)
    : Command(mediator), moduleIndex_(moduleIndex), percent_(percent), oldPercent_(0) {}

void DistributeEnergyCommand::execute()
{
    oldPercent_ = mediator_->getEnergyPercent(moduleIndex_);
    finish(mediator_->distributeEnergy(moduleIndex_, percent_));
}

std::string DistributeEnergyCommand::getName() const
{
    return "energy " + std::to_string(moduleIndex_) + " " + std::to_string(percent_);
}

bool DistributeEnergyCommand::canUndo() const
{
    return true;
}

bool DistributeEnergyCommand::undo()
{
    bool result = mediator_->distributeEnergy(moduleIndex_, oldPercent_);
    result_ = mediator_->getLastMessage();
    return result;
}

StartResearchCommand::StartResearchCommand(const std::shared_ptr<StationMediator>& mediator, int moduleIndex)
    : Command(mediator), moduleIndex_(moduleIndex) {}

void StartResearchCommand::execute()
{
    finish(mediator_->startResearch(moduleIndex_));
}

std::string StartResearchCommand::getName() const
{
    return "research " + std::to_string(moduleIndex_);
}

BuildModuleCommand::BuildModuleCommand(const std::shared_ptr<StationMediator>& mediator, const std::string& type, const std::string& name)
    : Command(mediator), type_(type), name_(name), builtId_(-1) {}

void BuildModuleCommand::execute()
{
    bool success = mediator_->buildModule(type_, name_);
    if (success)
    {
        builtId_ = mediator_->getLastBuiltId();
    }
    finish(success);
}

std::string BuildModuleCommand::getName() const
{
    return "build " + type_ + " \"" + name_ + "\"";
}

bool BuildModuleCommand::canUndo() const
{
    return true;
}

bool BuildModuleCommand::undo()
{
    bool result = mediator_->undoBuild(builtId_);
    result_ = mediator_->getLastMessage();
    return result;
}

StatusCommand::StatusCommand(const std::shared_ptr<StationMediator>& mediator, int moduleIndex)
    : Command(mediator), moduleIndex_(moduleIndex) {}

void StatusCommand::execute()
{
    finish(mediator_->getStatus(moduleIndex_));
}

std::string StatusCommand::getName() const
{
    if (moduleIndex_ == -1)
    {
        return "status";
    }
    return "status " + std::to_string(moduleIndex_);
}

DamageModuleCommand::DamageModuleCommand(const std::shared_ptr<StationMediator>& mediator, int moduleIndex, int amount)
    : Command(mediator), moduleIndex_(moduleIndex), amount_(amount) {}

void DamageModuleCommand::execute()
{
    finish(mediator_->damageModule(moduleIndex_, amount_));
}

std::string DamageModuleCommand::getName() const
{
    return "damage " + std::to_string(moduleIndex_) + " " + std::to_string(amount_);
}

ChangeEnvironmentCommand::ChangeEnvironmentCommand(const std::shared_ptr<StationMediator>& mediator, const std::string& type)
    : Command(mediator), type_(type) {}

void ChangeEnvironmentCommand::execute()
{
    oldType_ = mediator_->getEnvironmentType();
    finish(mediator_->changeEnvironment(type_));
}

std::string ChangeEnvironmentCommand::getName() const
{
    return "env " + type_;
}

bool ChangeEnvironmentCommand::canUndo() const
{
    return true;
}

bool ChangeEnvironmentCommand::undo()
{
    bool result = mediator_->changeEnvironment(oldType_);
    result_ = mediator_->getLastMessage();
    return result;
}

SetLoggerCommand::SetLoggerCommand(const std::shared_ptr<StationMediator>& mediator, const std::string& type, const std::string& fileName)
    : Command(mediator), type_(type), fileName_(fileName) {}

void SetLoggerCommand::execute()
{
    finish(mediator_->changeLogger(type_, fileName_));
}

std::string SetLoggerCommand::getName() const
{
    return "set_logger " + type_ + (fileName_.empty() ? "" : " " + fileName_);
}

SetFormatCommand::SetFormatCommand(const std::shared_ptr<StationMediator>& mediator, const std::string& type)
    : Command(mediator), type_(type) {}

void SetFormatCommand::execute()
{
    finish(mediator_->changeFormat(type_));
}

std::string SetFormatCommand::getName() const
{
    return "set_format " + type_;
}

ListModulesCommand::ListModulesCommand(const std::shared_ptr<StationMediator>& mediator) : Command(mediator) {}

void ListModulesCommand::execute()
{
    finish(mediator_->listModules());
}

std::string ListModulesCommand::getName() const
{
    return "list_modules";
}


SaveStationCommand::SaveStationCommand(const std::shared_ptr<StationMediator>& mediator, const std::string& filename)
    : Command(mediator), filename_(filename) {}

void SaveStationCommand::execute()
{
    try
    {
        StationSaver saver;
        saver.save(*mediator_, filename_);
        done_ = true;
        result_ = "Состояние станции сохранено в файл \"" + filename_ + "\".";
    }
    catch (const std::runtime_error& e)
    {
        done_ = false;
        result_ = std::string("Ошибка сохранения: ") + e.what();
    }
}

std::string SaveStationCommand::getName() const
{
    return "save " + filename_;
}

LoadStationCommand::LoadStationCommand(const std::shared_ptr<StationMediator>& mediator, const std::string& filename)
    : Command(mediator), filename_(filename) {}

void LoadStationCommand::execute()
{
    try
    {
        StationLoader loader;
        StationMemento memento = loader.load(filename_);    // проверка файла и разбор
        mediator_->restore(memento);                        // проверка значений и замена состояния
        done_ = true;
        result_ = "Состояние станции загружено из файла \"" + filename_ + "\".";
    }
    catch (const std::runtime_error& e)
    {
        done_ = false;
        result_ = std::string("Ошибка загрузки: ") + e.what() + ". Текущее состояние станции не изменено.";
    }
}

std::string LoadStationCommand::getName() const
{
    return "load " + filename_;
}

TriggerEventCommand::TriggerEventCommand(const std::shared_ptr<StationMediator>& mediator, const std::string& type, int moduleIndex)
    : Command(mediator), type_(type), moduleIndex_(moduleIndex) {}

void TriggerEventCommand::execute()
{
    finish(mediator_->triggerEvent(type_, moduleIndex_));
}

std::string TriggerEventCommand::getName() const
{
    return "trigger event " + type_ + " " + std::to_string(moduleIndex_);
}

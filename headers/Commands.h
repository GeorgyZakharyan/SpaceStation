#pragma once
#include "Command.h"

class ActivateModuleCommand : public Command
{
private:
    int moduleIndex_;
public:
    ActivateModuleCommand(const std::shared_ptr<StationMediator>& mediator, int moduleIndex);
    void execute() override;
    std::string getName() const override;
    bool canUndo() const override;
    bool undo() override;
};

class DeactivateModuleCommand : public Command
{
private:
    int moduleIndex_;
public:
    DeactivateModuleCommand(const std::shared_ptr<StationMediator>& mediator, int moduleIndex);
    void execute() override;
    std::string getName() const override;
    bool canUndo() const override;
    bool undo() override;
};

class MoveModuleCommand : public Command
{
private:
    int fromIndex_;
    int toIndex_;
public:
    MoveModuleCommand(const std::shared_ptr<StationMediator>& mediator, int fromIndex, int toIndex);
    void execute() override;
    std::string getName() const override;
    bool canUndo() const override;
    bool undo() override;
};

class RepairModuleCommand : public Command
{
private:
    int moduleIndex_;
    int oldDurability_;
    int spentEnergy_;
public:
    RepairModuleCommand(const std::shared_ptr<StationMediator>& mediator, int moduleIndex);
    void execute() override;
    std::string getName() const override;
    bool canUndo() const override;
    bool undo() override;
};

class DistributeEnergyCommand : public Command
{
private:
    int moduleIndex_;
    int percent_;
    int oldPercent_;
public:
    DistributeEnergyCommand(const std::shared_ptr<StationMediator>& mediator, int moduleIndex, int percent);
    void execute() override;
    std::string getName() const override;
    bool canUndo() const override;
    bool undo() override;
};

class StartResearchCommand : public Command
{
private:
    int moduleIndex_;
public:
    StartResearchCommand(const std::shared_ptr<StationMediator>& mediator, int moduleIndex);
    void execute() override;
    std::string getName() const override;
};

class BuildModuleCommand : public Command
{
private:
    std::string type_;
    std::string name_;
    int builtId_;
public:
    BuildModuleCommand(const std::shared_ptr<StationMediator>& mediator, const std::string& type, const std::string& name);
    void execute() override;
    std::string getName() const override;
    bool canUndo() const override;
    bool undo() override;
};

class StatusCommand : public Command
{
private:
    int moduleIndex_;
public:
    StatusCommand(const std::shared_ptr<StationMediator>& mediator, int moduleIndex = -1);
    void execute() override;
    std::string getName() const override;
};

class DamageModuleCommand : public Command
{
private:
    int moduleIndex_;
    int amount_;
public:
    DamageModuleCommand(const std::shared_ptr<StationMediator>& mediator, int moduleIndex, int amount);
    void execute() override;
    std::string getName() const override;
};

class ChangeEnvironmentCommand : public Command
{
private:
    std::string type_;
    std::string oldType_;
public:
    ChangeEnvironmentCommand(const std::shared_ptr<StationMediator>& mediator, const std::string& type);
    void execute() override;
    std::string getName() const override;
    bool canUndo() const override;
    bool undo() override;
};

class SetLoggerCommand : public Command
{
private:
    std::string type_;
    std::string fileName_;
public:
    SetLoggerCommand(const std::shared_ptr<StationMediator>& mediator, const std::string& type, const std::string& fileName);
    void execute() override;
    std::string getName() const override;
};

class SetFormatCommand : public Command
{
private:
    std::string type_;
public:
    SetFormatCommand(const std::shared_ptr<StationMediator>& mediator, const std::string& type);
    void execute() override;
    std::string getName() const override;
};

class ListModulesCommand : public Command
{
public:
    explicit ListModulesCommand(const std::shared_ptr<StationMediator>& mediator);
    void execute() override;
    std::string getName() const override;
};

class SaveStationCommand : public Command
{
private:
    std::string filename_;
public:
    SaveStationCommand(const std::shared_ptr<StationMediator>& mediator, const std::string& filename);
    void execute() override;
    std::string getName() const override;
};

class LoadStationCommand : public Command
{
private:
    std::string filename_;
public:
    LoadStationCommand(const std::shared_ptr<StationMediator>& mediator, const std::string& filename);
    void execute() override;
    std::string getName() const override;
};

class TriggerEventCommand : public Command
{
private:
    std::string type_;
    int moduleIndex_;
public:
    TriggerEventCommand(const std::shared_ptr<StationMediator>& mediator, const std::string& type, int moduleIndex);
    void execute() override;
    std::string getName() const override;
};

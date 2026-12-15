#pragma once
#include "Handler.h"

class ActivateHandler : public Handler
{
protected:
    std::string getKeyword() const override;
    void process(const std::vector<std::string>& words) override;
public:
    explicit ActivateHandler(StationFacade* facade);
};

class DeactivateHandler : public Handler
{
protected:
    std::string getKeyword() const override;
    void process(const std::vector<std::string>& words) override;
public:
    explicit DeactivateHandler(StationFacade* facade);
};

class MoveHandler : public Handler
{
protected:
    std::string getKeyword() const override;
    void process(const std::vector<std::string>& words) override;
public:
    explicit MoveHandler(StationFacade* facade);
};

class RepairHandler : public Handler
{
protected:
    std::string getKeyword() const override;
    void process(const std::vector<std::string>& words) override;
public:
    explicit RepairHandler(StationFacade* facade);
};

class EnergyHandler : public Handler
{
protected:
    std::string getKeyword() const override;
    void process(const std::vector<std::string>& words) override;
public:
    explicit EnergyHandler(StationFacade* facade);
};

class ResearchHandler : public Handler
{
protected:
    std::string getKeyword() const override;
    void process(const std::vector<std::string>& words) override;
public:
    explicit ResearchHandler(StationFacade* facade);
};

class BuildHandler : public Handler
{
protected:
    std::string getKeyword() const override;
    void process(const std::vector<std::string>& words) override;
public:
    explicit BuildHandler(StationFacade* facade);
};

class StatusHandler : public Handler
{
protected:
    std::string getKeyword() const override;
    void process(const std::vector<std::string>& words) override;
public:
    explicit StatusHandler(StationFacade* facade);
};

class HelpHandler : public Handler
{
protected:
    std::string getKeyword() const override;
    void process(const std::vector<std::string>& words) override;
public:
    explicit HelpHandler(StationFacade* facade);
};

class ExitHandler : public Handler
{
protected:
    std::string getKeyword() const override;
    void process(const std::vector<std::string>& words) override;
public:
    explicit ExitHandler(StationFacade* facade);
};

class DamageHandler : public Handler
{
protected:
    std::string getKeyword() const override;
    void process(const std::vector<std::string>& words) override;
public:
    explicit DamageHandler(StationFacade* facade);
};

class EnvHandler : public Handler 
{
protected:
    std::string getKeyword() const override;
    void process(const std::vector<std::string>& words) override;
public:
    explicit EnvHandler(StationFacade* facade);
};

class UndoHandler : public Handler
{
protected:
    std::string getKeyword() const override;
    void process(const std::vector<std::string>& words) override;
public:
    explicit UndoHandler(StationFacade* facade);
};


class SetLoggerHandler : public Handler
{
protected:
    std::string getKeyword() const override;
    void process(const std::vector<std::string>& words) override;
public:
    explicit SetLoggerHandler(StationFacade* facade);
};

class SetFormatHandler : public Handler
{
protected:
    std::string getKeyword() const override;
    void process(const std::vector<std::string>& words) override;
public:
    explicit SetFormatHandler(StationFacade* facade);
};

class ListModulesHandler : public Handler
{
protected:
    std::string getKeyword() const override;
    void process(const std::vector<std::string>& words) override;
public:
    explicit ListModulesHandler(StationFacade* facade);
};


// ===== ЛР5 =====
class SaveStationHandler : public Handler
{
protected:
    std::string getKeyword() const override;
    void process(const std::vector<std::string>& words) override;
public:
    explicit SaveStationHandler(StationFacade* facade);
};

class LoadStationHandler : public Handler
{
protected:
    std::string getKeyword() const override;
    void process(const std::vector<std::string>& words) override;
public:
    explicit LoadStationHandler(StationFacade* facade);
};

class TriggerHandler : public Handler
{
protected:
    std::string getKeyword() const override;
    void process(const std::vector<std::string>& words) override;
public:
    explicit TriggerHandler(StationFacade* facade);
};

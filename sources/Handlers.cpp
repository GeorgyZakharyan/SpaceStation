#include <cctype>
#include "Handlers.h"
#include "StationFacade.h"
#include "Commands.h"


ActivateHandler::ActivateHandler(StationFacade* facade) : Handler(facade) {}

std::string ActivateHandler::getKeyword() const
{
    return "activate";
}

void ActivateHandler::process(const std::vector<std::string>& words)
{
    int index;
    if (words.size() != 2 || !toInt(words[1], index))
    {
        showError("activate <индекс>");
        return;
    }
    facade_->executeCommand(std::make_shared<ActivateModuleCommand>(facade_->getMediator(), index));
}

DeactivateHandler::DeactivateHandler(StationFacade* facade) : Handler(facade) {}

std::string DeactivateHandler::getKeyword() const
{
    return "deactivate";
}

void DeactivateHandler::process(const std::vector<std::string>& words)
{
    int index;
    if (words.size() != 2 || !toInt(words[1], index))
    {
        showError("deactivate <индекс>");
        return;
    }
    facade_->executeCommand(std::make_shared<DeactivateModuleCommand>(facade_->getMediator(), index));
}

MoveHandler::MoveHandler(StationFacade* facade) : Handler(facade) {}

std::string MoveHandler::getKeyword() const
{
    return "move";
}

void MoveHandler::process(const std::vector<std::string>& words)
{
    int from;
    int to;
    if (words.size() != 3 || !toInt(words[1], from) || !toInt(words[2], to))
    {
        showError("move <индекс> <новый_индекс>");
        return;
    }
    facade_->executeCommand(std::make_shared<MoveModuleCommand>(facade_->getMediator(), from, to));
}

RepairHandler::RepairHandler(StationFacade* facade) : Handler(facade) {}

std::string RepairHandler::getKeyword() const
{
    return "repair";
}

void RepairHandler::process(const std::vector<std::string>& words)
{
    int index;
    if (words.size() != 2 || !toInt(words[1], index))
    {
        showError("repair <индекс>");
        return;
    }
    facade_->executeCommand(std::make_shared<RepairModuleCommand>(facade_->getMediator(), index));
}

EnergyHandler::EnergyHandler(StationFacade* facade) : Handler(facade) {}

std::string EnergyHandler::getKeyword() const
{
    return "energy";
}

void EnergyHandler::process(const std::vector<std::string>& words)
{
    int index;
    int percent;
    if (words.size() != 3 || !toInt(words[1], index) || !toInt(words[2], percent))
    {
        showError("energy <индекс> <процент>");
        return;
    }
    facade_->executeCommand(std::make_shared<DistributeEnergyCommand>(facade_->getMediator(), index, percent));
}

ResearchHandler::ResearchHandler(StationFacade* facade) : Handler(facade) {}

std::string ResearchHandler::getKeyword() const
{
    return "research";
}

void ResearchHandler::process(const std::vector<std::string>& words)
{
    int index;
    if (words.size() != 2 || !toInt(words[1], index))
    {
        showError("research <индекс>");
        return;
    }
    facade_->executeCommand(std::make_shared<StartResearchCommand>(facade_->getMediator(), index));
}

BuildHandler::BuildHandler(StationFacade* facade) : Handler(facade) {}

std::string BuildHandler::getKeyword() const
{
    return "build";
}

void BuildHandler::process(const std::vector<std::string>& words)
{
    if (words.size() < 2)
    {
        showError("build <тип> [имя]");
        return;
    }

    std::string name = words[1] + "_" + std::to_string(facade_->getMediator()->getCenter().getModuleCount() + 1);

    if (words.size() >= 3)
    {
        name = words[2];
        for (size_t i = 3; i < words.size(); i++)
        {
            name += " " + words[i];
        }
    }
    facade_->executeCommand(std::make_shared<BuildModuleCommand>(facade_->getMediator(), words[1], name));
}

StatusHandler::StatusHandler(StationFacade* facade) : Handler(facade) {}

std::string StatusHandler::getKeyword() const
{
    return "status";
}

void StatusHandler::process(const std::vector<std::string>& words)
{
    int index = -1;
    if (words.size() > 2 || (words.size() == 2 && !toInt(words[1], index)))
    {
        showError("status [индекс]");
        return;
    }
    facade_->executeCommand(std::make_shared<StatusCommand>(facade_->getMediator(), index));
}

HelpHandler::HelpHandler(StationFacade* facade) : Handler(facade) {}

std::string HelpHandler::getKeyword() const
{
    return "help";
}

void HelpHandler::process(const std::vector<std::string>&)
{
    facade_->showMessage(
        "Доступные команды:\n"
        "  activate <индекс>           - включить модуль\n"
        "  deactivate <индекс>         - выключить модуль\n"
        "  move <индекс> <новый_индекс> - переместить модуль\n"
        "  repair <индекс>             - отремонтировать модуль\n"
        "  status [индекс]             - показать статус (без индекса - общая статистика)\n"
        "  energy <индекс> <процент>   - выделить модулю долю энергии\n"
        "  research <индекс>           - запустить исследование\n"
        "  build <тип> [имя]           - построить модуль (crew, galley, solar, backup, biology, workshop,\n"
        "                                medical, coworking, reactor, physics, astronomy)\n"
        "  damage <индекс> [урон]      - нанести модулю урон (для проверки ремонта)\n"
        "  env <earth|deep|asteroid>   - сменить окружение\n"
        "  undo                        - отменить последнюю команду\n"
        "  set_logger <console|file <имя>|null> - куда писать журнал (консоль, файл или никуда)\n"
        "  set_format <text|json|csv>  - формат записей журнала\n"
        "  list_modules                - список модулей одной строкой\n"
        "  save <файл>                 - сохранить состояние станции в файл\n"
        "  load <файл>                 - загрузить состояние станции из файла (с проверкой файла)\n"
        "  trigger event <solar_storm|meteor|cargo|anomaly> [индекс] - внешнее событие\n"
        "  help                        - справка\n"
        "  exit                        - выход");
}

ExitHandler::ExitHandler(StationFacade* facade) : Handler(facade) {}

std::string ExitHandler::getKeyword() const
{
    return "exit";
}

void ExitHandler::process(const std::vector<std::string>&)
{
    facade_->showMessage("Выход из системы управления станцией.");
    facade_->stop();
}

DamageHandler::DamageHandler(StationFacade* facade) : Handler(facade) {}

std::string DamageHandler::getKeyword() const
{
    return "damage";
}

void DamageHandler::process(const std::vector<std::string>& words)
{
    int index;
    int amount = 30;
    if (words.size() < 2 || words.size() > 3 || !toInt(words[1], index) || (words.size() == 3 && !toInt(words[2], amount)))
    {
        showError("damage <индекс> [урон]");
        return;
    }
    facade_->executeCommand(std::make_shared<DamageModuleCommand>(facade_->getMediator(), index, amount));
}

EnvHandler::EnvHandler(StationFacade* facade) : Handler(facade) {}

std::string EnvHandler::getKeyword() const
{
    return "env";
}

void EnvHandler::process(const std::vector<std::string>& words)
{
    if (words.size() != 2)
    {
        showError("env <earth|deep|asteroid>");
        return;
    }
    facade_->executeCommand(std::make_shared<ChangeEnvironmentCommand>(facade_->getMediator(), words[1]));
}

UndoHandler::UndoHandler(StationFacade* facade) : Handler(facade) {}

std::string UndoHandler::getKeyword() const
{
    return "undo";
}

void UndoHandler::process(const std::vector<std::string>& words)
{
    if (words.size() != 1)
    {
        showError("undo");
        return;
    }
    facade_->undo();
}

SetLoggerHandler::SetLoggerHandler(StationFacade* facade) : Handler(facade) {}

std::string SetLoggerHandler::getKeyword() const
{
    return "set_logger";
}

void SetLoggerHandler::process(const std::vector<std::string>& words)
{
    std::string type = words.size() > 1 ? words[1] : "";
    for (size_t i = 0; i < type.size(); i++)
    {
        type[i] = (char)std::tolower((unsigned char)type[i]);
    }
    bool isFile = words.size() == 3 && type == "file";
    bool isSimple = words.size() == 2 && type != "file";
    if (!isFile && !isSimple)
    {
        showError("set_logger <console|null>  или  set_logger file <имя_файла>");
        return;
    }
    std::string fileName = isFile ? words[2] : "";
    facade_->executeCommand(std::make_shared<SetLoggerCommand>(facade_->getMediator(), type, fileName));
}

SetFormatHandler::SetFormatHandler(StationFacade* facade) : Handler(facade) {}

std::string SetFormatHandler::getKeyword() const
{
    return "set_format";
}

void SetFormatHandler::process(const std::vector<std::string>& words)
{
    if (words.size() != 2)
    {
        showError("set_format <text|json|csv>");
        return;
    }
    facade_->executeCommand(std::make_shared<SetFormatCommand>(facade_->getMediator(), words[1]));
}

ListModulesHandler::ListModulesHandler(StationFacade* facade) : Handler(facade) {}

std::string ListModulesHandler::getKeyword() const
{
    return "list_modules";
}

void ListModulesHandler::process(const std::vector<std::string>& words)
{
    if (words.size() != 1)
    {
        showError("list_modules");
        return;
    }
    facade_->executeCommand(std::make_shared<ListModulesCommand>(facade_->getMediator()));
}


SaveStationHandler::SaveStationHandler(StationFacade* facade) : Handler(facade) {}

std::string SaveStationHandler::getKeyword() const
{
    return "save";
}

void SaveStationHandler::process(const std::vector<std::string>& words)
{
    if (words.size() != 2)
    {
        showError("save <имя_файла>");
        return;
    }
    facade_->saveStation(words[1]);
}

LoadStationHandler::LoadStationHandler(StationFacade* facade) : Handler(facade) {}

std::string LoadStationHandler::getKeyword() const
{
    return "load";
}

void LoadStationHandler::process(const std::vector<std::string>& words)
{
    if (words.size() != 2)
    {
        showError("load <имя_файла>");
        return;
    }
    facade_->loadStation(words[1]);
}

TriggerHandler::TriggerHandler(StationFacade* facade) : Handler(facade) {}

std::string TriggerHandler::getKeyword() const
{
    return "trigger";
}

void TriggerHandler::process(const std::vector<std::string>& words)
{
    int index = 0;
    if (words.size() < 3 || words.size() > 4 || words[1] != "event" || (words.size() == 4 && !toInt(words[3], index)))
    {
        showError("trigger event <solar_storm|meteor|cargo|anomaly> [индекс_модуля]");
        return;
    }
    facade_->executeCommand(std::make_shared<TriggerEventCommand>(facade_->getMediator(), words[2], index));
}

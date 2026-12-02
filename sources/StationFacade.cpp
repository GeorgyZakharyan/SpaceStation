#include <iostream>
#include "StationFacade.h"
#include "Commands.h"
#include "Handlers.h"
#include "LoggingProxy.h"

StationFacade::StationFacade(const std::string& name, size_t maxModules, int energy, int oxygen, int safetyLevel)
    : mediator_(std::make_shared<StationMediator>(name, maxModules, energy, oxygen, safetyLevel)),
      running_(true), outputEnabled_(true), lastSuccess_(true)
{
    buildChain();
}

void StationFacade::buildChain()
{
    std::shared_ptr<Handler> help(new HelpHandler(this));
    std::shared_ptr<Handler> activate(new ActivateHandler(this));
    std::shared_ptr<Handler> deactivate(new DeactivateHandler(this));
    std::shared_ptr<Handler> move(new MoveHandler(this));
    std::shared_ptr<Handler> repair(new RepairHandler(this));
    std::shared_ptr<Handler> energy(new EnergyHandler(this));
    std::shared_ptr<Handler> research(new ResearchHandler(this));
    std::shared_ptr<Handler> build(new BuildHandler(this));
    std::shared_ptr<Handler> status(new StatusHandler(this));
    std::shared_ptr<Handler> damage(new DamageHandler(this));
    std::shared_ptr<Handler> env(new EnvHandler(this));
    std::shared_ptr<Handler> undo(new UndoHandler(this));
    std::shared_ptr<Handler> exit(new ExitHandler(this));

    help->setNext(activate);
    activate->setNext(deactivate);
    deactivate->setNext(move);
    move->setNext(repair);
    repair->setNext(energy);
    energy->setNext(research);
    research->setNext(build);
    build->setNext(status);
    status->setNext(damage);
    damage->setNext(env);
    env->setNext(undo);
    undo->setNext(exit);

    chain_ = help;
}

bool StationFacade::activateModule(int index)
{
    return executeCommand(std::make_shared<ActivateModuleCommand>(mediator_, index));
}

bool StationFacade::deactivateModule(int index)
{
    return executeCommand(std::make_shared<DeactivateModuleCommand>(mediator_, index));
}

bool StationFacade::moveModule(int fromIndex, int toIndex)
{
    return executeCommand(std::make_shared<MoveModuleCommand>(mediator_, fromIndex, toIndex));
}

bool StationFacade::repairModule(int index)
{
    return executeCommand(std::make_shared<RepairModuleCommand>(mediator_, index));
}

bool StationFacade::distributeEnergy(int index, int percent)
{
    return executeCommand(std::make_shared<DistributeEnergyCommand>(mediator_, index, percent));
}

bool StationFacade::startResearch(int index)
{
    return executeCommand(std::make_shared<StartResearchCommand>(mediator_, index));
}

bool StationFacade::buildModule(const std::string& type, const std::string& name)
{
    return executeCommand(std::make_shared<BuildModuleCommand>(mediator_, type, name));
}

bool StationFacade::getStatus(int index)
{
    return executeCommand(std::make_shared<StatusCommand>(mediator_, index));
}

bool StationFacade::executeCommand(const std::shared_ptr<Command>& cmd)
{
    if (cmd == nullptr)
    {
        return false;
    }
    LoggingProxy::log(LogSource::FACADE, "Выполняется команда: " + cmd->getName());
    cmd->execute();

    lastResult_ = cmd->getResult();
    lastSuccess_ = cmd->isDone();
    if (outputEnabled_)
    {
        std::cout << lastResult_ << std::endl;
    }
    LoggingProxy::log(LogSource::FACADE, std::string("Результат (") + (lastSuccess_ ? "успех" : "ошибка") + "): " + cmd->getName());

    if (lastSuccess_ && cmd->canUndo())
    {
        history_.push(cmd);
    }
    return lastSuccess_;
}

bool StationFacade::undo()
{
    std::shared_ptr<Command> last = history_.getLastCommand();
    if (last == nullptr)
    {
        reportError("нечего отменять");
        return false;
    }
    bool success = history_.undo();
    lastResult_ = last->getResult();
    lastSuccess_ = success;
    if (outputEnabled_)
    {
        std::cout << lastResult_ << std::endl;
    }
    LoggingProxy::log(LogSource::FACADE, std::string("Отмена команды \"") + last->getName() + "\": " + (success ? "успех" : "ошибка"));
    return success;
}

bool StationFacade::processInput(const std::string& input)
{
    if (Handler::splitWords(input).empty())
    {
        return true;
    }
    LoggingProxy::log(LogSource::FACADE, "Ввод пользователя: \"" + input + "\"");
    if (chain_->handle(input))
    {
        return true;
    }
    reportError("неизвестная команда \"" + input + "\". Введите help для справки.");
    return false;
}

void StationFacade::showMessage(const std::string& message)
{
    lastResult_ = message;
    if (outputEnabled_)
    {
        std::cout << message << std::endl;
    }
    LoggingProxy::log(LogSource::FACADE, "Сообщение пользователю: " + message.substr(0, message.find('\n')));
}

void StationFacade::reportError(const std::string& message)
{
    lastSuccess_ = false;
    showMessage("Ошибка: " + message);
}

bool StationFacade::isRunning() const
{
    return running_;
}

void StationFacade::stop()
{
    running_ = false;
}

void StationFacade::setOutputEnabled(bool enabled)
{
    outputEnabled_ = enabled;
}

const std::string& StationFacade::getLastResult() const
{
    return lastResult_;
}

bool StationFacade::wasLastSuccessful() const
{
    return lastSuccess_;
}

std::shared_ptr<StationMediator> StationFacade::getMediator() const
{
    return mediator_;
}

const CommandHistory& StationFacade::getHistory() const
{
    return history_;
}

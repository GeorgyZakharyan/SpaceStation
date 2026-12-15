#include <cctype>
#include <iostream>
#include "StationFacade.h"
#include "Commands.h"
#include "Handlers.h"
#include "LoggingProxy.h"

StationFacade::StationFacade(const std::string& name, size_t maxModules, int energy, int oxygen, int safetyLevel)
    : mediator_(std::make_shared<StationMediator>(name, maxModules, energy, oxygen, safetyLevel)),
      running_(true), outputEnabled_(true), lastSuccess_(true)
{

    std::shared_ptr<LoggingProxy> proxy = LoggingProxy::getShared();
    logger_ = proxy;
    mediator_->setLogger(proxy);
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

    std::shared_ptr<Handler> setLogger(new SetLoggerHandler(this));
    std::shared_ptr<Handler> setFormat(new SetFormatHandler(this));
    std::shared_ptr<Handler> listModules(new ListModulesHandler(this));
    std::shared_ptr<Handler> save(new SaveStationHandler(this));       // ЛР5
    std::shared_ptr<Handler> load(new LoadStationHandler(this));
    std::shared_ptr<Handler> trigger(new TriggerHandler(this));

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

    undo->setNext(setLogger);
    setLogger->setNext(setFormat);
    setFormat->setNext(listModules);
    listModules->setNext(save);
    save->setNext(load);
    load->setNext(trigger);
    trigger->setNext(exit);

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

bool StationFacade::setLogger(const std::string& type, const std::string& fileName)
{
    return executeCommand(std::make_shared<SetLoggerCommand>(mediator_, type, fileName));
}

bool StationFacade::setFormat(const std::string& type)
{
    return executeCommand(std::make_shared<SetFormatCommand>(mediator_, type));
}

bool StationFacade::listModules()
{
    return executeCommand(std::make_shared<ListModulesCommand>(mediator_));
}

bool StationFacade::saveStation(const std::string& filename)
{
    return executeCommand(std::make_shared<SaveStationCommand>(mediator_, filename));
}

bool StationFacade::loadStation(const std::string& filename)
{
    bool success = executeCommand(std::make_shared<LoadStationCommand>(mediator_, filename));
    if (success)
    {
        history_.clear();      
    }
    return success;
}

std::shared_ptr<ILogger> StationFacade::getLogger() const
{
    return logger_;
}

bool StationFacade::executeCommand(const std::shared_ptr<Command>& cmd)
{
    if (cmd == nullptr)
    {
        return false;
    }
    cmd->execute();

    lastResult_ = cmd->getResult();
    lastSuccess_ = cmd->isDone();
    if (outputEnabled_)
    {
        std::cout << lastResult_ << std::endl;
    }
    if (!lastSuccess_)
    {
        logger_->log(LogEvent(LogLevel::WARNING, "USER", "команда не выполнена: " + cmd->getName() + " (" + lastResult_ + ")"));
    }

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
    if (!success)
    {
        logger_->log(LogEvent(LogLevel::WARNING, "USER", "не удалось отменить команду: " + last->getName()));
    }
    return success;
}

bool StationFacade::processInput(const std::string& input)
{
    if (Handler::splitWords(input).empty())
    {
        return true; 
    }

    std::vector<std::string> words = Handler::splitWords(input);
    std::string firstWord = words[0];
    for (size_t i = 0; i < firstWord.size(); i++)
    {
        firstWord[i] = (char)std::tolower((unsigned char)firstWord[i]);
    }
    bool logAfter = (firstWord == "set_format");
    if (!logAfter)
    {
        logger_->log(LogEvent(LogLevel::INFO, "USER", input));
    }
    bool handled = chain_->handle(input);
    if (logAfter)
    {
        logger_->log(LogEvent(LogLevel::INFO, "USER", input));
    }
    if (handled)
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
}

void StationFacade::reportError(const std::string& message)
{
    lastSuccess_ = false;
    logger_->log(LogEvent(LogLevel::WARNING, "USER", "ошибка: " + message));      // ЛР4: добавлено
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

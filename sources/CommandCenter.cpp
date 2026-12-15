#include <iostream>
#include <cstdlib>
#include <algorithm>
#include "CommandCenter.h"
#include "ModuleFactory.h"
#include "ExternalObject.h"
#include "LoggingProxy.h"

static const int EVENT_DURATION = 3;     // сколько ходов внешнее событие считается действующим (ЛР5)

CommandCenter::CommandCenter(const std::string& name, size_t maxModules, int energy, int oxygen, int safetyLevel)
    : name_(name), energy_(energy < 0 ? 0 : energy), oxygen_(oxygen < 0 ? 0 : oxygen), safetyLevel_(0),
      radiation_(0), maxModules_(maxModules < 1 ? 1 : maxModules), eventCount_(0),
      mediator_(nullptr)
{
    setSafetyLevel(safetyLevel);
}

void CommandCenter::cloneModulesFrom(const CommandCenter& other)
{
    modules_.clear();
    for (size_t i = 0; i < other.modules_.size(); i++)
    {
        modules_.push_back(other.modules_[i]->clone());
        modules_.back()->subscribe(this);
        modules_.back()->setMediator(nullptr);
    }
}

CommandCenter::CommandCenter(const CommandCenter& other)
    : IObserver(other), name_(other.name_), energy_(other.energy_), oxygen_(other.oxygen_),
      safetyLevel_(other.safetyLevel_), radiation_(other.radiation_), maxModules_(other.maxModules_),
      destroyedIds_(other.destroyedIds_), activeEvents_(other.activeEvents_), eventCount_(other.eventCount_),
      mediator_(nullptr)
{
    cloneModulesFrom(other);
    if (other.currentEnvironment_ != nullptr)
    {
        currentEnvironment_ = std::make_shared<EnvironmentProxy>(other.currentEnvironment_->getRealEnvironment());
    }
}

CommandCenter& CommandCenter::operator=(const CommandCenter& other)
{
    if (this == &other)
    {
        return *this;
    }
    name_ = other.name_;
    energy_ = other.energy_;
    oxygen_ = other.oxygen_;
    safetyLevel_ = other.safetyLevel_;
    radiation_ = other.radiation_;
    maxModules_ = other.maxModules_;
    destroyedIds_ = other.destroyedIds_;
    activeEvents_ = other.activeEvents_;
    eventCount_ = other.eventCount_;
    mediator_ = nullptr;
    cloneModulesFrom(other);
    if (other.currentEnvironment_ != nullptr)
    {
        currentEnvironment_ = std::make_shared<EnvironmentProxy>(other.currentEnvironment_->getRealEnvironment());
    }
    else
    {
        currentEnvironment_ = nullptr;
    }
    return *this;
}

CommandCenter::CommandCenter(CommandCenter&& other)
    : IObserver(other), name_(std::move(other.name_)), energy_(other.energy_), oxygen_(other.oxygen_),
      safetyLevel_(other.safetyLevel_), radiation_(other.radiation_), maxModules_(other.maxModules_),
      modules_(std::move(other.modules_)), currentEnvironment_(std::move(other.currentEnvironment_)),
      destroyedIds_(std::move(other.destroyedIds_)), activeEvents_(std::move(other.activeEvents_)), eventCount_(other.eventCount_),
      mediator_(nullptr)
{
    for (size_t i = 0; i < modules_.size(); i++)
    {
        modules_[i]->unsubscribe(&other);
        modules_[i]->subscribe(this);
        modules_[i]->setMediator(nullptr); 
    }
    other.modules_.clear();
    other.destroyedIds_.clear();
    other.energy_ = 0;
    other.oxygen_ = 0;
    other.maxModules_ = 0;
}

CommandCenter& CommandCenter::operator=(CommandCenter&& other)
{
    if (this == &other)
    {
        return *this;
    }
    name_ = std::move(other.name_);
    energy_ = other.energy_;
    oxygen_ = other.oxygen_;
    safetyLevel_ = other.safetyLevel_;
    radiation_ = other.radiation_;
    maxModules_ = other.maxModules_;
    eventCount_ = other.eventCount_;
    modules_ = std::move(other.modules_);
    currentEnvironment_ = std::move(other.currentEnvironment_);
    destroyedIds_ = std::move(other.destroyedIds_);
    activeEvents_ = std::move(other.activeEvents_);
    mediator_ = nullptr;

    for (size_t i = 0; i < modules_.size(); i++)
    {
        modules_[i]->unsubscribe(&other);
        modules_[i]->subscribe(this);
        modules_[i]->setMediator(nullptr);  
    }
    other.modules_.clear();
    other.destroyedIds_.clear();
    other.energy_ = 0;
    other.oxygen_ = 0;
    other.maxModules_ = 0;
    return *this;
}

void CommandCenter::updatePositions()
{
    for (size_t i = 0; i < modules_.size(); i++)
    {
        modules_[i]->moveToIndex((int)i);
    }
}

void CommandCenter::setSafetyLevel(int newLevel)
{
    if (newLevel < 0)
    {
        newLevel = 0;
    }
    if (newLevel > 100)
    {
        newLevel = 100;
    }
    safetyLevel_ = newLevel;
}

bool CommandCenter::addModule(std::unique_ptr<Module> module)
{
    if (module == nullptr)
    {
        return false;
    }
    if (modules_.size() >= maxModules_)
    {
        LoggingProxy::log(LogSource::CENTER, "Нельзя добавить " + module->getName()
                          + ": достигнут максимум модулей (" + std::to_string(maxModules_) + ")");
        return false;
    }

    module->setTypeInfo(ModuleTypeInfoFactory::getInfo(*module));
    module->subscribe(this);
    module->setMediator(mediator_);

    LoggingProxy::log(LogSource::STATION, "Добавлен модуль " + module->getName() + " (" + module->getType() + "), индекс "
                      + std::to_string(modules_.size()));
    modules_.push_back(std::move(module));
    updatePositions();
    return true;
}

bool CommandCenter::createResidentialModule(ModuleFactory& factory, const std::string& name, int variant)
{
    return addModule(factory.createResidentialModule(name, variant));
}

bool CommandCenter::createEnergyModule(ModuleFactory& factory, const std::string& name, int variant)
{
    return addModule(factory.createEnergyModule(name, variant));
}

bool CommandCenter::createResearchModule(ModuleFactory& factory, const std::string& name, int variant)
{
    return addModule(factory.createResearchModule(name, variant));
}

bool CommandCenter::removeById(int id)
{
    for (size_t i = 0; i < modules_.size(); i++)
    {
        if (modules_[i]->getId() == id)
        {
            LoggingProxy::log(LogSource::CENTER, "Модуль " + modules_[i]->getName() + " удалён из списка станции");
            modules_.erase(modules_.begin() + i);
            updatePositions();
            return true;
        }
    }
    return false;
}

void CommandCenter::removeDestroyedModules()
{
    for (size_t i = 0; i < destroyedIds_.size(); i++)
    {
        removeById(destroyedIds_[i]);
    }
    destroyedIds_.clear();
}

Module* CommandCenter::findById(int id) const
{
    for (size_t i = 0; i < modules_.size(); i++)
    {
        if (modules_[i]->getId() == id)
        {
            return modules_[i].get();
        }
    }
    return nullptr;
}

Module* CommandCenter::getModule(int index) const
{
    if (index < 0 || index >= (int)modules_.size())
    {
        return nullptr;
    }
    return modules_[index].get();
}

int CommandCenter::getModuleCount() const
{
    return (int)modules_.size();
}

void CommandCenter::reportAlert(const std::string& message)
{
    LoggingProxy::log(LogSource::STATION, "АВАРИЯ: " + message, LogLevel::ALERT);
}

void CommandCenter::setMediator(StationMediator* mediator)
{
    mediator_ = mediator;
    for (size_t i = 0; i < modules_.size(); i++)
    {
        modules_[i]->setMediator(mediator);
    }
}

Module* CommandCenter::getModuleByIndex(int index) const
{
    return getModule(index);
}

bool CommandCenter::removeModule(int index)
{
    Module* module = getModule(index);
    if (module == nullptr)
    {
        return false;
    }
    return removeById(module->getId());
}

bool CommandCenter::moveModule(int fromIndex, int toIndex)
{
    int count = (int)modules_.size();
    if (fromIndex < 0 || fromIndex >= count || toIndex < 0 || toIndex >= count)
    {
        return false;
    }
    if (fromIndex == toIndex)
    {
        return false;
    }
    std::unique_ptr<Module> temp = std::move(modules_[fromIndex]);
    modules_.erase(modules_.begin() + fromIndex);
    modules_.insert(modules_.begin() + toIndex, std::move(temp));
    updatePositions();
    LoggingProxy::log(LogSource::MODULE, modules_[toIndex]->getName() + ": перемещён, позиция " + std::to_string(fromIndex)
                      + " -> " + std::to_string(toIndex), LogLevel::INFO, modules_[toIndex]->getType());
    return true;
}

bool CommandCenter::spendEnergy(int amount)
{
    if (amount < 0 || amount > energy_)
    {
        return false;
    }
    energy_ -= amount;
    LoggingProxy::log(LogSource::CENTER, "Потрачено энергии: " + std::to_string(amount) + ", осталось " + std::to_string(energy_));
    return true;
}

void CommandCenter::restoreEnergy(int amount)
{
    if (amount <= 0)
    {
        return;
    }
    energy_ += amount;
    LoggingProxy::log(LogSource::CENTER, "Энергия восстановлена: +" + std::to_string(amount) + ", теперь " + std::to_string(energy_));
}

bool CommandCenter::teleportModule(int id)
{
    int from = -1;
    for (size_t i = 0; i < modules_.size(); i++)
    {
        if (modules_[i]->getId() == id)
        {
            from = (int)i;
        }
    }
    if (from == -1 || modules_.size() < 2)
    {
        return false;
    }

    int to = std::rand() % ((int)modules_.size() - 1);
    if (to >= from)
    {
        to++;
    }
    std::unique_ptr<Module> temp = std::move(modules_[from]);
    modules_.erase(modules_.begin() + from);
    modules_.insert(modules_.begin() + to, std::move(temp));
    updatePositions();

    LoggingProxy::log(LogSource::CENTER, "Модуль id=" + std::to_string(id) + " телепортирован: позиция "
                      + std::to_string(from) + " -> " + std::to_string(to));
    return true;
}

bool CommandCenter::transferEnergy(int fromId, int toId, int amount)
{
    Module* from = findById(fromId);
    Module* to = findById(toId);
    if (from == nullptr || to == nullptr)
    {
        return false;
    }
    return from->transferEnergyTo(*to, amount);
}

const std::string& CommandCenter::getName() const
{
    return name_;
}

int CommandCenter::getEnergy() const
{
    return energy_;
}

int CommandCenter::getOxygen() const
{
    return oxygen_;
}

int CommandCenter::getSafetyLevel() const
{
    return safetyLevel_;
}

int CommandCenter::getRadiation() const
{
    return radiation_;
}

size_t CommandCenter::getMaxModules() const
{
    return maxModules_;
}

int CommandCenter::getEventCount() const
{
    return eventCount_;
}

void CommandCenter::addResources(const ResourcePackage& package)
{
    energy_ += package.getEnergy();
    oxygen_ += package.getOxygen();
    setSafetyLevel(safetyLevel_ + package.getSafetyLevel());
    LoggingProxy::log(LogSource::CENTER, "Ресурсы получены: энергия " + std::to_string(energy_)
                      + ", кислород " + std::to_string(oxygen_) + ", безопасность " + std::to_string(safetyLevel_));
}

void CommandCenter::addRadiation(int amount)
{
    if (amount > 0)
    {
        radiation_ += amount;
    }
}

void CommandCenter::setEnvironment(const std::shared_ptr<Environment>& environment)
{
    if (environment == nullptr)
    {
        return;
    }

    for (size_t i = 0; i < modules_.size(); i++)
    {
        modules_[i]->setBlocked(false);
    }

    currentEnvironment_ = std::make_shared<EnvironmentProxy>(environment);
    LoggingProxy::log(LogSource::STATION, "Установлено окружение: " + environment->getName());
    applyEnvironment();
}

std::string CommandCenter::getEnvironmentName() const
{
    if (currentEnvironment_ == nullptr)
    {
        return "не задано";
    }
    return currentEnvironment_->getName();
}

double CommandCenter::getEnergyModifier() const
{
    if (currentEnvironment_ == nullptr)
    {
        return 1.0;
    }
    return currentEnvironment_->getEnergyModifier();
}

double CommandCenter::getDamageModifier() const
{
    if (currentEnvironment_ == nullptr)
    {
        return 1.0;
    }
    return currentEnvironment_->getDamageModifier();
}

int CommandCenter::calculateDamage(int baseAmount) const
{
    double result = baseAmount * getDamageModifier();
    result = result * (100 - safetyLevel_ / 2.0) / 100.0;

    int amount = (int)result;
    if (baseAmount > 0 && amount < 1)
    {
        amount = 1;
    }
    return amount;
}

void CommandCenter::applyEnvironment()
{
    if (currentEnvironment_ == nullptr)
    {
        return;
    }
    for (size_t i = 0; i < modules_.size(); i++)
    {
        currentEnvironment_->applyEffect(*modules_[i]);
    }
    removeDestroyedModules();
}

std::shared_ptr<EnvironmentProxy> CommandCenter::getEnvironmentProxy() const
{
    return currentEnvironment_;
}

void CommandCenter::tick()
{
    LoggingProxy::log(LogSource::CENTER, "--- Новый ход ---");

    double energyModifier = getEnergyModifier();
    int oxygenUsed = 0;

    int energyNeeded = 0;
    for (size_t i = 0; i < modules_.size(); i++)
    {
        if (modules_[i]->isActive())
        {
            energyNeeded += (int)(modules_[i]->getEnergy().getValue() * energyModifier);
        }
    }
    if (energyNeeded > energy_)
    {
        reportAlert("энергопотребление " + std::to_string(energyNeeded) + " превышает запас энергии " + std::to_string(energy_));
    }
    int oxygenBefore = oxygen_;

    for (size_t i = 0; i < modules_.size(); i++)
    {
        Module& module = *modules_[i];
        if (!module.isActive())
        {
            continue;
        }
        int amount = (int)(module.getEnergy().getValue() * energyModifier);
        module.consumeEnergy(amount);

        if (module.needsOxygen())
        {
            oxygenUsed += module.getCapacity().getValue();
        }
    }

    oxygen_ -= oxygenUsed;
    if (oxygen_ < 0)
    {
        oxygen_ = 0;
    }
    if (oxygenUsed > 0 && oxygen_ == 0)
    {
        reportAlert("кислород закончился!");
        setSafetyLevel(safetyLevel_ - 2);
    }
    else if (oxygenBefore >= 15 && oxygen_ < 15)
    {
        reportAlert("уровень кислорода ниже 15% (" + std::to_string(oxygen_) + "%)");      // один раз - когда порог пересечён
    }

    if (currentEnvironment_ != nullptr)
    {
        currentEnvironment_->clearCache();
    }
    applyEnvironment();

    if (radiation_ > 0)
    {
        radiation_--;
    }

    for (size_t i = 0; i < activeEvents_.size(); i++)
    {
        activeEvents_[i].remainingTime--;
    }
    for (size_t i = 0; i < activeEvents_.size();)
    {
        if (activeEvents_[i].remainingTime <= 0)
        {
            LoggingProxy::log(LogSource::CENTER, "Событие закончилось: " + activeEvents_[i].type);
            activeEvents_.erase(activeEvents_.begin() + i);
        }
        else
        {
            i++;
        }
    }

    if (energy_ == 0)
    {
        LoggingProxy::log(LogSource::CENTER, "Энергия закончилась, все модули отключены");
        for (size_t i = 0; i < modules_.size(); i++)
        {
            modules_[i]->deactivate();
        }
    }
}

bool CommandCenter::receiveObject(ExternalObject& object, int moduleId)
{
    Module* module = findById(moduleId);
    if (module == nullptr)
    {
        LoggingProxy::log(LogSource::CENTER, "Модуль id=" + std::to_string(moduleId) + " не найден");
        return false;
    }

    LoggingProxy::log(LogSource::CENTER, "Обнаружен объект: " + object.getType());
    ActiveEvent event;
    event.type = object.getType();
    event.strength = object.getStrength();
    event.remainingTime = EVENT_DURATION;
    event.moduleId = moduleId;
    activeEvents_.push_back(event);
    object.interact(*this, *module);
    removeDestroyedModules();
    return true;
}

void CommandCenter::onModuleEvent(const ModuleEvent& event)
{
    eventCount_++;
    std::string id = std::to_string(event.getModuleId());

    switch (event.getType())
    {
        case EVENT_ACTIVATED:
            LoggingProxy::log(LogSource::CENTER, "Уведомление #" + std::to_string(event.getTimestamp())
                              + ": модуль id=" + id + " активирован");
            break;

        case EVENT_DAMAGED:
            setSafetyLevel(safetyLevel_ - 1);
            LoggingProxy::log(LogSource::CENTER, "Уведомление #" + std::to_string(event.getTimestamp())
                              + ": модуль id=" + id + " получил урон " + std::to_string(event.getDamage())
                              + ", безопасность " + std::to_string(safetyLevel_));
            break;

        case EVENT_DESTROYED:
            setSafetyLevel(safetyLevel_ - 5);
            destroyedIds_.push_back(event.getModuleId());
            LoggingProxy::log(LogSource::CENTER, "Уведомление #" + std::to_string(event.getTimestamp())
                              + ": модуль id=" + id + " РАЗРУШЕН, безопасность " + std::to_string(safetyLevel_));
            break;

        case EVENT_STATION_RESTORED:
            break;      // это сообщение для подписчиков станции, центр на него не реагирует

        case EVENT_ENERGY_CONSUMED:
            energy_ -= event.getDamage();       // в этом событии damage - потраченная энергия
            if (energy_ < 0)
            {
                energy_ = 0;
            }
            LoggingProxy::log(LogSource::CENTER, "Уведомление #" + std::to_string(event.getTimestamp())
                              + ": модуль id=" + id + " потратил энергию " + std::to_string(event.getDamage())
                              + ", запас станции " + std::to_string(energy_));
            break;
    }
}

void CommandCenter::showStatistics() const
{
    int totalCost = 0;
    for (size_t i = 0; i < modules_.size(); i++)
    {
        if (modules_[i]->getTypeInfo() != nullptr)
        {
            totalCost += modules_[i]->getTypeInfo()->getCost();
        }
    }

    std::cout << "Командный центр \"" << name_ << "\"" << std::endl;
    std::cout << "  Модулей: " << modules_.size() << "/" << maxModules_
              << ", окружение: " << getEnvironmentName() << std::endl;
    std::cout << "  Энергия: " << energy_ << ", кислород: " << oxygen_
              << ", безопасность: " << safetyLevel_ << ", радиация: " << radiation_ << std::endl;
    std::cout << "  Получено уведомлений: " << eventCount_
              << ", стоимость модулей: " << totalCost
              << ", общих описаний типов (легковес): " << ModuleTypeInfoFactory::getCount() << std::endl;
    for (size_t i = 0; i < modules_.size(); i++)
    {
        std::cout << "    ";
        modules_[i]->showInfo();
    }
}

const std::vector<ActiveEvent>& CommandCenter::getActiveEvents() const
{
    return activeEvents_;
}

void CommandCenter::restoreState(const std::string& name, size_t maxModules, int energy, int oxygen, int safetyLevel, int radiation,
                                 std::vector<std::unique_ptr<Module> >& newModules, const std::vector<ActiveEvent>& events,
                                 const std::shared_ptr<Environment>& environment)
{
    name_ = name;
    maxModules_ = maxModules;
    energy_ = energy;
    oxygen_ = oxygen;
    setSafetyLevel(safetyLevel);
    radiation_ = radiation;
    activeEvents_ = events;
    destroyedIds_.clear();

    modules_.swap(newModules);      // старые модули окажутся в newModules и удалятся у вызывающего
    for (size_t i = 0; i < modules_.size(); i++)
    {
        modules_[i]->subscribe(this);
        modules_[i]->setMediator(mediator_);
    }
    updatePositions();

    currentEnvironment_ = std::make_shared<EnvironmentProxy>(environment);   // эффекты окружения НЕ применяем
    LoggingProxy::log(LogSource::CENTER, "Состояние центра восстановлено из снимка: модулей " + std::to_string(modules_.size())
                      + ", окружение " + environment->getName());
}

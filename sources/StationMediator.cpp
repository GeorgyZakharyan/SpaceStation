#include <memory>
#include "StationMediator.h"
#include "LoggingProxy.h"
#include "StreamOperators.h"  
#include <stdexcept>
#include "ExternalObjects.h"
#include "SaveFormat.h"
#include "StationSerializer.h"

StationMediator::StationMediator(const std::string& name, size_t maxModules, int energy, int oxygen, int safetyLevel)
    : center_(name, maxModules, energy, oxygen, safetyLevel), energySystem_(center_), environmentSystem_(center_),
      researchPoints_(0), researchCount_(0), activationCount_(0), lastBuiltId_(-1),
      logger_(LoggingProxy::getShared())        
{
    center_.setMediator(this);
    energySystem_.setMediator(this);
    environmentSystem_.changeEnvironment("earth");
}

bool StationMediator::ok(const std::string& message)
{
    lastMessage_ = message;
    return true;
}

bool StationMediator::fail(const std::string& message)
{
    lastMessage_ = "Ошибка: " + message;
    return false;
}

Module* StationMediator::findModule(int index)
{
    Module* module = center_.getModuleByIndex(index);
    if (module == nullptr)
    {
        fail("модуля с индексом " + std::to_string(index) + " нет");
    }
    return module;
}

Module* StationMediator::findEnergySource(const Module& except)
{
    Module* source = nullptr;
    for (int i = 0; i < center_.getModuleCount(); i++)
    {
        Module* module = center_.getModule(i);
        if (module == &except || !module->isActive() || module->getCategory() != "Энергетический")
        {
            continue;
        }
        if (module->getType() == "ReactorModule")
        {
            return module;     
        }
        if (source == nullptr)
        {
            source = module;
        }
    }
    return source;
}

bool StationMediator::activateModule(int index)
{
    Module* module = findModule(index);
    if (module == nullptr)
    {
        return false;
    }
    if (module->isActive())
    {
        return fail("модуль \"" + module->getName() + "\" уже активен");
    }
    module->activate();
    if (!module->isActive())
    {
        return fail("не удалось включить \"" + module->getName() + "\" (состояние: " + module->getStateName()
                    + (module->isBlocked() ? ", заблокирован окружением" : "") + ")");
    }
    return ok("Модуль \"" + module->getName() + "\" активирован.");
}

bool StationMediator::deactivateModule(int index)
{
    Module* module = findModule(index);
    if (module == nullptr)
    {
        return false;
    }
    if (!module->isActive())
    {
        return fail("модуль \"" + module->getName() + "\" и так не активен");
    }
    module->deactivate();
    return ok("Модуль \"" + module->getName() + "\" отключён.");
}

bool StationMediator::moveModule(int fromIndex, int toIndex)
{
    Module* module = findModule(fromIndex);
    if (module == nullptr)
    {
        return false;
    }
    if (center_.getModuleByIndex(toIndex) == nullptr)
    {
        return fail("позиции " + std::to_string(toIndex) + " нет");
    }
    if (fromIndex == toIndex)
    {
        return fail("модуль уже находится на позиции " + std::to_string(toIndex));
    }
    std::string name = module->getName();
    center_.moveModule(fromIndex, toIndex);
    return ok("Модуль \"" + name + "\" перемещён: " + std::to_string(fromIndex) + " -> " + std::to_string(toIndex) + ".");
}

bool StationMediator::repairModule(int index)
{
    Module* module = findModule(index);
    if (module == nullptr)
    {
        return false;
    }
    int before = module->getDurability().getValue();
    int missing = module->getDurability().getMax() - before;
    if (missing == 0)
    {
        return fail("модуль \"" + module->getName() + "\" не нуждается в ремонте");
    }

    int cost = (missing + 1) / 2;
    if (energySystem_.getAvailable() < cost)
    {
        return fail("для ремонта нужно " + std::to_string(cost) + " энергии, а есть " + std::to_string(energySystem_.getAvailable()));
    }
    energySystem_.consume(cost);
    module->getDurability().repair(missing);
    return ok("Модуль \"" + module->getName() + "\" отремонтирован: прочность " + std::to_string(before) + " -> "
              + std::to_string(module->getDurability().getValue()) + ", потрачено энергии: " + std::to_string(cost) + ".");
}

bool StationMediator::distributeEnergy(int index, int percent)
{
    Module* module = findModule(index);
    if (module == nullptr)
    {
        return false;
    }
    if (percent < 0 || percent > 100)
    {
        return fail("процент должен быть от 0 до 100");
    }
    if (!energySystem_.distribute(module->getId(), percent))
    {
        return fail("суммарная доля энергии не может быть больше 100% (сейчас занято "
                    + std::to_string(energySystem_.getTotalPercent() - energySystem_.getPercent(module->getId())) + "% другими модулями)");
    }
    int amount = energySystem_.getAvailable() * percent / 100;
    return ok("Модулю \"" + module->getName() + "\" выделено " + std::to_string(percent) + "% энергии ("
              + std::to_string(amount) + " из " + std::to_string(energySystem_.getAvailable()) + ").");
}

bool StationMediator::startResearch(int index)
{
    Module* module = findModule(index);
    if (module == nullptr)
    {
        return false;
    }
    if (!module->isResearch())
    {
        return fail("модуль \"" + module->getName() + "\" не исследовательский");
    }
    if (module->isBlocked())
    {
        return fail("лаборатория \"" + module->getName() + "\" заблокирована окружением");
    }

    int cost = module->getEnergy().getValue();
    int budget = energySystem_.getAvailable();
    int percent = energySystem_.getPercent(module->getId());
    if (percent > 0)
    {
        budget = budget * percent / 100;
    }

    if (budget < cost)
    {
        requestEnergy(index, cost - budget);
        cost = module->getEnergy().getValue();
    }
    if (budget < cost)
    {
        return fail("для исследования нужно " + std::to_string(cost) + " энергии, а доступно " + std::to_string(budget));
    }

    if (!module->isActive())
    {
        module->activate();
        if (!module->isActive())
        {
            return fail("не удалось включить лабораторию \"" + module->getName() + "\"");
        }
    }

    if (cost > 0)
    {
        energySystem_.consume(cost);
    }

    int result = module->getEfficiency() * environmentSystem_.getResearchPercent() / 100;
    std::string name = module->getName();
    int efficiency = module->getEfficiency();
    notifyResearchComplete(module->getId(), result);
    return ok("Исследование в \"" + name + "\" завершено: результат " + std::to_string(result) + " очков (эффективность "
              + std::to_string(efficiency) + "%, окружение: " + center_.getEnvironmentName() + ", потрачено энергии: "
              + std::to_string(cost) + ").");
}

bool StationMediator::buildModule(const std::string& type, const std::string& name)
{
    if (name.empty())
    {
        return fail("у модуля должно быть имя");
    }
    std::unique_ptr<Module> module = standardFactory_.createModule(type, name);
    if (module == nullptr)
    {
        module = advancedFactory_.createModule(type, name);
    }
    if (module == nullptr)
    {
        return fail("неизвестный тип модуля \"" + type + "\" (crew, galley, solar, backup, biology, workshop, medical, coworking, reactor, physics, astronomy)");
    }

    int id = module->getId();
    std::string typeName = module->getType();
    if (!center_.addModule(std::move(module)))
    {
        return fail("нельзя построить модуль, достигнут максимум модулей (" + std::to_string(center_.getMaxModules()) + ")");
    }
    lastBuiltId_ = id;

    environmentSystem_.applyEffects();
    return ok("Строим новый модуль... Модуль \"" + name + "\" (" + typeName + ") добавлен, индекс "
              + std::to_string(center_.getModuleCount() - 1) + ".");
}

bool StationMediator::damageModule(int index, int amount)
{
    Module* module = findModule(index);
    if (module == nullptr)
    {
        return false;
    }
    if (amount <= 0)
    {
        return fail("урон должен быть больше нуля");
    }
    std::string name = module->getName();
    int real = center_.calculateDamage(amount);
    module->takeDamage(real);                     

    if (module->isDestroyed())
    {
        center_.removeDestroyedModules();    
        return ok("Модуль \"" + name + "\" получил урон " + std::to_string(real) + " и разрушен.");
    }
    return ok("Модуль \"" + name + "\" получил урон " + std::to_string(real) + ", прочность "
              + std::to_string(module->getDurability().getValue()) + ".");
}

bool StationMediator::changeEnvironment(const std::string& type)
{
    if (!environmentSystem_.changeEnvironment(type))
    {
        return fail("неизвестное окружение \"" + type + "\" (earth, deep, asteroid)");
    }
    return ok("Окружение изменено: " + center_.getEnvironmentName() + ", опасность "
              + std::to_string(environmentSystem_.getHazardLevel()) + "%.");
}

void StationMediator::writeLog(LogSource source, const std::string& message, LogLevel level)
{
    logger_->log(LogEvent(level, LoggingProxy::getSourceName(source), message));
}

void StationMediator::setLogger(const std::shared_ptr<LoggingProxy>& logger)
{
    if (logger != nullptr)
    {
        logger_ = logger;
    }
}

std::shared_ptr<LoggingProxy> StationMediator::getLogger() const
{
    return logger_;
}

bool StationMediator::changeLogger(const std::string& type, const std::string& fileName)
{
    if (!logger_->setLoggerFromString(type, fileName))
    {
        return fail(logger_->getLastError());
    }
    std::string text = "Журнал пишется в: " + logger_->getLoggerName();
    if (!fileName.empty() && logger_->getLoggerName() == "file")
    {
        text += " (" + fileName + ")";
    }
    return ok(text + ", формат " + logger_->getFormatterName() + ".");
}

bool StationMediator::changeFormat(const std::string& type)
{
    if (!logger_->setFormatterFromString(type))
    {
        return fail(logger_->getLastError());
    }
    return ok("Формат журнала: " + logger_->getFormatterName() + ".");
}

bool StationMediator::listModules()
{
    std::string text = "Модули:";
    if (center_.getModuleCount() == 0)
    {
        text += " нет";
    }
    for (int i = 0; i < center_.getModuleCount(); i++)
    {
        Module* module = center_.getModule(i);
        text += std::string(i == 0 ? " " : ", ") + "[" + std::to_string(i) + "] " + module->getName() + " (" + module->getType()
                + ", " + (module->isActive() ? "активен" : "выключен") + ", прочность " + std::to_string(module->getDurability().getValue())
                + "/" + std::to_string(module->getDurability().getMax()) + ")";
    }
    writeLog(LogSource::STATION, toLogString(center_) + ". " + text);
    return ok(text);
}

bool StationMediator::getStatus(int index)
{
    if (index == -1)
    {
        std::string text = "Станция \"" + center_.getName() + "\": энергия=" + std::to_string(center_.getEnergy())
                           + ", кислород=" + std::to_string(center_.getOxygen()) + "%, безопасность="
                           + std::to_string(center_.getSafetyLevel()) + "\n";
        text += "Окружение: " + center_.getEnvironmentName() + ", очки исследований: " + std::to_string(researchPoints_) + "\n";
        text += "Модули (" + std::to_string(center_.getModuleCount()) + "/" + std::to_string(center_.getMaxModules()) + "):";
        for (int i = 0; i < center_.getModuleCount(); i++)
        {
            Module* module = center_.getModule(i);
            text += "\n" + std::to_string(i) + ": " + module->getName() + " ("
                    + (module->isActive() ? "активен" : "не активен")
                    + ", прочность=" + std::to_string(module->getDurability().getValue()) + ")";
        }
        return ok(text);
    }

    Module* module = findModule(index);
    if (module == nullptr)
    {
        return false;
    }
    std::string text = "Модуль " + std::to_string(index) + ": " + module->getName() + " (" + module->getType() + ", "
                       + module->getCategory() + ")\n";
    text += "  прочность=" + std::to_string(module->getDurability().getValue()) + "/" + std::to_string(module->getDurability().getMax())
            + ", энергопотребление=" + std::to_string(module->getEnergy().getValue()) + " кВт"
            + ", эффективность=" + std::to_string(module->getEfficiency()) + "%\n";
    text += std::string("  состояние=") + module->getStateName() + ", " + (module->isActive() ? "активен" : "не активен");
    if (module->isBlocked())
    {
        text += ", заблокирован окружением";
    }
    text += ", выделено энергии: " + std::to_string(energySystem_.getPercent(module->getId())) + "%";
    return ok(text);
}

bool StationMediator::requestEnergy(int moduleIndex, int amount)
{
    Module* module = findModule(moduleIndex);
    if (module == nullptr)
    {
        return false;
    }
    if (amount <= 0)
    {
        return fail("запрос энергии должен быть больше нуля");
    }
    Module* source = findEnergySource(*module);
    if (source == nullptr)
    {
        writeLog(LogSource::MEDIATOR, "\"" + module->getName() + "\" просит энергию, но активного источника нет", LogLevel::WARNING);
        return fail("нет активного источника энергии (реактора)");
    }

    int before = module->getEnergy().getValue();
    if (!center_.transferEnergy(source->getId(), module->getId(), amount))
    {
        return fail("источник \"" + source->getName() + "\" не смог помочь");
    }
    int taken = before - module->getEnergy().getValue();
    writeLog(LogSource::MEDIATOR, "\"" + module->getName() + "\" запросил энергию, \"" + source->getName()
                      + "\" берёт на себя " + std::to_string(taken) + " кВт");
    return ok("Источник \"" + source->getName() + "\" взял на себя " + std::to_string(taken) + " кВт нагрузки \"" + module->getName() + "\".");
}

void StationMediator::notifyDamage(int moduleId, int damage)
{
    Module* module = center_.findById(moduleId);
    if (module == nullptr)
    {
        return;
    }
    writeLog(LogSource::MEDIATOR, "Уведомление о повреждении: \"" + module->getName() + "\", урон " + std::to_string(damage)
                      + ", прочность " + std::to_string(module->getDurability().getValue()));

    // Если модуль сильно повреждён (прочность меньше половины), энергию автоматически перераспределяем
    if (!module->isDestroyed() && module->getDurability().getValue() * 2 < module->getDurability().getMax())
    {
        distributeResources();
    }
}

void StationMediator::notifyActivation(int moduleId)
{
    activationCount_++;
    Module* module = center_.findById(moduleId);
    if (module != nullptr)
    {
        writeLog(LogSource::MEDIATOR, "Уведомление об активации: \"" + module->getName() + "\"");
    }
}

void StationMediator::notifyResearchComplete(int moduleId, int result)
{
    researchPoints_ += result;
    researchCount_++;
    Module* module = center_.findById(moduleId);
    std::string name = (module != nullptr) ? module->getName() : "?";
    writeLog(LogSource::STATION, "Исследование завершено: \"" + name + "\", результат " + std::to_string(result)
                      + ", всего очков " + std::to_string(researchPoints_));
}

bool StationMediator::distributeResources()
{
    std::vector<int> ids;
    for (int i = 0; i < center_.getModuleCount(); i++)
    {
        Module* module = center_.getModule(i);
        if (module->isActive() && !module->isDestroyed()
            && module->getDurability().getValue() * 2 >= module->getDurability().getMax())
        {
            ids.push_back(module->getId());
        }
    }
    if (ids.empty())
    {
        return fail("нет исправных активных модулей для распределения энергии");
    }

    energySystem_.clearDistribution();
    int part = 100 / (int)ids.size();
    int rest = 100 - part * (int)ids.size(); 
    std::string text = "Автоматическое распределение энергии:";
    for (size_t i = 0; i < ids.size(); i++)
    {
        int percent = part + (i == 0 ? rest : 0);
        energySystem_.distribute(ids[i], percent);
        text += " " + center_.findById(ids[i])->getName() + "=" + std::to_string(percent) + "%";
    }
    writeLog(LogSource::MEDIATOR, text);
    return ok(text);
}

void StationMediator::notifyLowEnergy(int available)
{
    writeLog(LogSource::MEDIATOR, "Мало энергии: осталось " + std::to_string(available)
                      + ", отключаем активные исследовательские модули");
    for (int i = 0; i < center_.getModuleCount(); i++)
    {
        Module* module = center_.getModule(i);
        if (module->isResearch() && module->isActive())
        {
            module->deactivate();
        }
    }
}

bool StationMediator::undoBuild(int moduleId)
{
    Module* module = center_.findById(moduleId);
    if (module == nullptr)
    {
        return fail("построенный модуль уже удалён");
    }
    std::string name = module->getName();
    center_.removeById(moduleId);
    return ok("Постройка модуля \"" + name + "\" отменена.");
}

bool StationMediator::undoRepair(int index, int oldDurability, int spentEnergy)
{
    Module* module = findModule(index);
    if (module == nullptr)
    {
        return false;
    }
    module->getDurability().setValue(oldDurability);
    center_.restoreEnergy(spentEnergy);
    return ok("Ремонт \"" + module->getName() + "\" отменён: прочность " + std::to_string(oldDurability)
              + ", энергия возвращена: " + std::to_string(spentEnergy) + ".");
}

const std::string& StationMediator::getLastMessage() const
{
    return lastMessage_;
}

int StationMediator::getLastBuiltId() const
{
    return lastBuiltId_;
}

int StationMediator::getModuleDurability(int index) const
{
    Module* module = center_.getModuleByIndex(index);
    if (module == nullptr)
    {
        return -1;
    }
    return module->getDurability().getValue();
}

int StationMediator::getEnergyPercent(int index) const
{
    Module* module = center_.getModuleByIndex(index);
    if (module == nullptr)
    {
        return -1;
    }
    return energySystem_.getPercent(module->getId());
}

const std::string& StationMediator::getEnvironmentType() const
{
    return environmentSystem_.getType();
}

int StationMediator::getResearchPoints() const
{
    return researchPoints_;
}

int StationMediator::getResearchCount() const
{
    return researchCount_;
}

int StationMediator::getActivationCount() const
{
    return activationCount_;
}

CommandCenter& StationMediator::getCenter()
{
    return center_;
}

const CommandCenter& StationMediator::getCenter() const
{
    return center_;
}

EnergySystem& StationMediator::getEnergySystem()
{
    return energySystem_;
}

EnvironmentSystem& StationMediator::getEnvironmentSystem()
{
    return environmentSystem_;
}

StationMemento StationMediator::createMemento() const
{
    std::vector<ModuleData> modules;
    for (int i = 0; i < center_.getModuleCount(); i++)
    {
        Module* module = center_.getModule(i);
        ModuleData d;
        d.type = module->getType();
        d.name = module->getName();
        d.id = module->getId();
        d.health = module->getDurability().getValue();
        d.maxHealth = module->getDurability().getMax();
        d.isActive = module->isActive();
        d.positionIndex = i;
        d.efficiency = module->getEfficiency();
        d.capacity = module->getCapacity().getValue();
        d.energy = module->getEnergy().getValue();
        d.state = (int)module->getState();
        d.isBlocked = module->isBlocked();
        d.energyPercent = energySystem_.getPercent(module->getId());
        modules.push_back(d);
    }

    ResourcesData resources;
    resources.energy = center_.getEnergy();
    resources.oxygen = center_.getOxygen();
    resources.safetyLevel = center_.getSafetyLevel();

    StationStateData state;
    state.name = center_.getName();
    state.maxModules = (int)center_.getMaxModules();
    state.currentModules = center_.getModuleCount();
    state.researchPoints = researchPoints_;
    state.researchCount = researchCount_;
    state.saveTimestamp = LogEvent::getCurrentTimestamp();

    std::vector<ActiveEventData> events;
    const std::vector<ActiveEvent>& activeEvents = center_.getActiveEvents();
    for (size_t i = 0; i < activeEvents.size(); i++)
    {
        ActiveEventData e;
        e.type = activeEvents[i].type;
        e.strength = activeEvents[i].strength;
        e.remainingTime = activeEvents[i].remainingTime;
        e.affectedModuleIndex = -1;
        Module* module = center_.findById(activeEvents[i].moduleId);
        if (module != nullptr)
        {
            e.affectedModuleIndex = module->getPosition();
        }
        events.push_back(e);
    }

    EnvironmentData environment;
    environment.type = environmentSystem_.getType();
    environment.hazardLevel = environmentSystem_.getHazardLevel();
    environment.radiationLevel = center_.getRadiation();

    StationMemento draft(modules, resources, state, events, environment, SAVE_VERSION, 0);
    unsigned int checksum = StationSerializer::calculateChecksum(draft);
    return StationMemento(modules, resources, state, events, environment, SAVE_VERSION, checksum);
}

void StationMediator::checkMemento(const StationMemento& memento) const
{
    if (memento.getVersion() != SAVE_VERSION)
    {
        throw std::runtime_error("неподдерживаемая версия снимка");
    }

    const StationStateData& state = memento.getStateData();
    const std::vector<ModuleData>& modules = memento.getModulesData();
    if (state.maxModules < 1)
    {
        throw std::runtime_error("максимум модулей должен быть не меньше 1");
    }
    if ((int)modules.size() > state.maxModules || state.currentModules != (int)modules.size())
    {
        throw std::runtime_error("число модулей не совпадает с заголовком или превышает максимум");
    }
    if (state.researchPoints < 0 || state.researchCount < 0)
    {
        throw std::runtime_error("очки исследований не могут быть отрицательными");
    }

    const ResourcesData& resources = memento.getResourcesData();
    if (resources.energy < 0 || resources.oxygen < 0 || resources.safetyLevel < 0 || resources.safetyLevel > 100)
    {
        throw std::runtime_error("недопустимые значения ресурсов");
    }

    const EnvironmentData& environment = memento.getEnvironmentData();
    if (EnvironmentSystem::createEnvironment(environment.type) == nullptr)
    {
        throw std::runtime_error("неизвестное окружение \"" + environment.type + "\"");
    }
    if (environment.hazardLevel < 0 || environment.hazardLevel > 100 || environment.radiationLevel < 0)
    {
        throw std::runtime_error("недопустимые значения окружения");
    }

    int percentSum = 0;
    for (size_t i = 0; i < modules.size(); i++)
    {
        const ModuleData& d = modules[i];
        if (d.positionIndex != (int)i)
        {
            throw std::runtime_error("модули в файле идут не по порядку позиций");
        }
        if (d.name.empty() || d.id < 1)
        {
            throw std::runtime_error("у модуля нет имени или неверный id");
        }
        for (size_t j = 0; j < i; j++)
        {
            if (modules[j].id == d.id)
            {
                throw std::runtime_error("в файле повторяется id модуля " + std::to_string(d.id));
            }
        }
        if (d.maxHealth < 1 || d.health < 0 || d.health > d.maxHealth)
        {
            throw std::runtime_error("недопустимая прочность модуля \"" + d.name + "\"");
        }
        if (d.efficiency < 0 || d.efficiency > 100 || d.capacity < 0 || d.energy < 0)
        {
            throw std::runtime_error("недопустимые параметры модуля \"" + d.name + "\"");
        }
        if (d.state < 0 || d.state > 2)
        {
            throw std::runtime_error("недопустимое состояние модуля \"" + d.name + "\"");
        }
        if (d.energyPercent < 0 || d.energyPercent > 100)
        {
            throw std::runtime_error("недопустимая доля энергии модуля \"" + d.name + "\"");
        }
        percentSum += d.energyPercent;
    }
    if (percentSum > 100)
    {
        throw std::runtime_error("суммарная доля энергии больше 100%");
    }

    const std::vector<ActiveEventData>& events = memento.getActiveEventsData();
    for (size_t i = 0; i < events.size(); i++)
    {
        if (events[i].strength < 0 || events[i].remainingTime < 0
            || events[i].affectedModuleIndex < -1 || events[i].affectedModuleIndex >= (int)modules.size())
        {
            throw std::runtime_error("недопустимое активное событие");
        }
    }
}

void StationMediator::restore(const StationMemento& memento)
{
    checkMemento(memento);

    const std::vector<ModuleData>& modulesData = memento.getModulesData();
    std::vector<std::unique_ptr<Module> > newModules;
    for (size_t i = 0; i < modulesData.size(); i++)
    {
        const ModuleData& d = modulesData[i];
        std::unique_ptr<Module> module = createModuleByType(d.type, d.name);
        if (module == nullptr)
        {
            throw std::runtime_error("неизвестный тип модуля \"" + d.type + "\"");
        }
        module->setTypeInfo(ModuleTypeInfoFactory::getInfo(*module));
        module->restoreState(d.id, d.health, d.maxHealth, d.energy, d.capacity, d.efficiency,
                             d.isActive, (ModuleState)d.state, d.isBlocked);
        newModules.push_back(std::move(module));
    }

    std::vector<ActiveEvent> events;
    const std::vector<ActiveEventData>& eventsData = memento.getActiveEventsData();
    for (size_t i = 0; i < eventsData.size(); i++)
    {
        ActiveEvent e;
        e.type = eventsData[i].type;
        e.strength = eventsData[i].strength;
        e.remainingTime = eventsData[i].remainingTime;
        e.moduleId = -1;
        if (eventsData[i].affectedModuleIndex >= 0)
        {
            e.moduleId = newModules[eventsData[i].affectedModuleIndex]->getId();
        }
        events.push_back(e);
    }

    const StationStateData& state = memento.getStateData();
    const ResourcesData& resources = memento.getResourcesData();
    const EnvironmentData& environment = memento.getEnvironmentData();
    std::shared_ptr<Environment> newEnvironment = EnvironmentSystem::createEnvironment(environment.type);

    center_.restoreState(state.name, (size_t)state.maxModules, resources.energy, resources.oxygen, resources.safetyLevel,
                         environment.radiationLevel, newModules, events, newEnvironment);
    environmentSystem_.restoreState(environment.type, environment.hazardLevel);

    energySystem_.clearDistribution();
    for (size_t i = 0; i < modulesData.size(); i++)
    {
        if (modulesData[i].energyPercent > 0)
        {
            energySystem_.distribute(modulesData[i].id, modulesData[i].energyPercent);
        }
    }
    researchPoints_ = state.researchPoints;
    researchCount_ = state.researchCount;
    lastBuiltId_ = -1;

    writeLog(LogSource::LOAD, "станция \"" + state.name + "\" восстановлена из снимка (файл от " + state.saveTimestamp + ")");
    notifyObservers();
}

void StationMediator::notifyObservers()
{
    notify(ModuleEvent(EVENT_STATION_RESTORED, 0));
}

bool StationMediator::triggerEvent(const std::string& type, int moduleIndex)
{
    Module* module = findModule(moduleIndex);
    if (module == nullptr)
    {
        return false;
    }

    std::unique_ptr<ExternalObject> object;
    if (type == "solar_storm")
    {
        object.reset(new SolarStorm());
    }
    else if (type == "meteor")
    {
        object.reset(new MeteorShower());
    }
    else if (type == "cargo")
    {
        object.reset(new CargoContainer());
    }
    else if (type == "anomaly")
    {
        object.reset(new SpaceAnomaly());
    }
    else
    {
        return fail("неизвестное событие \"" + type + "\" (solar_storm, meteor, cargo, anomaly)");
    }

    std::string name = module->getName(); 
    std::string objectType = object->getType();
    center_.receiveObject(*object, module->getId());
    return ok("Событие \"" + objectType + "\" затронуло модуль \"" + name + "\".");
}

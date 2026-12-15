#pragma once
#include <string>
#include "CommandCenter.h"
#include "EnergySystem.h"
#include "EnvironmentSystem.h"
#include "ModuleFactory.h"
#include "LoggingProxy.h" 
#include "IObservable.h"
#include "StationMemento.h"

class StationMediator : public IObservable    
{
private:
    CommandCenter center_;
    EnergySystem energySystem_;
    EnvironmentSystem environmentSystem_;
    StandardModuleFactory standardFactory_;
    AdvancedModuleFactory advancedFactory_;

    std::string lastMessage_;
    int researchPoints_;
    int researchCount_;
    int activationCount_;
    int lastBuiltId_;

    std::shared_ptr<LoggingProxy> logger_;  
    void writeLog(LogSource source, const std::string& message, LogLevel level = LogLevel::INFO);

    bool ok(const std::string& message);  
    bool fail(const std::string& message); 
    Module* findModule(int index);  
    Module* findEnergySource(const Module& except);  
    void checkMemento(const StationMemento& memento) const;   

public:
    StationMediator(const std::string& name, size_t maxModules, int energy, int oxygen, int safetyLevel);

    StationMediator(const StationMediator&) = delete;
    StationMediator& operator=(const StationMediator&) = delete;

    bool activateModule(int index);
    bool deactivateModule(int index);
    bool moveModule(int fromIndex, int toIndex);
    bool repairModule(int index);
    bool distributeEnergy(int index, int percent);
    bool startResearch(int index);
    bool buildModule(const std::string& type, const std::string& name);
    bool getStatus(int index = -1);         
    bool damageModule(int index, int amount);    
    bool changeEnvironment(const std::string& type);

    bool changeLogger(const std::string& type, const std::string& fileName);   
    bool changeFormat(const std::string& type);  
    bool listModules();   
    void setLogger(const std::shared_ptr<LoggingProxy>& logger); 
    std::shared_ptr<LoggingProxy> getLogger() const;
 
    bool requestEnergy(int moduleIndex, int amount); 
    void notifyDamage(int moduleId, int damage); 
    void notifyActivation(int moduleId);        
    void notifyResearchComplete(int moduleId, int result);  
    bool distributeResources();      
    void notifyLowEnergy(int available);   

    bool undoBuild(int moduleId);
    bool undoRepair(int index, int oldDurability, int spentEnergy);

    StationMemento createMemento() const;
    void restore(const StationMemento& memento); 
    void notifyObservers();
    bool triggerEvent(const std::string& type, int moduleIndex);

    const std::string& getLastMessage() const;
    int getLastBuiltId() const;
    int getModuleDurability(int index) const;        
    int getEnergyPercent(int index) const;       
    const std::string& getEnvironmentType() const;
    int getResearchPoints() const;
    int getResearchCount() const;
    int getActivationCount() const;

    CommandCenter& getCenter();
    const CommandCenter& getCenter() const;
    EnergySystem& getEnergySystem();
    EnvironmentSystem& getEnvironmentSystem();
};

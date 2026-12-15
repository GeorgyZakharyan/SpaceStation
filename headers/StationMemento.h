#pragma once
#include <string>
#include <vector>


struct ModuleData
{
    std::string type;  
    std::string name;
    int id;
    int health;       
    int maxHealth;
    bool isActive;
    int positionIndex;
    int efficiency;
    int capacity;
    int energy;           
    int state;       
    bool isBlocked;
    int energyPercent;   
};

struct ResourcesData
{
    int energy;
    int oxygen;
    int safetyLevel;
};

struct StationStateData
{
    std::string name;
    int maxModules;
    int currentModules;
    int researchPoints;
    int researchCount;
    std::string saveTimestamp;
};

struct ActiveEventData
{
    std::string type;
    int strength;
    int remainingTime;
    int affectedModuleIndex;  
};

struct EnvironmentData
{
    std::string type;   
    int hazardLevel;
    int radiationLevel;
};

class StationMemento
{
private:
    std::vector<ModuleData> modulesData_;
    ResourcesData resourcesData_;
    StationStateData stateData_;
    std::vector<ActiveEventData> activeEventsData_;
    EnvironmentData environmentData_;
    int version_;
    unsigned int checksum_;

public:
    StationMemento(const std::vector<ModuleData>& modulesData, const ResourcesData& resourcesData,
                   const StationStateData& stateData, const std::vector<ActiveEventData>& activeEventsData,
                   const EnvironmentData& environmentData, int version, unsigned int checksum);

    const std::vector<ModuleData>& getModulesData() const;
    const ResourcesData& getResourcesData() const;
    const StationStateData& getStateData() const;
    const std::vector<ActiveEventData>& getActiveEventsData() const;
    const EnvironmentData& getEnvironmentData() const;
    int getVersion() const;
    unsigned int getChecksum() const;
};

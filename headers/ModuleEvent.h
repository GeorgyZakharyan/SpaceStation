#pragma once
#include <string>

enum EventType
{
    EVENT_ACTIVATED,   
    EVENT_DAMAGED,       
    EVENT_DESTROYED,  
    EVENT_ENERGY_CONSUMED,
    EVENT_STATION_RESTORED   
};

class ModuleEvent
{
private:
    EventType type_;
    int moduleId_;
    int damage_;  
    int timestamp_;  

    static int nextTimestamp_;

public:
    ModuleEvent(EventType type, int moduleId, int damage = 0);

    EventType getType() const;
    int getModuleId() const;
    int getDamage() const;
    int getTimestamp() const;
    std::string getTypeName() const;
};

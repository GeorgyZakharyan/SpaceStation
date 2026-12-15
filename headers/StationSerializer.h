#pragma once
#include <string>
#include "StationMemento.h"
#include "JsonValue.h"

class StationSerializer
{
public:
    static std::string moduleToJson(const ModuleData& data);
    static ModuleData moduleFromJson(const JsonValue& json);

    static std::string resourcesToJson(const ResourcesData& data);
    static ResourcesData resourcesFromJson(const JsonValue& json);

    static std::string stateToJson(const StationStateData& data);
    static StationStateData stateFromJson(const JsonValue& json);

    static std::string eventToJson(const ActiveEventData& data);
    static ActiveEventData eventFromJson(const JsonValue& json);

    static std::string environmentToJson(const EnvironmentData& data);
    static EnvironmentData environmentFromJson(const JsonValue& json);

    static std::string mementoToJson(const StationMemento& memento);
    static StationMemento mementoFromJson(const std::string& body, int version, unsigned int checksum);

    static unsigned int calculateChecksum(const StationMemento& memento);
};

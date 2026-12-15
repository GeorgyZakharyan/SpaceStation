#include <stdexcept>
#include "StationSerializer.h"
#include "Checksum.h"

static std::string quote(const std::string& text)
{
    return "\"" + jsonEscape(text) + "\"";
}

static std::string boolText(bool value)
{
    return value ? "true" : "false";
}

std::string StationSerializer::moduleToJson(const ModuleData& d)
{
    return "{\"type\": " + quote(d.type) + ", \"name\": " + quote(d.name)
           + ", \"id\": " + std::to_string(d.id)
           + ", \"health\": " + std::to_string(d.health)
           + ", \"maxHealth\": " + std::to_string(d.maxHealth)
           + ", \"isActive\": " + boolText(d.isActive)
           + ", \"positionIndex\": " + std::to_string(d.positionIndex)
           + ", \"efficiency\": " + std::to_string(d.efficiency)
           + ", \"capacity\": " + std::to_string(d.capacity)
           + ", \"energy\": " + std::to_string(d.energy)
           + ", \"state\": " + std::to_string(d.state)
           + ", \"isBlocked\": " + boolText(d.isBlocked)
           + ", \"energyPercent\": " + std::to_string(d.energyPercent) + "}";
}

ModuleData StationSerializer::moduleFromJson(const JsonValue& json)
{
    ModuleData d;
    d.type = json.getString("type");
    d.name = json.getString("name");
    d.id = json.getInt("id");
    d.health = json.getInt("health");
    d.maxHealth = json.getInt("maxHealth");
    d.isActive = json.getBool("isActive");
    d.positionIndex = json.getInt("positionIndex");
    d.efficiency = json.getInt("efficiency");
    d.capacity = json.getInt("capacity");
    d.energy = json.getInt("energy");
    d.state = json.getInt("state");
    d.isBlocked = json.getBool("isBlocked");
    d.energyPercent = json.getInt("energyPercent");
    return d;
}

std::string StationSerializer::resourcesToJson(const ResourcesData& d)
{
    return "{\"energy\": " + std::to_string(d.energy) + ", \"oxygen\": " + std::to_string(d.oxygen)
           + ", \"safetyLevel\": " + std::to_string(d.safetyLevel) + "}";
}

ResourcesData StationSerializer::resourcesFromJson(const JsonValue& json)
{
    ResourcesData d;
    d.energy = json.getInt("energy");
    d.oxygen = json.getInt("oxygen");
    d.safetyLevel = json.getInt("safetyLevel");
    return d;
}

std::string StationSerializer::stateToJson(const StationStateData& d)
{
    return "{\"name\": " + quote(d.name) + ", \"maxModules\": " + std::to_string(d.maxModules)
           + ", \"currentModules\": " + std::to_string(d.currentModules)
           + ", \"researchPoints\": " + std::to_string(d.researchPoints)
           + ", \"researchCount\": " + std::to_string(d.researchCount)
           + ", \"saveTimestamp\": " + quote(d.saveTimestamp) + "}";
}

StationStateData StationSerializer::stateFromJson(const JsonValue& json)
{
    StationStateData d;
    d.name = json.getString("name");
    d.maxModules = json.getInt("maxModules");
    d.currentModules = json.getInt("currentModules");
    d.researchPoints = json.getInt("researchPoints");
    d.researchCount = json.getInt("researchCount");
    d.saveTimestamp = json.getString("saveTimestamp");
    return d;
}

std::string StationSerializer::eventToJson(const ActiveEventData& d)
{
    return "{\"type\": " + quote(d.type) + ", \"strength\": " + std::to_string(d.strength)
           + ", \"remainingTime\": " + std::to_string(d.remainingTime)
           + ", \"affectedModuleIndex\": " + std::to_string(d.affectedModuleIndex) + "}";
}

ActiveEventData StationSerializer::eventFromJson(const JsonValue& json)
{
    ActiveEventData d;
    d.type = json.getString("type");
    d.strength = json.getInt("strength");
    d.remainingTime = json.getInt("remainingTime");
    d.affectedModuleIndex = json.getInt("affectedModuleIndex");
    return d;
}

std::string StationSerializer::environmentToJson(const EnvironmentData& d)
{
    return "{\"type\": " + quote(d.type) + ", \"hazardLevel\": " + std::to_string(d.hazardLevel)
           + ", \"radiationLevel\": " + std::to_string(d.radiationLevel) + "}";
}

EnvironmentData StationSerializer::environmentFromJson(const JsonValue& json)
{
    EnvironmentData d;
    d.type = json.getString("type");
    d.hazardLevel = json.getInt("hazardLevel");
    d.radiationLevel = json.getInt("radiationLevel");
    return d;
}

std::string StationSerializer::mementoToJson(const StationMemento& memento)
{
    std::string body = "{\n  \"modules\": [";
    const std::vector<ModuleData>& modules = memento.getModulesData();
    for (size_t i = 0; i < modules.size(); i++)
    {
        body += (i == 0 ? "\n    " : ",\n    ");
        body += moduleToJson(modules[i]);
    }
    body += modules.empty() ? "],\n" : "\n  ],\n";

    body += "  \"resources\": " + resourcesToJson(memento.getResourcesData()) + ",\n";
    body += "  \"state\": " + stateToJson(memento.getStateData()) + ",\n";

    body += "  \"events\": [";
    const std::vector<ActiveEventData>& events = memento.getActiveEventsData();
    for (size_t i = 0; i < events.size(); i++)
    {
        body += (i == 0 ? "\n    " : ",\n    ");
        body += eventToJson(events[i]);
    }
    body += events.empty() ? "],\n" : "\n  ],\n";

    body += "  \"environment\": " + environmentToJson(memento.getEnvironmentData()) + "\n}\n";
    return body;
}

StationMemento StationSerializer::mementoFromJson(const std::string& body, int version, unsigned int checksum)
{
    JsonValue root = JsonValue::parse(body);

    std::vector<ModuleData> modules;
    const JsonValue& modulesJson = root.getArray("modules");
    for (size_t i = 0; i < modulesJson.size(); i++)
    {
        modules.push_back(moduleFromJson(modulesJson.at(i)));
    }

    std::vector<ActiveEventData> events;
    const JsonValue& eventsJson = root.getArray("events");
    for (size_t i = 0; i < eventsJson.size(); i++)
    {
        events.push_back(eventFromJson(eventsJson.at(i)));
    }

    ResourcesData resources = resourcesFromJson(root.getObject("resources"));
    StationStateData state = stateFromJson(root.getObject("state"));
    EnvironmentData environment = environmentFromJson(root.getObject("environment"));
    return StationMemento(modules, resources, state, events, environment, version, checksum);
}

unsigned int StationSerializer::calculateChecksum(const StationMemento& memento)
{
    return calculateCrc32(mementoToJson(memento));
}

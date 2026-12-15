#include "StationMemento.h"

StationMemento::StationMemento(const std::vector<ModuleData>& modulesData, const ResourcesData& resourcesData,
                               const StationStateData& stateData, const std::vector<ActiveEventData>& activeEventsData,
                               const EnvironmentData& environmentData, int version, unsigned int checksum)
    : modulesData_(modulesData), resourcesData_(resourcesData), stateData_(stateData),
      activeEventsData_(activeEventsData), environmentData_(environmentData), version_(version), checksum_(checksum) {}

const std::vector<ModuleData>& StationMemento::getModulesData() const
{
    return modulesData_;
}

const ResourcesData& StationMemento::getResourcesData() const
{
    return resourcesData_;
}

const StationStateData& StationMemento::getStateData() const
{
    return stateData_;
}

const std::vector<ActiveEventData>& StationMemento::getActiveEventsData() const
{
    return activeEventsData_;
}

const EnvironmentData& StationMemento::getEnvironmentData() const
{
    return environmentData_;
}

int StationMemento::getVersion() const
{
    return version_;
}

unsigned int StationMemento::getChecksum() const
{
    return checksum_;
}

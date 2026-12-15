#include "StreamOperators.h"

std::ostream& operator<<(std::ostream& out, const Module& module)
{
    out << "Module[id=" << module.getId()
        << ", type=" << module.getType()
        << ", name=\"" << module.getName() << "\""
        << ", position=" << module.getPosition()
        << ", active=" << (module.isActive() ? "yes" : "no")
        << ", state=" << module.getStateName()
        << ", durability=" << module.getDurability().getValue() << "/" << module.getDurability().getMax()
        << ", efficiency=" << module.getEfficiency() << "%"
        << ", energy=" << module.getEnergy().getValue() << "]";
    return out;
}

std::ostream& operator<<(std::ostream& out, const CommandCenter& center)
{
    out << "CommandCenter[energy=" << center.getEnergy()
        << ", oxygen=" << center.getOxygen() << "%"
        << ", safety=" << center.getSafetyLevel()
        << ", environment=\"" << center.getEnvironmentName() << "\""
        << ", modules=" << center.getModuleCount() << "/" << center.getMaxModules() << "]";
    return out;
}

std::ostream& operator<<(std::ostream& out, const Station& station)
{
    out << "Station \"" << station.getName() << "\" [modules=" << station.getCount() << "/" << station.getMax() << "]";
    for (int i = 0; i < station.getCount(); i++)
    {
        out << (i == 0 ? ": " : ", ");
        out << "[" << i << "] " << station.getModule(i)->getName() << " (" << station.getModule(i)->getType() << ")";
    }
    return out;
}

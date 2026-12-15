#include "ModuleFactory.h"
#include "ResidentialModule.h"  
#include "Energy.h"
#include "Research.h"

ModuleFactory::~ModuleFactory() {}

std::unique_ptr<Module> StandardModuleFactory::createResidentialModule(const std::string& name, int variant)
{
    if (variant == 1)
    {
        return std::unique_ptr<Module>(new GalleyModule(name));
    }
    return std::unique_ptr<Module>(new CrewCabin(name));
}

std::unique_ptr<Module> StandardModuleFactory::createEnergyModule(const std::string& name, int variant)
{
    if (variant == 1)
    {
        return std::unique_ptr<Module>(new BackupGeneratorModule(name));
    }
    return std::unique_ptr<Module>(new SolarModule(name));
}

std::unique_ptr<Module> StandardModuleFactory::createResearchModule(const std::string& name, int variant)
{
    if (variant == 1)
    {
        return std::unique_ptr<Module>(new Workshop(name));
    }
    return std::unique_ptr<Module>(new BiologyLab(name));
}

std::unique_ptr<Module> AdvancedModuleFactory::createResidentialModule(const std::string& name, int variant)
{
    if (variant == 1)
    {
        return std::unique_ptr<Module>(new Coworking(name));
    }
    return std::unique_ptr<Module>(new MedicalCabin(name));
}

std::unique_ptr<Module> AdvancedModuleFactory::createEnergyModule(const std::string& name, int variant)
{
    if (variant == 1)
    {
        return std::unique_ptr<Module>(new BackupGeneratorModule(name));
    }
    return std::unique_ptr<Module>(new ReactorModule(name));
}

std::unique_ptr<Module> AdvancedModuleFactory::createResearchModule(const std::string& name, int variant)
{
    if (variant == 1)
    {
        return std::unique_ptr<Module>(new AstronomyLab(name));
    }
    return std::unique_ptr<Module>(new PhysicsLab(name));
}

std::unique_ptr<Module> ModuleFactory::createModule(const std::string&, const std::string&)
{
    return nullptr;
}

std::unique_ptr<Module> StandardModuleFactory::createModule(const std::string& type, const std::string& name)
{
    if (type == "crew")
    {
        return createResidentialModule(name, 0);
    }
    if (type == "galley")
    {
        return createResidentialModule(name, 1);
    }
    if (type == "solar")
    {
        return createEnergyModule(name, 0);
    }
    if (type == "backup")
    {
        return createEnergyModule(name, 1);
    }
    if (type == "biology")
    {
        return createResearchModule(name, 0);
    }
    if (type == "workshop")
    {
        return createResearchModule(name, 1);
    }
    return nullptr;
}

std::unique_ptr<Module> AdvancedModuleFactory::createModule(const std::string& type, const std::string& name)
{
    if (type == "medical")
    {
        return createResidentialModule(name, 0);
    }
    if (type == "coworking")
    {
        return createResidentialModule(name, 1);
    }
    if (type == "reactor")
    {
        return createEnergyModule(name, 0);
    }
    if (type == "physics")
    {
        return createResearchModule(name, 0);
    }
    if (type == "astronomy")
    {
        return createResearchModule(name, 1);
    }
    return nullptr;
}

std::unique_ptr<Module> createModuleByType(const std::string& typeName, const std::string& name)
{
    if (typeName == "CrewCabin")
    {
        return std::unique_ptr<Module>(new CrewCabin(name));
    }
    if (typeName == "MedicalCabin")
    {
        return std::unique_ptr<Module>(new MedicalCabin(name));
    }
    if (typeName == "Coworking")
    {
        return std::unique_ptr<Module>(new Coworking(name));
    }
    if (typeName == "GalleyModule")
    {
        return std::unique_ptr<Module>(new GalleyModule(name));
    }
    if (typeName == "SolarModule")
    {
        return std::unique_ptr<Module>(new SolarModule(name));
    }
    if (typeName == "ReactorModule")
    {
        return std::unique_ptr<Module>(new ReactorModule(name));
    }
    if (typeName == "BackupGeneratorModule")
    {
        return std::unique_ptr<Module>(new BackupGeneratorModule(name));
    }
    if (typeName == "BiologyLab")
    {
        return std::unique_ptr<Module>(new BiologyLab(name));
    }
    if (typeName == "PhysicsLab")
    {
        return std::unique_ptr<Module>(new PhysicsLab(name));
    }
    if (typeName == "AstronomyLab")
    {
        return std::unique_ptr<Module>(new AstronomyLab(name));
    }
    if (typeName == "Workshop")
    {
        return std::unique_ptr<Module>(new Workshop(name));
    }
    return nullptr;
}

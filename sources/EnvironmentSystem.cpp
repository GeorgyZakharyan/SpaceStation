#include <memory>
#include "EnvironmentSystem.h"
#include "CommandCenter.h"
#include "SpaceEnvironments.h"

EnvironmentSystem::EnvironmentSystem(CommandCenter& center) : center_(center), type_("earth"), hazardLevel_(10) {}

std::shared_ptr<Environment> EnvironmentSystem::createEnvironment(const std::string& type)
{
    if (type == "earth")
    {
        return std::shared_ptr<Environment>(new EarthOrbit());
    }
    if (type == "deep")
    {
        return std::shared_ptr<Environment>(new DeepSpace());
    }
    if (type == "asteroid")
    {
        return std::shared_ptr<Environment>(new AsteroidField());
    }
    return nullptr;
}

void EnvironmentSystem::restoreState(const std::string& type, int hazardLevel)
{
    type_ = type;
    hazardLevel_ = hazardLevel;
}

bool EnvironmentSystem::changeEnvironment(const std::string& type)
{
    if (type == "earth")
    {
        center_.setEnvironment(std::shared_ptr<Environment>(new EarthOrbit()));
        hazardLevel_ = 10;
    }
    else if (type == "deep")
    {
        center_.setEnvironment(std::shared_ptr<Environment>(new DeepSpace()));
        hazardLevel_ = 40;
    }
    else if (type == "asteroid")
    {
        center_.setEnvironment(std::shared_ptr<Environment>(new AsteroidField()));
        hazardLevel_ = 70;
    }
    else
    {
        return false;
    }
    type_ = type;
    return true;
}

void EnvironmentSystem::applyEffects()
{
    center_.applyEnvironment();
}

const std::string& EnvironmentSystem::getType() const
{
    return type_;
}

int EnvironmentSystem::getHazardLevel() const
{
    return hazardLevel_;
}

int EnvironmentSystem::getResearchPercent() const
{
    return 100 - hazardLevel_;
}

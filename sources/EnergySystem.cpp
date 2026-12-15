#include "EnergySystem.h"
#include "CommandCenter.h"
#include "StationMediator.h"

static const int LOW_ENERGY = 50;

EnergySystem::EnergySystem(CommandCenter& center) : center_(center), mediator_(nullptr) {}

void EnergySystem::setMediator(StationMediator* mediator)
{
    mediator_ = mediator;
}

int EnergySystem::getTotalEnergy() const
{
    return center_.getEnergy();
}

int EnergySystem::getAvailable() const
{
    return center_.getEnergy();
}

bool EnergySystem::consume(int amount)
{
    if (amount <= 0)
    {
        return false;
    }
    if (!center_.spendEnergy(amount))
    {
        return false;
    }
    if (mediator_ != nullptr && center_.getEnergy() < LOW_ENERGY)
    {
        mediator_->notifyLowEnergy(center_.getEnergy());
    }
    return true;
}

bool EnergySystem::distribute(int moduleId, int percent)
{
    if (percent < 0 || percent > 100)
    {
        return false;
    }
    if (center_.findById(moduleId) == nullptr)
    {
        return false;
    }

    int others = getTotalPercent() - getPercent(moduleId);
    if (others + percent > 100)
    {
        return false;
    }

    if (percent == 0)
    {
        distribution_.erase(moduleId);
    }
    else
    {
        distribution_[moduleId] = percent;
    }
    return true;
}

int EnergySystem::getPercent(int moduleId) const
{
    std::map<int, int>::const_iterator it = distribution_.find(moduleId);
    if (it == distribution_.end())
    {
        return 0;
    }
    return it->second;
}

int EnergySystem::getTotalPercent() const
{
    int sum = 0;
    for (std::map<int, int>::const_iterator it = distribution_.begin(); it != distribution_.end(); ++it)
    {
        if (center_.findById(it->first) != nullptr)
        {
            sum += it->second;
        }
    }
    return sum;
}

void EnergySystem::clearDistribution()
{
    distribution_.clear();
}

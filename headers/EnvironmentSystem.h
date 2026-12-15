#pragma once
#include <memory>
#include <string>
#include "Environment.h"

class CommandCenter;

class EnvironmentSystem
{
private:
    CommandCenter& center_;
    std::string type_;
    int hazardLevel_;

public:
    explicit EnvironmentSystem(CommandCenter& center);

    bool changeEnvironment(const std::string& type);

    static std::shared_ptr<Environment> createEnvironment(const std::string& type);
    void restoreState(const std::string& type, int hazardLevel);
    void applyEffects();

    const std::string& getType() const;
    int getHazardLevel() const;
    int getResearchPercent() const; 
};

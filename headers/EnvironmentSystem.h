#pragma once
#include <string>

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
    void applyEffects();

    const std::string& getType() const;
    int getHazardLevel() const;
    int getResearchPercent() const;                  
};

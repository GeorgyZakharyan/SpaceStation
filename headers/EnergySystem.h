#pragma once
#include <map>

class CommandCenter;
class StationMediator;

class EnergySystem
{
private:
    CommandCenter& center_;
    std::map<int, int> distribution_;  
    StationMediator* mediator_;        

public:
    explicit EnergySystem(CommandCenter& center);

    void setMediator(StationMediator* mediator);

    int getTotalEnergy() const;    
    int getAvailable() const;  
    bool consume(int amount);  

    bool distribute(int moduleId, int percent);        
    int getPercent(int moduleId) const;               
    int getTotalPercent() const;            
    void clearDistribution();
};

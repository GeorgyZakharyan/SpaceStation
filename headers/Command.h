#pragma once
#include <memory>
#include <string>
#include "StationMediator.h"

class Command
{
protected:
    std::shared_ptr<StationMediator> mediator_;
    bool done_;                 
    std::string result_;       

    void finish(bool success);  

public:
    explicit Command(const std::shared_ptr<StationMediator>& mediator);
    virtual ~Command();

    virtual void execute() = 0;
    virtual std::string getName() const = 0;
    virtual bool canUndo() const;           
    virtual bool undo();                 

    bool isDone() const;
    const std::string& getResult() const;
};

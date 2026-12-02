#pragma once
#include <vector>
#include <memory>
#include "Command.h"

class CommandHistory
{
private:
    std::vector<std::shared_ptr<Command> > commands_;

public:
    void push(const std::shared_ptr<Command>& command);
    bool undo();                                        
    std::shared_ptr<Command> getLastCommand() const;    
    int getSize() const;
};

#include "CommandHistory.h"

void CommandHistory::push(const std::shared_ptr<Command>& command)
{
    if (command != nullptr)
    {
        commands_.push_back(command);
    }
}

bool CommandHistory::undo()
{
    if (commands_.empty())
    {
        return false;
    }
    std::shared_ptr<Command> last = commands_.back();
    commands_.pop_back();
    return last->undo();
}

std::shared_ptr<Command> CommandHistory::getLastCommand() const
{
    if (commands_.empty())
    {
        return nullptr;
    }
    return commands_.back();
}

int CommandHistory::getSize() const
{
    return (int)commands_.size();
}

void CommandHistory::clear()
{
    commands_.clear();
}

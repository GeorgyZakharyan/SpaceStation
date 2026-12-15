#include "Command.h"

Command::Command(const std::shared_ptr<StationMediator>& mediator) : mediator_(mediator), done_(false) {}

Command::~Command() {}

void Command::finish(bool success)
{
    done_ = success;
    result_ = mediator_->getLastMessage();
}

bool Command::canUndo() const
{
    return false;
}

bool Command::undo()
{
    return false;
}

bool Command::isDone() const
{
    return done_;
}

const std::string& Command::getResult() const
{
    return result_;
}

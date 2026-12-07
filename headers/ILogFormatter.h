#pragma once
#include <string>
#include "LogEvent.h"

class ILogFormatter
{
public:
    virtual ~ILogFormatter() {}
    virtual std::string format(const LogEvent& event) const = 0;
    virtual std::string getName() const = 0;
};

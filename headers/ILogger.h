#pragma once
#include <memory>
#include <string>
#include "LogEvent.h"
#include "ILogFormatter.h"

class ILogger
{
public:
    virtual ~ILogger() {}

    virtual void log(const LogEvent& event) = 0;
    virtual void setFormatter(std::unique_ptr<ILogFormatter> formatter) = 0;
    virtual void writeLine(const std::string& line) = 0;
    virtual std::string getName() const = 0;
};

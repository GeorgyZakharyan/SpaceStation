#include <ctime>
#include "LogEvent.h"

std::string levelToString(LogLevel level)
{
    switch (level)
    {
        case LogLevel::INFO:
            return "INFO";
        case LogLevel::WARNING:
            return "WARNING";
        case LogLevel::ERROR_LEVEL:
            return "ERROR";
        case LogLevel::ALERT:
            return "ALERT";
    }
    return "INFO";
}

std::string LogEvent::getCurrentTimestamp()
{
    std::time_t now = std::time(nullptr);
    std::tm* local = std::localtime(&now);
    if (local == nullptr)
    {
        return "1970-01-01T00:00:00";
    }
    char buffer[32];
    std::strftime(buffer, sizeof(buffer), "%Y-%m-%dT%H:%M:%S", local);
    return buffer;
}

LogEvent::LogEvent(LogLevel level, const std::string& source, const std::string& message)
    : timestamp(getCurrentTimestamp()), level(level), source(source), message(message)
{
}

LogEvent::LogEvent(const std::string& timestamp, LogLevel level, const std::string& source, const std::string& message)
    : timestamp(timestamp), level(level), source(source), message(message)
{
}

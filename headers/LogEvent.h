#pragma once
#include <string>

enum class LogLevel
{
    INFO,
    WARNING,
    ERROR_LEVEL,
    ALERT
};

std::string levelToString(LogLevel level);

struct LogEvent
{
    std::string timestamp;
    LogLevel level;
    std::string source;
    std::string message;

    LogEvent(LogLevel level, const std::string& source, const std::string& message);

    LogEvent(const std::string& timestamp, LogLevel level, const std::string& source, const std::string& message);

    static std::string getCurrentTimestamp();
};

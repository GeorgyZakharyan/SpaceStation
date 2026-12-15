#include <cctype>
#include "LoggingProxy.h"
#include "Loggers.h"
#include "Formatters.h"

LoggingProxy::LoggingProxy()
    : currentLogger_(new ConsoleLogger()), formatter_(new TextFormatter()), count_(0), enabled_(true)
{
    for (int i = 0; i < 11; i++)
    {
        sourceCounts_[i] = 0;
    }
}

LogSource LoggingProxy::sourceFromName(const std::string& name)
{
    if (name == "ENV")
    {
        return LogSource::ENV;
    }
    if (name == "OBJECT")
    {
        return LogSource::OBJECT;
    }
    if (name == "CENTER")
    {
        return LogSource::CENTER;
    }
    if (name == "FACADE")
    {
        return LogSource::FACADE;
    }
    if (name == "MEDIATOR")
    {
        return LogSource::MEDIATOR;
    }
    if (name == "USER")
    {
        return LogSource::USER;
    }
    if (name == "STATION")
    {
        return LogSource::STATION;
    }
    if (name == "SAVE")
    {
        return LogSource::SAVE;
    }
    if (name == "LOAD")
    {
        return LogSource::LOAD;
    }
    if (name.compare(0, 6, "MODULE") == 0)    
    {
        return LogSource::MODULE;
    }
    return LogSource::OTHER;
}

void LoggingProxy::log(const LogEvent& event)
{
    count_++;
    sourceCounts_[(int)sourceFromName(event.source)]++;
    if (!enabled_)
    {
        return;
    }
    currentLogger_->writeLine(formatter_->format(event));
}

void LoggingProxy::setFormatter(std::unique_ptr<ILogFormatter> formatter)
{
    if (formatter != nullptr)
    {
        formatter_ = std::move(formatter);
    }
}

void LoggingProxy::writeLine(const std::string& line)
{
    currentLogger_->writeLine(line);
}

std::string LoggingProxy::getName() const
{
    return "proxy";
}

void LoggingProxy::setLogger(std::unique_ptr<ILogger> logger)
{
    if (logger == nullptr)
    {
        return;
    }
    currentLogger_ = std::move(logger);   
}

bool LoggingProxy::setLoggerFromString(const std::string& type, const std::string& fileName)
{
    std::string name = type;
    for (size_t i = 0; i < name.size(); i++)
    {
        name[i] = (char)std::tolower((unsigned char)name[i]);
    }

    if (name == "console")
    {
        setLogger(std::unique_ptr<ILogger>(new ConsoleLogger()));
        return true;
    }
    if (name == "null")
    {
        setLogger(std::unique_ptr<ILogger>(new NullLogger()));
        return true;
    }
    if (name == "file")
    {
        if (fileName.empty())
        {
            lastError_ = "для file нужно имя файла";
            return false;
        }
        std::unique_ptr<FileLogger> file(new FileLogger(fileName));
        if (!file->isOpen())
        {
            lastError_ = "не удалось открыть файл \"" + fileName + "\"";
            return false;   
        }
        setLogger(std::move(file));
        return true;
    }
    lastError_ = "неизвестный логгер \"" + type + "\" (console, file, null)";
    return false;
}

bool LoggingProxy::setFormatterFromString(const std::string& type)
{
    std::unique_ptr<ILogFormatter> formatter = createFormatter(type);
    if (formatter == nullptr)
    {
        lastError_ = "неизвестный формат \"" + type + "\" (text, json, csv)";
        return false;
    }
    setFormatter(std::move(formatter));
    return true;
}

const std::string& LoggingProxy::getLastError() const
{
    return lastError_;
}

std::string LoggingProxy::getLoggerName() const
{
    return currentLogger_->getName();
}

std::string LoggingProxy::getFormatterName() const
{
    return formatter_->getName();
}

const ILogger* LoggingProxy::getLogger() const
{
    return currentLogger_.get();
}

int LoggingProxy::getTotalCount() const
{
    return count_;
}

int LoggingProxy::getSourceCount(LogSource source) const
{
    return sourceCounts_[(int)source];
}

void LoggingProxy::setOutputEnabled(bool enabled)
{
    enabled_ = enabled;
}

std::shared_ptr<LoggingProxy> LoggingProxy::getShared()
{
    static std::shared_ptr<LoggingProxy> shared(new LoggingProxy());
    return shared;
}

std::string LoggingProxy::getSourceName(LogSource source)
{
    switch (source)
    {
        case LogSource::ENV:
            return "ENV";
        case LogSource::OBJECT:
            return "OBJECT";
        case LogSource::MODULE:
            return "MODULE";
        case LogSource::CENTER:
            return "CENTER";
        case LogSource::FACADE:
            return "FACADE";
        case LogSource::MEDIATOR:
            return "MEDIATOR";
        case LogSource::USER:
            return "USER";
        case LogSource::STATION:
            return "STATION";
        case LogSource::OTHER:
            return "OTHER";
        case LogSource::SAVE:
            return "SAVE";
        case LogSource::LOAD:
            return "LOAD";
    }
    return "?";
}

void LoggingProxy::log(LogSource source, const std::string& message, LogLevel level, const std::string& detail)
{
    std::string sourceName = getSourceName(source);
    if (!detail.empty())
    {
        sourceName += ":" + detail;
    }
    getShared()->log(LogEvent(level, sourceName, message));
}

int LoggingProxy::getCount()
{
    return getShared()->getTotalCount();
}

int LoggingProxy::getCount(LogSource source)
{
    return getShared()->getSourceCount(source);
}

void LoggingProxy::setEnabled(bool enabled)
{
    getShared()->setOutputEnabled(enabled);
}

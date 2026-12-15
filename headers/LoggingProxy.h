#pragma once
#include <memory>
#include <string>
#include "ILogger.h"
#include "ILogFormatter.h"
#include "LogEvent.h"

enum class LogSource
{
    ENV, 
    OBJECT, 
    MODULE, 
    CENTER,   
    FACADE,    
    MEDIATOR,   
    USER,  
    STATION,  
    OTHER,
    SAVE,   
    LOAD   
};

class LoggingProxy : public ILogger
{
private:
    std::unique_ptr<ILogger> currentLogger_;
    std::unique_ptr<ILogFormatter> formatter_;
    int count_;
    int sourceCounts_[11]; 
    bool enabled_;
    std::string lastError_;

    static LogSource sourceFromName(const std::string& name);

public:
    LoggingProxy();

    LoggingProxy(const LoggingProxy&) = delete;
    LoggingProxy& operator=(const LoggingProxy&) = delete;

    void log(const LogEvent& event) override;
    void setFormatter(std::unique_ptr<ILogFormatter> formatter) override;
    void writeLine(const std::string& line) override;
    std::string getName() const override;

    void setLogger(std::unique_ptr<ILogger> logger);
    bool setLoggerFromString(const std::string& type, const std::string& fileName = "");
    bool setFormatterFromString(const std::string& type);

    const std::string& getLastError() const;
    std::string getLoggerName() const;
    std::string getFormatterName() const;
    const ILogger* getLogger() const;

    int getTotalCount() const;
    int getSourceCount(LogSource source) const;
    void setOutputEnabled(bool enabled);

    static std::shared_ptr<LoggingProxy> getShared();
    static void log(LogSource source, const std::string& message, LogLevel level = LogLevel::INFO, const std::string& detail = "");
    static std::string getSourceName(LogSource source);
    static int getCount();
    static int getCount(LogSource source);
    static void setEnabled(bool enabled);
};

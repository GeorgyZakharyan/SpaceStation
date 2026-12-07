#pragma once
#include <fstream>
#include <memory>
#include <string>
#include "ILogger.h"

class NullLogger : public ILogger
{
public:
    void log(const LogEvent& event) override;
    void setFormatter(std::unique_ptr<ILogFormatter> formatter) override;
    void writeLine(const std::string& line) override;
    std::string getName() const override;
};

class ConsoleLogger : public ILogger
{
private:
    std::unique_ptr<ILogFormatter> formatter_;

public:
    ConsoleLogger();

    void log(const LogEvent& event) override;
    void setFormatter(std::unique_ptr<ILogFormatter> formatter) override;
    void writeLine(const std::string& line) override;
    std::string getName() const override;
};

class FileLogger : public ILogger
{
private:
    std::ofstream out_;
    std::string fileName_;
    std::unique_ptr<ILogFormatter> formatter_;
    int errorCount_;
    static int openCount_;

public:
    explicit FileLogger(const std::string& fileName);
    ~FileLogger();

    FileLogger(const FileLogger&) = delete;
    FileLogger& operator=(const FileLogger&) = delete;

    bool isOpen() const;
    const std::string& getFileName() const;
    int getErrorCount() const;
    static int getOpenCount();

    void log(const LogEvent& event) override;
    void setFormatter(std::unique_ptr<ILogFormatter> formatter) override;
    void writeLine(const std::string& line) override;
    std::string getName() const override;
};

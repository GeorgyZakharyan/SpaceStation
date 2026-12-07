#include <iostream>
#include "Loggers.h"
#include "Formatters.h"

void NullLogger::log(const LogEvent&)
{
}

void NullLogger::setFormatter(std::unique_ptr<ILogFormatter>)
{
}

void NullLogger::writeLine(const std::string&)
{
}

std::string NullLogger::getName() const
{
    return "null";
}

ConsoleLogger::ConsoleLogger() : formatter_(new TextFormatter())
{
}

void ConsoleLogger::log(const LogEvent& event)
{
    writeLine(formatter_->format(event));
}

void ConsoleLogger::setFormatter(std::unique_ptr<ILogFormatter> formatter)
{
    if (formatter != nullptr)
    {
        formatter_ = std::move(formatter);
    }
}

void ConsoleLogger::writeLine(const std::string& line)
{
    std::cout << line << std::endl;
}

std::string ConsoleLogger::getName() const
{
    return "console";
}

int FileLogger::openCount_ = 0;

FileLogger::FileLogger(const std::string& fileName)
    : fileName_(fileName), formatter_(new TextFormatter()), errorCount_(0)
{
    out_.open(fileName.c_str());
    if (out_.is_open())
    {
        openCount_++;
    }
}

FileLogger::~FileLogger()
{
    if (out_.is_open())
    {
        out_.close();
        openCount_--;
    }
}

bool FileLogger::isOpen() const
{
    return out_.is_open();
}

const std::string& FileLogger::getFileName() const
{
    return fileName_;
}

int FileLogger::getErrorCount() const
{
    return errorCount_;
}

int FileLogger::getOpenCount()
{
    return openCount_;
}

void FileLogger::log(const LogEvent& event)
{
    writeLine(formatter_->format(event));
}

void FileLogger::setFormatter(std::unique_ptr<ILogFormatter> formatter)
{
    if (formatter != nullptr)
    {
        formatter_ = std::move(formatter);
    }
}

void FileLogger::writeLine(const std::string& line)
{
    if (!out_.is_open())
    {
        errorCount_++;
        return;
    }
    out_ << line << std::endl;
    if (!out_)
    {
        errorCount_++;
        out_.clear();
    }
}

std::string FileLogger::getName() const
{
    return "file";
}

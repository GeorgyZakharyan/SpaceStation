#pragma once
#include <memory>
#include <string>
#include "ILogFormatter.h"

class TextFormatter : public ILogFormatter
{
public:
    std::string format(const LogEvent& event) const override;
    std::string getName() const override;
};

class JsonFormatter : public ILogFormatter
{
public:
    std::string format(const LogEvent& event) const override;
    std::string getName() const override;
};

class CsvFormatter : public ILogFormatter
{
public:
    std::string format(const LogEvent& event) const override;
    std::string getName() const override;
};

std::unique_ptr<ILogFormatter> createFormatter(const std::string& type);

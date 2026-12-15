#include <cctype>
#include <cstdio>
#include "Formatters.h"

static std::string timeWithSpace(const std::string& isoTime)
{
    std::string result = isoTime;
    size_t pos = result.find('T');
    if (pos != std::string::npos)
    {
        result[pos] = ' ';
    }
    return result;
}

static std::string escapeJson(const std::string& text)
{
    std::string result;
    for (size_t i = 0; i < text.size(); i++)
    {
        char c = text[i];
        if (c == '"')
        {
            result += "\\\"";
        }
        else if (c == '\\')
        {
            result += "\\\\";
        }
        else if (c == '\n')
        {
            result += "\\n";
        }
        else if (c == '\r')
        {
            result += "\\r";
        }
        else if (c == '\t')
        {
            result += "\\t";
        }
        else if ((unsigned char)c < 0x20)
        {
            char code[8];
            std::snprintf(code, sizeof(code), "\\u%04x", (unsigned)(unsigned char)c);
            result += code;
        }
        else
        {
            result += c;  
        }
    }
    return result;
}

static std::string cleanCsv(const std::string& text)
{
    std::string result = text;
    for (size_t i = 0; i < result.size(); i++)
    {
        if (result[i] == ';' || result[i] == '\n' || result[i] == '\r')
        {
            result[i] = ' ';
        }
    }
    return result;
}

std::string TextFormatter::format(const LogEvent& event) const
{
    return "[" + timeWithSpace(event.timestamp) + "] [" + levelToString(event.level) + "] ["
           + event.source + "] " + event.message;
}

std::string TextFormatter::getName() const
{
    return "text";
}

std::string JsonFormatter::format(const LogEvent& event) const
{
    return "{\"timestamp\":\"" + escapeJson(event.timestamp) + "\",\"level\":\"" + levelToString(event.level)
           + "\",\"source\":\"" + escapeJson(event.source) + "\",\"message\":\"" + escapeJson(event.message) + "\"}";
}

std::string JsonFormatter::getName() const
{
    return "json";
}

std::string CsvFormatter::format(const LogEvent& event) const
{
    return cleanCsv(timeWithSpace(event.timestamp)) + ";" + levelToString(event.level) + ";"
           + cleanCsv(event.source) + ";" + cleanCsv(event.message);
}

std::string CsvFormatter::getName() const
{
    return "csv";
}

std::unique_ptr<ILogFormatter> createFormatter(const std::string& type)
{
    std::string name = type;
    for (size_t i = 0; i < name.size(); i++)
    {
        name[i] = (char)std::tolower((unsigned char)name[i]);
    }

    if (name == "text")
    {
        return std::unique_ptr<ILogFormatter>(new TextFormatter());
    }
    if (name == "json")
    {
        return std::unique_ptr<ILogFormatter>(new JsonFormatter());
    }
    if (name == "csv")
    {
        return std::unique_ptr<ILogFormatter>(new CsvFormatter());
    }
    return nullptr;
}

#include <cerrno> // коды ощибок 
#include <cstdlib> // строка в число
#include <climits>
#include <cctype>
#include "Handler.h"
#include "StationFacade.h"

Handler::Handler(StationFacade* facade) : facade_(facade) {}

Handler::~Handler() {}

void Handler::setNext(const std::shared_ptr<Handler>& next)
{
    next_ = next;
}

bool Handler::handle(const std::string& cmd)
{
    std::vector<std::string> words = splitWords(cmd);
    if (words.empty())
    {
        return false;
    }

    std::string first = words[0];
    for (size_t i = 0; i < first.size(); i++)
    {
        first[i] = (char)std::tolower((unsigned char)first[i]);
    }

    if (first == getKeyword())
    {
        process(words);
        return true;
    }
    if (next_ != nullptr)
    {
        return next_->handle(cmd);
    }
    return false;      
}

void Handler::showError(const std::string& usage)
{
    facade_->reportError("Неверные аргументы. Использование: " + usage);
}

std::vector<std::string> Handler::splitWords(const std::string& line)
{
    std::vector<std::string> words;
    std::string current;
    bool inQuotes = false;
    bool hasWord = false;

    for (size_t i = 0; i < line.size(); i++)
    {
        char c = line[i];
        if (c == '"')
        {
            inQuotes = !inQuotes;
            hasWord = true;
        }
        else if (!inQuotes && std::isspace((unsigned char)c))
        {
            if (hasWord)
            {
                words.push_back(current);
                current.clear();
                hasWord = false;
            }
        }
        else
        {
            current += c;
            hasWord = true;
        }
    }
    if (hasWord)
    {
        words.push_back(current);
    }
    return words;
}

bool Handler::toInt(const std::string& text, int& number)
{
    if (text.empty())
    {
        return false;
    }
    char* end = nullptr;
    errno = 0;
    long value = std::strtol(text.c_str(), &end, 10);
    if (*end != '\0' || errno == ERANGE || value > INT_MAX || value < INT_MIN)
    {
        return false;
    }
    number = (int)value;
    return true;
}

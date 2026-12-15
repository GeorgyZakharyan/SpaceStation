#include <stdexcept>
#include "JsonValue.h"

JsonValue::JsonValue() : type_(NONE), boolValue_(false), numberValue_(0) {}

class JsonParser
{
private:
    const std::string& text_;
    size_t pos_;

    void fail(const std::string& message) const
    {
        throw std::runtime_error("ошибка JSON (позиция " + std::to_string(pos_) + "): " + message);
    }

    void skipSpaces()
    {
        while (pos_ < text_.size() && (text_[pos_] == ' ' || text_[pos_] == '\n' || text_[pos_] == '\r' || text_[pos_] == '\t'))
        {
            pos_++;
        }
    }

    void expect(char c)
    {
        skipSpaces();
        if (pos_ >= text_.size() || text_[pos_] != c)
        {
            fail(std::string("ожидался символ '") + c + "'");
        }
        pos_++;
    }

    std::string parseString()
    {
        expect('"');
        std::string result;
        while (true)
        {
            if (pos_ >= text_.size())
            {
                fail("строка не закрыта");
            }
            char c = text_[pos_++];
            if (c == '"')
            {
                return result;
            }
            if (c != '\\')
            {
                result += c;
                continue;
            }
            if (pos_ >= text_.size())
            {
                fail("обрыв после \\");
            }
            char e = text_[pos_++];
            if (e == '"' || e == '\\' || e == '/')
            {
                result += e;
            }
            else if (e == 'n')
            {
                result += '\n';
            }
            else if (e == 'r')
            {
                result += '\r';
            }
            else if (e == 't')
            {
                result += '\t';
            }
            else
            {
                fail("неподдерживаемая escape-последовательность");
            }
        }
    }

    int parseNumber()
    {
        size_t start = pos_;
        if (pos_ < text_.size() && text_[pos_] == '-')
        {
            pos_++;
        }
        size_t digitsStart = pos_;
        long long value = 0;
        while (pos_ < text_.size() && text_[pos_] >= '0' && text_[pos_] <= '9')
        {
            value = value * 10 + (text_[pos_] - '0');
            if (value > 2000000000LL)
            {
                fail("слишком большое число");
            }
            pos_++;
        }
        if (pos_ == digitsStart)
        {
            pos_ = start;
            fail("ожидалось число");
        }
        if (text_[start] == '-')
        {
            value = -value;
        }
        return (int)value;
    }

    bool startsWith(const char* word) const
    {
        return text_.compare(pos_, std::string(word).size(), word) == 0;
    }

public:
    explicit JsonParser(const std::string& text) : text_(text), pos_(0) {}

    JsonValue parseValue(int depth)
    {
        if (depth > 10)
        {
            fail("слишком большая вложенность");
        }
        skipSpaces();
        if (pos_ >= text_.size())
        {
            fail("неожиданный конец текста");
        }

        JsonValue value;
        char c = text_[pos_];
        if (c == '{')
        {
            value.type_ = JsonValue::OBJECT;
            pos_++;
            skipSpaces();
            if (pos_ < text_.size() && text_[pos_] == '}')
            {
                pos_++;
                return value;
            }
            while (true)
            {
                skipSpaces();
                std::string key = parseString();
                expect(':');
                value.keys_.push_back(key);
                value.items_.push_back(parseValue(depth + 1));
                skipSpaces();
                if (pos_ < text_.size() && text_[pos_] == ',')
                {
                    pos_++;
                    continue;
                }
                expect('}');
                return value;
            }
        }
        if (c == '[')
        {
            value.type_ = JsonValue::ARRAY;
            pos_++;
            skipSpaces();
            if (pos_ < text_.size() && text_[pos_] == ']')
            {
                pos_++;
                return value;
            }
            while (true)
            {
                value.items_.push_back(parseValue(depth + 1));
                skipSpaces();
                if (pos_ < text_.size() && text_[pos_] == ',')
                {
                    pos_++;
                    continue;
                }
                expect(']');
                return value;
            }
        }
        if (c == '"')
        {
            value.type_ = JsonValue::STRING;
            value.textValue_ = parseString();
            return value;
        }
        if (startsWith("true"))
        {
            pos_ += 4;
            value.type_ = JsonValue::BOOL;
            value.boolValue_ = true;
            return value;
        }
        if (startsWith("false"))
        {
            pos_ += 5;
            value.type_ = JsonValue::BOOL;
            value.boolValue_ = false;
            return value;
        }
        value.type_ = JsonValue::NUMBER;
        value.numberValue_ = parseNumber();
        return value;
    }

    void checkEnd()
    {
        skipSpaces();
        if (pos_ != text_.size())
        {
            fail("лишние данные после конца JSON");
        }
    }
};

JsonValue JsonValue::parse(const std::string& text)
{
    JsonParser parser(text);
    JsonValue value = parser.parseValue(0);
    parser.checkEnd();
    return value;
}

JsonValue::Type JsonValue::getType() const
{
    return type_;
}

bool JsonValue::isObject() const
{
    return type_ == OBJECT;
}

bool JsonValue::isArray() const
{
    return type_ == ARRAY;
}

bool JsonValue::has(const std::string& key) const
{
    for (size_t i = 0; i < keys_.size(); i++)
    {
        if (keys_[i] == key)
        {
            return true;
        }
    }
    return false;
}

static const JsonValue& findField(const JsonValue& object, const std::vector<std::string>& keys,
                                  const std::vector<JsonValue>& items, const std::string& key)
{
    if (!object.isObject())
    {
        throw std::runtime_error("ожидался JSON-объект при чтении поля \"" + key + "\"");
    }
    for (size_t i = 0; i < keys.size(); i++)
    {
        if (keys[i] == key)
        {
            return items[i];
        }
    }
    throw std::runtime_error("в файле нет обязательного поля \"" + key + "\"");
}

int JsonValue::getInt(const std::string& key) const
{
    const JsonValue& v = findField(*this, keys_, items_, key);
    if (v.type_ != NUMBER)
    {
        throw std::runtime_error("поле \"" + key + "\" должно быть числом");
    }
    return v.numberValue_;
}

bool JsonValue::getBool(const std::string& key) const
{
    const JsonValue& v = findField(*this, keys_, items_, key);
    if (v.type_ != BOOL)
    {
        throw std::runtime_error("поле \"" + key + "\" должно быть true/false");
    }
    return v.boolValue_;
}

const std::string& JsonValue::getString(const std::string& key) const
{
    const JsonValue& v = findField(*this, keys_, items_, key);
    if (v.type_ != STRING)
    {
        throw std::runtime_error("поле \"" + key + "\" должно быть строкой");
    }
    return v.textValue_;
}

const JsonValue& JsonValue::getObject(const std::string& key) const
{
    const JsonValue& v = findField(*this, keys_, items_, key);
    if (v.type_ != OBJECT)
    {
        throw std::runtime_error("поле \"" + key + "\" должно быть объектом");
    }
    return v;
}

const JsonValue& JsonValue::getArray(const std::string& key) const
{
    const JsonValue& v = findField(*this, keys_, items_, key);
    if (v.type_ != ARRAY)
    {
        throw std::runtime_error("поле \"" + key + "\" должно быть массивом");
    }
    return v;
}

size_t JsonValue::size() const
{
    return items_.size();
}

const JsonValue& JsonValue::at(size_t index) const
{
    if (index >= items_.size())
    {
        throw std::runtime_error("индекс элемента массива вне диапазона");
    }
    return items_[index];
}

std::string jsonEscape(const std::string& text)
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
        else
        {
            result += c;
        }
    }
    return result;
}

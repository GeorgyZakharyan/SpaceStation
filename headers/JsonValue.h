#pragma once
#include <string>
#include <vector>

class JsonValue
{
public:
    enum Type { NONE, BOOL, NUMBER, STRING, ARRAY, OBJECT };

private:
    Type type_;
    bool boolValue_;
    int numberValue_;
    std::string textValue_;
    std::vector<JsonValue> items_;      
    std::vector<std::string> keys_;    

public:
    JsonValue();

    static JsonValue parse(const std::string& text);

    Type getType() const;
    bool isObject() const;
    bool isArray() const;

    bool has(const std::string& key) const;
    int getInt(const std::string& key) const;
    bool getBool(const std::string& key) const;
    const std::string& getString(const std::string& key) const;
    const JsonValue& getObject(const std::string& key) const;
    const JsonValue& getArray(const std::string& key) const;

    size_t size() const;
    const JsonValue& at(size_t index) const;
    friend class JsonParser;
};

std::string jsonEscape(const std::string& text);

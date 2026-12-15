#include <cstdlib>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include "FileValidator.h"
#include "SaveFormat.h"
#include "Checksum.h"
#include "JsonValue.h"

bool FileValidator::readParts(std::istream& in, SaveFileParts& parts)
{
    in.clear();
    in.seekg(0, std::ios::beg);
    if (!std::getline(in, parts.signature) || !std::getline(in, parts.versionText) || !std::getline(in, parts.checksumText))
    {
        return false;
    }
    parts.body.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
    return true;
}

bool FileValidator::validateSignature(std::istream& in)
{
    SaveFileParts parts;
    if (!readParts(in, parts))
    {
        return false;
    }
    return parts.signature == SAVE_SIGNATURE;
}

bool FileValidator::validateVersion(std::istream& in)
{
    SaveFileParts parts;
    if (!readParts(in, parts))
    {
        return false;
    }
    return parts.versionText == std::to_string(SAVE_VERSION);
}

bool FileValidator::validateChecksum(std::istream& in)
{
    SaveFileParts parts;
    if (!readParts(in, parts))
    {
        return false;
    }
    return parts.checksumText == checksumToHex(calculateCrc32(parts.body));
}

bool FileValidator::validateStructure(std::istream& in)
{
    SaveFileParts parts;
    if (!readParts(in, parts))
    {
        return false;
    }
    try
    {
        JsonValue root = JsonValue::parse(parts.body);
        root.getArray("modules");
        root.getObject("resources");
        root.getObject("state");
        root.getArray("events");
        root.getObject("environment");
    }
    catch (const std::runtime_error&)
    {
        return false;
    }
    return true;
}

bool FileValidator::validate(const std::string& filename, std::string& error)
{
    std::ifstream in(filename.c_str(), std::ios::binary);      // закроется сам при выходе из функции
    if (!in.is_open())
    {
        error = "не удалось открыть файл \"" + filename + "\"";
        return false;
    }
    if (!validateSignature(in))
    {
        error = std::string("неверная сигнатура файла (ожидалась ") + SAVE_SIGNATURE + ")";
        return false;
    }
    if (!validateVersion(in))
    {
        error = "неподдерживаемая версия формата (ожидалась " + std::to_string(SAVE_VERSION) + ")";
        return false;
    }
    if (!validateChecksum(in))
    {
        error = "контрольная сумма не совпадает, файл повреждён";
        return false;
    }
    if (!validateStructure(in))
    {
        error = "нарушена структура файла: нет обязательных разделов или они неверного типа";
        return false;
    }
    return true;
}

bool FileValidator::validate(const std::string& filename)
{
    std::string error;
    return validate(filename, error);
}

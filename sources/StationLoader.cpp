#include <cstdlib>
#include <fstream>
#include <stdexcept>
#include "StationLoader.h"
#include "FileValidator.h"
#include "StationSerializer.h"
#include "LoggingProxy.h"

StationMemento StationLoader::load(const std::string& filename)
{
    std::string error;
    if (!FileValidator::validate(filename, error))
    {
        LoggingProxy::log(LogSource::LOAD, "загрузка \"" + filename + "\" отменена: " + error, LogLevel::WARNING);
        throw std::runtime_error("ошибка валидации файла: " + error);
    }

    std::ifstream in(filename.c_str(), std::ios::binary);       // RAII
    SaveFileParts parts;
    if (!in.is_open() || !FileValidator::readParts(in, parts))
    {
        LoggingProxy::log(LogSource::LOAD, "не удалось прочитать файл \"" + filename + "\"", LogLevel::WARNING);
        throw std::runtime_error("не удалось прочитать файл \"" + filename + "\"");
    }

    int version = std::atoi(parts.versionText.c_str());
    unsigned int checksum = (unsigned int)std::strtoul(parts.checksumText.c_str(), nullptr, 16);

    try
    {
        StationMemento memento = StationSerializer::mementoFromJson(parts.body, version, checksum);
        LoggingProxy::log(LogSource::LOAD, "файл \"" + filename + "\" прочитан, модулей в снимке: "
                          + std::to_string(memento.getModulesData().size()));
        return memento;
    }
    catch (const std::runtime_error& e)
    {
        LoggingProxy::log(LogSource::LOAD, "ошибка разбора файла \"" + filename + "\": " + e.what(), LogLevel::WARNING);
        throw std::runtime_error(std::string("ошибка разбора файла: ") + e.what());
    }
}

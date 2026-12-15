#include <fstream>
#include <stdexcept>
#include "StationSaver.h"
#include "StationSerializer.h"
#include "SaveFormat.h"
#include "Checksum.h"
#include "LoggingProxy.h"

void StationSaver::save(const StationMediator& station, const std::string& filename)
{
    StationMemento memento = station.createMemento();
    std::string body = StationSerializer::mementoToJson(memento);
    unsigned int checksum = calculateCrc32(body);

    {
        std::ofstream out(filename.c_str(), std::ios::binary | std::ios::trunc);
        if (!out.is_open())
        {
            LoggingProxy::log(LogSource::SAVE, "не удалось открыть файл \"" + filename + "\" для записи", LogLevel::WARNING);
            throw std::runtime_error("не удалось открыть файл \"" + filename + "\" для записи");
        }
        out << SAVE_SIGNATURE << "\n" << SAVE_VERSION << "\n" << checksumToHex(checksum) << "\n" << body;
        out.flush();
        if (!out)
        {
            LoggingProxy::log(LogSource::SAVE, "ошибка записи в файл \"" + filename + "\"", LogLevel::WARNING);
            throw std::runtime_error("ошибка записи в файл \"" + filename + "\"");
        }
    }

    LoggingProxy::log(LogSource::SAVE, "состояние станции сохранено в \"" + filename + "\": модулей "
                      + std::to_string(memento.getModulesData().size()) + ", CRC32 " + checksumToHex(checksum));
}

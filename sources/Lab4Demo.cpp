#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>
#include "Lab4Demo.h"
#include "StationFacade.h"
#include "LoggingProxy.h"
#include "StreamOperators.h"

static void enter(StationFacade& facade, const std::string& line)
{
    std::cout << "> " << line << std::endl;
    facade.processInput(line);
}

static void resetLogging()
{
    LoggingProxy::getShared()->setLoggerFromString("console");
    LoggingProxy::getShared()->setFormatterFromString("text");
    LoggingProxy::setEnabled(true);
}

static void printFile(const std::string& fileName)
{
    std::cout << "-- содержимое файла " << fileName << ":" << std::endl;
    std::ifstream in(fileName.c_str());
    if (!in.is_open())
    {
        std::cout << "(файл не открылся)" << std::endl;
        return;
    }
    std::string line;
    while (std::getline(in, line))
    {
        std::cout << "   " << line << std::endl;
    }
}

void runLab4Demo()
{
    std::cout << std::endl << "################ ЛАБОРАТОРНАЯ РАБОТА 4 ################" << std::endl;
    resetLogging();

    // ===== Сценарий 1 =====
    std::cout << std::endl << "===== Сценарий 1. Журнал в консоль, текстовый формат =====" << std::endl;
    {
        StationFacade facade("Альфа", 10, 500, 80, 70);
        enter(facade, "set_logger console");
        enter(facade, "set_format text");
        enter(facade, "build solar");
        enter(facade, "activate 0");
    }

    // ===== Сценарий 2 =====
    std::cout << std::endl << "===== Сценарий 2. Журнал в файл, формат JSON =====" << std::endl;
    {
        StationFacade facade("Альфа", 10, 500, 80, 70);
        std::cout << "-- подготовка станции (журнал выключен) --" << std::endl;
        enter(facade, "set_logger null");
        enter(facade, "build solar \"Солнечная панель\"");
        enter(facade, "build reactor \"Реактор\"");
        enter(facade, "build biology \"Биолаборатория\"");
        enter(facade, "set_logger file logs.json");
        enter(facade, "set_format json");
        enter(facade, "research 2");
        std::cout << "-- в консоль ничего не выводится, всё ушло в файл. Возвращаем консоль --" << std::endl;
        enter(facade, "set_logger console");
        printFile("logs.json");
    }
    resetLogging();

    // ===== Сценарий 3 =====
    std::cout << std::endl << "===== Сценарий 3. Авария и отключение журнала =====" << std::endl;
    {
        StationFacade facade("Альфа", 10, 500, 80, 70);
        std::cout << "-- подготовка станции (журнал выключен) --" << std::endl;
        enter(facade, "set_logger null");
        enter(facade, "build solar \"Солнечная панель\"");
        enter(facade, "build reactor \"Реактор\"");
        enter(facade, "set_logger console");
        enter(facade, "damage 1 120");
        enter(facade, "set_logger null");
        enter(facade, "repair 1");
        std::cout << "-- журнал выключен: записей нет, но ремонт выполнился --" << std::endl;
        enter(facade, "set_logger console");
        enter(facade, "status");
    }

    // ===== Сценарий 4 =====
    std::cout << std::endl << "===== Сценарий 4. Переключение формата на лету =====" << std::endl;
    {
        StationFacade facade("Альфа", 10, 500, 80, 70);
        std::cout << "-- подготовка станции (журнал выключен) --" << std::endl;
        enter(facade, "set_logger null");
        enter(facade, "build solar \"Солнечная панель\"");
        enter(facade, "build reactor \"Реактор\"");
        enter(facade, "activate 0");
        enter(facade, "damage 1 120");
        enter(facade, "set_logger console");
        enter(facade, "set_format csv");
        enter(facade, "list_modules");
        enter(facade, "set_format text");
        enter(facade, "list_modules");
    }

    // ===== Сценарий 5 =====
    std::cout << std::endl << "===== Сценарий 5. Ошибки настройки, аварии станции и вывод объектов =====" << std::endl;
    {
        StationFacade facade("Гамма", 10, 3, 16, 70);
        enter(facade, "set_logger tape");
        enter(facade, "set_logger file");
        enter(facade, "set_logger file /нет/такой/папки/log.txt");
        enter(facade, "set_format xml");
        std::cout << "-- ошибки не ломают журнал: он по-прежнему пишет в консоль --" << std::endl;
        enter(facade, "build crew \"Каюта\"");
        enter(facade, "activate 0");
        std::cout << "-- конец хода: энергии мало, кислород упал ниже 15% --" << std::endl;
        facade.getMediator()->getCenter().tick();

        std::cout << "-- вывод объектов через operator<< --" << std::endl;
        std::cout << *facade.getMediator()->getCenter().getModule(0) << std::endl;
        std::cout << facade.getMediator()->getCenter() << std::endl;
        Station station("Станция-копия", 5);
        station.addModule(facade.getMediator()->getCenter().getModule(0)->clone());
        std::cout << station << std::endl;
    }

    resetLogging();
    std::remove("logs.json");
}

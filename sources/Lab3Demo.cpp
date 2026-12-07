#include <iostream>
#include <string>
#include "Lab3Demo.h"
#include "StationFacade.h"
#include "LoggingProxy.h"

static void enter(StationFacade& facade, const std::string& line)
{
    std::cout << "> " << line << std::endl;
    facade.processInput(line);
}

void runLab3Demo()
{
    std::cout << std::endl << "################ ЛАБОРАТОРНАЯ РАБОТА 3 ################" << std::endl;

    // ===== Сценарий 1 =====
    std::cout << std::endl << "===== Сценарий 1. Создание и активация модулей =====" << std::endl;
    {
        StationFacade facade("Альфа", 10, 500, 80, 70);
        enter(facade, "build solar \"Солнечная панель\"");
        enter(facade, "build crew \"Жилой отсек А\"");
        enter(facade, "activate 0");
        enter(facade, "activate 1");
        enter(facade, "status");
    }

    // ===== Сценарий 2 =====
    std::cout << std::endl << "===== Сценарий 2. Ремонт и распределение энергии =====" << std::endl;
    {
        StationFacade facade("Альфа", 10, 500, 80, 70);
        enter(facade, "build solar \"Солнечная панель\"");
        enter(facade, "build crew \"Жилой отсек А\"");
        enter(facade, "damage 0");
        enter(facade, "repair 0");
        enter(facade, "energy 1 80");
        enter(facade, "status 1");
    }

    // ===== Сценарий 3 =====
    std::cout << std::endl << "===== Сценарий 3. Исследование и перемещение модулей =====" << std::endl;
    {
        StationFacade facade("Альфа", 10, 500, 80, 70);
        enter(facade, "build solar \"Солнечная панель\"");
        enter(facade, "build crew \"Жилой отсек А\"");
        enter(facade, "build biology \"Биолаборатория\"");
        enter(facade, "move 2 0");
        enter(facade, "research 0");
        enter(facade, "status");
    }

    // ===== Сценарий 4 =====
    std::cout << std::endl << "===== Сценарий 4. Взаимодействие через посредника =====" << std::endl;
    {
        StationFacade facade("Бета", 10, 200, 80, 70);
        enter(facade, "build reactor \"Реактор\"");
        enter(facade, "build biology \"Лаборатория\"");
        enter(facade, "activate 0");
        enter(facade, "activate 1");
        std::cout << "-- лаборатории выделили только 10% энергии, ей не хватает: она просит реактор --" << std::endl;
        enter(facade, "energy 1 10");
        enter(facade, "research 1");
        std::cout << "-- повреждение лаборатории: посредник получает уведомление и сам перераспределяет энергию --" << std::endl;
        enter(facade, "damage 1 80");
        enter(facade, "status");
    }

    // ===== Сценарий 5 =====
    std::cout << std::endl << "===== Сценарий 5. Ошибки ввода и отмена команд =====" << std::endl;
    {
        StationFacade facade("Гамма", 10, 300, 80, 70);
        enter(facade, "fly 5");
        enter(facade, "activate abc");
        enter(facade, "activate 7");
        enter(facade, "build tractor \"Трактор\"");
        enter(facade, "build crew \"Каюта\"");
        enter(facade, "activate 0");
        enter(facade, "undo");
        enter(facade, "status 0");
        enter(facade, "undo");
        enter(facade, "status");
        enter(facade, "undo");
    }
}

void runLab3Interactive()
{

    LoggingProxy::getShared()->setLoggerFromString("null");
    StationFacade facade;

    std::cout << std::endl << "Добро пожаловать в систему управления станцией!" << std::endl;
    std::cout << "Введите команду (help - справка):" << std::endl;
    std::cout << "Журнал сейчас выключен. Включить: set_logger console, формат: set_format text|json|csv" << std::endl;

    std::string line;
    while (facade.isRunning())
    {
        std::cout << "> ";
        if (!std::getline(std::cin, line))
        {
            break;      // ввод закончился
        }
        facade.processInput(line);
    }

    LoggingProxy::getShared()->setLoggerFromString("console");
    LoggingProxy::getShared()->setFormatterFromString("text");

}

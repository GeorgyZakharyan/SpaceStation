#include <cstdio>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include "Lab5Demo.h"
#include "StationFacade.h"
#include "LoggingProxy.h"

static void enter(StationFacade& facade, const std::string& line)
{
    std::cout << "> " << line << std::endl;
    facade.processInput(line);
}

static void logToConsole(bool on)
{
    LoggingProxy::getShared()->setLoggerFromString(on ? "console" : "null");
}

static void printFileStart(const std::string& fileName, int lines)
{
    std::cout << "-- начало файла " << fileName << ":" << std::endl;
    std::ifstream in(fileName.c_str(), std::ios::binary);
    std::string line;
    for (int i = 0; i < lines && std::getline(in, line); i++)
    {
        std::cout << "   " << line << std::endl;
    }
}

// Портим один символ в теле файла (как будто файл правили руками)
static void damageFile(const std::string& fileName)
{
    std::ifstream in(fileName.c_str(), std::ios::binary);
    std::string content((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    in.close();

    size_t pos = content.find("\"health\": ");
    if (pos != std::string::npos)
    {
        pos += 10;
        content[pos] = (content[pos] == '9') ? '8' : '9';
    }
    std::ofstream out(fileName.c_str(), std::ios::binary | std::ios::trunc);
    out << content;
}

void runLab5Demo()
{
    std::cout << std::endl << "################ ЛАБОРАТОРНАЯ РАБОТА 5 ################" << std::endl;
    LoggingProxy::getShared()->setFormatterFromString("text");
    logToConsole(false);

    // ===== Сценарий 1 =====
    std::cout << std::endl << "===== Сценарий 1. Сохранение текущего состояния =====" << std::endl;
    {
        StationFacade facade("Альфа", 10, 500, 80, 70);
        enter(facade, "build reactor \"Реактор\"");
        enter(facade, "build biology \"Лаборатория\"");
        enter(facade, "activate 0");
        enter(facade, "activate 1");
        enter(facade, "research 1");
        enter(facade, "energy 1 40");
        enter(facade, "damage 1 20");
        enter(facade, "status");
        logToConsole(true);
        enter(facade, "save station1.sav");
        logToConsole(false);
        printFileStart("station1.sav", 8);
    }

    // ===== Сценарий 2 =====
    std::cout << std::endl << "===== Сценарий 2. Загрузка сохранённого состояния =====" << std::endl;
    {
        StationFacade facade("Другая", 3, 10, 10, 10);
        std::cout << "-- сейчас станция другая и пустая --" << std::endl;
        enter(facade, "status");
        enter(facade, "load station1.sav");
        enter(facade, "status");
        enter(facade, "status 1");
    }

    // ===== Сценарий 3 =====
    std::cout << std::endl << "===== Сценарий 3. Загрузка повреждённого файла =====" << std::endl;
    {
        StationFacade facade("Рабочая", 5, 300, 60, 50);
        enter(facade, "build crew \"Каюта\"");
        damageFile("station1.sav");
        std::cout << "-- в station1.sav изменён один символ --" << std::endl;
        logToConsole(true);
        enter(facade, "load station1.sav");
        logToConsole(false);
        std::cout << "-- станция осталась прежней: --" << std::endl;
        enter(facade, "status");
        enter(facade, "load net_takogo_faila.sav");
    }

    // ===== Сценарий 4 =====
    std::cout << std::endl << "===== Сценарий 4. Сохранение во время работы и продолжение без перезапуска =====" << std::endl;
    {
        StationFacade facade("Альфа", 10, 500, 80, 70);
        enter(facade, "build solar \"Солнечная панель\"");
        enter(facade, "build crew \"Каюта\"");
        enter(facade, "activate 0");
        enter(facade, "save mid.sav");
        enter(facade, "trigger event solar_storm 1");
        enter(facade, "status");
        enter(facade, "load mid.sav");
        std::cout << "-- состояние вернулось к моменту сохранения, станция работает дальше --" << std::endl;
        enter(facade, "status");
        enter(facade, "build galley \"Камбуз\"");
        enter(facade, "undo");
    }

    std::remove("station1.sav");
    std::remove("mid.sav");
}

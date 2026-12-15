#include <iostream>
#include <string>
#include "Lab1Demo.h"
#include "Lab2Demo.h"
#include "Lab3Demo.h"   
#include "Lab4Demo.h"  
#include "Lab5Demo.h"

#ifdef _WIN32
#include <windows.h>
#endif

int main()
{
#ifdef _WIN32
    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);    
#endif

    std::string choice;
    do
    {
        std::cout << std::endl;
        std::cout << "=== Станция: главное меню ===" << std::endl;
        std::cout << "1 - интерактивный режим (ввод команд)" << std::endl;
        std::cout << "2 - демонстрационные сценарии ЛР4 (журнал)" << std::endl;                                     
        std::cout << "3 - демонстрационные сценарии ЛР5 (сохранение и загрузка)" << std::endl;
        std::cout << "0 - выход" << std::endl;
        std::cout << "Выбор: ";
        if (!std::getline(std::cin, choice))
        {
            break;
        }

        if (choice == "1")
        {
            runLab3Interactive();
        }
        else if (choice == "2")
        {
            runLab4Demo();
        }
        else if (choice == "3")
        {
            runLab5Demo();
        }
        else if (choice != "0")
        {
            std::cout << "Нет такого пункта меню" << std::endl;
        }
    } while (choice != "0");
    std::cout << std::endl << "Конец программы" << std::endl;
    return 0;
}

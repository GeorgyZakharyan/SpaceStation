#include <cstdio>
#include <fstream>
#include <iostream>
#include <memory>
#include <sstream>
#include <string>
#include <type_traits>
#include <vector>
#include "Lab4Demo.h"
#include "StationFacade.h"
#include "LoggingProxy.h"
#include "Loggers.h"
#include "Formatters.h"
#include "StreamOperators.h"

// ===== ЛР4: новый файл =====

static int passed4 = 0;
static int failed4 = 0;

static void check4(bool condition, const std::string& text)
{
    if (condition)
    {
        passed4++;
        std::cout << "  [OK]   " << text << std::endl;
    }
    else
    {
        failed4++;
        std::cout << "  [FAIL] " << text << std::endl;
    }
}

static bool has(const std::string& text, const std::string& part)
{
    return text.find(part) != std::string::npos;
}

// Логгер для тестов: складывает строки в вектор, чтобы их можно было проверить
class MemoryLogger : public ILogger
{
public:
    std::vector<std::string> lines;
    std::unique_ptr<ILogFormatter> formatter;

    MemoryLogger() : formatter(new TextFormatter()) {}

    void log(const LogEvent& event) override
    {
        lines.push_back(formatter->format(event));
    }
    void setFormatter(std::unique_ptr<ILogFormatter> newFormatter) override
    {
        if (newFormatter != nullptr)
        {
            formatter = std::move(newFormatter);
        }
    }
    void writeLine(const std::string& line) override
    {
        lines.push_back(line);
    }
    std::string getName() const override
    {
        return "memory";
    }
};

// Сколько строк содержат фрагмент
static int countLines(const MemoryLogger& memory, const std::string& part)
{
    int count = 0;
    for (size_t i = 0; i < memory.lines.size(); i++)
    {
        if (has(memory.lines[i], part))
        {
            count++;
        }
    }
    return count;
}

// Ставит MemoryLogger в общий прокси и в конце возвращает консоль и текстовый формат
class LogCapture
{
public:
    MemoryLogger* memory;

    LogCapture() : memory(nullptr)
    {
        restart();
    }
    ~LogCapture()
    {
        LoggingProxy::getShared()->setLoggerFromString("console");
        LoggingProxy::getShared()->setFormatterFromString("text");
    }
    // Нужно вызывать после команды set_logger: она заменяет логгер, и старый указатель уже не годится
    void restart()
    {
        std::unique_ptr<MemoryLogger> newMemory(new MemoryLogger());
        memory = newMemory.get();
        LoggingProxy::getShared()->setLogger(std::move(newMemory));
        LoggingProxy::getShared()->setFormatterFromString("text");
        LoggingProxy::setEnabled(true);
    }
    void clear()
    {
        memory->lines.clear();
    }
};

static std::unique_ptr<StationFacade> makeFacade4(int energy = 500, int oxygen = 80)
{
    std::unique_ptr<StationFacade> facade(new StationFacade("Тест", 10, energy, oxygen, 70));
    facade->setOutputEnabled(false);
    return facade;
}

// Читает все строки файла
static std::vector<std::string> readLines(const std::string& fileName)
{
    std::vector<std::string> lines;
    std::ifstream in(fileName.c_str());
    std::string line;
    while (std::getline(in, line))
    {
        lines.push_back(line);
    }
    return lines;
}

void runLab4Tests()
{
    std::cout << std::endl << "################ ТЕСТЫ ЛР 4 ################" << std::endl;
    passed4 = 0;
    failed4 = 0;
    const std::string fileA = "lab4_test_a.log";
    const std::string fileB = "lab4_test_b.json";
    std::remove(fileA.c_str());
    std::remove(fileB.c_str());

    // ---------- Событие журнала ----------
    std::cout << "-- LogEvent и уровни" << std::endl;
    {
        check4(levelToString(LogLevel::INFO) == "INFO" && levelToString(LogLevel::WARNING) == "WARNING"
               && levelToString(LogLevel::ERROR_LEVEL) == "ERROR" && levelToString(LogLevel::ALERT) == "ALERT", "названия четырёх уровней");

        LogEvent now(LogLevel::WARNING, "USER", "привет");
        check4(now.level == LogLevel::WARNING && now.source == "USER" && now.message == "привет", "поля события");
        const std::string& t = now.timestamp;
        check4(t.size() == 19 && t[4] == '-' && t[7] == '-' && t[10] == 'T' && t[13] == ':' && t[16] == ':', "время в формате ISO: ГГГГ-ММ-ДДTЧЧ:ММ:СС");
        check4(LogEvent::getCurrentTimestamp().size() == 19, "getCurrentTimestamp() возвращает строку нужной длины");

        LogEvent fixed("2025-04-07T14:23:01", LogLevel::INFO, "USER", "x");
        check4(fixed.timestamp == "2025-04-07T14:23:01", "время можно задать вручную");
    }

    // ---------- Форматтеры (паттерн Адаптер) ----------
    std::cout << "-- Форматтеры" << std::endl;
    {
        LogEvent e("2025-04-07T14:23:01", LogLevel::INFO, "USER", "build crew_cabin");
        TextFormatter text;
        JsonFormatter json;
        CsvFormatter csv;
        check4(text.format(e) == "[2025-04-07 14:23:01] [INFO] [USER] build crew_cabin", "текст: как в задании");
        check4(json.format(e) == "{\"timestamp\":\"2025-04-07T14:23:01\",\"level\":\"INFO\",\"source\":\"USER\",\"message\":\"build crew_cabin\"}",
               "json: как в задании");
        check4(csv.format(e) == "2025-04-07 14:23:01;INFO;USER;build crew_cabin", "csv: как в задании");
        check4(text.getName() == "text" && json.getName() == "json" && csv.getName() == "csv", "имена форматтеров");

        LogEvent warn("2025-04-07T14:23:01", LogLevel::WARNING, "STATION", "m");
        LogEvent err("2025-04-07T14:23:01", LogLevel::ERROR_LEVEL, "STATION", "m");
        LogEvent alert("2025-04-07T14:23:01", LogLevel::ALERT, "MODULE:ReactorModule", "m");
        check4(has(text.format(warn), "[WARNING]") && has(text.format(err), "[ERROR]") && has(text.format(alert), "[ALERT] [MODULE:ReactorModule]"),
               "уровни WARNING, ERROR, ALERT и источник с типом модуля в тексте");
        check4(has(csv.format(alert), ";ALERT;MODULE:ReactorModule;"), "csv: уровень и источник");

        // JSON: специальные символы экранируются
        std::string hard = "say \"hi\"\nback\\slash\ttab\x01";
        LogEvent h("2025-04-07T14:23:01", LogLevel::INFO, "SRC\"1", hard);
        std::string jsonLine = json.format(h);
        check4(has(jsonLine, "\"message\":\"say \\\"hi\\\"\\nback\\\\slash\\ttab\\u0001\""), "json: кавычки, \\n, \\\\, \\t и управляющий символ экранированы");
        check4(has(jsonLine, "\"source\":\"SRC\\\"1\""), "json: источник тоже экранируется");
        check4(jsonLine.find('\n') == std::string::npos, "json: одна запись остаётся одной строкой");

        LogEvent ru("2025-04-07T14:23:01", LogLevel::INFO, "USER", "Жилой отсек А");
        check4(has(json.format(ru), "\"message\":\"Жилой отсек А\""), "json: русские буквы не портятся");

        // CSV: разделитель и переводы строк заменяются пробелами
        LogEvent c("2025-04-07T14:23:01", LogLevel::INFO, "A;B", "a;b\nc\r\nd");
        check4(csv.format(c) == "2025-04-07 14:23:01;INFO;A B;a b c  d", "csv: ; и переводы строк в полях заменены пробелами");

        // Фабричный метод
        check4(createFormatter("text") != nullptr && createFormatter("text")->getName() == "text", "createFormatter(text)");
        check4(createFormatter("json") != nullptr && createFormatter("json")->getName() == "json", "createFormatter(json)");
        check4(createFormatter("csv") != nullptr && createFormatter("csv")->getName() == "csv", "createFormatter(csv)");
        check4(createFormatter("JSON") != nullptr && createFormatter("Csv") != nullptr, "регистр названия не важен");
        check4(createFormatter("xml") == nullptr && createFormatter("") == nullptr, "неизвестный формат: nullptr");
    }

    // ---------- Логгеры ----------
    std::cout << "-- Логгеры" << std::endl;
    {
        LogEvent e("2025-04-07T14:23:01", LogLevel::INFO, "USER", "hello");

        NullLogger nothing;
        std::ostringstream captured;
        std::streambuf* oldBuffer = std::cout.rdbuf(captured.rdbuf());
        nothing.log(e);
        nothing.writeLine("строка");
        ConsoleLogger console;
        console.log(e);
        std::cout.rdbuf(oldBuffer);
        check4(captured.str() == "[2025-04-07 14:23:01] [INFO] [USER] hello\n", "NullLogger молчит, ConsoleLogger печатает в cout");
        check4(nothing.getName() == "null" && console.getName() == "console", "имена логгеров");

        std::ostringstream captured2;
        oldBuffer = std::cout.rdbuf(captured2.rdbuf());
        console.setFormatter(createFormatter("csv"));
        console.log(e);
        console.setFormatter(nullptr);          // пустой форматтер игнорируется, формат остаётся прежним
        console.log(e);
        std::cout.rdbuf(oldBuffer);
        check4(captured2.str() == "2025-04-07 14:23:01;INFO;USER;hello\n2025-04-07 14:23:01;INFO;USER;hello\n",
               "ConsoleLogger: смена формата и игнорирование nullptr");

        // Файл и RAII
        int openBefore = FileLogger::getOpenCount();
        {
            FileLogger file(fileA);
            check4(file.isOpen() && file.getFileName() == fileA && file.getName() == "file", "FileLogger открыл файл в конструкторе");
            check4(FileLogger::getOpenCount() == openBefore + 1, "счётчик открытых файлов вырос");
            file.log(e);
            file.setFormatter(createFormatter("json"));
            file.log(e);
            file.writeLine("готовая строка");
        }
        check4(FileLogger::getOpenCount() == openBefore, "RAII: при выходе из области видимости файл закрыт");
        std::vector<std::string> lines = readLines(fileA);
        check4(lines.size() == 3 && lines[0] == "[2025-04-07 14:23:01] [INFO] [USER] hello" && lines[2] == "готовая строка", "в файле три записи");
        check4(lines.size() == 3 && lines[1][0] == '{' && has(lines[1], "\"message\":\"hello\""), "формат файлового логгера сменился на json");

        {
            FileLogger again(fileA);     // файл создаётся заново
            check4(readLines(fileA).empty(), "повторное открытие стирает старое содержимое");
        }

        FileLogger broken("/нет/такой/папки/log.txt");
        check4(!broken.isOpen() && FileLogger::getOpenCount() == openBefore, "несуществующая папка: файл не открылся, счётчик не вырос");
        broken.log(e);
        broken.writeLine("x");
        check4(broken.getErrorCount() == 2, "запись в неоткрытый файл считается ошибкой, программа не падает");

#ifdef __linux__
        {
            FileLogger full("/dev/full");       // специальный файл: всегда "диск полон"
            full.writeLine("x");
            check4(full.isOpen() && full.getErrorCount() == 1, "ошибка записи (диск полон) обнаружена");
        }
#endif

        check4(!std::is_copy_constructible<FileLogger>::value && !std::is_copy_assignable<FileLogger>::value,
               "FileLogger нельзя копировать (владеет файлом)");
        check4(!std::is_copy_constructible<LoggingProxy>::value && !std::is_copy_assignable<LoggingProxy>::value,
               "LoggingProxy нельзя копировать (владеет логгером)");
    }

    // ---------- Прокси ----------
    std::cout << "-- LoggingProxy" << std::endl;
    {
        LoggingProxy proxy;          // свой прокси, не общий
        check4(proxy.getLoggerName() == "console" && proxy.getFormatterName() == "text" && proxy.getName() == "proxy", "по умолчанию: консоль и текст");

        std::unique_ptr<MemoryLogger> memoryOwner(new MemoryLogger());
        MemoryLogger* memory = memoryOwner.get();
        proxy.setLogger(std::move(memoryOwner));
        check4(proxy.getLoggerName() == "memory", "setLogger: логгер заменён");

        ILogger& asLogger = proxy;                 // прокси - это тоже ILogger
        asLogger.log(LogEvent("2025-04-07T14:23:01", LogLevel::INFO, "USER", "a"));
        check4(memory->lines.size() == 1 && memory->lines[0] == "[2025-04-07 14:23:01] [INFO] [USER] a", "событие дошло до логгера ровно один раз, в текстовом формате");

        check4(proxy.setFormatterFromString("json"), "set_format json принят");
        proxy.log(LogEvent("2025-04-07T14:23:01", LogLevel::INFO, "USER", "b"));
        check4(memory->lines.size() == 2 && memory->lines[1][0] == '{' && memory->lines[0][0] == '[', "формат сменился на лету: старая запись не изменилась, новая в json");
        check4(proxy.getFormatterName() == "json", "прокси знает текущий формат");

        check4(proxy.setFormatterFromString("csv"), "set_format csv принят");
        proxy.log(LogEvent("2025-04-07T14:23:01", LogLevel::INFO, "USER", "c"));
        check4(memory->lines.size() == 3 && memory->lines[2] == "2025-04-07 14:23:01;INFO;USER;c", "csv");

        check4(!proxy.setFormatterFromString("xml") && has(proxy.getLastError(), "xml") && proxy.getFormatterName() == "csv", "неизвестный формат: отказ, прежний остался");
        check4(!proxy.setLoggerFromString("tape") && has(proxy.getLastError(), "tape") && proxy.getLoggerName() == "memory", "неизвестный логгер: отказ, прежний остался");
        check4(!proxy.setLoggerFromString("file") && has(proxy.getLastError(), "имя файла") && proxy.getLoggerName() == "memory", "file без имени: отказ");
        check4(!proxy.setLoggerFromString("file", "/нет/такой/папки/x.log") && proxy.getLoggerName() == "memory", "файл не открылся: прежний логгер остался");
        check4(proxy.getLogger() == memory, "после неудачных попыток работает тот же самый логгер");

        // Файл, замена файла и закрытие
        int openBefore = FileLogger::getOpenCount();
        check4(proxy.setLoggerFromString("file", fileA) && proxy.getLoggerName() == "file", "file <имя> принят");
        check4(FileLogger::getOpenCount() == openBefore + 1, "файл открыт");
        proxy.log(LogEvent("2025-04-07T14:23:01", LogLevel::ALERT, "STATION", "авария"));
        check4(proxy.setLoggerFromString("file", fileB), "замена одного файла другим");
        check4(FileLogger::getOpenCount() == openBefore + 1, "старый файловый логгер уничтожен, его файл закрыт (открыт только новый)");
        check4(readLines(fileA).size() == 1 && has(readLines(fileA)[0], ";ALERT;STATION;авария"), "в первом файле осталась запись (в csv, как был настроен прокси)");
        check4(proxy.setLoggerFromString("NULL") && proxy.getLoggerName() == "null", "null (регистр не важен)");
        check4(FileLogger::getOpenCount() == openBefore, "после замены на null все файлы закрыты");
        check4(proxy.setLoggerFromString("console") && proxy.getLoggerName() == "console", "console");

        // Вложенные прокси: запись не дублируется и не форматируется дважды
        LoggingProxy outer;
        std::unique_ptr<LoggingProxy> inner(new LoggingProxy());
        std::unique_ptr<MemoryLogger> innerMemoryOwner(new MemoryLogger());
        MemoryLogger* innerMemory = innerMemoryOwner.get();
        inner->setLogger(std::move(innerMemoryOwner));
        inner->setFormatterFromString("csv");           // внутренний прокси настроен на csv, но внешний должен победить
        outer.setLogger(std::move(inner));
        outer.setFormatterFromString("json");
        outer.log(LogEvent("2025-04-07T14:23:01", LogLevel::INFO, "USER", "x"));
        check4(innerMemory->lines.size() == 1, "вложенные прокси: одна запись на одно событие");
        check4(innerMemory->lines.size() == 1 && innerMemory->lines[0][0] == '{', "вложенные прокси: формат внешнего прокси, форматирование не повторяется");
    }

    // ---------- Счётчики прокси ----------
    std::cout << "-- Счётчики записей" << std::endl;
    {
        LoggingProxy proxy;
        proxy.setLoggerFromString("null");
        proxy.log(LogEvent(LogLevel::INFO, "USER", "a"));
        proxy.log(LogEvent(LogLevel::INFO, "MODULE:SolarModule", "b"));
        proxy.log(LogEvent(LogLevel::INFO, "MODULE", "c"));
        proxy.log(LogEvent(LogLevel::INFO, "STATION", "d"));
        proxy.log(LogEvent(LogLevel::INFO, "MEDIATOR", "e"));
        proxy.log(LogEvent(LogLevel::INFO, "CENTER", "f"));
        proxy.log(LogEvent(LogLevel::INFO, "ENV", "g"));
        proxy.log(LogEvent(LogLevel::INFO, "OBJECT", "h"));
        proxy.log(LogEvent(LogLevel::INFO, "FACADE", "i"));
        proxy.log(LogEvent(LogLevel::INFO, "что-то другое", "j"));
        check4(proxy.getTotalCount() == 10, "null-логгер ничего не пишет, но события считаются");
        check4(proxy.getSourceCount(LogSource::USER) == 1 && proxy.getSourceCount(LogSource::STATION) == 1 && proxy.getSourceCount(LogSource::MEDIATOR) == 1,
               "счётчики USER, STATION, MEDIATOR");
        check4(proxy.getSourceCount(LogSource::MODULE) == 2, "MODULE и MODULE:<тип> считаются как один источник");
        check4(proxy.getSourceCount(LogSource::CENTER) == 1 && proxy.getSourceCount(LogSource::ENV) == 1 && proxy.getSourceCount(LogSource::OBJECT) == 1
               && proxy.getSourceCount(LogSource::FACADE) == 1, "счётчики CENTER, ENV, OBJECT, FACADE");
        check4(proxy.getSourceCount(LogSource::OTHER) == 1, "неизвестный источник попадает в OTHER");

        std::unique_ptr<MemoryLogger> memoryOwner(new MemoryLogger());
        MemoryLogger* memory = memoryOwner.get();
        proxy.setLogger(std::move(memoryOwner));
        proxy.setOutputEnabled(false);
        proxy.log(LogEvent(LogLevel::INFO, "USER", "тихо"));
        check4(memory->lines.empty() && proxy.getTotalCount() == 11, "тихий режим (setEnabled) не пишет, но считает");
        proxy.setOutputEnabled(true);

        check4(LoggingProxy::getShared().get() == LoggingProxy::getShared().get(), "общий прокси один и тот же");
        int before = LoggingProxy::getCount();
        LoggingProxy::setEnabled(false);
        LoggingProxy::log(LogSource::ENV, "старый интерфейс");
        LoggingProxy::log(LogSource::MODULE, "с типом", LogLevel::ALERT, "SolarModule");
        LoggingProxy::setEnabled(true);
        check4(LoggingProxy::getCount() == before + 2, "старый статический интерфейс (ЛР2-3) работает через общий прокси");
        check4(LoggingProxy::getSourceName(LogSource::USER) == "USER" && LoggingProxy::getSourceName(LogSource::STATION) == "STATION"
               && LoggingProxy::getSourceName(LogSource::OTHER) == "OTHER", "имена новых источников");
    }

    // ---------- Интеграция: фасад ----------
    std::cout << "-- Журнал станции: фасад, команды, источники" << std::endl;
    {
        LogCapture capture;
        std::unique_ptr<StationFacade> f = makeFacade4();
        check4(f->getLogger().get() == LoggingProxy::getShared().get() && f->getMediator()->getLogger().get() == LoggingProxy::getShared().get(),
               "фасад и посредник пишут через один и тот же прокси");

        capture.clear();
        f->processInput("build solar");
        check4(countLines(*capture.memory, "[USER] build solar") == 1, "ввод пользователя записан один раз с источником USER");
        check4(countLines(*capture.memory, "[USER]") == 1, "на команду build ровно одна запись от USER");
        check4(countLines(*capture.memory, "[STATION] Добавлен модуль solar_1 (SolarModule), индекс 0") == 1, "новый модуль: запись от STATION с типом и индексом");
        check4(f->getMediator()->getCenter().getModule(0)->getName() == "solar_1", "build без имени: имя по умолчанию solar_1");

        capture.clear();
        f->processInput("activate 0");
        check4(countLines(*capture.memory, "[USER] activate 0") == 1, "activate: запись USER");
        check4(countLines(*capture.memory, "[MODULE:SolarModule] solar_1: активирован") == 1, "активация: источник MODULE:SolarModule");
        check4(countLines(*capture.memory, "[MEDIATOR]") == 1, "активация: одна запись от MEDIATOR");

        capture.clear();
        f->processInput("deactivate 0");
        check4(countLines(*capture.memory, "[MODULE:SolarModule] solar_1: отключён") == 1, "деактивация: источник MODULE:SolarModule");

        f->processInput("build crew Каюта");
        capture.clear();
        f->processInput("move 1 0");
        check4(countLines(*capture.memory, "[MODULE:CrewCabin] Каюта: перемещён, позиция 1 -> 0") == 1, "перемещение: источник MODULE:CrewCabin");
        check4(countLines(*capture.memory, "[CENTER]") == 0, "перемещение: центр не дублирует запись");

        // Обычный урон и критический
        capture.clear();
        f->processInput("damage 1 30");
        check4(countLines(*capture.memory, "[INFO] [MODULE:SolarModule] solar_1: урон") == 1, "небольшой урон: уровень INFO");
        capture.clear();
        f->processInput("damage 1 120");
        check4(countLines(*capture.memory, "[ALERT] [MODULE:SolarModule] solar_1: критические повреждения!") == 1, "критический урон: уровень ALERT");
        check4(countLines(*capture.memory, "[INFO] [MODULE:SolarModule]") == 0, "критический урон: нет второй записи с урон от того же модуля");
        capture.clear();
        f->processInput("damage 1 1000");
        check4(countLines(*capture.memory, "[ALERT] [MODULE:SolarModule] solar_1: модуль разрушен!") == 1, "разрушение: уровень ALERT");
        check4(countLines(*capture.memory, "[MEDIATOR] Уведомление о повреждении") == 1, "урон: посредник получил уведомление (одна запись)");

        // Ошибки пользователя
        capture.clear();
        f->processInput("activate 7");
        check4(countLines(*capture.memory, "[USER] activate 7") == 1 && countLines(*capture.memory, "[WARNING] [USER] команда не выполнена: activate 7") == 1,
               "неудачная команда: запись о вводе и предупреждение WARNING");
        capture.clear();
        f->processInput("fly");
        check4(countLines(*capture.memory, "[USER] fly") == 1 && countLines(*capture.memory, "[WARNING] [USER] ошибка: неизвестная команда") == 1,
               "неизвестная команда: запись о вводе и предупреждение WARNING");
        capture.clear();
        f->processInput("");
        f->processInput("   ");
        check4(capture.memory->lines.empty(), "пустой ввод не логируется");
        f->processInput("activate abc");
        check4(countLines(*capture.memory, "[WARNING] [USER] ошибка: Неверные аргументы") == 1, "неверные аргументы: предупреждение");
    }

    std::cout << "-- Журнал станции: посредник, окружение, исследование" << std::endl;
    {
        LogCapture capture;
        std::unique_ptr<StationFacade> h = makeFacade4(20);
        h->processInput("build reactor Р");
        h->processInput("build biology Б");
        h->processInput("activate 0");
        capture.clear();
        h->processInput("research 1");
        check4(countLines(*capture.memory, "[MEDIATOR] \"Б\" запросил энергию") == 1, "запрос энергии: запись MEDIATOR");
        check4(countLines(*capture.memory, "[MODULE:ReactorModule] Р берёт на себя") == 1, "запрос энергии: запись MODULE:ReactorModule от реактора");
        check4(countLines(*capture.memory, "[STATION] Исследование завершено") == 1, "исследование: запись STATION");
        check4(countLines(*capture.memory, "[MEDIATOR] Исследование") == 0, "исследование записано один раз, не от MEDIATOR");

        capture.clear();
        h->processInput("env deep");
        check4(countLines(*capture.memory, "[STATION] Установлено окружение: Глубокий космос") == 1, "смена окружения: запись STATION");
        check4(countLines(*capture.memory, "[CENTER] Установлено окружение") == 0, "смена окружения: центр не дублирует запись");
        check4(countLines(*capture.memory, "[ENV]") >= 1, "окружение и его прокси продолжают писать от ENV");

        capture.clear();
        h->processInput("list_modules");
        check4(countLines(*capture.memory, "[USER] list_modules") == 1, "list_modules: запись USER");
        check4(countLines(*capture.memory, "[STATION] CommandCenter[energy=") == 1 && countLines(*capture.memory, "[0] Р (ReactorModule") == 1
               && countLines(*capture.memory, "[1] Б (BiologyLab") == 1, "list_modules: запись STATION с оператором вывода центра и списком модулей");
        check4(has(h->getLastResult(), "Модули: [0] Р") && h->wasLastSuccessful(), "list_modules: пользователю выводится список");
        h->processInput("list_modules 1");
        check4(!h->wasLastSuccessful() && has(h->getLastResult(), "Использование: list_modules"), "list_modules с лишним аргументом");
    }

    std::cout << "-- Аварии станции" << std::endl;
    {
        LogCapture capture;
        // Кислород падает ниже 15%
        std::unique_ptr<StationFacade> o = makeFacade4(100, 17);
        o->processInput("build crew К");
        o->processInput("activate 0");
        capture.clear();
        o->getMediator()->getCenter().tick();
        check4(countLines(*capture.memory, "[ALERT] [STATION] АВАРИЯ: уровень кислорода ниже 15%") == 1, "кислород 17 -> ниже 15: авария ALERT");
        check4(countLines(*capture.memory, "энергопотребление") == 0, "энергии хватает: аварии по энергии нет");
        capture.clear();
        o->getMediator()->getCenter().tick();
        check4(countLines(*capture.memory, "уровень кислорода ниже 15%") == 0, "порог пересекается один раз: следующий ход без повторной аварии");

        // Кислород закончился
        std::unique_ptr<StationFacade> z = makeFacade4(100, 3);
        z->processInput("build crew К");
        z->processInput("activate 0");
        capture.clear();
        z->getMediator()->getCenter().tick();
        check4(countLines(*capture.memory, "[ALERT] [STATION] АВАРИЯ: кислород закончился!") == 1, "кислород закончился: авария ALERT");
        check4(countLines(*capture.memory, "ниже 15%") == 0, "одна авария на одно событие (нет второй про 15%)");

        // Энергопотребление выше запаса
        std::unique_ptr<StationFacade> e = makeFacade4(3, 80);
        e->processInput("build crew К");
        e->processInput("activate 0");
        capture.clear();
        e->getMediator()->getCenter().tick();
        check4(countLines(*capture.memory, "[ALERT] [STATION] АВАРИЯ: энергопотребление") == 1, "потребление больше запаса: авария ALERT");

        // Прямой вызов
        capture.clear();
        e->getMediator()->getCenter().reportAlert("тест");
        check4(capture.memory->lines.size() == 1 && has(capture.memory->lines[0], "[ALERT] [STATION] АВАРИЯ: тест"), "reportAlert: уровень ALERT, источник STATION");
    }

    std::cout << "-- Команды set_logger, set_format" << std::endl;
    {
        LogCapture capture;
        std::unique_ptr<StationFacade> f = makeFacade4();
        LoggingProxy& proxy = *LoggingProxy::getShared();

        f->processInput("set_format json");
        check4(f->wasLastSuccessful() && proxy.getFormatterName() == "json", "set_format json");
        check4(capture.memory->lines.size() > 0 && capture.memory->lines.back()[0] == '{' && has(capture.memory->lines.back(), "\"message\":\"set_format json\""),
               "сама команда set_format записана уже в новом формате");
        f->processInput("build solar П");
        check4(countLines(*capture.memory, "{\"timestamp\":") >= 3 && countLines(*capture.memory, "\"source\":\"STATION\"") >= 1, "после смены формата все записи в json");
        f->processInput("SET_FORMAT Csv");
        check4(f->wasLastSuccessful() && proxy.getFormatterName() == "csv", "команда и название формата в любом регистре");
        f->processInput("set_format text");

        // Ошибки
        std::string loggerBefore = proxy.getLoggerName();
        f->processInput("set_logger tape");
        check4(!f->wasLastSuccessful() && has(f->getLastResult(), "tape") && proxy.getLoggerName() == loggerBefore, "set_logger tape: ошибка, логгер прежний");
        f->processInput("set_logger file");
        check4(!f->wasLastSuccessful() && has(f->getLastResult(), "Использование: set_logger") && proxy.getLoggerName() == loggerBefore, "set_logger file без имени");
        f->processInput("SET_LOGGER NULL");
        check4(f->wasLastSuccessful() && proxy.getLoggerName() == "null", "SET_LOGGER NULL: регистр не важен");
        f->processInput("set_logger console");
        check4(f->wasLastSuccessful() && proxy.getLoggerName() == "console", "set_logger console");
        capture.restart();
        loggerBefore = proxy.getLoggerName();
        f->processInput("set_logger console null");
        check4(!f->wasLastSuccessful() && has(f->getLastResult(), "Использование: set_logger"), "set_logger с лишним аргументом");
        f->processInput("set_logger");
        check4(!f->wasLastSuccessful() && has(f->getLastResult(), "Использование: set_logger"), "set_logger без аргументов");
        f->processInput("set_logger file /нет/такой/папки/x.log");
        check4(!f->wasLastSuccessful() && has(f->getLastResult(), "не удалось открыть") && proxy.getLoggerName() == loggerBefore, "set_logger file: файл не открылся, логгер прежний");
        f->processInput("set_format xml");
        check4(!f->wasLastSuccessful() && has(f->getLastResult(), "xml") && proxy.getFormatterName() == "text", "set_format xml: ошибка, формат прежний");
        f->processInput("set_format");
        check4(!f->wasLastSuccessful() && has(f->getLastResult(), "Использование: set_format"), "set_format без аргумента");
        check4(f->getHistory().getSize() == 1, "команды журнала не попадают в историю отмены (только build)");

        // Через фасад напрямую
        check4(f->setFormat("csv") && proxy.getFormatterName() == "csv" && f->setFormat("text"), "метод фасада setFormat");
        check4(f->setLogger("null") && proxy.getLoggerName() == "null", "метод фасада setLogger");
        check4(!f->setLogger("file", "") && !f->setLogger("tape"), "метод фасада setLogger: ошибки");
        check4(f->listModules() && has(f->getLastResult(), "[0] П (SolarModule"), "метод фасада listModules");
    }

    // ---------- Файл и сценарий 2 ----------
    std::cout << "-- Журнал в файл (сценарий 2)" << std::endl;
    {
        LogCapture capture;
        std::unique_ptr<StationFacade> f = makeFacade4();
        f->processInput("set_logger null");
        f->processInput("build solar П");
        f->processInput("build reactor Р");
        f->processInput("build biology Б");
        int openBefore = FileLogger::getOpenCount();
        f->processInput("set_logger file " + fileB);
        check4(f->wasLastSuccessful() && LoggingProxy::getShared()->getLoggerName() == "file" && FileLogger::getOpenCount() == openBefore + 1, "set_logger file: файл открыт");
        f->processInput("set_format json");
        f->processInput("research 2");
        f->processInput("set_logger console");
        check4(FileLogger::getOpenCount() == openBefore, "set_logger console: файл закрыт");

        std::vector<std::string> lines = readLines(fileB);
        bool allJson = !lines.empty();
        for (size_t i = 0; i < lines.size(); i++)
        {
            if (lines[i].empty() || lines[i][0] != '{' || lines[i][lines[i].size() - 1] != '}')
            {
                allJson = false;
            }
        }
        check4(allJson, "все строки файла в формате json (даже самая первая)");
        check4(lines.size() > 2 && has(lines[0], "\"message\":\"set_format json\""), "первая запись файла: set_format json");
        bool hasResearch = false;
        bool hasStationResult = false;
        for (size_t i = 0; i < lines.size(); i++)
        {
            if (has(lines[i], "\"source\":\"USER\",\"message\":\"research 2\""))
            {
                hasResearch = true;
            }
            if (has(lines[i], "\"source\":\"STATION\"") && has(lines[i], "Исследование завершено"))
            {
                hasStationResult = true;
            }
        }
        check4(hasResearch, "в файле есть запись о вводе research 2");
        check4(hasStationResult, "в файле есть запись STATION об окончании исследования");
        check4(lines.size() > 0 && has(lines.back(), "\"message\":\"set_logger console\""), "последняя запись файла: переключение обратно на консоль");
    }

    // ---------- Отсутствие дублей ----------
    std::cout << "-- Одна запись на одно событие" << std::endl;
    {
        LogCapture capture;
        std::unique_ptr<StationFacade> f = makeFacade4();
        capture.clear();
        f->processInput("build solar П");
        f->processInput("build reactor Р");
        f->processInput("build biology Б");
        f->processInput("activate 0");
        f->processInput("activate 1");
        f->processInput("energy 2 50");
        f->processInput("damage 0 30");
        f->processInput("repair 0");
        f->processInput("research 2");
        f->processInput("env deep");
        f->processInput("research 2");
        f->processInput("env asteroid");
        f->processInput("move 2 0");
        f->processInput("list_modules");
        f->processInput("status");
        f->processInput("undo");
        f->processInput("undo");
        f->processInput("fly");
        bool duplicate = false;
        for (size_t i = 1; i < capture.memory->lines.size(); i++)
        {
            if (capture.memory->lines[i] == capture.memory->lines[i - 1])
            {
                duplicate = true;
                std::cout << "    повтор: " << capture.memory->lines[i] << std::endl;
            }
        }
        check4(capture.memory->lines.size() > 30 && !duplicate, "в длинной цепочке команд нет двух одинаковых записей подряд");
        check4(countLines(*capture.memory, "[USER]") >= 18, "каждая введённая команда записана (источник USER)");
    }

    // ---------- Оператор вывода ----------
    std::cout << "-- operator<<" << std::endl;
    {
        LogCapture capture;
        std::unique_ptr<StationFacade> f = makeFacade4();
        f->processInput("build solar П");
        f->processInput("activate 0");
        CommandCenter& center = f->getMediator()->getCenter();
        const Module& module = *center.getModule(0);

        std::string moduleText = toLogString(module);
        check4(has(moduleText, "Module[id=") && has(moduleText, "type=SolarModule") && has(moduleText, "name=\"П\"") && has(moduleText, "position=0")
               && has(moduleText, "active=yes") && has(moduleText, "durability=100/100"), "operator<< для Module: id, тип, имя, позиция, активность, прочность");
        check4(moduleText.find('\n') == std::string::npos, "Module выводится одной строкой");
        f->processInput("deactivate 0");
        f->processInput("damage 0 30");
        check4(has(toLogString(module), "active=no") && has(toLogString(module), "durability=81/100"), "вывод отражает текущее состояние модуля");

        check4(toLogString(static_cast<const CommandCenter&>(center)) == "CommandCenter[energy=500, oxygen=80%, safety=69, environment=\"Орбита Земли\", modules=1/10]",
               "operator<< для CommandCenter");

        Station station("Станция", 5);
        check4(toLogString(station) == "Station \"Станция\" [modules=0/5]", "operator<< для пустой Station");
        station.addModule(module.clone());
        check4(toLogString(station) == "Station \"Станция\" [modules=1/5]: [0] П (SolarModule)", "operator<< для Station со списком модулей");

        std::ostringstream out;
        std::ostream& returned = (out << module << " | " << center);
        check4(&returned == &out && has(out.str(), "Module[") && has(out.str(), " | CommandCenter["), "operator<< возвращает поток, можно выводить цепочкой");
        std::ostringstream fileText;
        fileText << station;
        check4(fileText.str() == toLogString(station), "вывод в любой поток даёт тот же текст");

        capture.clear();
        f->getMediator()->getLogger()->log(LogEvent(LogLevel::INFO, "STATION", toLogString(center)));
        check4(capture.memory->lines.size() == 1 && has(capture.memory->lines[0], "CommandCenter[energy=500"), "объект можно отправить в журнал");
    }

    // ---------- Присваивание и независимость ----------
    std::cout << "-- Владение и присваивание ссылок" << std::endl;
    {
        LogCapture capture;
        std::unique_ptr<StationFacade> f = makeFacade4();
        std::shared_ptr<ILogger> first = f->getLogger();
        std::shared_ptr<ILogger> second = first;            // вторая ссылка на тот же объект, а не копия
        check4(second.get() == first.get() && first.use_count() >= 2, "присваивание shared_ptr: вторая ссылка на тот же логгер, копии нет");
        second->setFormatter(createFormatter("csv"));
        check4(LoggingProxy::getShared()->getFormatterName() == "csv", "изменение через вторую ссылку видно через первую");
        LoggingProxy::getShared()->setFormatterFromString("text");

        // Копия командного центра независима (глубокое копирование из ЛР1)
        f->processInput("build solar П");
        CommandCenter& center = f->getMediator()->getCenter();
        CommandCenter copy(center);
        copy.getModule(0)->takeDamage(30);
        check4(center.getModule(0)->getDurability().getValue() == 100 && copy.getModule(0)->getDurability().getValue() < 100, "копия центра независима: урон копии не задел оригинал");
        check4(toLogString(static_cast<const CommandCenter&>(copy)) != "" && copy.getModuleCount() == 1, "копию центра можно выводить через operator<<");

        Station s1("А", 3);
        s1.addModule(center.getModule(0)->clone());
        Station s2 = s1;
        s2.getModule(0)->takeDamage(30);
        check4(s1.getModule(0)->getDurability().getValue() == 100 && s2.getModule(0)->getDurability().getValue() < 100, "копия Station независима (операция присваивания копирует модули)");
        Station s3("Б", 3);
        s3 = s1;
        s3.getModule(0)->activate();
        check4(!s1.getModule(0)->isActive() && s3.getModule(0)->isActive(), "присваивание Station копирует состояние, а не ссылку");
    }

    std::remove(fileA.c_str());
    std::remove(fileB.c_str());
    LoggingProxy::setEnabled(true);
    std::cout << std::endl << "Итого ЛР 4: пройдено " << passed4 << ", провалено " << failed4 << std::endl;
}

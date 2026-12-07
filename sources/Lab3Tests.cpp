#include <iostream>
#include <memory>
#include <string>
#include <type_traits>
#include "Lab3Demo.h"
#include "StationFacade.h"
#include "StationMediator.h"
#include "Commands.h"
#include "CommandHistory.h"
#include "Handlers.h"
#include "ModuleFactory.h"
#include "ResidentialModule.h"
#include "Energy.h"
#include "Research.h"
#include "LoggingProxy.h"

static int passed3 = 0;
static int failed3 = 0;

static void check3(bool condition, const std::string& description)
{
    if (condition)
    {
        passed3++;
        std::cout << "  [OK]   " << description << std::endl;
    }
    else
    {
        failed3++;
        std::cout << "  [FAIL] " << description << std::endl;
    }
}

// Проверка, что строка text содержит кусок part
static bool has(const std::string& text, const std::string& part)
{
    return text.find(part) != std::string::npos;
}

// Тестовый обработчик цепочки: запоминает, что его вызвали
class PingHandler : public Handler
{
public:
    std::string keyword;
    int calls;

    PingHandler(const std::string& word) : Handler(nullptr), keyword(word), calls(0) {}

protected:
    std::string getKeyword() const override { return keyword; }
    void process(const std::vector<std::string>&) override { calls++; }
};

class CountingCommand : public Command
{
public:
    int executed;
    int undone;

    CountingCommand(const std::shared_ptr<StationMediator>& mediator) : Command(mediator), executed(0), undone(0) {}
    void execute() override { executed++; done_ = true; }
    std::string getName() const override { return "counting"; }
    bool canUndo() const override { return true; }
    bool undo() override { undone++; return true; }
};


static std::unique_ptr<StationFacade> makeFacade(int energy = 500, size_t maxModules = 10)
{
    std::unique_ptr<StationFacade> facade(new StationFacade("Тест", maxModules, energy, 80, 70));
    facade->setOutputEnabled(false);
    return facade;
}

void runLab3Tests()
{
    std::cout << std::endl << "===== Тестирование ЛР 3 =====" << std::endl;
    LoggingProxy::setEnabled(false);        // чтобы логи не мешали читать результаты тестов

    // ---------- Разбор строки ----------
    std::cout << "-- Разбор строки" << std::endl;
    {
        std::vector<std::string> words = Handler::splitWords("build crew \"Жилой отсек А\"");
        check3(words.size() == 3, "три слова: команда, тип и имя в кавычках");
        check3(words.size() == 3 && words[0] == "build" && words[1] == "crew" && words[2] == "Жилой отсек А",
               "слова в кавычках не разрываются, кавычки убираются");
        check3(Handler::splitWords("   status    1  ").size() == 2, "лишние пробелы игнорируются");
        check3(Handler::splitWords("").empty() && Handler::splitWords("   ").empty(), "пустая строка - нет слов");
        check3(Handler::splitWords("a \"\" b").size() == 3, "пустые кавычки дают пустое слово");
        std::vector<std::string> unclosed = Handler::splitWords("build x \"без конца");
        check3(unclosed.size() == 3 && unclosed[2] == "без конца", "незакрытая кавычка: остаток строки - одно слово");

        int number = 0;
        check3(Handler::toInt("12", number) && number == 12, "toInt: 12");
        check3(Handler::toInt("-3", number) && number == -3, "toInt: отрицательное число");
        check3(!Handler::toInt("", number), "toInt: пустая строка - ошибка");
        check3(!Handler::toInt("12abc", number), "toInt: мусор после числа - ошибка");
        check3(!Handler::toInt("abc", number), "toInt: не число - ошибка");
        check3(!Handler::toInt("1.5", number), "toInt: дробное - ошибка");
        check3(!Handler::toInt("99999999999", number), "toInt: слишком большое число - ошибка");
    }

    // ---------- Фабрики ----------
    std::cout << "-- Фабрики: createModule(тип, имя)" << std::endl;
    {
        StandardModuleFactory sf;
        AdvancedModuleFactory af;
        check3(sf.createModule("crew", "a")->getType() == "CrewCabin", "стандартная: crew -> CrewCabin");
        check3(sf.createModule("galley", "a")->getType() == "GalleyModule", "стандартная: galley -> GalleyModule");
        check3(sf.createModule("solar", "a")->getType() == "SolarModule", "стандартная: solar -> SolarModule");
        check3(sf.createModule("backup", "a")->getType() == "BackupGeneratorModule", "стандартная: backup");
        check3(sf.createModule("biology", "a")->getType() == "BiologyLab", "стандартная: biology -> BiologyLab");
        check3(sf.createModule("workshop", "a")->getType() == "Workshop", "стандартная: workshop");
        check3(af.createModule("medical", "a")->getType() == "MedicalCabin", "улучшенная: medical");
        check3(af.createModule("coworking", "a")->getType() == "Coworking", "улучшенная: coworking");
        check3(af.createModule("reactor", "a")->getType() == "ReactorModule", "улучшенная: reactor");
        check3(af.createModule("physics", "a")->getType() == "PhysicsLab", "улучшенная: physics");
        check3(af.createModule("astronomy", "a")->getType() == "AstronomyLab", "улучшенная: astronomy");
        check3(sf.createModule("reactor", "a") == nullptr, "стандартная фабрика не делает реакторы");
        check3(af.createModule("crew", "a") == nullptr, "улучшенная фабрика не делает crew");
        check3(sf.createModule("tractor", "a") == nullptr && af.createModule("", "a") == nullptr, "неизвестный тип - nullptr");
        check3(sf.createModule("crew", "Каюта")->getName() == "Каюта", "имя модуля передаётся");
    }

    // ---------- Новые методы командного центра ----------
    std::cout << "-- Командный центр: новые методы" << std::endl;
    {
        StandardModuleFactory sf;
        CommandCenter center("Тест", 5, 100, 50, 50);
        center.createEnergyModule(sf, "A", 0);
        center.createResidentialModule(sf, "B", 0);
        center.createResearchModule(sf, "C", 0);

        check3(center.getModuleByIndex(1) == center.getModule(1) && center.getModuleByIndex(1)->getName() == "B", "getModuleByIndex");
        check3(center.getModuleByIndex(3) == nullptr && center.getModuleByIndex(-1) == nullptr, "getModuleByIndex: неверный индекс - nullptr");

        check3(center.spendEnergy(30) && center.getEnergy() == 70, "spendEnergy: энергия уменьшилась");
        check3(!center.spendEnergy(71) && center.getEnergy() == 70, "spendEnergy: больше запаса нельзя, энергия не меняется");
        check3(center.spendEnergy(70) && center.getEnergy() == 0, "spendEnergy: можно потратить всё");
        check3(!center.spendEnergy(-5), "spendEnergy: отрицательное количество нельзя");
        center.restoreEnergy(25);
        check3(center.getEnergy() == 25, "restoreEnergy: энергия вернулась");
        center.restoreEnergy(-10);
        center.restoreEnergy(0);
        check3(center.getEnergy() == 25, "restoreEnergy: отрицательное и нулевое значения игнорируются");

        check3(center.moveModule(2, 0), "moveModule: успешно");
        check3(center.getModule(0)->getName() == "C" && center.getModule(1)->getName() == "A" && center.getModule(2)->getName() == "B",
               "moveModule: порядок модулей C, A, B");
        check3(center.getModule(0)->getPosition() == 0 && center.getModule(2)->getPosition() == 2, "moveModule: позиции обновились");
        check3(!center.moveModule(0, 3) && !center.moveModule(-1, 0) && !center.moveModule(0, 0), "moveModule: неверные индексы и одинаковые позиции - false");
        check3(center.getModule(0)->getName() == "C", "moveModule: при ошибке порядок не меняется");

        check3(center.removeModule(1) && center.getModuleCount() == 2, "removeModule: модуль удалён");
        check3(center.getModule(0)->getName() == "C" && center.getModule(1)->getName() == "B", "removeModule: остальные на месте");
        check3(!center.removeModule(5) && center.getModuleCount() == 2, "removeModule: неверный индекс - false");

        // Копия центра не должна писать в посредника оригинала
        StationMediator mediator("М", 5, 100, 50, 50);
        StandardModuleFactory sf2;
        mediator.getCenter().createEnergyModule(sf2, "X", 0);
        CommandCenter copy(mediator.getCenter());
        copy.getModule(0)->activate();
        check3(mediator.getActivationCount() == 0, "у копии центра нет посредника: оригинальный посредник не уведомлён");
        mediator.getCenter().getModule(0)->activate();
        check3(mediator.getActivationCount() == 1, "у модуля оригинала посредник есть");
    }

    // ---------- Энергосистема ----------
    std::cout << "-- EnergySystem" << std::endl;
    {
        StationMediator mediator("М", 5, 200, 50, 50);
        StandardModuleFactory sf;
        mediator.getCenter().createEnergyModule(sf, "A", 0);
        mediator.getCenter().createResidentialModule(sf, "B", 0);
        mediator.getCenter().createResearchModule(sf, "C", 0);
        EnergySystem& energy = mediator.getEnergySystem();
        int a = mediator.getCenter().getModule(0)->getId();
        int b = mediator.getCenter().getModule(1)->getId();
        int c = mediator.getCenter().getModule(2)->getId();

        check3(energy.getTotalEnergy() == 200 && energy.getAvailable() == 200, "запас энергии берётся у командного центра");
        check3(energy.consume(50) && energy.getAvailable() == 150 && mediator.getCenter().getEnergy() == 150, "consume: энергия списана в центре");
        check3(!energy.consume(151) && energy.getAvailable() == 150, "consume: больше запаса нельзя");
        check3(!energy.consume(0) && !energy.consume(-5), "consume: ноль и отрицательные значения нельзя");

        check3(energy.distribute(a, 60) && energy.getPercent(a) == 60, "distribute: 60% первому модулю");
        check3(energy.distribute(b, 40) && energy.getTotalPercent() == 100, "distribute: 40% второму, всего 100%");
        check3(!energy.distribute(c, 1) && energy.getPercent(c) == 0, "distribute: больше 100% суммарно нельзя");
        check3(energy.distribute(a, 50) && energy.getPercent(a) == 50, "distribute: свою долю можно уменьшить");
        check3(energy.distribute(c, 10) && energy.getTotalPercent() == 100, "distribute: освободившиеся 10% можно отдать другому");
        check3(!energy.distribute(a, 101) && !energy.distribute(a, -1), "distribute: процент вне 0..100 нельзя");
        check3(energy.getPercent(a) == 50, "distribute: после ошибки доля не изменилась");
        check3(!energy.distribute(9999, 5), "distribute: неизвестный модуль нельзя");
        check3(energy.distribute(c, 0) && energy.getPercent(c) == 0 && energy.getTotalPercent() == 90, "distribute: 0% убирает долю");
        check3(energy.getPercent(9999) == 0, "getPercent: у неизвестного модуля 0");

        // Доля удалённого модуля не должна занимать место
        mediator.getCenter().removeById(a);
        check3(energy.getTotalPercent() == 40, "getTotalPercent: удалённые модули не считаются");
        check3(energy.distribute(c, 60), "после удаления модуля его доля освобождается");
        energy.clearDistribution();
        check3(energy.getTotalPercent() == 0, "clearDistribution: все доли сброшены");

        // Предупреждение посреднику при малом запасе энергии
        StationMediator low("Л", 5, 100, 50, 50);
        low.getCenter().createResearchModule(sf, "Лаб", 0);
        low.getCenter().getModule(0)->activate();
        low.getEnergySystem().consume(40);
        check3(low.getCenter().getModule(0)->isActive(), "запас 60 (>= 50): лаборатория работает");
        low.getEnergySystem().consume(20);
        check3(!low.getCenter().getModule(0)->isActive(), "запас 40 (< 50): посредник отключил лабораторию");
    }

    // ---------- Система окружения ----------
    std::cout << "-- EnvironmentSystem" << std::endl;
    {
        StationMediator mediator("М", 5, 200, 50, 50);
        EnvironmentSystem& env = mediator.getEnvironmentSystem();
        check3(env.getType() == "earth" && env.getHazardLevel() == 10, "по умолчанию орбита Земли, опасность 10");
        check3(mediator.getCenter().getEnvironmentName() == "Орбита Земли", "центр получил окружение через прокси");
        check3(env.changeEnvironment("deep") && env.getType() == "deep" && env.getHazardLevel() == 40, "deep: опасность 40");
        check3(mediator.getCenter().getEnvironmentName() == "Глубокий космос", "центр: Глубокий космос");
        check3(env.getResearchPercent() == 60, "результат исследований = 100 - опасность");
        check3(env.changeEnvironment("asteroid") && env.getHazardLevel() == 70, "asteroid: опасность 70");
        check3(mediator.getCenter().getEnvironmentName() == "Астероидное поле", "центр: Астероидное поле");
        check3(!env.changeEnvironment("moon") && env.getType() == "asteroid" && env.getHazardLevel() == 70,
               "неизвестное окружение: ничего не меняется");
        check3(mediator.getCenter().getEnvironmentName() == "Астероидное поле", "неизвестное окружение: центр не изменился");

        StandardModuleFactory sf;
        mediator.getCenter().createResearchModule(sf, "Лаб", 0);
        env.applyEffects();
        check3(mediator.getCenter().getModule(0)->isBlocked(), "applyEffects: астероиды блокируют лабораторию");
        env.changeEnvironment("earth");
        check3(!mediator.getCenter().getModule(0)->isBlocked(), "смена окружения снимает блокировку");
    }

    // ---------- Посредник ----------
    std::cout << "-- StationMediator" << std::endl;
    {
        StationMediator m("М", 10, 500, 80, 70);
        StandardModuleFactory sf;
        AdvancedModuleFactory af;
        CommandCenter& center = m.getCenter();

        // Все модули центра знают посредника: активация доходит до него
        center.createEnergyModule(sf, "Панель", 0);
        center.getModule(0)->activate();
        check3(m.getActivationCount() == 1, "активация модуля дошла до посредника");
        center.getModule(0)->activate();
        check3(m.getActivationCount() == 1, "повторная активация посреднику не отправляется");

        // Уведомления о повреждениях
        int mediatorLogs = LoggingProxy::getCount(LogSource::MEDIATOR);
        center.getModule(0)->takeDamage(10);
        check3(LoggingProxy::getCount(LogSource::MEDIATOR) == mediatorLogs + 1, "повреждение: одно сообщение от MEDIATOR");

        // Автоматическое распределение: только если прочность стала меньше половины
        center.createEnergyModule(af, "Реактор", 0);
        center.createResearchModule(sf, "Лаб", 0);
        center.getModule(1)->activate();
        center.getModule(2)->activate();
        center.getModule(0)->takeDamage(30);        // прочность 60 - распределения нет
        check3(m.getEnergySystem().getTotalPercent() == 0, "прочность 60 (>= 50): распределения нет");
        center.getModule(0)->takeDamage(10);        // прочность 50 - ровно половина, ещё нет
        check3(m.getEnergySystem().getTotalPercent() == 0, "прочность ровно 50: распределения нет");
        center.getModule(0)->takeDamage(1);         // прочность 49 - ниже половины
        check3(m.getEnergySystem().getTotalPercent() == 100, "прочность 49 (< 50): энергия распределена автоматически");
        check3(m.getEnergySystem().getPercent(center.getModule(0)->getId()) == 0, "сильно повреждённый модуль доли не получил");
        check3(m.getEnergySystem().getPercent(center.getModule(1)->getId()) == 50
               && m.getEnergySystem().getPercent(center.getModule(2)->getId()) == 50, "две исправные активные: по 50%");

        // distributeResources напрямую
        check3(m.distributeResources() && has(m.getLastMessage(), "Автоматическое распределение"), "distributeResources: сообщение");
        center.getModule(2)->deactivate();
        m.distributeResources();
        check3(m.getEnergySystem().getPercent(center.getModule(1)->getId()) == 100, "неактивные модули доли не получают");
        center.getModule(1)->deactivate();
        check3(!m.distributeResources() && has(m.getLastMessage(), "Ошибка"), "нет подходящих модулей: false и ошибка");

        // Три модуля: 100 / 3 = 33, остаток 1 получает первый
        StationMediator m3("М3", 10, 500, 80, 70);
        m3.getCenter().createEnergyModule(sf, "A", 0);
        m3.getCenter().createResidentialModule(sf, "B", 0);
        m3.getCenter().createResearchModule(sf, "C", 0);
        for (int i = 0; i < 3; i++)
        {
            m3.getCenter().getModule(i)->activate();
        }
        m3.distributeResources();
        check3(m3.getEnergyPercent(0) == 34 && m3.getEnergyPercent(1) == 33 && m3.getEnergyPercent(2) == 33, "три модуля: 34%, 33%, 33%");
        check3(m3.getEnergySystem().getTotalPercent() == 100, "сумма долей ровно 100%");

        // Результаты исследований и посредник
        StationMediator r("Р", 10, 500, 80, 70);
        r.getCenter().createResearchModule(sf, "Лаб", 0);
        r.notifyResearchComplete(r.getCenter().getModule(0)->getId(), 40);
        r.notifyResearchComplete(r.getCenter().getModule(0)->getId(), 25);
        check3(r.getResearchPoints() == 65 && r.getResearchCount() == 2, "очки исследований копятся: 40 + 25");

        // Запрос энергии у реактора
        StationMediator q("Q", 10, 500, 80, 70);
        q.getCenter().createEnergyModule(sf, "Панель", 0);
        q.getCenter().createEnergyModule(af, "Реактор", 0);
        q.getCenter().createResearchModule(sf, "Лаб", 0);
        int labBefore = q.getCenter().getModule(2)->getEnergy().getValue();
        check3(!q.requestEnergy(2, 10) && has(q.getLastMessage(), "нет активного источника"), "запрос без активного источника - отказ");
        check3(q.getCenter().getModule(2)->getEnergy().getValue() == labBefore, "отказ: нагрузка лаборатории не изменилась");
        q.getCenter().getModule(0)->activate();     // активна только панель
        int panelBefore = q.getCenter().getModule(0)->getEnergy().getValue();
        check3(q.requestEnergy(2, 10), "запрос: подходит любой активный энергетический модуль");
        check3(q.getCenter().getModule(0)->getEnergy().getValue() == panelBefore + 10, "панель взяла 10 кВт");
        q.getCenter().getModule(1)->activate();     // теперь активен и реактор
        int reactorBefore = q.getCenter().getModule(1)->getEnergy().getValue();
        panelBefore = q.getCenter().getModule(0)->getEnergy().getValue();
        check3(q.requestEnergy(2, 5), "запрос при двух источниках");
        check3(q.getCenter().getModule(1)->getEnergy().getValue() == reactorBefore + 5
               && q.getCenter().getModule(0)->getEnergy().getValue() == panelBefore, "реактор имеет приоритет над панелью");
        check3(q.getCenter().getModule(2)->getEnergy().getValue() == labBefore - 15, "нагрузка лаборатории уменьшилась на 15");
        check3(!q.requestEnergy(2, 0) && !q.requestEnergy(2, -3), "запрос нуля и отрицательных значений - ошибка");
        check3(!q.requestEnergy(7, 5), "запрос от несуществующего модуля - ошибка");
        check3(!q.requestEnergy(1, 5) || q.getCenter().getModule(1)->isActive(), "реактор не может быть источником для самого себя");

        // Забрать больше, чем потребляет лаборатория, нельзя
        int labNow = q.getCenter().getModule(2)->getEnergy().getValue();
        check3(q.requestEnergy(2, 1000) && q.getCenter().getModule(2)->getEnergy().getValue() == 0, "запрос ограничен нагрузкой лаборатории");
        check3(labNow > 0 && has(q.getLastMessage(), std::to_string(labNow)), "в сообщении указано реально забранное количество");
        check3(!q.requestEnergy(2, 5), "у лаборатории не осталось нагрузки: запрос отклонён");
    }

    // ---------- Команды ----------
    std::cout << "-- Команды" << std::endl;
    {
        std::shared_ptr<StationMediator> m = std::make_shared<StationMediator>("К", 10, 500, 80, 70);

        BuildModuleCommand buildSolar(m, "solar", "Панель");
        buildSolar.execute();
        check3(buildSolar.isDone() && m->getCenter().getModuleCount() == 1, "BuildModuleCommand: модуль построен");
        check3(buildSolar.getName() == "build solar \"Панель\"" && has(buildSolar.getResult(), "добавлен"), "BuildModuleCommand: имя и результат");
        BuildModuleCommand buildBio(m, "biology", "Лаб");
        buildBio.execute();
        BuildModuleCommand buildBad(m, "tractor", "Т");
        buildBad.execute();
        check3(!buildBad.isDone() && m->getCenter().getModuleCount() == 2 && has(buildBad.getResult(), "неизвестный тип"),
               "BuildModuleCommand: неизвестный тип - ошибка, модуль не добавлен");
        BuildModuleCommand buildNoName(m, "crew", "");
        buildNoName.execute();
        check3(!buildNoName.isDone() && m->getCenter().getModuleCount() == 2, "BuildModuleCommand: пустое имя - ошибка");

        ActivateModuleCommand activate(m, 0);
        check3(!activate.isDone() && activate.getResult().empty(), "до execute команда ничего не сделала");
        activate.execute();
        check3(activate.isDone() && m->getCenter().getModule(0)->isActive(), "ActivateModuleCommand: модуль включён");
        ActivateModuleCommand activateAgain(m, 0);
        activateAgain.execute();
        check3(!activateAgain.isDone() && has(activateAgain.getResult(), "уже активен"), "повторное включение - ошибка");
        ActivateModuleCommand activateBad(m, 9);
        activateBad.execute();
        check3(!activateBad.isDone() && has(activateBad.getResult(), "нет"), "включение несуществующего модуля - ошибка");
        check3(activate.canUndo() && activate.undo() && !m->getCenter().getModule(0)->isActive(), "отмена включения: модуль выключен");

        DeactivateModuleCommand deactivate(m, 0);
        deactivate.execute();
        check3(!deactivate.isDone(), "выключение неактивного модуля - ошибка");
        m->getCenter().getModule(0)->activate();
        DeactivateModuleCommand deactivate2(m, 0);
        deactivate2.execute();
        check3(deactivate2.isDone() && !m->getCenter().getModule(0)->isActive(), "DeactivateModuleCommand: модуль выключен");
        check3(deactivate2.canUndo() && deactivate2.undo() && m->getCenter().getModule(0)->isActive(), "отмена выключения: модуль снова включён");

        MoveModuleCommand move(m, 1, 0);
        move.execute();
        check3(move.isDone() && m->getCenter().getModule(0)->getName() == "Лаб", "MoveModuleCommand: модуль на позиции 0");
        check3(move.canUndo() && move.undo() && m->getCenter().getModule(0)->getName() == "Панель", "отмена перемещения: порядок вернулся");
        MoveModuleCommand moveBad(m, 0, 5);
        moveBad.execute();
        check3(!moveBad.isDone() && m->getCenter().getModule(0)->getName() == "Панель", "перемещение на несуществующую позицию - ошибка");
        MoveModuleCommand moveSame(m, 1, 1);
        moveSame.execute();
        check3(!moveSame.isDone(), "перемещение на ту же позицию - ошибка");

        DamageModuleCommand damage(m, 0, 30);
        damage.execute();
        check3(damage.isDone() && m->getModuleDurability(0) == 81, "DamageModuleCommand: урон 30 -> 19 с учётом безопасности 70, прочность 81");
        check3(!damage.canUndo() && !damage.undo(), "урон отменить нельзя");

        int energyBefore = m->getCenter().getEnergy();
        RepairModuleCommand repair(m, 0);
        repair.execute();
        check3(repair.isDone() && m->getModuleDurability(0) == 100 && m->getCenter().getEnergy() == energyBefore - 10,
               "RepairModuleCommand: прочность 100, потрачено 10 энергии (19 / 2 с округлением вверх)");
        check3(repair.canUndo() && repair.undo(), "отмена ремонта");
        check3(m->getModuleDurability(0) == 81 && m->getCenter().getEnergy() == energyBefore, "отмена ремонта вернула прочность и энергию");
        RepairModuleCommand repairNothing(m, 1);
        repairNothing.execute();
        check3(!repairNothing.isDone() && has(repairNothing.getResult(), "не нуждается"), "ремонт целого модуля - ошибка");

        DistributeEnergyCommand dist(m, 0, 30);
        dist.execute();
        check3(dist.isDone() && m->getEnergyPercent(0) == 30, "DistributeEnergyCommand: доля 30%");
        DistributeEnergyCommand dist2(m, 0, 50);
        dist2.execute();
        check3(dist2.isDone() && m->getEnergyPercent(0) == 50, "доля заменена на 50%");
        check3(dist2.undo() && m->getEnergyPercent(0) == 30, "отмена вернула прежнюю долю 30%");
        check3(dist.undo() && m->getEnergyPercent(0) == 0, "отмена первой команды: доли нет");
        DistributeEnergyCommand distBad(m, 0, 150);
        distBad.execute();
        check3(!distBad.isDone() && m->getEnergyPercent(0) == 0, "150% - ошибка, доля не изменилась");
        DistributeEnergyCommand distOverflow1(m, 0, 70);
        distOverflow1.execute();
        DistributeEnergyCommand distOverflow2(m, 1, 40);
        distOverflow2.execute();
        check3(distOverflow1.isDone() && !distOverflow2.isDone() && m->getEnergyPercent(1) == 0, "70% + 40% > 100%: вторая команда отклонена");
        distOverflow1.undo();

        StartResearchCommand research(m, 1);
        research.execute();
        check3(research.isDone() && m->getResearchPoints() == 67 && m->getCenter().getModule(1)->isActive(),
               "StartResearchCommand: 75% эффективности * 90% = 67 очков, лаборатория включилась сама");
        check3(!research.canUndo() && !research.undo(), "исследование отменить нельзя");
        StartResearchCommand researchNotLab(m, 0);
        researchNotLab.execute();
        check3(!researchNotLab.isDone() && has(researchNotLab.getResult(), "не исследовательский"), "исследование в неисследовательском модуле - ошибка");

        StatusCommand statusAll(m);
        statusAll.execute();
        check3(statusAll.isDone() && has(statusAll.getResult(), "энергия=") && has(statusAll.getResult(), "кислород=80%")
               && has(statusAll.getResult(), "безопасность=") && has(statusAll.getResult(), "Панель") && has(statusAll.getResult(), "Лаб"),
               "StatusCommand: энергия, кислород, безопасность и список модулей");
        check3(has(statusAll.getResult(), "0: Панель (активен, прочность=81)"), "StatusCommand: формат строки модуля как в задании");
        StatusCommand statusOne(m, 1);
        statusOne.execute();
        check3(statusOne.isDone() && has(statusOne.getResult(), "Лаб") && has(statusOne.getResult(), "эффективность=75%"),
               "StatusCommand с индексом: данные одного модуля");
        StatusCommand statusBad(m, 8);
        statusBad.execute();
        check3(!statusBad.isDone(), "StatusCommand: несуществующий модуль - ошибка");
        check3(statusAll.getName() == "status" && statusOne.getName() == "status 1", "имена команд status");

        ChangeEnvironmentCommand env(m, "deep");
        env.execute();
        check3(env.isDone() && m->getEnvironmentType() == "deep", "ChangeEnvironmentCommand: deep");
        check3(env.canUndo() && env.undo() && m->getEnvironmentType() == "earth", "отмена: окружение вернулось");
        ChangeEnvironmentCommand envBad(m, "moon");
        envBad.execute();
        check3(!envBad.isDone() && m->getEnvironmentType() == "earth", "неизвестное окружение - ошибка");

        // Отмена постройки
        BuildModuleCommand buildCrew(m, "crew", "Каюта");
        buildCrew.execute();
        check3(m->getCenter().getModuleCount() == 3, "построена каюта");
        check3(buildCrew.undo() && m->getCenter().getModuleCount() == 2, "отмена постройки удалила модуль");
        check3(!buildCrew.undo(), "повторная отмена постройки - ошибка");

        // Все команды хранят посредника
        check3(m.use_count() > 1, "команды вместе с вызывающим кодом владеют посредником (shared_ptr)");
    }

    // ---------- История команд ----------
    std::cout << "-- CommandHistory" << std::endl;
    {
        std::shared_ptr<StationMediator> m = std::make_shared<StationMediator>("И", 10, 500, 80, 70);
        CommandHistory history;
        check3(history.getSize() == 0 && history.getLastCommand() == nullptr, "пустая история");
        check3(!history.undo(), "undo пустой истории - false");
        history.push(nullptr);
        check3(history.getSize() == 0, "nullptr в историю не попадает");

        std::shared_ptr<CountingCommand> first(new CountingCommand(m));
        std::shared_ptr<CountingCommand> second(new CountingCommand(m));
        history.push(first);
        history.push(second);
        check3(history.getSize() == 2 && history.getLastCommand() == second, "getLastCommand - последняя добавленная");
        check3(history.undo() && second->undone == 1 && first->undone == 0, "undo отменяет последнюю команду");
        check3(history.getSize() == 1 && history.getLastCommand() == first, "после undo последней стала первая");
        check3(history.undo() && first->undone == 1 && history.getSize() == 0, "второй undo отменяет первую команду");
        check3(!history.undo() && first->undone == 1, "третий undo ничего не делает");
    }

    // ---------- Цепочка обязанностей ----------
    std::cout << "-- Handler: цепочка" << std::endl;
    {
        std::shared_ptr<PingHandler> a(new PingHandler("a"));
        std::shared_ptr<PingHandler> b(new PingHandler("b"));
        std::shared_ptr<PingHandler> c(new PingHandler("c"));
        a->setNext(b);
        b->setNext(c);

        check3(a->handle("a 1") && a->calls == 1 && b->calls == 0 && c->calls == 0, "первый обработчик обработал свою команду");
        check3(a->handle("c") && a->calls == 1 && b->calls == 0 && c->calls == 1, "команда прошла по цепочке до третьего");
        check3(a->handle("B") && b->calls == 1, "регистр команды не важен");
        check3(!a->handle("zzz") && a->calls == 1 && b->calls == 1 && c->calls == 1, "никто не подошёл: false, никто не вызван");
        check3(!a->handle("") && !a->handle("   "), "пустая строка: false");
        check3(!c->handle("a"), "последний обработчик не знает про предыдущих");
    }

    // ---------- Фасад ----------
    std::cout << "-- StationFacade: делегирование" << std::endl;
    {
        std::unique_ptr<StationFacade> f = makeFacade();
        check3(f->buildModule("solar", "Панель") && f->getMediator()->getCenter().getModuleCount() == 1, "buildModule через фасад");
        check3(f->buildModule("crew", "Каюта") && f->buildModule("biology", "Лаб"), "ещё два модуля");
        check3(f->activateModule(0) && f->getMediator()->getCenter().getModule(0)->isActive(), "activateModule через фасад");
        check3(f->deactivateModule(0) && !f->getMediator()->getCenter().getModule(0)->isActive(), "deactivateModule через фасад");
        check3(f->moveModule(2, 0) && f->getMediator()->getCenter().getModule(0)->getName() == "Лаб", "moveModule через фасад");
        check3(f->distributeEnergy(0, 40) && f->getMediator()->getEnergyPercent(0) == 40, "distributeEnergy через фасад");
        check3(f->startResearch(0) && f->getMediator()->getResearchPoints() == 67, "startResearch через фасад");
        check3(f->getStatus() && has(f->getLastResult(), "Станция \"Тест\""), "getStatus через фасад");
        check3(f->getStatus(1) && has(f->getLastResult(), "Панель"), "getStatus(индекс) через фасад");
        check3(!f->repairModule(0) && has(f->getLastResult(), "не нуждается"), "repairModule через фасад: целый модуль");
        check3(!f->activateModule(9) && !f->wasLastSuccessful(), "ошибка команды видна через wasLastSuccessful");
        check3(f->activateModule(1) && f->wasLastSuccessful(), "успех команды виден через wasLastSuccessful");

        // Фасад и посредник, а не копии
        check3(f->getMediator() == f->getMediator(), "getMediator всегда возвращает один и тот же объект");
        check3(!std::is_copy_constructible<StationFacade>::value && !std::is_copy_assignable<StationFacade>::value, "фасад нельзя копировать");
        check3(!std::is_copy_constructible<StationMediator>::value && !std::is_copy_assignable<StationMediator>::value, "посредника нельзя копировать");
    }

    std::cout << "-- StationFacade: история и отмена" << std::endl;
    {
        std::unique_ptr<StationFacade> f = makeFacade();
        check3(f->getHistory().getSize() == 0, "история пуста");
        f->buildModule("crew", "Каюта");
        check3(f->getHistory().getSize() == 1 && f->getHistory().getLastCommand()->getName() == "build crew \"Каюта\"", "build попал в историю");
        f->activateModule(0);
        check3(f->getHistory().getSize() == 2, "activate попал в историю");
        f->activateModule(0);
        check3(f->getHistory().getSize() == 2, "неудачная команда в историю не попадает");
        f->getStatus();
        f->startResearch(0);
        check3(f->getHistory().getSize() == 2, "status и research (нельзя отменить) в историю не попадают");

        check3(f->undo() && !f->getMediator()->getCenter().getModule(0)->isActive() && f->getHistory().getSize() == 1, "undo: включение отменено");
        check3(f->undo() && f->getMediator()->getCenter().getModuleCount() == 0 && f->getHistory().getSize() == 0, "undo: постройка отменена");
        check3(!f->undo() && has(f->getLastResult(), "нечего отменять"), "undo пустой истории: ошибка");

        // Ремонт с отменой: значения возвращаются точно
        f->buildModule("solar", "П");
        f->getMediator()->damageModule(0, 30);
        int before = f->getMediator()->getCenter().getEnergy();
        f->repairModule(0);
        check3(f->getMediator()->getModuleDurability(0) == 100, "ремонт выполнен");
        f->undo();
        check3(f->getMediator()->getModuleDurability(0) == 81 && f->getMediator()->getCenter().getEnergy() == before, "undo ремонта вернул прочность и энергию");
    }

    std::cout << "-- StationFacade: текстовые команды (цепочка)" << std::endl;
    {
        std::unique_ptr<StationFacade> f = makeFacade();
        StationMediator& m = *f->getMediator();

        check3(f->processInput("build solar \"Солнечная панель\"") && f->wasLastSuccessful(), "build solar \"Солнечная панель\"");
        check3(m.getCenter().getModule(0)->getName() == "Солнечная панель", "имя в кавычках сохранилось целиком");
        f->processInput("build crew Жилой отсек А");
        check3(m.getCenter().getModule(1)->getName() == "Жилой отсек А", "имя без кавычек из нескольких слов склеилось");
        f->processInput("build biology \"Биолаборатория\"");
        f->processInput("build reactor Реактор");
        check3(m.getCenter().getModuleCount() == 4 && m.getCenter().getModule(3)->getType() == "ReactorModule", "build reactor (улучшенная фабрика)");
        f->processInput("build medical Мед");
        f->processInput("build galley Кухня");
        f->processInput("build backup Резерв");
        f->processInput("build workshop Мастерская");
        f->processInput("build physics Физика");
        f->processInput("build astronomy Астро");
        f->processInput("build coworking Коворкинг");
        check3(m.getCenter().getModuleCount() == 10, "все 11 типов строятся (последний влез в лимит 10: 4+7 = 11)");
        check3(!f->wasLastSuccessful() && has(f->getLastResult(), "максимум"), "11-й модуль не помещается: ошибка про максимум");

        check3(f->processInput("activate 0") && m.getCenter().getModule(0)->isActive(), "activate 0");
        check3(f->processInput("ACTIVATE 1") && m.getCenter().getModule(1)->isActive(), "ACTIVATE 1 (регистр не важен)");
        check3(f->processInput("  activate   2  ") && m.getCenter().getModule(2)->isActive(), "лишние пробелы");
        check3(f->processInput("deactivate 1") && !m.getCenter().getModule(1)->isActive(), "deactivate 1");
        check3(f->processInput("move 2 0") && m.getCenter().getModule(0)->getName() == "Биолаборатория", "move 2 0");
        check3(f->processInput("damage 0 20") && m.getModuleDurability(0) < 100, "damage 0 20");
        check3(f->processInput("repair 0") && m.getModuleDurability(0) == 100, "repair 0");
        check3(f->processInput("energy 1 80") && m.getEnergyPercent(1) == 80, "energy 1 80");
        check3(f->processInput("research 0") && m.getResearchCount() == 1, "research 0");
        check3(f->processInput("status") && has(f->getLastResult(), "Станция"), "status");
        check3(f->processInput("status 1") && has(f->getLastResult(), "Модуль 1"), "status 1");
        check3(f->processInput("env deep") && m.getEnvironmentType() == "deep", "env deep");
        check3(f->processInput("undo") && m.getEnvironmentType() == "earth", "undo отменил смену окружения");
        check3(f->processInput("help") && has(f->getLastResult(), "activate") && has(f->getLastResult(), "deactivate")
               && has(f->getLastResult(), "move") && has(f->getLastResult(), "repair") && has(f->getLastResult(), "status")
               && has(f->getLastResult(), "energy") && has(f->getLastResult(), "research") && has(f->getLastResult(), "build")
               && has(f->getLastResult(), "exit"), "help показывает все основные команды");
        check3(f->isRunning(), "до exit программа работает");
        check3(f->processInput("exit") && !f->isRunning(), "exit останавливает программу");
    }

    std::cout << "-- StationFacade: ошибки ввода" << std::endl;
    {
        std::unique_ptr<StationFacade> f = makeFacade();
        StationMediator& m = *f->getMediator();
        f->processInput("build crew Каюта");
        int historySize = f->getHistory().getSize();

        check3(!f->processInput("fly 5") && has(f->getLastResult(), "неизвестная команда"), "неизвестная команда: false и сообщение");
        check3(f->processInput("") && f->processInput("   "), "пустая строка игнорируется без ошибки");
        check3(f->processInput("activate") && !f->wasLastSuccessful() && has(f->getLastResult(), "Использование: activate"), "activate без аргументов");
        check3(f->processInput("activate abc") && !f->wasLastSuccessful(), "activate abc");
        check3(f->processInput("activate 1 2") && !f->wasLastSuccessful(), "activate с лишним аргументом");
        check3(f->processInput("activate 0abc") && !f->wasLastSuccessful(), "activate 0abc (мусор после числа)");
        check3(!m.getCenter().getModule(0)->isActive(), "неверные аргументы: команда не выполнялась");
        check3(f->processInput("move 1") && !f->wasLastSuccessful() && has(f->getLastResult(), "Использование: move"), "move с одним аргументом");
        check3(f->processInput("energy 0") && !f->wasLastSuccessful(), "energy с одним аргументом");
        check3(f->processInput("energy 0 много") && !f->wasLastSuccessful(), "energy: процент не число");
        check3(f->processInput("build") && !f->wasLastSuccessful(), "build без аргументов");
        // ЛР4: изменено - имя стало необязательным, модуль получает имя по умолчанию crew_2 (раньше ожидалась ошибка)
        check3(f->processInput("build crew") && f->wasLastSuccessful() && m.getCenter().getModuleCount() == 2
               && m.getCenter().getModule(1)->getName() == "crew_2", "build без имени: имя по умолчанию");
        historySize++;      // ЛР4: эта команда выполнилась и попала в историю
        check3(f->processInput("status 1 2") && !f->wasLastSuccessful(), "status с двумя аргументами");
        check3(f->processInput("status x") && !f->wasLastSuccessful(), "status x");
        check3(f->processInput("damage") && !f->wasLastSuccessful(), "damage без аргументов");
        check3(f->processInput("damage 0 x") && !f->wasLastSuccessful(), "damage: урон не число");
        check3(f->processInput("env") && !f->wasLastSuccessful(), "env без аргументов");
        check3(f->processInput("undo now") && !f->wasLastSuccessful(), "undo с аргументом");
        check3(f->getHistory().getSize() == historySize, "ошибки ввода не меняют историю");

        check3(f->processInput("activate 5") && !f->wasLastSuccessful() && has(f->getLastResult(), "нет"), "несуществующий индекс: ошибка команды");
        check3(f->processInput("activate -1") && !f->wasLastSuccessful(), "отрицательный индекс: ошибка команды");
        check3(f->processInput("build tractor T") && !f->wasLastSuccessful(), "неизвестный тип при вводе");
        check3(f->processInput("env moon") && !f->wasLastSuccessful(), "env moon");
        check3(f->processInput("energy 0 101") && !f->wasLastSuccessful(), "energy 0 101");
        check3(f->processInput("energy 0 -5") && !f->wasLastSuccessful(), "energy 0 -5");
        check3(f->processInput("damage 0 0") && !f->wasLastSuccessful(), "damage 0 0");
        check3(f->processInput("damage 0 -4") && !f->wasLastSuccessful(), "damage 0 -4");
    }

    // ---------- Интеграция: сценарии и правила ----------
    std::cout << "-- Интеграция: правила станции" << std::endl;
    {
        // Ремонт и расчёт энергии (сценарий 2)
        std::unique_ptr<StationFacade> f = makeFacade();
        StationMediator& m = *f->getMediator();
        f->processInput("build solar П");
        f->processInput("build crew К");
        f->processInput("damage 0");
        check3(m.getModuleDurability(0) == 81, "damage 0: по умолчанию 30, с безопасностью 70 -> 19");
        check3(m.getCenter().getSafetyLevel() == 69, "повреждение снизило безопасность на 1");
        f->processInput("repair 0");
        check3(m.getModuleDurability(0) == 100 && m.getCenter().getEnergy() == 490, "repair 0: прочность 100, энергия 500 -> 490");
        f->processInput("energy 1 80");
        check3(m.getEnergyPercent(1) == 80 && m.getEnergyPercent(0) == 0, "energy 1 80: 80% второму модулю");
        f->processInput("energy 0 30");
        check3(!f->wasLastSuccessful() && m.getEnergyPercent(0) == 0, "80% + 30% > 100%: отказ");
        f->processInput("energy 0 20");
        check3(f->wasLastSuccessful() && m.getEnergySystem().getTotalPercent() == 100, "80% + 20% = 100%: можно");

        // Нехватка энергии на ремонт
        std::unique_ptr<StationFacade> poor = makeFacade(5);
        poor->processInput("build solar П");
        poor->getMediator()->getCenter().getModule(0)->getDurability().setValue(10);
        poor->processInput("repair 0");
        check3(!poor->wasLastSuccessful() && poor->getMediator()->getModuleDurability(0) == 10 && poor->getMediator()->getCenter().getEnergy() == 5,
               "ремонт без энергии: отказ, прочность и энергия не изменились");

        // Разрушение модуля
        std::unique_ptr<StationFacade> d = makeFacade();
        d->processInput("build solar П");
        d->processInput("build crew К");
        d->processInput("damage 0 1000");
        check3(d->wasLastSuccessful() && has(d->getLastResult(), "разрушен"), "damage 0 1000: модуль разрушен");
        check3(d->getMediator()->getCenter().getModuleCount() == 1 && d->getMediator()->getCenter().getModule(0)->getName() == "К",
               "разрушенный модуль убран со станции, индексы сдвинулись");
        check3(d->getMediator()->getCenter().getSafetyLevel() == 64, "безопасность упала на 1 (урон) + 5 (разрушение)");

        // Исследование и окружение (сценарий 3)
        std::unique_ptr<StationFacade> r = makeFacade();
        r->processInput("build biology Б");
        r->processInput("research 0");
        check3(r->getMediator()->getResearchPoints() == 67 && r->getMediator()->getCenter().getEnergy() == 470, "earth: 67 очков, потрачено 30 энергии");
        r->processInput("env deep");
        int deepEfficiency = r->getMediator()->getCenter().getModule(0)->getEfficiency();   // в глубоком космосе лаборатория получает урон и теряет эффективность
        r->processInput("research 0");
        check3(r->getMediator()->getResearchPoints() == 67 + deepEfficiency * 60 / 100, "deep: эффективность лаборатории * 60% окружения");
        r->processInput("env asteroid");
        int pointsBefore = r->getMediator()->getResearchPoints();
        int energyBefore = r->getMediator()->getCenter().getEnergy();
        r->processInput("research 0");
        check3(!r->wasLastSuccessful() && has(r->getLastResult(), "заблокирована"), "asteroid: исследование невозможно");
        check3(r->getMediator()->getResearchPoints() == pointsBefore && r->getMediator()->getCenter().getEnergy() == energyBefore,
               "при отказе очки и энергия не изменились");
        r->processInput("build physics Ф");
        r->processInput("activate 1");
        check3(!r->wasLastSuccessful() && !r->getMediator()->getCenter().getModule(1)->isActive(), "asteroid: новая лаборатория сразу заблокирована");
        r->processInput("env earth");
        int physicsEfficiency = r->getMediator()->getCenter().getModule(1)->getEfficiency();
        r->processInput("research 1");
        check3(r->wasLastSuccessful() && r->getMediator()->getResearchPoints() == pointsBefore + physicsEfficiency * 90 / 100, "earth снова: исследование физики, эффективность * 90%");

        // Исследование без энергии и без реактора
        std::unique_ptr<StationFacade> p = makeFacade(20);
        p->processInput("build biology Б");
        p->processInput("research 0");
        check3(!p->wasLastSuccessful() && has(p->getLastResult(), "нужно 30"), "энергии 20, нужно 30, реактора нет: отказ");
        check3(p->getMediator()->getCenter().getEnergy() == 20 && p->getMediator()->getResearchCount() == 0, "отказ: энергия и очки без изменений");
        check3(!p->getMediator()->getCenter().getModule(0)->isActive(), "отказ: лаборатория не включилась");

        // То же, но реактор помогает (сценарий 4)
        std::unique_ptr<StationFacade> h = makeFacade(20);
        h->processInput("build reactor Р");
        h->processInput("build biology Б");
        h->processInput("activate 0");
        h->processInput("research 1");
        check3(h->wasLastSuccessful() && h->getMediator()->getResearchCount() == 1, "энергии 20, нужно 30: реактор взял 10 кВт, исследование прошло");
        check3(h->getMediator()->getCenter().getEnergy() == 0 && h->getMediator()->getCenter().getModule(1)->getEnergy().getValue() == 20,
               "потрачено 20 энергии, нагрузка лаборатории стала 20");

        // Доля энергии ограничивает исследование
        std::unique_ptr<StationFacade> s = makeFacade(200);
        s->processInput("build biology Б");
        s->processInput("energy 0 10");
        s->processInput("research 0");
        check3(!s->wasLastSuccessful() && has(s->getLastResult(), "нужно 30 энергии, а доступно 20"), "доля 10% от 200 = 20 < 30: отказ");
        s->processInput("energy 0 30");
        s->processInput("research 0");
        check3(s->wasLastSuccessful() && s->getMediator()->getCenter().getEnergy() == 170, "доля 30% от 200 = 60 >= 30: исследование прошло");

        // Лимит модулей
        std::unique_ptr<StationFacade> small = makeFacade(500, 2);
        small->processInput("build solar А");
        small->processInput("build solar Б");
        small->processInput("build solar В");
        check3(!small->wasLastSuccessful() && small->getMediator()->getCenter().getModuleCount() == 2, "лимит модулей на станции соблюдается");

        // Перемещение: ошибки
        std::unique_ptr<StationFacade> mv = makeFacade();
        mv->processInput("build solar А");
        mv->processInput("build crew Б");
        mv->processInput("move 0 5");
        check3(!mv->wasLastSuccessful(), "move 0 5: такой позиции нет");
        mv->processInput("move 0 0");
        check3(!mv->wasLastSuccessful(), "move 0 0: модуль уже там");
        mv->processInput("move 0 1");
        check3(mv->wasLastSuccessful() && mv->getMediator()->getCenter().getModule(0)->getName() == "Б"
               && mv->getMediator()->getCenter().getModule(1)->getPosition() == 1, "move 0 1: порядок и позиции обновились");
    }

    // ---------- Владение объектами ----------
    std::cout << "-- Владение и присваивание ссылок" << std::endl;
    {
        std::unique_ptr<StationFacade> f = makeFacade();
        std::shared_ptr<StationMediator> a = f->getMediator();
        std::shared_ptr<StationMediator> b = a;          // вторая переменная - ещё одна ссылка на тот же объект, не копия
        check3(a.get() == b.get(), "присваивание shared_ptr: обе переменные указывают на один объект");
        b->getCenter().restoreEnergy(100);
        check3(a->getCenter().getEnergy() == 600 && f->getMediator()->getCenter().getEnergy() == 600, "изменение через одну ссылку видно через другие");
        check3(a.use_count() >= 3, "у посредника несколько владельцев: фасад и две переменные");

        // Команда переживает фасад: посредник остаётся жить, пока на него кто-то ссылается
        std::shared_ptr<Command> cmd;
        {
            std::unique_ptr<StationFacade> temp = makeFacade();
            temp->buildModule("solar", "П");
            cmd = std::make_shared<StatusCommand>(temp->getMediator());
        }
        cmd->execute();
        check3(cmd->isDone() && has(cmd->getResult(), "П"), "команда работает после уничтожения фасада (посредник жив)");

        // Модули и энергосистема посредником не владеют (обычные указатели), поэтому циклов из shared_ptr нет
        std::weak_ptr<StationMediator> watcher;
        {
            std::unique_ptr<StationFacade> temp = makeFacade();
            temp->buildModule("solar", "П");
            temp->activateModule(0);
            watcher = temp->getMediator();
            check3(!watcher.expired(), "пока фасад жив, посредник жив");
        }
        check3(watcher.expired(), "после уничтожения фасада и команд посредник освобождён (нет утечки через циклы)");
    }

    // ---------- Логирование ----------
    // ===== ЛР4: изменено =====
    // В ЛР4 ввод пользователя пишется от источника USER (одна запись на команду), а лишние записи фасада убраны,
    // поэтому ожидаемые числа записей другие, чем в ЛР3
    std::cout << "-- Логирование команд" << std::endl;
    {
        std::unique_ptr<StationFacade> f = makeFacade();
        int userBefore = LoggingProxy::getCount(LogSource::USER);
        int facadeBefore = LoggingProxy::getCount(LogSource::FACADE);
        int total = LoggingProxy::getCount();
        f->processInput("build solar П");
        check3(LoggingProxy::getCount(LogSource::USER) == userBefore + 1 && LoggingProxy::getCount(LogSource::FACADE) == facadeBefore,
               "build: одна запись от USER, фасад ничего не дублирует");
        check3(LoggingProxy::getCount() > total, "общий счётчик логов вырос");

        userBefore = LoggingProxy::getCount(LogSource::USER);
        f->processInput("fly");
        check3(LoggingProxy::getCount(LogSource::USER) == userBefore + 2, "неизвестная команда: ввод и ошибка залогированы");
        userBefore = LoggingProxy::getCount(LogSource::USER);
        f->processInput("");
        check3(LoggingProxy::getCount(LogSource::USER) == userBefore, "пустая строка не логируется");

        userBefore = LoggingProxy::getCount(LogSource::USER);
        int mediatorBefore = LoggingProxy::getCount(LogSource::MEDIATOR);
        f->processInput("activate 0");
        check3(LoggingProxy::getCount(LogSource::USER) == userBefore + 1, "activate: одна запись от USER");
        check3(LoggingProxy::getCount(LogSource::MEDIATOR) == mediatorBefore + 1, "activate: уведомление об активации от MEDIATOR");

        userBefore = LoggingProxy::getCount(LogSource::USER);
        f->processInput("undo");
        check3(LoggingProxy::getCount(LogSource::USER) == userBefore + 1, "undo: одна запись о вводе");

        userBefore = LoggingProxy::getCount(LogSource::USER);
        f->processInput("activate abc");
        check3(LoggingProxy::getCount(LogSource::USER) == userBefore + 2, "неверные аргументы: ввод и сообщение залогированы");
        check3(LoggingProxy::getSourceName(LogSource::USER) == "USER" && LoggingProxy::getSourceName(LogSource::MEDIATOR) == "MEDIATOR",
               "имена источников USER и MEDIATOR");
    }
    // ===== конец ЛР4 =====

    LoggingProxy::setEnabled(true);
    std::cout << std::endl << "Итого ЛР 3: пройдено " << passed3 << ", провалено " << failed3 << std::endl;
}

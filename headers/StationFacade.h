#pragma once
#include <memory>
#include <string>
#include "StationMediator.h"
#include "Command.h"
#include "CommandHistory.h"
#include "Handler.h"
#include "ILogger.h"  

class StationFacade
{
private:
    std::shared_ptr<StationMediator> mediator_;
    CommandHistory history_;
    std::shared_ptr<Handler> chain_;
    bool running_;
    bool outputEnabled_; 
    std::string lastResult_;
    bool lastSuccess_;

    std::shared_ptr<ILogger> logger_; 

    void buildChain();

public:
    StationFacade(const std::string& name = "Альфа", size_t maxModules = 10, int energy = 500, int oxygen = 80, int safetyLevel = 70);

    StationFacade(const StationFacade&) = delete;
    StationFacade& operator=(const StationFacade&) = delete;

    bool activateModule(int index);
    bool deactivateModule(int index);
    bool moveModule(int fromIndex, int toIndex);
    bool repairModule(int index);
    bool distributeEnergy(int index, int percent);
    bool startResearch(int index);
    bool buildModule(const std::string& type, const std::string& name);
    bool getStatus(int index = -1);

    bool setLogger(const std::string& type, const std::string& fileName = "");   
    bool setFormat(const std::string& type);
    bool listModules();     
    bool saveStation(const std::string& filename);     // ЛР5
    bool loadStation(const std::string& filename);     // ЛР5

    std::shared_ptr<ILogger> getLogger() const;
 
    bool executeCommand(const std::shared_ptr<Command>& cmd);
    bool undo();     

    bool processInput(const std::string& input);

    void showMessage(const std::string& message);
    void reportError(const std::string& message);

    bool isRunning() const;
    void stop();
    void setOutputEnabled(bool enabled);
    const std::string& getLastResult() const;
    bool wasLastSuccessful() const;

    std::shared_ptr<StationMediator> getMediator() const;
    const CommandHistory& getHistory() const;
};

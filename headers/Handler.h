#pragma once
#include <memory>
#include <string>
#include <vector>

class StationFacade;

class Handler
{
protected:
    std::shared_ptr<Handler> next_;
    StationFacade* facade_;      

    virtual std::string getKeyword() const = 0;
    virtual void process(const std::vector<std::string>& words) = 0;

    void showError(const std::string& usage); 

public:
    explicit Handler(StationFacade* facade);
    virtual ~Handler();

    void setNext(const std::shared_ptr<Handler>& next);
    bool handle(const std::string& cmd);

    static std::vector<std::string> splitWords(const std::string& line);

    static bool toInt(const std::string& text, int& number);
};

#pragma once
#include <string>
#include "StationMediator.h"

class StationSaver
{
public:
    void save(const StationMediator& station, const std::string& filename);
};

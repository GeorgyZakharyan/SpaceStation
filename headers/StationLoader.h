#pragma once
#include <string>
#include "StationMemento.h"

class StationLoader
{
public:

    StationMemento load(const std::string& filename);
};

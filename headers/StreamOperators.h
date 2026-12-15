#pragma once
#include <iostream>
#include <sstream>
#include <string>
#include "Module.h"
#include "CommandCenter.h"
#include "Station.h"

std::ostream& operator<<(std::ostream& out, const Module& module);
std::ostream& operator<<(std::ostream& out, const CommandCenter& center);
std::ostream& operator<<(std::ostream& out, const Station& station);

template <class T>
std::string toLogString(const T& object)
{
    std::ostringstream out;
    out << object;
    return out.str();
}

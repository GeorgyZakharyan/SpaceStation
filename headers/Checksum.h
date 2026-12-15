#pragma once
#include <string>

unsigned int calculateCrc32(const std::string& data);

std::string checksumToHex(unsigned int checksum);

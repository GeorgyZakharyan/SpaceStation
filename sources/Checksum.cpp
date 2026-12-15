#include <cstdio>
#include "Checksum.h"

unsigned int calculateCrc32(const std::string& data)
{
    unsigned int crc = 0xFFFFFFFFu;
    for (size_t i = 0; i < data.size(); i++)
    {
        crc = crc ^ (unsigned char)data[i];
        for (int bit = 0; bit < 8; bit++)
        {
            if (crc & 1u)
            {
                crc = (crc >> 1) ^ 0xEDB88320u;
            }
            else
            {
                crc = crc >> 1;
            }
        }
    }
    return crc ^ 0xFFFFFFFFu;
}

std::string checksumToHex(unsigned int checksum)
{
    char buffer[16];
    std::snprintf(buffer, sizeof(buffer), "%08X", checksum);
    return buffer;
}

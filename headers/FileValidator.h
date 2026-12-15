#pragma once
#include <istream>
#include <string>

struct SaveFileParts
{
    std::string signature;
    std::string versionText;
    std::string checksumText;
    std::string body;
};

class FileValidator
{
public:
    static bool readParts(std::istream& in, SaveFileParts& parts);

    static bool validateSignature(std::istream& in);   
    static bool validateVersion(std::istream& in);      
    static bool validateChecksum(std::istream& in);   
    static bool validateStructure(std::istream& in);   

    static bool validate(const std::string& filename, std::string& error);
    static bool validate(const std::string& filename);
};

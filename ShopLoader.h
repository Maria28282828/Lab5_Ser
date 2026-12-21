#pragma once
#include <string>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include "ShopSystem.h"
#include "ShopMemento.h"
#include "FileValidator.h"

class ShopLoader {
public:
    static ShopMemento load(const std::string& filename) {
        std::string realName = filename;
        if (realName.find('.') == std::string::npos) {
            realName += ".txt";
        }
        if (!FileValidator::validate(realName))
            throw std::runtime_error("Validation failed for " + realName);
        std::ifstream in(realName);
        if (!in.is_open()) throw std::runtime_error("Cannot open file for reading: " + realName);
        std::string sig, ver, cs;
        std::getline(in, sig);
        std::getline(in, ver);
        std::getline(in, cs);
        std::stringstream body;
        body << in.rdbuf();
        return ShopSystem::deserializeFromJson(body.str());
    }
};
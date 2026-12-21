#pragma once
#include <string>
#include <fstream>
#include <stdexcept>
#include "ShopSystem.h"
#include "FileValidator.h"

class ShopSaver {
public:
    static void save(const ShopSystem& system, const std::string& filename) {
        std::string realName = filename;
        if (realName.find('.') == std::string::npos) {
            realName += ".txt";
        }
        ShopMemento m = system.createMemento();
        std::string json = system.serializeToJson(m);
        unsigned int crc = FileValidator::crc32(json);
        std::ofstream out(realName);
        if (!out.is_open()) throw std::runtime_error("Cannot open file for writing: " + realName);
        out << "SHOP_SAVE_V1\n";
        out << "1\n";
        out << crc << "\n";
        out << json;
        out.close();
    }
};
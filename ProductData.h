#pragma once
#include <string>

struct ProductData {
    int id = 0;
    std::string name;
    std::string category;
    int price = 0;
    double weight = 0.0;
    std::string manufacturer = "unknown";
    std::string baseCharacteristics = "";
};
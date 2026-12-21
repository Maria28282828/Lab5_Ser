#pragma once
#include <string>

struct DiscountData {
    std::string type;
    int percent = 0;
    int cashbackRate = 0;
    bool isActive = false;
    std::string validUntil;
};
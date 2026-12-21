#pragma once
#include <string>

struct ShopSettingsData {
    int maxActiveOrders = 5;
    int warehouseLoadLimit = 100;
    std::string defaultDeliveryType = "courier";
    std::string region = "RU";
    double vatRate = 0.2;
};
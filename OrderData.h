#pragma once
#include <string>
#include <vector>
#include "OrderItemData.h"

struct OrderData {
    int id = 0;
    std::string customer;
    std::vector<OrderItemData> items;
    std::string status;
    std::string deliveryType;
    std::vector<std::string> appliedDiscounts;
    std::string createdAt;
};
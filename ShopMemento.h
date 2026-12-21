#pragma once
#include <vector>
#include <string>
#include "ProductData.h"
#include "WarehouseStockData.h"
#include "OrderData.h"
#include "DiscountData.h"
#include "ShopSettingsData.h"

struct ShopMemento {
    std::vector<ProductData> productsData;
    std::vector<WarehouseStockData> warehouseStock;
    std::vector<OrderData> ordersData;
    std::vector<DiscountData> activeDiscounts;
    ShopSettingsData shopSettings;
    int version = 1;
    unsigned int checksum = 0;

    const std::vector<ProductData>& getProductsData() const { return productsData; }
    const std::vector<WarehouseStockData>& getWarehouseStock() const { return warehouseStock; }
    const std::vector<OrderData>& getOrdersData() const { return ordersData; }
    const std::vector<DiscountData>& getActiveDiscounts() const { return activeDiscounts; }
    const ShopSettingsData& getShopSettings() const { return shopSettings; }
    int getVersion() const { return version; }
    unsigned int getChecksum() const { return checksum; }
};
#pragma once
#include <memory>
#include <vector>
#include <sstream>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <algorithm>
#include <cctype>
#include "Warehouse.h"
#include "OrderManager.h"
#include "ProductFactory.h"
#include "ShopMemento.h"
#include "ProductData.h"
#include "WarehouseStockData.h"
#include "OrderData.h"
#include "DiscountData.h"
#include "ShopSettingsData.h"
#include "IShopObserver.h"
#include "DiscountStrategies.h"
#include "TeaLeaf.h"
#include "Teaware.h"
#include "Packaging.h"

class ShopSystem {
public:
    ShopSystem(std::shared_ptr<OrderManager> manager,
               std::shared_ptr<Warehouse> warehouse,
               std::shared_ptr<ProductFactory> factory)
        : manager_(manager), warehouse_(warehouse), factory_(factory) {}

    ShopSystem(const ShopSystem&) = delete;
    ShopSystem& operator=(const ShopSystem&) = delete;
    ShopSystem(ShopSystem&&) = delete;
    ShopSystem& operator=(ShopSystem&&) = delete;

    void subscribe(IShopObserver* obs) { observers_.push_back(obs); }

    ShopMemento createMemento() const {
        ShopMemento m;
        for (auto it = warehouse_->begin(); it != warehouse_->end(); ++it) {
            Product* p = *it;
            ProductData pd;
            pd.id = p->getId();
            pd.name = p->getName();
            pd.category = p->getCategory();
            pd.price = p->getPrice().getValue();
            pd.weight = p->getWeight().getValue();
            pd.manufacturer = "unknown";
            pd.baseCharacteristics = "";
            m.productsData.push_back(pd);

            WarehouseStockData ws;
            ws.warehouseId = 1;
            ws.productId = p->getId();
            ws.quantity = p->getQuantity().getValue();
            m.warehouseStock.push_back(ws);
        }
        for (const auto& order : manager_->getAllOrders()) {
            OrderData od;
            od.id = order->getId();
            od.customer = order->getCustomer();
            switch (order->getStatus()) {
                case OrderStatus::Pending:   od.status = "pending"; break;
                case OrderStatus::Paid:      od.status = "paid"; break;
                case OrderStatus::Shipped:   od.status = "shipped"; break;
                case OrderStatus::Delivered: od.status = "delivered"; break;
                case OrderStatus::Cancelled: od.status = "cancelled"; break;
            }
            for (const auto& item : order->getItems()) {
                OrderItemData oi;
                oi.productId = item->getId();
                oi.quantity = item->getQuantity().getValue();
                oi.priceAtOrder = item->getPrice().getValue();
                od.items.push_back(oi);
            }
            od.deliveryType = "courier";
            m.ordersData.push_back(od);
        }
        m.activeDiscounts = activeDiscounts_;
        m.shopSettings = settings_;
        return m;
    }
    void restore(const ShopMemento& m) {
        manager_->clearAll();
        warehouse_->clearAll();

        for (size_t i = 0; i < m.productsData.size(); ++i) {
            const auto& pd = m.productsData[i];
            int qty = (i < m.warehouseStock.size()) ? m.warehouseStock[i].quantity : 0;
            auto p = createByCategory(pd.category, pd.name, pd.price, qty, pd.weight);
            warehouse_->addRestoredProduct(std::move(p));
        }

        for (const auto& od : m.ordersData) {
            auto order = std::make_shared<Order>(od.id, od.customer);
            for (const auto& oi : od.items) {
                std::string itemName = "Товар #" + std::to_string(oi.productId);
                std::string itemCat = "tea_leaf";
                double itemWeight = 0.1;
                for (const auto& pd : m.productsData) {
                    if (pd.id == oi.productId) {
                        itemName = pd.name;
                        itemCat = pd.category;
                        itemWeight = pd.weight;
                        break;
                    }
                }
                auto p = createByCategory(itemCat, itemName, static_cast<int>(oi.priceAtOrder), oi.quantity, itemWeight);
                order->addItem(std::shared_ptr<Product>(std::move(p)));
            }
            if (od.status == "paid") order->setStatus(OrderStatus::Paid);
            else if (od.status == "shipped") order->setStatus(OrderStatus::Shipped);
            else if (od.status == "delivered") order->setStatus(OrderStatus::Delivered);
            else if (od.status == "cancelled") order->setStatus(OrderStatus::Cancelled);
            manager_->addRestoredOrder(order);
        }

        activeDiscounts_ = m.activeDiscounts;
        settings_ = m.shopSettings;
        notifyObservers();
    }

    void notifyObservers() {
        for (auto* obs : observers_) obs->onShopRestored();
    }

    void activateDiscount(const std::string& type, int percent) {
        DiscountData d;
        d.type = type;
        d.percent = percent;
        d.isActive = true;
        activeDiscounts_.push_back(d);

        for (const auto& order : manager_->getAllOrders()) {
            if (order->getStatus() == OrderStatus::Pending) {
                if (type == "percent") order->applyDiscount(std::make_shared<PercentDiscount>(percent));
                else if (type == "cashback") order->applyDiscount(std::make_shared<CashbackDiscount>(percent));
                else if (type == "free_delivery") order->applyDiscount(std::make_shared<FreeDeliveryDiscount>());
                else if (type == "gift") order->applyDiscount(std::make_shared<GiftDiscount>());
            }
        }
    }

    const std::vector<DiscountData>& getActiveDiscounts() const { return activeDiscounts_; }

    static std::string serializeToJson(const ShopMemento& m) {
        std::stringstream ss;
        ss << "{\"version\":" << m.version
           << ",\"settings\":{\"maxActiveOrders\":" << m.shopSettings.maxActiveOrders
           << ",\"warehouseLoadLimit\":" << m.shopSettings.warehouseLoadLimit
           << ",\"defaultDeliveryType\":\"" << escapeJson(m.shopSettings.defaultDeliveryType) << "\""
           << ",\"region\":\"" << escapeJson(m.shopSettings.region) << "\""
           << ",\"vatRate\":" << m.shopSettings.vatRate << "},\"products\":[";
        for (size_t i = 0; i < m.productsData.size(); ++i) {
            if (i > 0) ss << ",";
            ss << "{\"id\":" << m.productsData[i].id << ",\"name\":\"" << escapeJson(m.productsData[i].name)
               << "\",\"category\":\"" << escapeJson(m.productsData[i].category)
               << "\",\"price\":" << m.productsData[i].price << ",\"weight\":" << m.productsData[i].weight << "}";
        }
        ss << "],\"stock\":[";
        for (size_t i = 0; i < m.warehouseStock.size(); ++i) {
            if (i > 0) ss << ",";
            ss << "{\"warehouseId\":" << m.warehouseStock[i].warehouseId
               << ",\"productId\":" << m.warehouseStock[i].productId << ",\"quantity\":" << m.warehouseStock[i].quantity << "}";
        }
        ss << "],\"orders\":[";
        for (size_t i = 0; i < m.ordersData.size(); ++i) {
            if (i > 0) ss << ",";
            ss << "{\"id\":" << m.ordersData[i].id << ",\"customer\":\"" << escapeJson(m.ordersData[i].customer)
               << "\",\"status\":\"" << escapeJson(m.ordersData[i].status) << "\",\"items\":[";
            for (size_t j = 0; j < m.ordersData[i].items.size(); ++j) {
                if (j > 0) ss << ",";
                ss << "{\"productId\":" << m.ordersData[i].items[j].productId
                   << ",\"quantity\":" << m.ordersData[i].items[j].quantity
                   << ",\"priceAtOrder\":" << m.ordersData[i].items[j].priceAtOrder << "}";
            }
            ss << "]}";
        }
        ss << "],\"discounts\":[";
        for (size_t i = 0; i < m.activeDiscounts.size(); ++i) {
            if (i > 0) ss << ",";
            ss << "{\"type\":\"" << escapeJson(m.activeDiscounts[i].type) << "\",\"percent\":" << m.activeDiscounts[i].percent
               << ",\"isActive\":" << (m.activeDiscounts[i].isActive ? "true" : "false") << "}";
        }
        ss << "]}";
        return ss.str();
    }

    static ShopMemento deserializeFromJson(const std::string& json) {
        ShopMemento m;
        size_t pos = json.find("\"version\":");
        if (pos != std::string::npos) m.version = std::stoi(extractNumber(json, pos + 10));
        std::string productsArr = extractArrayContent(json, "\"products\":[");
        if (!productsArr.empty()) m.productsData = parseProducts(productsArr);
        std::string stockArr = extractArrayContent(json, "\"stock\":[");
        if (!stockArr.empty()) m.warehouseStock = parseStock(stockArr);
        std::string ordersArr = extractArrayContent(json, "\"orders\":[");
        if (!ordersArr.empty()) m.ordersData = parseOrders(ordersArr);
        std::string discountsArr = extractArrayContent(json, "\"discounts\":[");
        if (!discountsArr.empty()) m.activeDiscounts = parseDiscounts(discountsArr);
        return m;
    }
private:
    std::shared_ptr<OrderManager> manager_;
    std::shared_ptr<Warehouse> warehouse_;
    std::shared_ptr<ProductFactory> factory_;
    std::vector<DiscountData> activeDiscounts_;
    ShopSettingsData settings_;
    std::vector<IShopObserver*> observers_;

    std::unique_ptr<Product> createByCategory(const std::string& cat, const std::string& name, int price, int qty, double weight) const {
        if (cat == "tea_leaf" || cat == "green_tea") return std::make_unique<GreenTea>(name, price, qty, weight);
        if (cat == "puer") return std::make_unique<Puer>(name, price, qty, weight);
        if (cat == "teaware" || cat == "teapot") return std::make_unique<Teapot>(name, price, qty, weight);
        if (cat == "cup") return std::make_unique<Cup>(name, price, qty, weight);
        if (cat == "packaging" || cat == "box") return std::make_unique<Box>(name, price, qty, weight);
        if (cat == "bag") return std::make_unique<Bag>(name, price, qty, weight);
        return factory_->createProduct(0, name, price, qty, weight);
    }

    static std::string escapeJson(const std::string& s) {
        std::string out;
        for (char c : s) {
            if (c == '"') out += "\\\"";
            else if (c == '\\') out += "\\\\";
            else out += c;
        }
        return out;
    }

    static size_t findMatchingDelimiter(const std::string& s, size_t openPos, char openCh, char closeCh) {
        int depth = 0;
        bool inQuotes = false;
        for (size_t i = openPos; i < s.size(); ++i) {
            if (s[i] == '"' && (i == 0 || s[i - 1] != '\\')) inQuotes = !inQuotes;
            if (inQuotes) continue;
            if (s[i] == openCh) depth++;
            else if (s[i] == closeCh) { if (--depth == 0) return i; }
        }
        return std::string::npos;
    }

    static std::string extractArrayContent(const std::string& json, const std::string& key) {
        size_t pos = json.find(key);
        if (pos == std::string::npos) return "";
        size_t openBracket = pos + key.size() - 1;
        size_t closeBracket = findMatchingDelimiter(json, openBracket, '[', ']');
        return (closeBracket == std::string::npos) ? "" : json.substr(openBracket + 1, closeBracket - openBracket - 1);
    }

    static std::string extractNumber(const std::string& s, size_t start) {
        while (start < s.size() && std::isspace(static_cast<unsigned char>(s[start]))) start++;
        size_t end = start;
        while (end < s.size() && (std::isdigit(static_cast<unsigned char>(s[end])) || s[end] == '-' || s[end] == '.')) end++;
        std::string res = s.substr(start, end - start);
        return res.empty() ? "0" : res;
    }

    static std::string extractString(const std::string& s, const std::string& key) {
        size_t pos = s.find(key);
        if (pos == std::string::npos) return "";
        pos = s.find("\"", pos + key.size());
        if (pos == std::string::npos) return "";
        size_t end = ++pos;
        while (end < s.size()) {
            if (s[end] == '"' && s[end - 1] != '\\') break;
            end++;
        }
        return (end >= s.size()) ? "" : s.substr(pos, end - pos);
    }

    static std::vector<ProductData> parseProducts(const std::string& arr) {
        std::vector<ProductData> result;
        size_t pos = 0;
        while ((pos = arr.find("{", pos)) != std::string::npos) {
            size_t end = findMatchingDelimiter(arr, pos, '{', '}');
            if (end == std::string::npos) break;
            std::string obj = arr.substr(pos, end - pos + 1);
            ProductData pd;
            pd.id = std::stoi(extractNumber(obj, obj.find("\"id\":") + 5));
            pd.name = extractString(obj, "\"name\":");
            pd.category = extractString(obj, "\"category\":");
            pd.price = static_cast<int>(std::stod(extractNumber(obj, obj.find("\"price\":") + 8)));
            pd.weight = std::stod(extractNumber(obj, obj.find("\"weight\":") + 9));
            result.push_back(pd);
            pos = end + 1;
        }
        return result;
    }

    static std::vector<WarehouseStockData> parseStock(const std::string& arr) {
        std::vector<WarehouseStockData> result;
        size_t pos = 0;
        while ((pos = arr.find("{", pos)) != std::string::npos) {
            size_t end = findMatchingDelimiter(arr, pos, '{', '}');
            if (end == std::string::npos) break;
            std::string obj = arr.substr(pos, end - pos + 1);
            WarehouseStockData ws{1, std::stoi(extractNumber(obj, obj.find("\"productId\":") + 12)),
                                  std::stoi(extractNumber(obj, obj.find("\"quantity\":") + 11))};
            result.push_back(ws);
            pos = end + 1;
        }
        return result;
    }

    static std::vector<OrderData> parseOrders(const std::string& arr) {
        std::vector<OrderData> result;
        size_t pos = 0;
        while ((pos = arr.find("{", pos)) != std::string::npos) {
            size_t end = findMatchingDelimiter(arr, pos, '{', '}');
            if (end == std::string::npos) break;
            std::string obj = arr.substr(pos, end - pos + 1);
            OrderData od;
            od.id = std::stoi(extractNumber(obj, obj.find("\"id\":") + 5));
            od.customer = extractString(obj, "\"customer\":");
            od.status = extractString(obj, "\"status\":");
            std::string itemsArr = extractArrayContent(obj, "\"items\":[");
            size_t ipos = 0;
            while ((ipos = itemsArr.find("{", ipos)) != std::string::npos) {
                size_t iend = findMatchingDelimiter(itemsArr, ipos, '{', '}');
                if (iend == std::string::npos) break;
                std::string iobj = itemsArr.substr(ipos, iend - ipos + 1);
                OrderItemData oi{std::stoi(extractNumber(iobj, iobj.find("\"productId\":") + 12)),
                                 std::stoi(extractNumber(iobj, iobj.find("\"quantity\":") + 11)),
                                 std::stod(extractNumber(iobj, iobj.find("\"priceAtOrder\":") + 15))};
                od.items.push_back(oi);
                ipos = iend + 1;
            }
            result.push_back(od);
            pos = end + 1;
        }
        return result;
    }

    static std::vector<DiscountData> parseDiscounts(const std::string& arr) {
        std::vector<DiscountData> result;
        size_t pos = 0;
        while ((pos = arr.find("{", pos)) != std::string::npos) {
            size_t end = findMatchingDelimiter(arr, pos, '{', '}');
            if (end == std::string::npos) break;
            std::string obj = arr.substr(pos, end - pos + 1);
            DiscountData dd;
            dd.type = extractString(obj, "\"type\":");
            dd.percent = std::stoi(extractNumber(obj, obj.find("\"percent\":") + 10));
            dd.isActive = obj.find("\"isActive\":true") != std::string::npos;
            result.push_back(dd);
            pos = end + 1;
        }
        return result;
    }
};

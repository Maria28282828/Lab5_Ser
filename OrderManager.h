#pragma once
#include <vector>
#include <string>
#include <memory>
#include <set>
#include <stdexcept>
#include "Order.h"
#include "IObserver.h"
#include "IShopObserver.h"
#include "ILogger.h"

class OrderManager : public IObserver, public IShopObserver {
private:
    std::vector<std::shared_ptr<Order>> orders_;
    std::set<std::string> customers_;
    double turnover_ = 0.0;
    int nextOrderId_ = 1;
    size_t maxActiveOrders_;
    std::shared_ptr<ILogger> logger_;

public:
    explicit OrderManager(size_t maxActiveOrders = 100)
        : maxActiveOrders_(maxActiveOrders) {}

    explicit OrderManager(std::shared_ptr<ILogger> logger, size_t maxActiveOrders = 100)
        : maxActiveOrders_(maxActiveOrders), logger_(logger) {}

    void setLogger(std::shared_ptr<ILogger> logger) {
        logger_ = logger;
    }

    std::shared_ptr<Order> createOrder(const std::string& customer) {
        if (customer.empty()) {
            throw std::invalid_argument("Ошибка: Имя клиента не может быть пустым!");
        }
        size_t activeCount = 0;
        for (const auto& o : orders_) {
            if (o->getStatus() == OrderStatus::Pending || o->getStatus() == OrderStatus::Paid) {
                activeCount++;
            }
        }
        if (activeCount >= maxActiveOrders_) {
            throw std::runtime_error("Ошибка: Превышен лимит активных заказов (" + std::to_string(maxActiveOrders_) + ")!");
        }

        auto newOrder = std::make_shared<Order>(nextOrderId_++, customer);
        newOrder->subscribe(this);
        orders_.push_back(newOrder);
        customers_.insert(customer);
        if (logger_) logger_->log(LogEvent("INFO", "ORDER", "Order created for " + customer));
        return newOrder;
    }

    std::shared_ptr<Order> findOrderById(int id) {
        for (auto& order : orders_) {
            if (order->getId() == id) {
                return order;
            }
        }
        return nullptr;
    }

    std::vector<std::shared_ptr<Order>> getAllOrders() const {
        return orders_;
    }

    void onOrderEvent(const OrderEvent& event) override {
        if (event.newStatus == OrderStatus::Paid && event.oldStatus == OrderStatus::Pending) {
            for (const auto& order : orders_) {
                if (order->getId() == event.orderId) {
                    turnover_ += order->getTotalPrice();
                    if (logger_) logger_->log(LogEvent("INFO", "ORDER", "Order #" + std::to_string(event.orderId) + " paid"));
                    break;
                }
            }
        }
        else if (event.newStatus == OrderStatus::Cancelled &&
                (event.oldStatus == OrderStatus::Paid || event.oldStatus == OrderStatus::Shipped)) {
            for (const auto& order : orders_) {
                if (order->getId() == event.orderId) {
                    turnover_ -= order->getTotalPrice();
                    if (logger_) logger_->log(LogEvent("WARNING", "ORDER", "Order #" + std::to_string(event.orderId) + " cancelled"));
                    break;
                }
            }
        }
    }

    void onShopRestored() override {
        if (logger_) {
            logger_->log(LogEvent("INFO", "ORDER", "Shop restored; orders reloaded"));
        }
    }

    double getTurnover() const { return turnover_; }
    size_t getCustomerCount() const { return customers_.size(); }

    void clearAll() {
        orders_.clear();
        customers_.clear();
        turnover_ = 0.0;
        nextOrderId_ = 1;
    }

    void addRestoredOrder(std::shared_ptr<Order> order) {
        orders_.push_back(order);
        customers_.insert(order->getCustomer());
        order->subscribe(this);
        if (order->getId() >= nextOrderId_) nextOrderId_ = order->getId() + 1;
        if (order->getStatus() == OrderStatus::Paid ||
            order->getStatus() == OrderStatus::Shipped ||
            order->getStatus() == OrderStatus::Delivered) {
            turnover_ += order->getTotalPrice();
        }
    }
};

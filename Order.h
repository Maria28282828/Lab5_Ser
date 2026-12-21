#pragma once
#include <string>
#include <vector>
#include <memory>
#include <ostream>
#include <algorithm>
#include "Product.h"
#include "IObservable.h"
#include "OrderStatus.h"
#include "Discount.h"
#include "Delivery.h"

class Order : public IObservable {
private:
    int id_;
    std::string customer_;
    std::vector<std::shared_ptr<Product>> items_;
    OrderStatus status_;
    std::shared_ptr<Delivery> delivery_;
    std::vector<std::shared_ptr<Discount>> discounts_;

public:
    Order(int id, const std::string& customer)
        : id_(id), customer_(customer), status_(OrderStatus::Pending) {}

    int getId() const { return id_; }
    std::string getCustomer() const { return customer_; }
    OrderStatus getStatus() const { return status_; }

    const std::vector<std::shared_ptr<Product>>& getItems() const {
        return items_;
    }

    void addItem(std::shared_ptr<Product> product) {
        items_.push_back(product);
    }

    void removeItem(int itemId) {
        for (auto it = items_.begin(); it != items_.end(); ++it) {
            if ((*it)->getId() == itemId) {
                items_.erase(it);
                return;
            }
        }
    }

    std::shared_ptr<Product> findItemById(int itemId) {
        for (auto& item : items_) {
            if (item->getId() == itemId) return item;
        }
        return nullptr;
    }

    double getTotalWeight() const {
        double total = 0;
        for (const auto& item : items_) {
            total += item->getWeight().getValue() * item->getQuantity().getValue();
        }
        return total;
    }

    double getTotalPrice() const {
        double subtotal = 0.0;
        for (const auto& item : items_) {
            subtotal += item->getPrice().getValue() * item->getQuantity().getValue();
        }
        for (const auto& d : discounts_) {
            subtotal = d->applyToSubtotal(subtotal);
        }

        double deliveryCost = 0.0;
        if (delivery_) {
            double cost = delivery_->getCost(*this);
            if (cost > 0.0) deliveryCost = cost;
            for (const auto& d : discounts_) {
                deliveryCost = d->applyToDelivery(deliveryCost);
            }
        }
        return std::max(0.0, subtotal + deliveryCost);
    }

    void setStatus(OrderStatus newStatus) {
        if (status_ != newStatus) {
            OrderStatus oldStatus = status_;
            status_ = newStatus;
            OrderEvent event(id_, oldStatus, newStatus, 0);
            notify(event);
        }
    }

    void setDelivery(std::shared_ptr<Delivery> d) { delivery_ = d; }
    std::shared_ptr<Delivery> getDelivery() const { return delivery_; }

    void applyDiscount(std::shared_ptr<Discount> d) {
        discounts_.push_back(d);
        d->apply(*this);
    }
};

inline Order& operator+(Order& order, const std::shared_ptr<Discount>& discount) {
    order.applyDiscount(discount);
    return order;
}

inline Order& operator<<(const std::shared_ptr<Delivery>& delivery, Order& order) {
    order.setDelivery(delivery);
    return order;
}

inline std::ostream& operator<<(std::ostream& os, const Order& order) {
    os << "Заказ ID: " << order.getId()
       << " Клиент: " << order.getCustomer()
       << " Статус: ";

    switch(order.getStatus()) {
        case OrderStatus::Pending: os << "Ожидает оплаты"; break;
        case OrderStatus::Paid: os << "Оплачен"; break;
        case OrderStatus::Shipped: os << "Отправлен"; break;
        case OrderStatus::Delivered: os << "Доставлен"; break;
        case OrderStatus::Cancelled: os << "Отменен"; break;
    }
    os << " Стоимость: " << order.getTotalPrice() << " руб.";
    return os;
}

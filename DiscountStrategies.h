#pragma once
#include "Discount.h"
#include "Order.h"
#include "Teaware.h"
#include <iostream>
#include <memory>

class PercentDiscount : public Discount {
    int percent_;
public:
    explicit PercentDiscount(int percent = 10) : percent_(percent) {}

    void apply(Order& order) override {
        std::cout << "Применена скидка " << percent_ << "% на заказ " << order.getId() << "\n";
    }
    double applyToSubtotal(double subtotal) const override {
        return subtotal * (100.0 - percent_) / 100.0;
    }
};

class CashbackDiscount : public Discount {
    int percent_;
public:
    explicit CashbackDiscount(int percent = 5) : percent_(percent) {}

    void apply(Order& order) override {
        std::cout << "Начислен кэшбэк " << percent_ << "% за заказ " << order.getId() << "\n";
    }
};

class FreeDeliveryDiscount : public Discount {
public:
    void apply(Order& order) override {
        std::cout << "Доставка для заказа " << order.getId() << " стала бесплатной!\n";
    }
    double applyToDelivery(double) const override {
        return 0.0;
    }
};

class GiftDiscount : public Discount {
public:
    void apply(Order& order) override {
        order.addItem(std::make_shared<Cup>("Подарочная кружка", 0, 1, 0.2));
        std::cout << "К заказу " << order.getId() << " добавлен подарок: Кружка!\n";
    }
};

#pragma once
class Order;

class Discount {
public:
    virtual ~Discount() = default;
    virtual void apply(Order& order) = 0;
    virtual double applyToSubtotal(double subtotal) const { return subtotal; }
    virtual double applyToDelivery(double deliveryCost) const { return deliveryCost; }
};

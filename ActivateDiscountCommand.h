#pragma once
#include <memory>
#include <string>
#include "Command.h"
#include "ShopFacade.h"

class ActivateDiscountCommand : public Command {
    std::shared_ptr<ShopFacade> facade_;
    std::string type_;
    int percent_;
public:
    ActivateDiscountCommand(std::shared_ptr<ShopFacade> f, const std::string& type, int percent)
        : facade_(f), type_(type), percent_(percent) {}
    void execute() override { facade_->activateDiscount(type_, percent_); }
};
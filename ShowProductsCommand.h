#pragma once
#include <memory>
#include "Command.h"
#include "ShopFacade.h"

class ShowProductsCommand : public Command {
    std::shared_ptr<ShopFacade> facade_;
public:
    ShowProductsCommand(std::shared_ptr<ShopFacade> f) : facade_(f) {}
    void execute() override { facade_->showProducts(); }
};
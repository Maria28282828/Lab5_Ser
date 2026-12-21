#pragma once
#include <string>
#include <memory>
#include "Command.h"
#include "ShopFacade.h"

class LoadShopCommand : public Command {
    std::shared_ptr<ShopFacade> facade_;
    std::string filename_;
public:
    LoadShopCommand(std::shared_ptr<ShopFacade> f, const std::string& filename) : facade_(f), filename_(filename) {}
    void execute() override { facade_->loadShop(filename_); }
};
#pragma once
#include <string>
#include <memory>
#include "Command.h"
#include "ShopFacade.h"

class SaveShopCommand : public Command {
    std::shared_ptr<ShopFacade> facade_;
    std::string filename_;
public:
    SaveShopCommand(std::shared_ptr<ShopFacade> f, const std::string& filename) : facade_(f), filename_(filename) {}
    void execute() override { facade_->saveShop(filename_); }
};
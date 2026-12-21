#pragma once
#include "Handler.h"
#include "LoadShopCommand.h"

class LoadShopHandler : public Handler {
public:
    LoadShopHandler(std::shared_ptr<ShopFacade> f) : Handler(f) {}
    bool handle(const std::vector<std::string>& t) override {
        if (t.size() >= 2 && t[0] == "load") {
            auto cmd = std::make_shared<LoadShopCommand>(facade_, t[1]);
            cmd->execute();
            return true;
        }
        if (next_) return next_->handle(t);
        return false;
    }
};
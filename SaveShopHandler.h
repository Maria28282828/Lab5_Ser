#pragma once
#include "Handler.h"
#include "SaveShopCommand.h"

class SaveShopHandler : public Handler {
public:
    SaveShopHandler(std::shared_ptr<ShopFacade> f) : Handler(f) {}
    bool handle(const std::vector<std::string>& t) override {
        if (t.size() >= 2 && t[0] == "save") {
            auto cmd = std::make_shared<SaveShopCommand>(facade_, t[1]);
            cmd->execute();
            return true;
        }
        if (next_) return next_->handle(t);
        return false;
    }
};
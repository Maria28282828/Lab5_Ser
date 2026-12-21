#pragma once
#include "Handler.h"
#include "ShowProductsCommand.h"

class ShowProductsHandler : public Handler {
public:
    ShowProductsHandler(std::shared_ptr<ShopFacade> f) : Handler(f) {}
    bool handle(const std::vector<std::string>& t) override {
        if (t.size() >= 2 && t[0] == "show" && t[1] == "products") {
            auto cmd = std::make_shared<ShowProductsCommand>(facade_);
            cmd->execute();
            return true;
        }
        if (next_) return next_->handle(t);
        return false;
    }
};
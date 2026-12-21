#pragma once
#include "Handler.h"
#include "ActivateDiscountCommand.h"

class ActivateDiscountHandler : public Handler {
public:
    ActivateDiscountHandler(std::shared_ptr<ShopFacade> f) : Handler(f) {}
    bool handle(const std::vector<std::string>& t) override {
        if (t.size() >= 4 && t[0] == "activate" && t[1] == "discount") {
            try {
                std::string type = t[2];
                int percent = std::stoi(t[3]);
                auto cmd = std::make_shared<ActivateDiscountCommand>(facade_, type, percent);
                cmd->execute();
            } catch (const std::exception&) {
                std::cout << "Ошибка: некорректный процент скидки!\n";
            }
            return true;
        }
        return Handler::handle(t);
    }
};

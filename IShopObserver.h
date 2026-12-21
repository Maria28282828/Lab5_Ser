#pragma once

class IShopObserver {
public:
    virtual ~IShopObserver() = default;
    virtual void onShopRestored() = 0;
};
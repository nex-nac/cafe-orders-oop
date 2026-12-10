#pragma once

#include "cafe/MenuItem.h"
#include <memory>
#include <string>

namespace cafe {
//фабричный метод подкласс решает, какой MenuItem создать
class MenuFactory {
public:
    virtual ~MenuFactory() = default;
    virtual std::shared_ptr<const MenuItem> create(
        std::string name, int price, int size) const = 0;
};

class DishFactory final : public MenuFactory {
public:
    std::shared_ptr<const MenuItem> create(
        std::string name, int price, int grams) const override;
};

class DrinkFactory final : public MenuFactory {
public:
    std::shared_ptr<const MenuItem> create(
        std::string name, int price, int milliliters) const override;
};

} //namespace cafe

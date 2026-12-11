#pragma once

#include <string>

namespace cafe {
//базовый класс для двух видов позиций меню.
class MenuItem {
public:
    MenuItem(std::string name, int price);
    virtual ~MenuItem() = default;

    const std::string& name() const { return name_; }
    int price() const { return price_; } //цена в целых рублях
    virtual std::string description() const = 0;

private:
    std::string name_;
    int price_;
};

class Dish final : public MenuItem {
public:
    Dish(std::string name, int price, int grams);
    std::string description() const override;

private:
    int grams_;
};

class Drink final : public MenuItem {
public:
    Drink(std::string name, int price, int milliliters);
    std::string description() const override;

private:
    int milliliters_;
};

} //namespace cafe

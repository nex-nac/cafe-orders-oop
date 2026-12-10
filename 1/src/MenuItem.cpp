#include "cafe/MenuItem.h"

#include <stdexcept>
#include <utility>
namespace cafe {

MenuItem::MenuItem(std::string name, int price)
    : name_(std::move(name)), price_(price) {
    if (name_.empty() || price <= 0) {
        throw std::invalid_argument("Название и цена должны быть положительными");
    }
}

Dish::Dish(std::string name, int price, int grams)
    : MenuItem(std::move(name), price), grams_(grams) {
    if (grams <= 0) throw std::invalid_argument("Масса блюда должна быть положительной");
}

std::string Dish::description() const {
    return "Блюдо, " + std::to_string(grams_) + " г";
}

Drink::Drink(std::string name, int price, int milliliters)
    : MenuItem(std::move(name), price), milliliters_(milliliters) {
    if (milliliters_ <= 0) throw std::invalid_argument("Объём напитка должен быть положительным");
}

std::string Drink::description() const {
    return "Напиток, " + std::to_string(milliliters_) + " мл";
}

} //namespace cafe

#include "cafe/MenuFactory.h"
#include <utility>

namespace cafe {

std::shared_ptr<const MenuItem> DishFactory::create(
    std::string name, int price, int grams) const {
    return std::make_shared<Dish>(std::move(name), price, grams);
}
std::shared_ptr<const MenuItem> DrinkFactory::create(
    std::string name, int price, int milliliters) const {
    return std::make_shared<Drink>(std::move(name), price, milliliters);
}

} //namespace cafe

#include "cafe/MenuFactory.h"
#include <cassert>
#include <stdexcept>

int main() {
    cafe::DishFactory dishes;
    cafe::DrinkFactory drinks;
    const auto dish = dishes.create("Паста", 350, 280);
    const auto drink = drinks.create("Чай", 100, 250);
    assert(dish->price() == 350);
    assert(dish->description() == "Блюдо, 280 г");
    assert(drink->description() == "Напиток, 250 мл");
    bool rejected = false;
    try { dishes.create("", 350, 280); }
    catch (const std::invalid_argument&) { rejected = true; }
    assert(rejected);
}

#include "cafe/MenuFactory.h"
#include "cafe/Order.h"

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

    cafe::Order order(1);
    order.add(dish, 2);
    order.add(drink, 1);
    order.add(dish, 1);
    assert(order.lines().size() == 2);
    assert(order.subtotal() == 1150);

    cafe::NoDiscount none;
    cafe::PercentDiscount student(10, "Студенческая 10%");
    assert(order.total(none) == 1150);
    assert(order.discount(student) == 115);
    assert(order.total(student) == 1035);
    order.remove(1);
    assert(order.subtotal() == 1050);

    rejected = false;
    try { order.add(dish, 99); }
    catch (const std::invalid_argument&) { rejected = true; }
    assert(rejected);
}

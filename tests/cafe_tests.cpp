#include "cafe/MenuFactory.h"
#include "cafe/Catalog.h"
#include "cafe/Order.h"
#include "cafe/OrderBook.h"
#include "cafe/Receipt.h"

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

    const auto catalog = cafe::makeCatalog();
    assert(catalog.size() == 8);
    assert(catalog[0]->description().find("Блюдо") == 0);
    assert(catalog[4]->description().find("Напиток") == 0);

    cafe::Order receiptOrder(3);
    receiptOrder.add(catalog[0], 2);
    receiptOrder.add(catalog[4], 1);
    receiptOrder.setDiscount(std::make_shared<cafe::PercentDiscount>(10, "Студенческая 10%"));
    const std::string receipt = cafe::makeReceipt(receiptOrder);
    assert(receipt.find("ЧЕК №3") != std::string::npos);
    assert(receipt.find("Сумма: 940 руб.") != std::string::npos);
    assert(receipt.find("ИТОГО: 846 руб.") != std::string::npos);

    cafe::OrderBook book;
    cafe::Order& order = book.create();
    assert(book.find(1) == &order);
    assert(book.find(2) == nullptr);
    assert(order.status() == cafe::OrderStatus::New);
    order.add(dish, 2);
    order.add(drink, 1);
    order.add(dish, 1);
    assert(order.lines().size() == 2);
    assert(order.subtotal() == 1150);

    assert(order.total() == 1150);
    order.setDiscount(std::make_shared<cafe::PercentDiscount>(10, "Студенческая 10%"));
    assert(order.discount() == 115);
    assert(order.total() == 1035);
    order.remove(1);
    assert(order.subtotal() == 1050);

    rejected = false;
    try { order.add(dish, 99); }
    catch (const std::invalid_argument&) { rejected = true; }
    assert(rejected);

    order.advanceStatus();
    assert(order.status() == cafe::OrderStatus::Preparing);
    assert(cafe::statusName(order.status()) == "Готовится");
    rejected = false;
    try { order.add(drink, 1); }
    catch (const std::logic_error&) { rejected = true; }
    assert(rejected);
    order.advanceStatus();
    order.advanceStatus();
    assert(order.status() == cafe::OrderStatus::Completed);
    rejected = false;
    try { order.advanceStatus(); }
    catch (const std::logic_error&) { rejected = true; }
    assert(rejected);

    cafe::Order& empty = book.create();
    rejected = false;
    try { empty.advanceStatus(); }
    catch (const std::logic_error&) { rejected = true; }
    assert(rejected);
}

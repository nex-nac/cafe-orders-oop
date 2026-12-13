#include "cafe/MenuFactory.h"
#include "cafe/Catalog.h"
#include "cafe/Order.h"
#include "cafe/OrderBook.h"
#include "cafe/Receipt.h"

#include <filesystem>
#include <fstream>
#include <stdexcept>

#define CHECK(condition) do { \
    if (!(condition)) throw std::runtime_error("Failed: " #condition); \
} while (false)

int main() {
    cafe::DishFactory dishes;
    cafe::DrinkFactory drinks;
    const auto dish = dishes.create("Паста", 350, 280);
    const auto drink = drinks.create("Чай", 100, 250);

    CHECK(dish->price() == 350);
    CHECK(dish->description() == "Блюдо, 280 г");
    CHECK(drink->description() == "Напиток, 250 мл");

    bool rejected = false;
    try { dishes.create("", 350, 280); }
    catch (const std::invalid_argument&) { rejected = true; }
    CHECK(rejected);

    const auto catalog = cafe::makeCatalog();
    CHECK(catalog.size() == 8);
    CHECK(catalog[0]->description().find("Блюдо") == 0);
    CHECK(catalog[4]->description().find("Напиток") == 0);

    cafe::Order receiptOrder(3);
    receiptOrder.add(catalog[0], 2);
    receiptOrder.add(catalog[4], 1);
    receiptOrder.setDiscount(std::make_shared<cafe::PercentDiscount>(10, "Студенческая 10%"));
    const std::string receipt = cafe::makeReceipt(receiptOrder);
    CHECK(receipt.find("ЧЕК №3") != std::string::npos);
    CHECK(receipt.find("Сумма: 940 руб.") != std::string::npos);
    CHECK(receipt.find("ИТОГО: 846 руб.") != std::string::npos);

    cafe::OrderBook book;
    cafe::Order& order = book.create();
    CHECK(book.find(1) == &order);
    CHECK(book.find(2) == nullptr);
    CHECK(order.status() == cafe::OrderStatus::New);
    order.add(dish, 2);
    order.add(drink, 1);
    order.add(dish, 1);
    CHECK(order.lines().size() == 2);
    CHECK(order.subtotal() == 1150);

    CHECK(order.total() == 1150);
    order.setDiscount(std::make_shared<cafe::PercentDiscount>(10, "Студенческая 10%"));
    CHECK(order.discount() == 115);
    CHECK(order.total() == 1035);
    order.remove(1);
    CHECK(order.subtotal() == 1050);

    rejected = false;
    try { order.add(dish, 99); }
    catch (const std::invalid_argument&) { rejected = true; }
    CHECK(rejected);

    order.advanceStatus();
    CHECK(order.status() == cafe::OrderStatus::Preparing);
    CHECK(cafe::statusName(order.status()) == "Готовится");
    rejected = false;
    try { order.add(drink, 1); }
    catch (const std::logic_error&) { rejected = true; }
    CHECK(rejected);
    order.advanceStatus();
    order.advanceStatus();
    CHECK(order.status() == cafe::OrderStatus::Completed);
    rejected = false;
    try { order.advanceStatus(); }
    catch (const std::logic_error&) { rejected = true; }
    CHECK(rejected);

    cafe::Order& empty = book.create();
    rejected = false;
    try { empty.advanceStatus(); }
    catch (const std::logic_error&) { rejected = true; }
    CHECK(rejected);

    //новая книга должна прочитать данные, записанные предыдущей книгой
    const auto file = std::filesystem::path("test_orders.txt");
    std::filesystem::remove(file);
    cafe::OrderBook saved;
    cafe::Order& first = saved.create();
    first.add(catalog[0], 2);
    first.add(catalog[4], 1);
    first.setDiscount(std::make_shared<cafe::PercentDiscount>(10, "Студенческая 10%"));
    first.advanceStatus();
    first.advanceStatus();
    cafe::Order& second = saved.create();
    second.add(catalog[1], 3);
    saved.save(file.string(), catalog);

    cafe::OrderBook loaded;
    loaded.load(file.string(), catalog);
    CHECK(loaded.orders().size() == 2);
    CHECK(loaded.find(1)->status() == cafe::OrderStatus::Ready);
    CHECK(loaded.find(1)->discountPercent() == 10);
    CHECK(loaded.find(1)->lines()[0].quantity == 2);
    CHECK(loaded.find(1)->total() == first.total());
    CHECK(loaded.find(2)->lines()[0].quantity == 3);
    CHECK(loaded.create().id() == 3);
    loaded.save(file.string(), catalog); //повторная запись заменяет прежнюю версию файла
    cafe::OrderBook reopened;
    reopened.load(file.string(), catalog);
    CHECK(reopened.orders().size() == 3);
    CHECK(reopened.create().id() == 4);
    std::filesystem::remove(file);

    const auto broken = std::filesystem::path("broken_orders.txt");
    { std::ofstream out(broken); out << "неверный формат"; }
    rejected = false;
    try { loaded.load(broken.string(), catalog); }
    catch (const std::runtime_error&) { rejected = true; }
    CHECK(rejected);
    CHECK(loaded.orders().size() == 3); //ошибка чтения не стирает открытые заказы
    std::filesystem::remove(broken);

    //новая цена в меню не меняет уже оформленный заказ
    const auto menuFile = std::filesystem::path("test_menu.txt");
    const auto historyFile = std::filesystem::path("test_menu_orders.txt");
    std::filesystem::remove(menuFile);
    std::filesystem::remove(historyFile);
    cafe::Catalog editable;
    cafe::OrderBook history;
    cafe::Order& oldOrder = history.create();
    oldOrder.add(editable.items()[0], 1);
    editable.replace(0, false, "Паста новая", 490, 300);
    CHECK(!editable.entry(0).active);
    CHECK(editable.entry(editable.size() - 1).active);
    CHECK(oldOrder.total() == 390);
    cafe::Order& newOrder = history.create();
    newOrder.add(editable.items().back(), 1);
    newOrder.setDiscount(std::make_shared<cafe::PercentDiscount>(17, "Своя 17%"));
    CHECK(newOrder.total() == 407);
    editable.deactivate(1);
    editable.save(menuFile.string());
    history.save(historyFile.string(), editable.items());

    cafe::Catalog reopenedMenu;
    reopenedMenu.load(menuFile.string());
    cafe::OrderBook reopenedHistory;
    reopenedHistory.load(historyFile.string(), reopenedMenu.items());
    CHECK(reopenedMenu.size() == editable.size());
    CHECK(!reopenedMenu.entry(0).active);
    CHECK(!reopenedMenu.entry(1).active);
    CHECK(reopenedHistory.find(1)->total() == 390);
    CHECK(reopenedHistory.find(2)->total() == 407);
    CHECK(reopenedHistory.find(2)->discountPercent() == 17);
    std::filesystem::remove(menuFile);
    std::filesystem::remove(historyFile);
}

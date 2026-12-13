#include "cafe/Catalog.h"
#include "cafe/OrderBook.h"
#include "cafe/Receipt.h"

#include <iostream>
#include <memory>
#include <stdexcept>

int main(int argc, char* argv[]) {
    const std::string path = argc > 1 ? argv[1] : "cafe_orders.txt";
    try {
        cafe::OrderBook book;
        const auto catalog = cafe::makeCatalog();
        book.load(path, catalog);
        if (book.orders().empty()) {
            cafe::Order& order = book.create();
            order.add(catalog[0], 2);
            order.add(catalog[5], 1);
            order.setDiscount(std::make_shared<cafe::PercentDiscount>(10, "Студенческая 10%"));
            order.advanceStatus();
            order.advanceStatus();
            book.save(path, catalog);
            std::cout << "Создан и сохранён заказ\n";
        } else {
            std::cout << "Загружены заказы из файла\n";
        }
        for (const auto& order : book.orders()) {
            if (!order.lines().empty()) std::cout << cafe::makeReceipt(order);
        }
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}

#include "cafe/Catalog.h"
#include "cafe/OrderBook.h"
#include "cafe/Receipt.h"

#include <iostream>
#include <memory>

int main() {
    cafe::OrderBook book;
    const auto catalog = cafe::makeCatalog();
    cafe::Order& order = book.create();
    order.add(catalog[0], 2);
    order.add(catalog[5], 1);
    order.setDiscount(std::make_shared<cafe::PercentDiscount>(10, "Студенческая 10%"));
    order.advanceStatus();
    order.advanceStatus();
    std::cout << cafe::makeReceipt(order);
}

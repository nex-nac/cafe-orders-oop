#pragma once

#include "cafe/Order.h"

#include <deque>

namespace cafe {

class OrderBook {
public:
    Order& create();
    Order* find(int id);
    const std::deque<Order>& orders() const { return orders_; }

private:
    std::deque<Order> orders_;
    int nextId_ = 1;
};

} //namespace cafe

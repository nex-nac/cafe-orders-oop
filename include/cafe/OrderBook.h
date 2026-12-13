#pragma once

#include "cafe/Order.h"

#include <deque>
#include <memory>
#include <string>
#include <vector>

namespace cafe {

class OrderBook {
public:
    Order& create();
    Order* find(int id);
    const std::deque<Order>& orders() const { return orders_; }
    void save(const std::string& path,
              const std::vector<std::shared_ptr<const MenuItem>>& catalog) const;
    void load(const std::string& path,
              const std::vector<std::shared_ptr<const MenuItem>>& catalog);

private:
    std::deque<Order> orders_;
    int nextId_ = 1;
};

} //namespace cafe

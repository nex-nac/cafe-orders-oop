#include "cafe/OrderBook.h"

#include <algorithm>

namespace cafe {

Order& OrderBook::create() {
    orders_.emplace_back(nextId_++);
    return orders_.back();
}

Order* OrderBook::find(int id) {
    const auto it = std::find_if(orders_.begin(), orders_.end(),
        [id](const Order& order) { return order.id() == id; });
    return it == orders_.end() ? nullptr : &*it;
}

} //namespace cafe

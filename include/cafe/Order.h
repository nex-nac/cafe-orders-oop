#pragma once

#include "cafe/Discount.h"
#include "cafe/MenuItem.h"

#include <cstddef>
#include <memory>
#include <vector>

namespace cafe {

struct OrderLine {
    std::shared_ptr<const MenuItem> item;
    int quantity;
    int cost() const { return item->price() * quantity; }
};
class Order {
public:
    explicit Order(int id);
    int id() const { return id_; }
    const std::vector<OrderLine>& lines() const { return lines_; }

    void add(std::shared_ptr<const MenuItem> item, int quantity);
    void remove(std::size_t index);
    int subtotal() const;
    int discount(const Discount& strategy) const;
    int total(const Discount& strategy) const;

private:
    int id_;
    std::vector<OrderLine> lines_;
};

} //namespace cafe

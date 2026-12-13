#pragma once

#include "cafe/Discount.h"
#include "cafe/MenuItem.h"

#include <cstddef>
#include <memory>
#include <string>
#include <vector>

namespace cafe {

struct OrderLine {
    std::shared_ptr<const MenuItem> item;
    int quantity;
};

enum class OrderStatus { New, Preparing, Ready, Completed };
std::string statusName(OrderStatus status);

class Order {
public:
    explicit Order(int id);
    int id() const { return id_; }
    const std::vector<OrderLine>& lines() const { return lines_; }
    OrderStatus status() const { return status_; }

    void add(std::shared_ptr<const MenuItem> item, int quantity);
    void remove(std::size_t index);
    void setDiscount(std::shared_ptr<const Discount> strategy);
    const std::string discountName() const { return discount_->name(); }
    int discountPercent() const { return discount_->percent(); }
    void advanceStatus();
    int subtotal() const;
    int discount() const;
    int total() const;

private:
    int id_;
    std::vector<OrderLine> lines_;
    std::shared_ptr<const Discount> discount_ = std::make_shared<NoDiscount>();
    OrderStatus status_ = OrderStatus::New;
};

} //namespace cafe

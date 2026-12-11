#include "cafe/Order.h"

#include <limits>
#include <stdexcept>
#include <utility>

namespace cafe {

std::string statusName(OrderStatus status) {
    switch (status) {
    case OrderStatus::New: return "Новый";
    case OrderStatus::Preparing: return "Готовится";
    case OrderStatus::Ready: return "Готов";
    case OrderStatus::Completed: return "Выдан";
    }
    throw std::logic_error("Неизвестный статус");
}

Order::Order(int id) : id_(id) {
    if (id <= 0) throw std::invalid_argument("Номер заказа должен быть положительным");
}

void Order::add(std::shared_ptr<const MenuItem> item, int quantity) {
    if (status_ != OrderStatus::New) throw std::logic_error("Заказ уже готовится");
    if (!item || quantity < 1 || quantity > 99) {
        throw std::invalid_argument("Выберите позицию и количество от 1 до 99");
    }
    for (auto& line : lines_) {
        if (line.item == item) {
            if (line.quantity + quantity > 99) {
                throw std::invalid_argument("Не более 99 штук одной позиции");
            }
            line.quantity += quantity;
            return;
        }
    }
    lines_.push_back({std::move(item), quantity});
}

void Order::remove(std::size_t index) {
    if (status_ != OrderStatus::New) throw std::logic_error("Заказ уже готовится");
    if (index >= lines_.size()) throw std::out_of_range("Позиция заказа не найдена");
    lines_.erase(lines_.begin() + static_cast<std::ptrdiff_t>(index));
}

void Order::setDiscount(std::shared_ptr<const Discount> strategy) {
    if (status_ != OrderStatus::New) throw std::logic_error("Заказ уже готовится");
    if (!strategy) throw std::invalid_argument("Скидка не выбрана");
    discount_ = std::move(strategy);
}

void Order::advanceStatus() {
    if (status_ == OrderStatus::Completed) throw std::logic_error("Заказ уже выдан");
    if (status_ == OrderStatus::New && lines_.empty()) {
        throw std::logic_error("Нельзя готовить пустой заказ");
    }
    status_ = static_cast<OrderStatus>(static_cast<int>(status_) + 1);
}

int Order::subtotal() const {
    long long sum = 0;
    for (const auto& line : lines_) sum += static_cast<long long>(line.item->price()) * line.quantity;
    if (sum > std::numeric_limits<int>::max()) throw std::overflow_error("Слишком большая сумма заказа");
    return static_cast<int>(sum);
}

int Order::discount() const {
    return discount_->amount(subtotal());
}

int Order::total() const {
    const int sum = subtotal();
    const int reduced = discount_->amount(sum);
    if (reduced < 0 || reduced > sum) throw std::logic_error("Скидка вне суммы заказа");
    return sum - reduced;
}

} //namespace cafe

#include "cafe/Order.h"

#include <limits>
#include <stdexcept>
#include <utility>

namespace cafe {

Order::Order(int id) : id_(id) {
    if (id <= 0) throw std::invalid_argument("Номер заказа должен быть положительным");
}
void Order::add(std::shared_ptr<const MenuItem> item, int quantity) {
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
    if (index >= lines_.size()) throw std::out_of_range("Позиция заказа не найдена");
    lines_.erase(lines_.begin() + static_cast<std::ptrdiff_t>(index));
}
int Order::subtotal() const {
    long long sum = 0;
    for (const auto& line : lines_) sum += static_cast<long long>(line.item->price()) * line.quantity;
    if (sum > std::numeric_limits<int>::max()) throw std::overflow_error("Слишком большая сумма заказа");
    return static_cast<int>(sum);
}
int Order::discount(const Discount& strategy) const {
    return strategy.amount(subtotal());
}
int Order::total(const Discount& strategy) const {
    const int sum = subtotal();
    const int reduced = strategy.amount(sum);
    if (reduced < 0 || reduced > sum) throw std::logic_error("Скидка вне суммы заказа");
    return sum - reduced;
}

} //namespace cafe

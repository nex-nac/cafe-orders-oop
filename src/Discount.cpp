#include "cafe/Discount.h"

#include <stdexcept>
#include <utility>

namespace cafe {

PercentDiscount::PercentDiscount(int percent, std::string name)
    : percent_(percent), name_(std::move(name)) {
    if (percent < 0 || percent > 100 || name_.empty()) {
        throw std::invalid_argument("Некорректная скидка");
    }
}
int PercentDiscount::amount(int subtotal) const {
    if (subtotal < 0) throw std::invalid_argument("Сумма не может быть отрицательной");
    return static_cast<int>((static_cast<long long>(subtotal) * percent_ + 50) / 100);
}

} //namespace cafe

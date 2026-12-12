#include "cafe/Receipt.h"

#include <sstream>
#include <stdexcept>

namespace cafe {

std::string makeReceipt(const Order& order) {
    if (order.lines().empty()) throw std::logic_error("Чек для пустого заказа невозможен");
    std::ostringstream out;
    out << "КАФЕ — ЧЕК №" << order.id() << '\n';
    out << "Статус: " << statusName(order.status()) << "\n\n";
    for (const auto& line : order.lines()) {
        out << line.item->name() << " (" << line.item->description() << ")\n";
        out << "  " << line.quantity << " × " << line.item->price() << " = "
            << static_cast<long long>(line.quantity) * line.item->price() << " руб.\n";
    }
    out << "\nСумма: " << order.subtotal() << " руб.\n";
    out << "Скидка (" << order.discountName() << "): -"
        << order.discount() << " руб.\n";
    out << "ИТОГО: " << order.total() << " руб.\n";
    return out.str();
}

} //namespace cafe

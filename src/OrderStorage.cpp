#include "cafe/OrderBook.h"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iterator>
#include <limits>
#include <stdexcept>
#include <utility>

namespace cafe {

void OrderBook::save(const std::string& path, const std::vector<std::shared_ptr<const MenuItem>>& catalog) const {
    const std::filesystem::path file(path);
    if (!file.parent_path().empty()) std::filesystem::create_directories(file.parent_path());
    const std::filesystem::path temporary = file.string() + ".tmp";
    std::ofstream out(temporary);
    if (!out) throw std::runtime_error("Не удалось открыть файл заказов для записи");

    out << "CAFE_ORDERS 1 " << orders_.size() << '\n';
    for (const auto& order : orders_) {
        out << order.id() << ' ' << static_cast<int>(order.status()) << ' '
            << order.discountPercent() << ' ' << std::quoted(order.discountName()) << ' '
            << order.lines().size() << '\n';
        for (const auto& line : order.lines()) {
            const auto it = std::find(catalog.begin(), catalog.end(), line.item);
            if (it == catalog.end()) throw std::runtime_error("Позиция заказа отсутствует в меню");
            out << std::distance(catalog.begin(), it) << ' ' << line.quantity << '\n';
        }
    }
    out.close();
    if (!out) throw std::runtime_error("Не удалось записать файл заказов");
    std::filesystem::rename(temporary, file); // Старый файл остаётся целым до завершения записи.
}

void OrderBook::load(const std::string& path, const std::vector<std::shared_ptr<const MenuItem>>& catalog) {
    OrderBook restored;
    if (!std::filesystem::exists(path)) {
        *this = std::move(restored); // Первый запуск: файла ещё нет.
        return;
    }
    std::ifstream in(path);
    if (!in) throw std::runtime_error("Не удалось открыть файл заказов для чтения");

    std::string header;
    int version = 0;
    int count = 0;
    if (!(in >> header >> version >> count) || header != "CAFE_ORDERS" || version != 1 || count < 0 || count > 10000) {
        throw std::runtime_error("Повреждён файл заказов");
    }

    for (int n = 0; n < count; ++n) {
        int id = 0, status = 0, percent = 0, lineCount = 0;
        std::string discountName;
        if (!(in >> id >> status >> percent >> std::quoted(discountName) >> lineCount) || id <= 0 || id == std::numeric_limits<int>::max() || restored.find(id) ||
            status < 0 || status > 3 || percent < 0 || percent > 100 || discountName.empty() || lineCount < 0 || lineCount > static_cast<int>(catalog.size())) {
            throw std::runtime_error("Повреждён файл заказов");
        }

        restored.orders_.emplace_back(id);
        Order& order = restored.orders_.back();
        for (int i = 0; i < lineCount; ++i) {
            int itemIndex = -1, quantity = 0;
            if (!(in >> itemIndex >> quantity) || itemIndex < 0 || itemIndex >= static_cast<int>(catalog.size()) || quantity < 1 || quantity > 99) {
                throw std::runtime_error("Повреждён файл заказов");
            }
            order.add(catalog[itemIndex], quantity);
        }
        if (percent == 0 && discountName == "Без скидки") {
            order.setDiscount(std::make_shared<NoDiscount>());
        } else {
            order.setDiscount(std::make_shared<PercentDiscount>(percent, discountName));
        }
        for (int i = 0; i < status; ++i) order.advanceStatus();
        restored.nextId_ = std::max(restored.nextId_, id + 1);
    }
    std::string extra;
    if (in >> extra) throw std::runtime_error("Повреждён файл заказов");
    *this = std::move(restored);
}

} //namespace cafe

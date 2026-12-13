#include "cafe/Catalog.h"

#include "cafe/MenuFactory.h"

#include <stdexcept>
#include <utility>

namespace cafe {

Catalog::Catalog() {
    addDish("Паста с курицей", 390, 280);
    addDish("Суп дня", 260, 300);
    addDish("Салат", 320, 220);
    addDish("Сырники", 290, 180);
    addDrink("Американо", 160, 250);
    addDrink("Капучино", 220, 300);
    addDrink("Чай", 120, 300);
    addDrink("Морс", 150, 300);
}

void Catalog::append(CatalogEntry entry) {
    if (entry.name.empty() || entry.name.size() > 160 || entries_.size() >= 1000 ||
        entry.price < 1 || entry.price > 10000 ||
        entry.portion < 1 || entry.portion > 10000) {
        throw std::invalid_argument("Проверьте название, цену и размер порции");
    }
    DishFactory dishes;
    DrinkFactory drinks;
    auto item = entry.drink
        ? drinks.create(entry.name, entry.price, entry.portion)
        : dishes.create(entry.name, entry.price, entry.portion);
    items_.push_back(std::move(item));
    entries_.push_back(std::move(entry));
}

void Catalog::addDish(std::string name, int price, int grams) {
    append({false, std::move(name), price, grams, true});
}

void Catalog::addDrink(std::string name, int price, int milliliters) {
    append({true, std::move(name), price, milliliters, true});
}

void Catalog::replace(std::size_t index, bool drink, std::string name, int price, int portion) {
    if (index >= entries_.size() || !entries_[index].active) {
        throw std::out_of_range("Позиция меню не найдена");
    }
    append({drink, std::move(name), price, portion, true});
    entries_[index].active = false; // старый вариант сохраняется для уже созданных заказов
}

void Catalog::deactivate(std::size_t index) {
    if (index >= entries_.size() || !entries_[index].active) {
        throw std::out_of_range("Позиция меню не найдена");
    }
    entries_[index].active = false;
}

std::vector<std::shared_ptr<const MenuItem>> makeCatalog() {
    Catalog catalog;
    return catalog.items();
}

} // namespace cafe

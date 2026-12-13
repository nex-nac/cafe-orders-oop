#pragma once

#include "cafe/MenuItem.h"

#include <cstddef>
#include <memory>
#include <string>
#include <vector>

namespace cafe {

struct CatalogEntry {
    bool drink;
    std::string name;
    int price;
    int portion; // граммы для блюда, миллилитры для напитка
    bool active;
};

class Catalog {
public:
    Catalog();

    const std::vector<std::shared_ptr<const MenuItem>>& items() const { return items_; }
    const CatalogEntry& entry(std::size_t index) const { return entries_.at(index); }
    std::size_t size() const { return entries_.size(); }

    void addDish(std::string name, int price, int grams);
    void addDrink(std::string name, int price, int milliliters);
    void replace(std::size_t index, bool drink, std::string name, int price, int portion);
    void deactivate(std::size_t index);
    void save(const std::string& path) const;
    void load(const std::string& path);

private:
    void append(CatalogEntry entry);

    std::vector<CatalogEntry> entries_;
    std::vector<std::shared_ptr<const MenuItem>> items_;
};

// простой каталог для консольного примера и тестов
std::vector<std::shared_ptr<const MenuItem>> makeCatalog();

} // namespace cafe

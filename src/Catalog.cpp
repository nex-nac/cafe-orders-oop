#include "cafe/Catalog.h"

#include "cafe/MenuFactory.h"

namespace cafe {

std::vector<std::shared_ptr<const MenuItem>> makeCatalog() {
    DishFactory dishes;
    DrinkFactory drinks;
    return {
        dishes.create("Паста с курицей", 390, 280),
        dishes.create("Суп дня", 260, 300),
        dishes.create("Салат", 320, 220),
        dishes.create("Сырники", 290, 180),
        drinks.create("Американо", 160, 250),
        drinks.create("Капучино", 220, 300),
        drinks.create("Чай", 120, 300),
        drinks.create("Морс", 150, 300),
    };
}

} //namespace cafe

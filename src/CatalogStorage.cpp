#include "cafe/Catalog.h"

#include <filesystem>
#include <fstream>
#include <iomanip>
#include <stdexcept>
#include <utility>

namespace cafe {

void Catalog::save(const std::string& path) const {
    const std::filesystem::path file(path);
    if (!file.parent_path().empty()) std::filesystem::create_directories(file.parent_path());
    const std::filesystem::path temporary = file.string() + ".tmp";
    std::ofstream out(temporary);
    if (!out) throw std::runtime_error("Не удалось открыть файл меню для записи");

    out << "CAFE_MENU 1 " << entries_.size() << '\n';
    for (const CatalogEntry& entry : entries_) {
        out << (entry.drink ? 'R' : 'D') << ' ' << entry.active << ' '
            << entry.price << ' ' << entry.portion << ' '
            << std::quoted(entry.name) << '\n';
    }
    out.close();
    if (!out) throw std::runtime_error("Не удалось записать файл меню");
    std::filesystem::rename(temporary, file);
}

void Catalog::load(const std::string& path) {
    if (!std::filesystem::exists(path)) {
        *this = Catalog(); // при первом запуске используется исходное меню
        return;
    }
    std::ifstream in(path);
    if (!in) throw std::runtime_error("Не удалось открыть файл меню для чтения");
    std::string header;
    int version = 0;
    int count = 0;
    if (!(in >> header >> version >> count) || header != "CAFE_MENU" ||
        version != 1 || count < 0 || count > 1000) {
        throw std::runtime_error("Повреждён файл меню");
    }

    Catalog restored;
    restored.items_.clear();
    restored.entries_.clear();
    for (int i = 0; i < count; ++i) {
        char type = 0;
        int active = -1;
        int price = 0;
        int portion = 0;
        std::string name;
        if (!(in >> type >> active >> price >> portion >> std::quoted(name)) ||
            (type != 'D' && type != 'R') || (active != 0 && active != 1) ||
            name.empty() || name.size() > 160 || price < 1 || price > 10000 ||
            portion < 1 || portion > 10000) {
            throw std::runtime_error("Повреждён файл меню");
        }
        restored.append({type == 'R', std::move(name), price, portion, active == 1});
    }
    std::string extra;
    if (in >> extra) throw std::runtime_error("Повреждён файл меню");
    *this = std::move(restored);
}

} // namespace cafe

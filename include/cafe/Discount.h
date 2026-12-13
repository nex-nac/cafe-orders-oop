#pragma once

#include <string>

namespace cafe {
// стратегия:итоговый расчёт вызывает выбранный способ скидки
class Discount {
public:
    virtual ~Discount() = default;
    virtual int amount(int subtotal) const = 0;
    virtual std::string name() const = 0;
    virtual int percent() const = 0;
};
class NoDiscount final : public Discount {
public:
    int amount(int) const override { return 0; }
    std::string name() const override { return "Без скидки"; }
    int percent() const override { return 0; }
};
class PercentDiscount final : public Discount {
public:
    PercentDiscount(int percent, std::string name);
    int amount(int subtotal) const override;
    std::string name() const override { return name_; }
    int percent() const override { return percent_; }

private:
    int percent_;
    std::string name_;
};

} //namespace cafe

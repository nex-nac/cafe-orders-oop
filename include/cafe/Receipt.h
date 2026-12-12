#pragma once

#include "cafe/Order.h"

#include <string>

namespace cafe {

std::string makeReceipt(const Order& order);

} //namespace cafe

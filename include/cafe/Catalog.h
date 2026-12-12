#pragma once

#include "cafe/MenuItem.h"

#include <memory>
#include <vector>

namespace cafe {

std::vector<std::shared_ptr<const MenuItem>> makeCatalog();

} //namespace cafe

cmake_minimum_required(VERSION 3.16)
project(CafeOrders VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(cafe_core
    src/MenuItem.cpp
    src/MenuFactory.cpp
    src/Discount.cpp
    src/Order.cpp
    src/OrderBook.cpp
    src/OrderStorage.cpp
    src/Catalog.cpp
    src/Receipt.cpp
)
target_include_directories(cafe_core PUBLIC include)

add_executable(cafe_demo src/demo.cpp)
target_link_libraries(cafe_demo PRIVATE cafe_core)

include(CTest)
if(BUILD_TESTING)
    add_executable(cafe_tests tests/cafe_tests.cpp)
    target_link_libraries(cafe_tests PRIVATE cafe_core)
    add_test(NAME cafe_tests COMMAND cafe_tests)
endif()

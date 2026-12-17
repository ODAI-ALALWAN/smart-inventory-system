cmake_minimum_required(VERSION 3.16)
project(SmartInventorySystem)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED True)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra")

add_library(inventory_core STATIC
    src/InventoryManager.cpp
    src/CsvStorage.cpp
)
target_include_directories(inventory_core PUBLIC include)

add_executable(inventory_app
    main.cpp
    src/CliApp.cpp
)
target_link_libraries(inventory_app PRIVATE inventory_core)

enable_testing()
add_executable(inventory_tests
    tests/test_inventory.cpp
)
target_link_libraries(inventory_tests PRIVATE inventory_core)
add_test(NAME InventoryUnitTests COMMAND inventory_tests)
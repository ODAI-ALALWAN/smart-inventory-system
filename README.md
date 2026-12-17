# Smart Inventory Management System

This project is a C++17 command-line inventory management system designed for a small electronics and computer-hardware store. It manages products, linked suppliers, and append-only IN/OUT stock transactions, while preventing negative stock levels and retaining historical transaction entries as `[deleted product]` when a product is removed.

## Architecture and Structure

The codebase separates presentation, business logic, and persistence into three layers. `InventoryManager` and `CsvStorage` (under `include/` and `src/`) are compiled into the static library `inventory_core`, which both the interactive CLI executable (`inventory_app`, using `main.cpp` and `src/CliApp.cpp`) and the unit test runner (`inventory_tests`, under `tests/test_inventory.cpp`) link against. Records live in RAII-managed `std::vector` containers with an auxiliary `std::unordered_map` index for constant-time ID lookups, and changes persist to `data/products.csv`, `data/suppliers.csv`, and `data/transactions.csv`.

## Build, Run, and Test

Ensure CMake 3.16 or newer and a C++17 compiler (Apple Clang or GCC) are installed, then run the following commands from the project root:

```bash
rm -rf build && mkdir build && cd build
cmake ..
cmake --build .
./inventory_app
```

To execute the automated `<cassert>` test suite covering empty states, input validation, CRUD and transaction rules, search/sorting/reports, duplicate or corrupted CSV rows, and save/load persistence:

```bash
ctest --output-on-failure
```

You can also run `./inventory_tests` directly inside the `build/` directory.
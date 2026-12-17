#include "CliApp.h"
#include "CsvStorage.h"
#include <cctype>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

std::string trim(const std::string& s) {
    size_t start = 0;
    while (start < s.size() && std::isspace(static_cast<unsigned char>(s[start]))) {
        ++start;
    }
    size_t end = s.size();
    while (end > start && std::isspace(static_cast<unsigned char>(s[end - 1]))) {
        --end;
    }
    return s.substr(start, end - start);
}

std::string truncate(const std::string& s, size_t max_len) {
    if (s.size() <= max_len) {
        return s;
    }
    if (max_len <= 3) {
        return s.substr(0, max_len);
    }
    return s.substr(0, max_len - 3) + "...";
}

bool readLine(const std::string& prompt, std::string& out) {
    std::cout << prompt;
    if (!std::getline(std::cin, out)) {
        return false;
    }
    out = trim(out);
    return true;
}

bool readTextField(const std::string& prompt, std::string& out) {
    while (true) {
        if (!readLine(prompt, out)) {
            return false;
        }
        if (!CsvStorage::isValidTextField(out)) {
            std::cout << "  Invalid text (must be non-empty and contain no commas).\n";
            continue;
        }
        return true;
    }
}

bool readOptionalText(const std::string& prompt, std::string& current) {
    while (true) {
        std::string raw;
        if (!readLine(prompt, raw)) {
            return false;
        }
        if (raw.empty()) {
            return true; 
        }
        if (!CsvStorage::isValidTextField(raw)) {
            std::cout << "  Invalid text (must contain no commas).\n";
            continue;
        }
        current = raw;
        return true;
    }
}

bool readInt(const std::string& prompt, int& out, int min_val,
             int max_val = std::numeric_limits<int>::max()) {
    while (true) {
        std::string raw;
        if (!readLine(prompt, raw)) {
            return false;
        }
        if (raw.empty()) {
            std::cout << "  Input cannot be empty.\n";
            continue;
        }
        try {
            size_t pos = 0;
            int value = std::stoi(raw, &pos);
            if (pos != raw.size() || value < min_val || value > max_val) {
                std::cout << "  Enter an integer between " << min_val << " and " << max_val << ".\n";
                continue;
            }
            out = value;
            return true;
        } catch (const std::invalid_argument&) {
            std::cout << "  Invalid input. Please enter a whole number.\n";
        } catch (const std::out_of_range&) {
            std::cout << "  Number is out of range.\n";
        }
    }
}

bool readOptionalInt(const std::string& prompt, int& current, int min_val) {
    while (true) {
        std::string raw;
        if (!readLine(prompt, raw)) {
            return false;
        }
        if (raw.empty()) {
            return true;
        }
        try {
            size_t pos = 0;
            int value = std::stoi(raw, &pos);
            if (pos != raw.size() || value < min_val) {
                std::cout << "  Enter an integer >= " << min_val << ".\n";
                continue;
            }
            current = value;
            return true;
        } catch (const std::invalid_argument&) {
            std::cout << "  Invalid input. Please enter a whole number.\n";
        } catch (const std::out_of_range&) {
            std::cout << "  Number is out of range.\n";
        }
    }
}

bool readDouble(const std::string& prompt, double& out, double min_val) {
    while (true) {
        std::string raw;
        if (!readLine(prompt, raw)) {
            return false;
        }
        if (raw.empty()) {
            std::cout << "  Input cannot be empty.\n";
            continue;
        }
        try {
            size_t pos = 0;
            double value = std::stod(raw, &pos);
            if (pos != raw.size() || !std::isfinite(value) || value < min_val) {
                std::cout << "  Enter a valid number >= " << min_val << ".\n";
                continue;
            }
            out = value;
            return true;
        } catch (const std::invalid_argument&) {
            std::cout << "  Invalid input. Please enter a decimal number.\n";
        } catch (const std::out_of_range&) {
            std::cout << "  Number is out of range.\n";
        }
    }
}

bool readOptionalDouble(const std::string& prompt, double& current, double min_val) {
    while (true) {
        std::string raw;
        if (!readLine(prompt, raw)) {
            return false;
        }
        if (raw.empty()) {
            return true;
        }
        try {
            size_t pos = 0;
            double value = std::stod(raw, &pos);
            if (pos != raw.size() || !std::isfinite(value) || value < min_val) {
                std::cout << "  Enter a valid number >= " << min_val << ".\n";
                continue;
            }
            current = value;
            return true;
        } catch (const std::invalid_argument&) {
            std::cout << "  Invalid input. Please enter a decimal number.\n";
        } catch (const std::out_of_range&) {
            std::cout << "  Number is out of range.\n";
        }
    }
}

void printProductsTable(const InventoryManager& manager, const std::vector<Product>& items) {
    if (items.empty()) {
        std::cout << "  No products found.\n";
        return;
    }

    std::cout << '\n'
              << std::left
              << std::setw(5) << "ID"
              << std::setw(24) << "Name"
              << std::setw(14) << "Category"
              << std::right
              << std::setw(10) << "Price"
              << std::setw(7) << "Qty"
              << std::setw(7) << "Min"
              << "  "
              << std::left
              << std::setw(18) << "Supplier" << '\n';
    std::cout << std::string(87, '-') << '\n';

    std::cout << std::fixed << std::setprecision(2);
    for (const Product& p : items) {
        std::cout << std::left
                  << std::setw(5) << p.id
                  << std::setw(24) << truncate(p.name, 22)
                  << std::setw(14) << truncate(p.category, 12)
                  << std::right
                  << std::setw(10) << p.price
                  << std::setw(7) << p.quantity
                  << std::setw(7) << p.min_stock
                  << "  "
                  << std::left
                  << std::setw(18) << truncate(manager.resolveSupplierName(p.supplier_id), 18)
                  << '\n';
    }
}

void printSuppliersTable(const std::vector<Supplier>& items) {
    if (items.empty()) {
        std::cout << "  No suppliers found.\n";
        return;
    }

    std::cout << '\n'
              << std::left
              << std::setw(5) << "ID"
              << std::setw(26) << "Name"
              << std::setw(30) << "Contact Email" << '\n';
    std::cout << std::string(61, '-') << '\n';

    for (const Supplier& s : items) {
        std::cout << std::left
                  << std::setw(5) << s.id
                  << std::setw(26) << truncate(s.name, 24)
                  << std::setw(30) << truncate(s.contact_email, 28) << '\n';
    }
}

bool readValidSupplierId(const InventoryManager& manager, int& supplier_id, bool optional) {
    const auto& suppliers = manager.getAllSuppliers();
    if (!suppliers.empty()) {
        std::cout << "  Available suppliers (enter 0 for Unassigned): ";
        for (size_t i = 0; i < suppliers.size(); ++i) {
            std::cout << suppliers[i].id << ":" << suppliers[i].name;
            if (i + 1 < suppliers.size()) {
                std::cout << ", ";
            }
        }
        std::cout << '\n';
    }

    while (true) {
        int candidate = supplier_id;
        bool ok = optional
            ? readOptionalInt("Supplier ID [Enter to keep " + std::to_string(supplier_id) + "]: ",
                              candidate, 0)
            : readInt("Supplier ID (0 for Unassigned): ", candidate, 0);
        if (!ok) {
            return false;
        }
        if (candidate == 0 || manager.findSupplierById(candidate) != nullptr) {
            supplier_id = candidate;
            return true;
        }
        std::cout << "  Supplier ID " << candidate
                  << " does not exist. Add it first under menu 6, or enter 0.\n";
    }
}

bool handleProductsMenu(InventoryManager& manager) {
    while (true) {
        std::cout << "\n--- Products Menu ---\n"
                  << "1. List all products\n"
                  << "2. Add product\n"
                  << "3. Edit product\n"
                  << "4. Remove product\n"
                  << "0. Back to main menu\n";

        int choice = 0;
        if (!readInt("Choice: ", choice, 0, 4)) {
            return false;
        }

        if (choice == 0) {
            return true;
        }
        if (choice == 1) {
            printProductsTable(manager, manager.getAllProducts());
        } else if (choice == 2) {
            std::string name, category;
            double price = 0.0;
            int quantity = 0, min_stock = 0, supplier_id = 0;
            if (!readTextField("Product name: ", name) ||
                !readTextField("Category: ", category) ||
                !readDouble("Price: ", price, 0.0) ||
                !readInt("Initial quantity: ", quantity, 0) ||
                !readInt("Minimum stock threshold: ", min_stock, 0) ||
                !readValidSupplierId(manager, supplier_id, false)) {
                return false;
            }
            int id = manager.addProduct(name, category, price, quantity, min_stock, supplier_id);
            if (id != -1) {
                std::cout << "  Product added with ID " << id << " and saved.\n";
            } else {
                std::cout << "  Failed to add product.\n";
            }
        } else if (choice == 3) {
            int id = 0;
            if (!readInt("Product ID to edit: ", id, 1)) {
                return false;
            }
            Product* existing = manager.findProductById(id);
            if (existing == nullptr) {
                std::cout << "  Product ID " << id << " not found.\n";
                continue;
            }
            std::string name = existing->name;
            std::string category = existing->category;
            double price = existing->price;
            int min_stock = existing->min_stock;
            int supplier_id = existing->supplier_id;

            std::cout << "  Press Enter to keep current value. "
                      << "(Use menu 2 to change stock quantity.)\n";
            if (!readOptionalText("Name [" + name + "]: ", name) ||
                !readOptionalText("Category [" + category + "]: ", category) ||
                !readOptionalDouble("Price [" + std::to_string(price) + "]: ", price, 0.0) ||
                !readOptionalInt("Min stock [" + std::to_string(min_stock) + "]: ", min_stock, 0) ||
                !readValidSupplierId(manager, supplier_id, true)) {
                return false;
            }

            if (manager.editProduct(id, name, category, price, min_stock, supplier_id)) {
                std::cout << "  Product updated and saved.\n";
            } else {
                std::cout << "  Failed to update product.\n";
            }
        } else if (choice == 4) {
            int id = 0;
            if (!readInt("Product ID to remove: ", id, 1)) {
                return false;
            }
            if (manager.removeProduct(id)) {
                std::cout << "  Product removed (transaction history retained).\n";
            } else {
                std::cout << "  Product ID " << id << " not found.\n";
            }
        }
    }
}

bool handleRecordTransaction(InventoryManager& manager) {
    if (manager.getAllProducts().empty()) {
        std::cout << "\n  Inventory is empty. Add a product first.\n";
        return true;
    }

    printProductsTable(manager, manager.getAllProducts());

    int product_id = 0;
    if (!readInt("\nProduct ID: ", product_id, 1)) {
        return false;
    }
    Product* p = manager.findProductById(product_id);
    if (p == nullptr) {
        std::cout << "  Product ID " << product_id << " not found.\n";
        return true;
    }

    std::string type_str;
    TransactionType type = TransactionType::IN;
    while (true) {
        if (!readLine("Transaction type (IN / OUT): ", type_str)) {
            return false;
        }
        for (char& c : type_str) {
            c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
        }
        if (type_str == "IN") {
            type = TransactionType::IN;
            break;
        }
        if (type_str == "OUT") {
            type = TransactionType::OUT;
            break;
        }
        std::cout << "  Please enter IN or OUT.\n";
    }

    int quantity = 0;
    if (!readInt("Quantity: ", quantity, 1)) {
        return false;
    }

    if (type == TransactionType::OUT && quantity > p->quantity) {
        std::cout << "  Rejected: cannot remove " << quantity
                  << " units (available stock: " << p->quantity << ").\n";
        return true;
    }

    int tx_id = manager.recordTransaction(product_id, type, quantity);
    if (tx_id != -1) {
        Product* updated = manager.findProductById(product_id);
        std::cout << "  Transaction #" << tx_id << " recorded.";
        if (updated != nullptr) {
            std::cout << " New quantity: " << updated->quantity << '.';
        }
        std::cout << '\n';
    } else {
        std::cout << "  Failed to record transaction.\n";
    }
    return true;
}

bool handleSearch(const InventoryManager& manager) {
    std::cout << "\n--- Search Products ---\n"
              << "1. Search by ID\n"
              << "2. Search by Name\n"
              << "0. Back\n";

    int choice = 0;
    if (!readInt("Choice: ", choice, 0, 2)) {
        return false;
    }
    if (choice == 0) {
        return true;
    }
    if (choice == 1) {
        int id = 0;
        if (!readInt("Product ID: ", id, 1)) {
            return false;
        }
        const Product* p = manager.findProductById(id);
        if (p == nullptr) {
            std::cout << "  No product found with ID " << id << ".\n";
        } else {
            printProductsTable(manager, {*p});
        }
    } else if (choice == 2) {
        std::string query;
        if (!readLine("Name substring: ", query)) {
            return false;
        }
        printProductsTable(manager, manager.searchProductsByName(query));
    }
    return true;
}

bool handleSortAndList(const InventoryManager& manager) {
    std::cout << "\n--- Sort Products ---\n"
              << "1. By Name\n"
              << "2. By Price\n"
              << "3. By Quantity\n"
              << "0. Back\n";

    int choice = 0;
    if (!readInt("Choice: ", choice, 0, 3)) {
        return false;
    }
    if (choice == 0) {
        return true;
    }

    int order = 1;
    if (!readInt("Order (1 = Ascending, 2 = Descending): ", order, 1, 2)) {
        return false;
    }

    SortField field = SortField::Name;
    if (choice == 2) {
        field = SortField::Price;
    } else if (choice == 3) {
        field = SortField::Quantity;
    }

    printProductsTable(manager, manager.getSortedProducts(field, order == 1));
    return true;
}

bool handleReports(const InventoryManager& manager) {
    while (true) {
        std::cout << "\n--- Reports Menu ---\n"
                  << "1. Current Stock Report\n"
                  << "2. Low Stock Report\n"
                  << "3. Transaction History Report\n"
                  << "0. Back to main menu\n";

        int choice = 0;
        if (!readInt("Choice: ", choice, 0, 3)) {
            return false;
        }
        if (choice == 0) {
            return true;
        }
        if (choice == 1) {
            printProductsTable(manager, manager.getAllProducts());
            std::cout << std::fixed << std::setprecision(2)
                      << "\n  Total distinct products: " << manager.getAllProducts().size()
                      << " | Total units: " << manager.calculateTotalUnits()
                      << " | Total value: $" << manager.calculateTotalInventoryValue() << '\n';
        } else if (choice == 2) {
            std::vector<Product> low = manager.getLowStockProducts();
            if (low.empty()) {
                std::cout << "  All products are above their minimum stock threshold.\n";
            } else {
                printProductsTable(manager, low);
            }
        } else if (choice == 3) {
            const auto& txs = manager.getAllTransactions();
            if (txs.empty()) {
                std::cout << "  No transactions recorded yet.\n";
                continue;
            }
            std::cout << '\n'
                      << std::left
                      << std::setw(5) << "ID"
                      << std::setw(6) << "PID"
                      << std::setw(24) << "Product"
                      << std::setw(6) << "Type"
                      << std::right
                      << std::setw(6) << "Qty"
                      << "  "
                      << std::left
                      << std::setw(22) << "Timestamp (UTC)" << '\n';
            std::cout << std::string(71, '-') << '\n';
            for (const Transaction& t : txs) {
                const char* type_str = (t.type == TransactionType::IN) ? "IN" : "OUT";
                std::cout << std::left
                          << std::setw(5) << t.id
                          << std::setw(6) << t.product_id
                          << std::setw(24) << truncate(manager.resolveProductName(t.product_id), 22)
                          << std::setw(6) << type_str
                          << std::right
                          << std::setw(6) << t.quantity
                          << "  "
                          << std::left
                          << std::setw(22) << t.timestamp << '\n';
            }
        }
    }
}

bool handleSuppliersMenu(InventoryManager& manager) {
    while (true) {
        std::cout << "\n--- Suppliers Menu (Extension) ---\n"
                  << "1. List all suppliers\n"
                  << "2. Add supplier\n"
                  << "3. Edit supplier\n"
                  << "4. Remove supplier\n"
                  << "0. Back to main menu\n";

        int choice = 0;
        if (!readInt("Choice: ", choice, 0, 4)) {
            return false;
        }
        if (choice == 0) {
            return true;
        }
        if (choice == 1) {
            printSuppliersTable(manager.getAllSuppliers());
        } else if (choice == 2) {
            std::string name, email;
            if (!readTextField("Supplier name: ", name) ||
                !readTextField("Contact email: ", email)) {
                return false;
            }
            int id = manager.addSupplier(name, email);
            if (id != -1) {
                std::cout << "  Supplier added with ID " << id << " and saved.\n";
            } else {
                std::cout << "  Failed to add supplier.\n";
            }
        } else if (choice == 3) {
            int id = 0;
            if (!readInt("Supplier ID to edit: ", id, 1)) {
                return false;
            }
            Supplier* existing = manager.findSupplierById(id);
            if (existing == nullptr) {
                std::cout << "  Supplier ID " << id << " not found.\n";
                continue;
            }
            std::string name = existing->name;
            std::string email = existing->contact_email;
            std::cout << "  Press Enter to keep current value.\n";
            if (!readOptionalText("Name [" + name + "]: ", name) ||
                !readOptionalText("Email [" + email + "]: ", email)) {
                return false;
            }
            if (manager.editSupplier(id, name, email)) {
                std::cout << "  Supplier updated and saved.\n";
            } else {
                std::cout << "  Failed to update supplier.\n";
            }
        } else if (choice == 4) {
            int id = 0;
            if (!readInt("Supplier ID to remove: ", id, 1)) {
                return false;
            }
            if (manager.isSupplierUsedByProducts(id)) {
                std::cout << "  Cannot remove: one or more products still reference supplier ID "
                          << id << ".\n";
            } else if (manager.removeSupplier(id)) {
                std::cout << "  Supplier removed.\n";
            } else {
                std::cout << "  Supplier ID " << id << " not found.\n";
            }
        }
    }
}

} // namespace

void runCli(InventoryManager& manager) {
    while (true) {
        std::cout << "\n=== Smart Inventory Management System ===\n"
                  << "1. Products (Add / Edit / Remove / List)\n"
                  << "2. Record Transaction (IN / OUT)\n"
                  << "3. Search (ID or Name)\n"
                  << "4. Sort & List\n"
                  << "5. Reports (Current Stock, Low Stock, History)\n"
                  << "6. Suppliers (Extension)\n"
                  << "0. Save & Exit\n";

        int choice = 0;
        if (!readInt("Select option: ", choice, 0, 6)) {
            std::cout << "\nInput closed. Saving data...\n";
            manager.saveAll();
            return;
        }

        bool keep_running = true;
        switch (choice) {
            case 1:
                keep_running = handleProductsMenu(manager);
                break;
            case 2:
                keep_running = handleRecordTransaction(manager);
                break;
            case 3:
                keep_running = handleSearch(manager);
                break;
            case 4:
                keep_running = handleSortAndList(manager);
                break;
            case 5:
                keep_running = handleReports(manager);
                break;
            case 6:
                keep_running = handleSuppliersMenu(manager);
                break;
            case 0:
                if (manager.saveAll()) {
                    std::cout << "Data saved successfully. Goodbye!\n";
                } else {
                    std::cout << "Warning: Some files could not be saved.\n";
                }
                return;
        }

        if (!keep_running) {
            std::cout << "\nInput closed. Saving data...\n";
            manager.saveAll();
            return;
        }
    }
}
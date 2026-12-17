#include <iostream>
#include "InventoryManager.h"

int main() {
    InventoryManager manager("data");
    manager.loadData();

    std::cout << "Loaded products on startup: " << manager.getAllProducts().size() << std::endl;

    if (manager.getAllProducts().empty()) {
        int id = manager.addProduct("USB-C Cable 1m", "Cables", 7.99, 120, 20, 1);
        if (id != -1) {
            std::cout << "Saved sample product with ID: " << id << std::endl;
        }
    }

    for (const Product& p : manager.getAllProducts()) {
        std::cout << "- ID " << p.id << ": " << p.name
                  << " | Price: $" << p.price
                  << " | Qty: " << p.quantity << std::endl;
    }
    return 0;
}
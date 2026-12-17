#include <iostream>
#include "InventoryManager.h"

int main() {
    InventoryManager manager;
    int id = manager.addProduct("USB-C Cable 1m", "Cables", 7.99, 120, 20, 1);

    Product* p = manager.findProductById(id);
    if (p != nullptr) {
        std::cout << "Added & Found: " << p->name << " | Price: $" << p->price << " | Qty: " << p->quantity << std::endl;
    }
    return 0;
}
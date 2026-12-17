#include "InventoryManager.h"

void InventoryManager::rebuildProductIndex() {
    product_index.clear();
    for (size_t i = 0; i < products.size(); ++i) {
        product_index[products[i].id] = i;
    }
}

int InventoryManager::addProduct(const std::string& name, const std::string& category, double price, int quantity, int min_stock, int supplier_id) {
    if (price < 0 || quantity < 0 || min_stock < 0) {
        return -1;
    }
    Product p{next_product_id++, name, category, price, quantity, min_stock, supplier_id};
    products.push_back(p);
    product_index[p.id] = products.size() - 1;
    return p.id;
}

bool InventoryManager::removeProduct(int id) {
    auto it = product_index.find(id);
    if (it == product_index.end()) {
        return false;
    }
    size_t idx = it->second;
    products.erase(products.begin() + static_cast<long>(idx));
    rebuildProductIndex();
    return true;
}

Product* InventoryManager::findProductById(int id) {
    auto it = product_index.find(id);
    if (it == product_index.end()) {
        return nullptr;
    }
    return &products[it->second];
}

const std::vector<Product>& InventoryManager::getAllProducts() const {
    return products;
}
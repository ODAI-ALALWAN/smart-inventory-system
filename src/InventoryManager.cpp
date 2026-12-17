#include "InventoryManager.h"
#include <cmath>
#include <cstddef>
#include <iostream>
#include <unordered_set>

InventoryManager::InventoryManager(const std::string& data_dir) : storage(data_dir) {}

void InventoryManager::rebuildProductIndex() {
    product_index.clear();
    for (size_t i = 0; i < products.size(); ++i) {
        product_index[products[i].id] = i;
    }
}

void InventoryManager::loadData() {
    products.clear();
    product_index.clear();
    next_product_id = 1;

    std::unordered_set<int> seen_product_ids;
    for (const Product& p : storage.loadProducts()) {
        if (seen_product_ids.insert(p.id).second) {
            products.push_back(p);
            if (p.id >= next_product_id) {
                next_product_id = p.id + 1;
            }
        } else {
            std::cerr << "[Warning] Duplicate product ID " << p.id << " skipped.\n";
        }
    }
    rebuildProductIndex();

    suppliers.clear();
    next_supplier_id = 1;

    std::unordered_set<int> seen_supplier_ids;
    for (const Supplier& s : storage.loadSuppliers()) {
        if (seen_supplier_ids.insert(s.id).second) {
            suppliers.push_back(s);
            if (s.id >= next_supplier_id) {
                next_supplier_id = s.id + 1;
            }
        } else {
            std::cerr << "[Warning] Duplicate supplier ID " << s.id << " skipped.\n";
        }
    }

    transactions.clear();
    next_transaction_id = 1;

    std::unordered_set<int> seen_transaction_ids;
    for (const Transaction& t : storage.loadTransactions()) {
        if (seen_transaction_ids.insert(t.id).second) {
            transactions.push_back(t);
            if (t.id >= next_transaction_id) {
                next_transaction_id = t.id + 1;
            }
        } else {
            std::cerr << "[Warning] Duplicate transaction ID " << t.id << " skipped.\n";
        }
    }
}

bool InventoryManager::saveAll() const {
    bool ok_products = storage.saveProducts(products);
    bool ok_suppliers = storage.saveSuppliers(suppliers);
    bool ok_transactions = storage.saveTransactions(transactions);
    return ok_products && ok_suppliers && ok_transactions;
}

int InventoryManager::addProduct(const std::string& name, const std::string& category,
                                 double price, int quantity, int min_stock, int supplier_id) {
    if (!CsvStorage::isValidTextField(name) ||
        !CsvStorage::isValidTextField(category) ||
        !std::isfinite(price) || price < 0.0 ||
        quantity < 0 || min_stock < 0 || supplier_id < 0) {
        return -1;
    }

    Product p{next_product_id, name, category, price, quantity, min_stock, supplier_id};
    products.push_back(p);

    if (!storage.saveProducts(products)) {
        products.pop_back();
        return -1;
    }

    ++next_product_id;
    product_index[p.id] = products.size() - 1;
    return p.id;
}

bool InventoryManager::removeProduct(int id) {
    auto it = product_index.find(id);
    if (it == product_index.end()) {
        return false;
    }
    size_t idx = it->second;
    products.erase(products.begin() + static_cast<std::ptrdiff_t>(idx));
    rebuildProductIndex();
    return storage.saveProducts(products);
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

const std::vector<Supplier>& InventoryManager::getAllSuppliers() const {
    return suppliers;
}

const std::vector<Transaction>& InventoryManager::getAllTransactions() const {
    return transactions;
}
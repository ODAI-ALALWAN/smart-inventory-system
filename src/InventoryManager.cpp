#include "InventoryManager.h"
#include <algorithm>
#include <cctype>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <ctime>
#include <iostream>
#include <limits>
#include <unordered_set>

namespace {

std::string toLowerCopy(std::string text) {
    std::transform(text.begin(), text.end(), text.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return text;
}

std::string currentTimestampIso8601() {
    auto now = std::chrono::system_clock::now();
    std::time_t now_time = std::chrono::system_clock::to_time_t(now);
    std::tm utc_tm{};
#if defined(_WIN32)
    gmtime_s(&utc_tm, &now_time);
#else
    gmtime_r(&now_time, &utc_tm);
#endif
    char buffer[21];
    std::strftime(buffer, sizeof(buffer), "%Y-%m-%dT%H:%M:%SZ", &utc_tm);
    return std::string(buffer);
}

} // namespace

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

bool InventoryManager::editProduct(int id, const std::string& name, const std::string& category,
                                   double price, int min_stock, int supplier_id) {
    Product* p = findProductById(id);
    if (p == nullptr) {
        return false;
    }
    if (!CsvStorage::isValidTextField(name) ||
        !CsvStorage::isValidTextField(category) ||
        !std::isfinite(price) || price < 0.0 ||
        min_stock < 0 || supplier_id < 0) {
        return false;
    }

    Product backup = *p;
    p->name = name;
    p->category = category;
    p->price = price;
    p->min_stock = min_stock;
    p->supplier_id = supplier_id;

    if (!storage.saveProducts(products)) {
        *p = backup;
        return false;
    }
    return true;
}

bool InventoryManager::removeProduct(int id) {
    auto it = product_index.find(id);
    if (it == product_index.end()) {
        return false;
    }
    size_t idx = it->second;
    Product backup = products[idx];
    products.erase(products.begin() + static_cast<std::ptrdiff_t>(idx));
    rebuildProductIndex();

    if (!storage.saveProducts(products)) {
        products.insert(products.begin() + static_cast<std::ptrdiff_t>(idx), backup);
        rebuildProductIndex();
        return false;
    }
    return true;
}

Product* InventoryManager::findProductById(int id) {
    auto it = product_index.find(id);
    if (it == product_index.end()) {
        return nullptr;
    }
    return &products[it->second];
}

const Product* InventoryManager::findProductById(int id) const {
    auto it = product_index.find(id);
    if (it == product_index.end()) {
        return nullptr;
    }
    return &products[it->second];
}

std::vector<Product> InventoryManager::searchProductsByName(const std::string& query) const {
    std::vector<Product> matches;
    std::string needle = toLowerCopy(query);
    if (needle.empty()) {
        return matches;
    }
    for (const Product& p : products) {
        if (toLowerCopy(p.name).find(needle) != std::string::npos) {
            matches.push_back(p);
        }
    }
    return matches;
}

std::vector<Product> InventoryManager::getSortedProducts(SortField field, bool ascending) const {
    std::vector<Product> sorted = products;
    std::sort(sorted.begin(), sorted.end(),
              [field, ascending](const Product& a, const Product& b) {
                  switch (field) {
                      case SortField::Name: {
                          std::string na = toLowerCopy(a.name);
                          std::string nb = toLowerCopy(b.name);
                          if (na == nb) {
                              return a.id < b.id;
                          }
                          return ascending ? (na < nb) : (na > nb);
                      }
                      case SortField::Price:
                          if (a.price == b.price) {
                              return a.id < b.id;
                          }
                          return ascending ? (a.price < b.price) : (a.price > b.price);
                      case SortField::Quantity:
                          if (a.quantity == b.quantity) {
                              return a.id < b.id;
                          }
                          return ascending ? (a.quantity < b.quantity) : (a.quantity > b.quantity);
                  }
                  return a.id < b.id;
              });
    return sorted;
}

std::vector<Product> InventoryManager::getLowStockProducts() const {
    std::vector<Product> low;
    for (const Product& p : products) {
        if (p.quantity <= p.min_stock) {
            low.push_back(p);
        }
    }
    return low;
}

int InventoryManager::calculateTotalUnits() const {
    int total = 0;
    for (const Product& p : products) {
        total += p.quantity;
    }
    return total;
}

double InventoryManager::calculateTotalInventoryValue() const {
    double total = 0.0;
    for (const Product& p : products) {
        total += p.price * static_cast<double>(p.quantity);
    }
    return total;
}

int InventoryManager::recordTransaction(int product_id, TransactionType type, int quantity) {
    if (quantity <= 0) {
        return -1;
    }
    Product* p = findProductById(product_id);
    if (p == nullptr) {
        return -1;
    }

    if (type == TransactionType::OUT) {
        if (quantity > p->quantity) {
            return -1;     
        }
    } else {
        if (p->quantity > std::numeric_limits<int>::max() - quantity) {
            return -1; 
        }
    }

    int old_quantity = p->quantity;
    p->quantity = (type == TransactionType::IN) ? (p->quantity + quantity)
                                                : (p->quantity - quantity);

    Transaction t{next_transaction_id, product_id, type, quantity, currentTimestampIso8601()};
    transactions.push_back(t);

    if (!storage.saveProducts(products) || !storage.saveTransactions(transactions)) {
        transactions.pop_back();
        p->quantity = old_quantity;
        storage.saveProducts(products);
        return -1;
    }

    ++next_transaction_id;
    return t.id;
}

std::string InventoryManager::resolveProductName(int product_id) const {
    const Product* p = findProductById(product_id);
    return (p != nullptr) ? p->name : "[deleted product]";
}

int InventoryManager::addSupplier(const std::string& name, const std::string& contact_email) {
    if (!CsvStorage::isValidTextField(name) || !CsvStorage::isValidTextField(contact_email)) {
        return -1;
    }

    Supplier s{next_supplier_id, name, contact_email};
    suppliers.push_back(s);

    if (!storage.saveSuppliers(suppliers)) {
        suppliers.pop_back();
        return -1;
    }

    ++next_supplier_id;
    return s.id;
}

bool InventoryManager::editSupplier(int id, const std::string& name, const std::string& contact_email) {
    Supplier* s = findSupplierById(id);
    if (s == nullptr) {
        return false;
    }
    if (!CsvStorage::isValidTextField(name) || !CsvStorage::isValidTextField(contact_email)) {
        return false;
    }

    Supplier backup = *s;
    s->name = name;
    s->contact_email = contact_email;

    if (!storage.saveSuppliers(suppliers)) {
        *s = backup;
        return false;
    }
    return true;
}

bool InventoryManager::removeSupplier(int id) {
    if (isSupplierUsedByProducts(id)) {
        return false;
    }
    for (auto it = suppliers.begin(); it != suppliers.end(); ++it) {
        if (it->id == id) {
            Supplier backup = *it;
            size_t idx = static_cast<size_t>(it - suppliers.begin());
            suppliers.erase(it);
            if (!storage.saveSuppliers(suppliers)) {
                suppliers.insert(suppliers.begin() + static_cast<std::ptrdiff_t>(idx), backup);
                return false;
            }
            return true;
        }
    }
    return false;
}

Supplier* InventoryManager::findSupplierById(int id) {
    for (Supplier& s : suppliers) {
        if (s.id == id) {
            return &s;
        }
    }
    return nullptr;
}

const Supplier* InventoryManager::findSupplierById(int id) const {
    for (const Supplier& s : suppliers) {
        if (s.id == id) {
            return &s;
        }
    }
    return nullptr;
}

bool InventoryManager::isSupplierUsedByProducts(int supplier_id) const {
    for (const Product& p : products) {
        if (p.supplier_id == supplier_id) {
            return true;
        }
    }
    return false;
}

std::string InventoryManager::resolveSupplierName(int supplier_id) const {
    if (supplier_id == 0) {
        return "Unassigned";
    }
    const Supplier* s = findSupplierById(supplier_id);
    return (s != nullptr) ? s->name : "[deleted supplier]";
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
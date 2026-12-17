#pragma once
#include "CsvStorage.h"
#include "Models.h"
#include <string>
#include <unordered_map>
#include <vector>

class InventoryManager {
private:
    std::vector<Product> products;
    std::vector<Supplier> suppliers;
    std::vector<Transaction> transactions;

    std::unordered_map<int, size_t> product_index;

    CsvStorage storage;

    int next_product_id = 1;
    int next_supplier_id = 1;
    int next_transaction_id = 1;

    void rebuildProductIndex();

public:
    explicit InventoryManager(const std::string& data_dir = "data");

    void loadData();
    bool saveAll() const;

    int addProduct(const std::string& name, const std::string& category,
                   double price, int quantity, int min_stock, int supplier_id);
    bool removeProduct(int id);

    Product* findProductById(int id);
    const std::vector<Product>& getAllProducts() const;
    const std::vector<Supplier>& getAllSuppliers() const;
    const std::vector<Transaction>& getAllTransactions() const;
};
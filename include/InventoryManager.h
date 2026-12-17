#pragma once
#include "CsvStorage.h"
#include "Models.h"
#include <string>
#include <unordered_map>
#include <vector>

enum class SortField {
    Name,
    Price,
    Quantity
};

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
    bool editProduct(int id, const std::string& name, const std::string& category,
                     double price, int min_stock, int supplier_id);
    bool removeProduct(int id);

    Product* findProductById(int id);
    const Product* findProductById(int id) const;

    std::vector<Product> searchProductsByName(const std::string& query) const;
    std::vector<Product> getSortedProducts(SortField field, bool ascending = true) const;
    std::vector<Product> getLowStockProducts() const;
    int calculateTotalUnits() const;
    double calculateTotalInventoryValue() const;

    int recordTransaction(int product_id, TransactionType type, int quantity);
    std::string resolveProductName(int product_id) const;

    int addSupplier(const std::string& name, const std::string& contact_email);
    bool editSupplier(int id, const std::string& name, const std::string& contact_email);
    bool removeSupplier(int id);
    Supplier* findSupplierById(int id);
    const Supplier* findSupplierById(int id) const;
    bool isSupplierUsedByProducts(int supplier_id) const;
    std::string resolveSupplierName(int supplier_id) const;

    const std::vector<Product>& getAllProducts() const;
    const std::vector<Supplier>& getAllSuppliers() const;
    const std::vector<Transaction>& getAllTransactions() const;
};
#pragma once
#include "Models.h"
#include <string>
#include <vector>

class CsvStorage {
public:
    explicit CsvStorage(std::string data_dir = "data");

    std::vector<Product> loadProducts() const;
    std::vector<Supplier> loadSuppliers() const;
    std::vector<Transaction> loadTransactions() const;

    bool saveProducts(const std::vector<Product>& products) const;
    bool saveSuppliers(const std::vector<Supplier>& suppliers) const;
    bool saveTransactions(const std::vector<Transaction>& transactions) const;

    static bool isValidTextField(const std::string& text);

    const std::string& getDataDir() const;

private:
    std::string data_dir;

    std::string getFilePath(const std::string& filename) const;
    bool ensureDirectoryExists() const;
    static std::string trimCarriageReturn(std::string line);
};
#pragma once
#include <string>

enum class TransactionType {
    IN,
    OUT
};


struct Product {
    int id;
    std::string name;
    std::string category;
    double price;
    int quantity;
    int min_stock;
    int supplier_id;
};


struct Supplier {
    int id;
    std::string name;
    std::string contact_email;
};


struct Transaction {
    int id;
    int product_id;
    TransactionType type;
    int quantity;
    std::string timestamp;
};
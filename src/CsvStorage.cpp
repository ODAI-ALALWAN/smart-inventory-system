#include "CsvStorage.h"
#include <cmath>
#include <exception>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <utility>

namespace {

std::vector<std::string> splitCsvLine(const std::string& line) {
    std::vector<std::string> fields;
    std::stringstream ss(line);
    std::string field;
    while (std::getline(ss, field, ',')) {
        fields.push_back(field);
    }
    if (!line.empty() && line.back() == ',') {
        fields.emplace_back("");
    }
    return fields;
}

bool parseStrictInt(const std::string& text, int& out) {
    if (text.empty()) {
        return false;
    }
    try {
        size_t pos = 0;
        int value = std::stoi(text, &pos);
        if (pos != text.size()) {
            return false;
        }
        out = value;
        return true;
    } catch (const std::exception&) {
        return false;
    }
}

bool parseStrictDouble(const std::string& text, double& out) {
    if (text.empty()) {
        return false;
    }
    try {
        size_t pos = 0;
        double value = std::stod(text, &pos);
        if (pos != text.size()) {
            return false;
        }
        out = value;
        return true;
    } catch (const std::exception&) {
        return false;
    }
}

} // namespace

CsvStorage::CsvStorage(std::string dir) : data_dir(std::move(dir)) {}

const std::string& CsvStorage::getDataDir() const {
    return data_dir;
}

std::string CsvStorage::getFilePath(const std::string& filename) const {
    if (data_dir.empty()) {
        return filename;
    }
    return (std::filesystem::path(data_dir) / filename).string();
}

bool CsvStorage::ensureDirectoryExists() const {
    if (data_dir.empty()) {
        return true;
    }
    std::error_code ec;
    if (std::filesystem::exists(data_dir, ec)) {
        return std::filesystem::is_directory(data_dir, ec);
    }
    return std::filesystem::create_directories(data_dir, ec);
}

std::string CsvStorage::trimCarriageReturn(std::string line) {
    if (!line.empty() && line.back() == '\r') {
        line.pop_back();
    }
    return line;
}

bool CsvStorage::isValidTextField(const std::string& text) {
    if (text.empty()) {
        return false;
    }
    return text.find(',') == std::string::npos &&
           text.find('\n') == std::string::npos &&
           text.find('\r') == std::string::npos;
}

std::vector<Product> CsvStorage::loadProducts() const {
    std::vector<Product> products;
    const std::string filename = "products.csv";
    const std::string path = getFilePath(filename);

    std::ifstream file(path);
    if (!file.is_open()) {
        return products;
    }

    std::string line;
    int line_number = 0;

    if (std::getline(file, line)) {
        ++line_number;
        if (trimCarriageReturn(line) != "id,name,category,price,quantity,min_stock,supplier_id") {
            std::cerr << "[Warning] " << filename << ":" << line_number
                      << " unexpected header row.\n";
        }
    }

    while (std::getline(file, line)) {
        ++line_number;
        line = trimCarriageReturn(line);
        if (line.empty()) {
            continue;
        }

        std::vector<std::string> fields = splitCsvLine(line);
        if (fields.size() != 7U) {
            std::cerr << "[Warning] " << filename << ":" << line_number
                      << " expected 7 columns, skipped.\n";
            continue;
        }

        int id = 0;
        double price = 0.0;
        int quantity = 0;
        int min_stock = 0;
        int supplier_id = 0;

        if (!parseStrictInt(fields[0], id) ||
            !isValidTextField(fields[1]) ||
            !isValidTextField(fields[2]) ||
            !parseStrictDouble(fields[3], price) ||
            !parseStrictInt(fields[4], quantity) ||
            !parseStrictInt(fields[5], min_stock) ||
            !parseStrictInt(fields[6], supplier_id) ||
            id <= 0 || !std::isfinite(price) || price < 0.0 ||
            quantity < 0 || min_stock < 0 || supplier_id < 0) {
            std::cerr << "[Warning] " << filename << ":" << line_number
                      << " invalid field value, skipped.\n";
            continue;
        }

        products.push_back(Product{id, fields[1], fields[2], price, quantity, min_stock, supplier_id});
    }

    return products;
}

std::vector<Supplier> CsvStorage::loadSuppliers() const {
    std::vector<Supplier> suppliers;
    const std::string filename = "suppliers.csv";
    const std::string path = getFilePath(filename);

    std::ifstream file(path);
    if (!file.is_open()) {
        return suppliers;
    }

    std::string line;
    int line_number = 0;

    if (std::getline(file, line)) {
        ++line_number;
        if (trimCarriageReturn(line) != "id,name,contact_email") {
            std::cerr << "[Warning] " << filename << ":" << line_number
                      << " unexpected header row.\n";
        }
    }

    while (std::getline(file, line)) {
        ++line_number;
        line = trimCarriageReturn(line);
        if (line.empty()) {
            continue;
        }

        std::vector<std::string> fields = splitCsvLine(line);
        if (fields.size() != 3U) {
            std::cerr << "[Warning] " << filename << ":" << line_number
                      << " expected 3 columns, skipped.\n";
            continue;
        }

        int id = 0;
        if (!parseStrictInt(fields[0], id) ||
            !isValidTextField(fields[1]) ||
            !isValidTextField(fields[2]) ||
            id <= 0) {
            std::cerr << "[Warning] " << filename << ":" << line_number
                      << " invalid field value, skipped.\n";
            continue;
        }

        suppliers.push_back(Supplier{id, fields[1], fields[2]});
    }

    return suppliers;
}

std::vector<Transaction> CsvStorage::loadTransactions() const {
    std::vector<Transaction> transactions;
    const std::string filename = "transactions.csv";
    const std::string path = getFilePath(filename);

    std::ifstream file(path);
    if (!file.is_open()) {
        return transactions;
    }

    std::string line;
    int line_number = 0;

    if (std::getline(file, line)) {
        ++line_number;
        if (trimCarriageReturn(line) != "id,product_id,type,quantity,timestamp") {
            std::cerr << "[Warning] " << filename << ":" << line_number
                      << " unexpected header row.\n";
        }
    }

    while (std::getline(file, line)) {
        ++line_number;
        line = trimCarriageReturn(line);
        if (line.empty()) {
            continue;
        }

        std::vector<std::string> fields = splitCsvLine(line);
        if (fields.size() != 5U) {
            std::cerr << "[Warning] " << filename << ":" << line_number
                      << " expected 5 columns, skipped.\n";
            continue;
        }

        int id = 0;
        int product_id = 0;
        int quantity = 0;
        TransactionType type = TransactionType::IN;

        if (fields[2] == "IN") {
            type = TransactionType::IN;
        } else if (fields[2] == "OUT") {
            type = TransactionType::OUT;
        } else {
            std::cerr << "[Warning] " << filename << ":" << line_number
                      << " invalid transaction type '" << fields[2] << "', skipped.\n";
            continue;
        }

        if (!parseStrictInt(fields[0], id) ||
            !parseStrictInt(fields[1], product_id) ||
            !parseStrictInt(fields[3], quantity) ||
            !isValidTextField(fields[4]) ||
            id <= 0 || product_id <= 0 || quantity <= 0) {
            std::cerr << "[Warning] " << filename << ":" << line_number
                      << " invalid field value, skipped.\n";
            continue;
        }

        transactions.push_back(Transaction{id, product_id, type, quantity, fields[4]});
    }

    return transactions;
}

bool CsvStorage::saveProducts(const std::vector<Product>& products) const {
    if (!ensureDirectoryExists()) {
        std::cerr << "[Error] Could not create data directory: " << data_dir << '\n';
        return false;
    }

    const std::string path = getFilePath("products.csv");
    std::ofstream file(path);
    if (!file.is_open()) {
        std::cerr << "[Error] Could not open file for writing: " << path << '\n';
        return false;
    }

    file << "id,name,category,price,quantity,min_stock,supplier_id\n";
    file << std::fixed << std::setprecision(2);
    for (const Product& p : products) {
        file << p.id << ','
             << p.name << ','
             << p.category << ','
             << p.price << ','
             << p.quantity << ','
             << p.min_stock << ','
             << p.supplier_id << '\n';
    }
    return file.good();
}

bool CsvStorage::saveSuppliers(const std::vector<Supplier>& suppliers) const {
    if (!ensureDirectoryExists()) {
        std::cerr << "[Error] Could not create data directory: " << data_dir << '\n';
        return false;
    }

    const std::string path = getFilePath("suppliers.csv");
    std::ofstream file(path);
    if (!file.is_open()) {
        std::cerr << "[Error] Could not open file for writing: " << path << '\n';
        return false;
    }

    file << "id,name,contact_email\n";
    for (const Supplier& s : suppliers) {
        file << s.id << ','
             << s.name << ','
             << s.contact_email << '\n';
    }
    return file.good();
}

bool CsvStorage::saveTransactions(const std::vector<Transaction>& transactions) const {
    if (!ensureDirectoryExists()) {
        std::cerr << "[Error] Could not create data directory: " << data_dir << '\n';
        return false;
    }

    const std::string path = getFilePath("transactions.csv");
    std::ofstream file(path);
    if (!file.is_open()) {
        std::cerr << "[Error] Could not open file for writing: " << path << '\n';
        return false;
    }

    file << "id,product_id,type,quantity,timestamp\n";
    for (const Transaction& t : transactions) {
        const char* type_str = (t.type == TransactionType::IN) ? "IN" : "OUT";
        file << t.id << ','
             << t.product_id << ','
             << type_str << ','
             << t.quantity << ','
             << t.timestamp << '\n';
    }
    return file.good();
}
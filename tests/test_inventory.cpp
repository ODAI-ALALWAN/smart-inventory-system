#include "InventoryManager.h"
#include <cassert>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <system_error>

namespace fs = std::filesystem;

namespace {

bool nearlyEqual(double a, double b) {
    return std::fabs(a - b) < 1e-6;
}

void resetDir(const fs::path& dir) {
    std::error_code ec;
    fs::remove_all(dir, ec);
}

void writeFile(const fs::path& path, const std::string& content) {
    std::error_code ec;
    fs::create_directories(path.parent_path(), ec);
    std::ofstream out(path);
    assert(out.is_open());
    out << content;
    out.close();
}

void testEmptyInventory(const fs::path& dir) {
    resetDir(dir);
    InventoryManager mgr(dir.string());
    mgr.loadData();

    assert(mgr.getAllProducts().empty());
    assert(mgr.getAllSuppliers().empty());
    assert(mgr.getAllTransactions().empty());
    assert(mgr.findProductById(1) == nullptr);
    assert(mgr.searchProductsByName("usb").empty());
    assert(mgr.getLowStockProducts().empty());
    assert(mgr.calculateTotalUnits() == 0);
    assert(nearlyEqual(mgr.calculateTotalInventoryValue(), 0.0));

    [[maybe_unused]] bool removed = mgr.removeProduct(1);
    [[maybe_unused]] bool edited = mgr.editProduct(1, "A", "B", 1.0, 1, 0);
    [[maybe_unused]] int tx_id = mgr.recordTransaction(1, TransactionType::IN, 5);
    assert(!removed);
    assert(!edited);
    assert(tx_id == -1);

    resetDir(dir);
}

void testValidationAndNegativeValues(const fs::path& dir) {
    resetDir(dir);
    InventoryManager mgr(dir.string());
    mgr.loadData();

    [[maybe_unused]] int r1 = mgr.addProduct("Item", "Cat", -1.0, 5, 1, 0);
    [[maybe_unused]] int r2 = mgr.addProduct("Item", "Cat", 5.0, -2, 1, 0);
    [[maybe_unused]] int r3 = mgr.addProduct("Item", "Cat", 5.0, 5, -1, 0);
    [[maybe_unused]] int r4 = mgr.addProduct("Item", "Cat", 5.0, 5, 1, -1);
    [[maybe_unused]] int r5 = mgr.addProduct("", "Cat", 5.0, 5, 1, 0);
    [[maybe_unused]] int r6 = mgr.addProduct("Bad,Name", "Cat", 5.0, 5, 1, 0);
    [[maybe_unused]] int r7 = mgr.addProduct("Item", "Bad\nCat", 5.0, 5, 1, 0);
    assert(r1 == -1 && r2 == -1 && r3 == -1 && r4 == -1);
    assert(r5 == -1 && r6 == -1 && r7 == -1);

    [[maybe_unused]] int s1 = mgr.addSupplier("", "a@example.com");
    [[maybe_unused]] int s2 = mgr.addSupplier("Tech, Co", "a@example.com");
    assert(s1 == -1 && s2 == -1);

    assert(mgr.getAllProducts().empty());
    assert(mgr.getAllSuppliers().empty());

    resetDir(dir);
}

void testCrudTransactionsAndHistory(const fs::path& dir) {
    resetDir(dir);
    InventoryManager mgr(dir.string());
    mgr.loadData();

    [[maybe_unused]] int sup_id = mgr.addSupplier("TechSupply", "sales@techsupply.com");
    assert(sup_id == 1);

    [[maybe_unused]] int p1 = mgr.addProduct("USB-C Cable 1m", "Cables", 7.99, 10, 15, sup_id);
    [[maybe_unused]] int p2 = mgr.addProduct("Wireless Mouse", "Peripherals", 24.50, 30, 5, sup_id);
    assert(p1 == 1 && p2 == 2);

    [[maybe_unused]] bool edited = mgr.editProduct(p1, "USB-C Cable 2m", "Cables", 8.50, 20, sup_id);
    assert(edited);

    [[maybe_unused]] Product* found = mgr.findProductById(p1);
    assert(found != nullptr);
    assert(found->name == "USB-C Cable 2m");
    assert(nearlyEqual(found->price, 8.50));
    assert(found->quantity == 10);

    [[maybe_unused]] int tx_in = mgr.recordTransaction(p1, TransactionType::IN, 5);
    assert(tx_in == 1);
    assert(mgr.findProductById(p1)->quantity == 15);

    [[maybe_unused]] int tx_over = mgr.recordTransaction(p1, TransactionType::OUT, 20);
    [[maybe_unused]] int tx_zero = mgr.recordTransaction(p1, TransactionType::IN, 0);
    [[maybe_unused]] int tx_neg = mgr.recordTransaction(p1, TransactionType::OUT, -3);
    assert(tx_over == -1 && tx_zero == -1 && tx_neg == -1);
    assert(mgr.findProductById(p1)->quantity == 15);

    [[maybe_unused]] int tx_out = mgr.recordTransaction(p1, TransactionType::OUT, 5);
    assert(tx_out == 2);
    assert(mgr.findProductById(p1)->quantity == 10);

    [[maybe_unused]] bool sup_removed = mgr.removeSupplier(sup_id);
    assert(!sup_removed);

    [[maybe_unused]] bool removed = mgr.removeProduct(p1);
    assert(removed);
    assert(mgr.findProductById(p1) == nullptr);
    assert(mgr.findProductById(p2) != nullptr);
    assert(mgr.resolveProductName(p1) == "[deleted product]");
    assert(mgr.getAllTransactions().size() == 2U);

    resetDir(dir);
}

void testSearchSortAndReports(const fs::path& dir) {
    resetDir(dir);
    InventoryManager mgr(dir.string());
    mgr.loadData();

    [[maybe_unused]] int id_a = mgr.addProduct("Keyboard Pro", "Input", 49.99, 3, 5, 0);
    [[maybe_unused]] int id_b = mgr.addProduct("HDMI Adapter", "Cables", 12.00, 25, 5, 0);
    [[maybe_unused]] int id_c = mgr.addProduct("Alpha Hub", "Hubs", 19.99, 10, 10, 0);
    assert(id_a == 1 && id_b == 2 && id_c == 3);

    [[maybe_unused]] auto search_res = mgr.searchProductsByName("hub");
    assert(search_res.size() == 1U && search_res[0].name == "Alpha Hub");
    assert(mgr.searchProductsByName("").empty());

    [[maybe_unused]] auto by_name_asc = mgr.getSortedProducts(SortField::Name, true);
    [[maybe_unused]] auto by_name_desc = mgr.getSortedProducts(SortField::Name, false);
    assert(by_name_asc.front().name == "Alpha Hub");
    assert(by_name_desc.front().name == "Keyboard Pro");

    [[maybe_unused]] auto by_price_asc = mgr.getSortedProducts(SortField::Price, true);
    [[maybe_unused]] auto by_price_desc = mgr.getSortedProducts(SortField::Price, false);
    assert(nearlyEqual(by_price_asc.front().price, 12.00));
    assert(nearlyEqual(by_price_desc.front().price, 49.99));

    [[maybe_unused]] auto by_qty_asc = mgr.getSortedProducts(SortField::Quantity, true);
    [[maybe_unused]] auto by_qty_desc = mgr.getSortedProducts(SortField::Quantity, false);
    assert(by_qty_asc.front().quantity == 3);
    assert(by_qty_desc.front().quantity == 25);

    assert(mgr.findProductById(id_a) != nullptr);
    assert(mgr.findProductById(id_a)->name == "Keyboard Pro");

    [[maybe_unused]] auto low = mgr.getLowStockProducts();
    assert(low.size() == 2U);
    assert(mgr.calculateTotalUnits() == 38);
    assert(nearlyEqual(mgr.calculateTotalInventoryValue(), 649.87));

    resetDir(dir);
}

void testDuplicateIdsAndCorruptedCsv(const fs::path& dir) {
    resetDir(dir);

    writeFile(dir / "products.csv",
              "id,name,category,price,quantity,min_stock,supplier_id\n"
              "5,First Cable,Cables,9.99,10,2,0\n"
              "5,Duplicate Cable,Cables,12.99,5,1,0\n"
              "bad,line,only,four\n"
              "6,Negative Price,Cables,-5.00,10,2,0\n"
              "7,Bad Qty,Cables,5.00,abc,2,0\n"
              "10,Valid Mouse,Peripherals,15.50,8,3,0\n");

    writeFile(dir / "suppliers.csv",
              "id,name,contact_email\n"
              "2,Alpha Supply,alpha@example.com\n"
              "2,Duplicate Supply,dup@example.com\n"
              "99,Missing Column\n");

    writeFile(dir / "transactions.csv",
              "id,product_id,type,quantity,timestamp\n"
              "3,5,IN,4,2026-12-01T10:00:00Z\n"
              "3,5,OUT,2,2026-12-01T11:00:00Z\n"
              "4,5,DROP,1,2026-12-01T12:00:00Z\n"
              "7,10,OUT,2,2026-12-01T13:00:00Z\n");

    InventoryManager mgr(dir.string());
    mgr.loadData();

    assert(mgr.getAllProducts().size() == 2U);
    assert(mgr.findProductById(5)->name == "First Cable");
    assert(mgr.findProductById(10)->name == "Valid Mouse");

    assert(mgr.getAllSuppliers().size() == 1U);
    assert(mgr.findSupplierById(2)->name == "Alpha Supply");

    assert(mgr.getAllTransactions().size() == 2U);
    assert(mgr.getAllTransactions()[0].type == TransactionType::IN);
    assert(mgr.getAllTransactions()[1].type == TransactionType::OUT);

    [[maybe_unused]] int next_id = mgr.addProduct("New Item", "Misc", 4.00, 1, 0, 0);
    assert(next_id == 11);

    resetDir(dir);
}

void testSaveLoadRoundTrip(const fs::path& dir) {
    resetDir(dir);

    {
        InventoryManager writer(dir.string());
        writer.loadData();

        [[maybe_unused]] int sup = writer.addSupplier("Nordic Tech", "orders@nordic.example");
        [[maybe_unused]] int p1 = writer.addProduct("SSD 1TB", "Storage", 89.95, 12, 4, sup);
        [[maybe_unused]] int p2 = writer.addProduct("RAM 16GB", "Memory", 55.50, 20, 5, sup);
        [[maybe_unused]] int t1 = writer.recordTransaction(p1, TransactionType::IN, 8);
        [[maybe_unused]] int t2 = writer.recordTransaction(p2, TransactionType::OUT, 5);
        [[maybe_unused]] bool saved = writer.saveAll();

        assert(sup == 1 && p1 == 1 && p2 == 2 && t1 == 1 && t2 == 2 && saved);
    }

    {
        InventoryManager reader(dir.string());
        reader.loadData();

        assert(reader.getAllSuppliers().size() == 1U);
        assert(reader.findSupplierById(1)->name == "Nordic Tech");

        assert(reader.getAllProducts().size() == 2U);
        assert(reader.findProductById(1)->quantity == 20);
        assert(nearlyEqual(reader.findProductById(1)->price, 89.95));
        assert(reader.findProductById(2)->quantity == 15);

        assert(reader.getAllTransactions().size() == 2U);
        assert(reader.getAllTransactions()[0].type == TransactionType::IN);
        assert(reader.getAllTransactions()[1].type == TransactionType::OUT);

        [[maybe_unused]] int next_p = reader.addProduct("Monitor 27", "Displays", 220.0, 4, 2, 1);
        assert(next_p == 3);
    }

    resetDir(dir);
}

} // namespace

int main() {
    const fs::path base_dir = fs::temp_directory_path() / "smart_inventory_tests";
    resetDir(base_dir);

    testEmptyInventory(base_dir / "empty");
    testValidationAndNegativeValues(base_dir / "validation");
    testCrudTransactionsAndHistory(base_dir / "crud");
    testSearchSortAndReports(base_dir / "search_sort");
    testDuplicateIdsAndCorruptedCsv(base_dir / "corrupted");
    testSaveLoadRoundTrip(base_dir / "round_trip");

    resetDir(base_dir);
    std::cout << "All 6 unit test suites passed successfully!" << std::endl;
    return 0;
}
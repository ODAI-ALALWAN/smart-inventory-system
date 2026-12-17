#include "CliApp.h"
#include "InventoryManager.h"

int main() {
    InventoryManager manager("data");
    manager.loadData();
    runCli(manager);
    return 0;
}
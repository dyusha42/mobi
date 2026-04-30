#include "common.h"
#include "server.h"
#include "gui.h"
#include "db.h"

#include <thread>
#include <iostream>

int main() {
    std::cout << "=== GPS Location Server ===\n";

    if (!db_init()) {
        std::cerr << "[main] PostgreSQL недоступен, продолжаем без БД.\n";
    }

    std::thread server_thread(run_server, 5557);
    std::thread gui_thread(run_gui);

    gui_thread.join();
    server_thread.join(); 

    db_close();

    std::cout << "[main] Завершено.\n";
    return 0;
}

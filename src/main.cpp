#include "console.hpp"

#include <exception>
#include <iostream>
#include <memory>

int main(int argc, char* argv[]) {
    if (argc > 2 || (argc == 2 && argv[1][0] == '\0')) {
        std::cerr << "Запуск: ./planner [файл_расписания]\n";
        return 2;
    }

    try {
        const char* path = argc == 2 ? argv[1] : "events.txt";
        planner::Planner planner(std::make_unique<planner::FileEventStorage>(path));
        planner::Console(planner).Run();
    } catch (const std::exception& error) {
        std::cerr << "Планировщик не запустился: " << error.what() << '\n';
        return 1;
    }
}

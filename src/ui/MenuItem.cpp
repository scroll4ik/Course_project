// src/ui/MenuItem.cpp
#include "ui/MenuItem.hpp"

#include <exception>
#include <iostream>

#include "core/io/SafeInput.hpp"

namespace ui {

void runMenu(const std::string& title, const std::vector<MenuItem>& items, const char* backTitle) {
    while (true) {
        std::cout << "\n--- " << title << " ---\n";
        for (std::size_t i = 0; i < items.size(); ++i) {
            std::cout << i + 1 << ". " << items[i].title << '\n';
        }
        std::cout << "0. " << backTitle << '\n';
        try {
            const int choice = core::io::inputInt(std::cin, "Выбор: ", "menu::choice",
                                                  0, static_cast<int>(items.size()));
            if (choice == 0) return;
            const MenuItem& item = items[static_cast<std::size_t>(choice) - 1];
            item.action();
            if (item.leaveAfter) return;
        } catch (const std::exception& ex) {
            std::cout << "Ошибка: " << ex.what() << '\n';
        }
    }
}

} // namespace ui

// include/ui/MenuItem.hpp
#pragma once

#include <functional>
#include <string>
#include <vector>

namespace ui {

struct MenuItem {
    std::string title;
    std::function<void()> action;
    bool leaveAfter = false;  // после действия выйти из меню (например, данные перезагружены)
};

// Общий цикл любого меню: пункты 1..n, 0 - назад; ошибки действий печатаются и меню продолжается
void runMenu(const std::string& title, const std::vector<MenuItem>& items,
             const char* backTitle = "Назад");

} // namespace ui

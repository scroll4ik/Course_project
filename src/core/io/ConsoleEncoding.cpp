// src/core/io/ConsoleEncoding.cpp
#include "core/io/ConsoleEncoding.hpp"

#include <cstdio>
#include <cstdlib>
#include <cstring>

#ifdef _WIN32
#include <io.h>
#include <windows.h>
#else
#include <unistd.h>
#endif

namespace core::io {

bool& colorEnabled() {
    static bool enabled = false;
    return enabled;
}

bool& clearEnabled() {
    static bool enabled = false;
    return enabled;
}

bool terminalSupportsColor() {
#ifdef _WIN32
    if (!_isatty(_fileno(stdout))) return false;  // вывод перенаправлен в файл
    HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode = 0;
    if (out == INVALID_HANDLE_VALUE || !GetConsoleMode(out, &mode)) return false;
    // На Windows обработку VT нужно включить явно; старая консоль откажет - тогда без цвета
    return SetConsoleMode(out, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING) != 0;
#else
    const char* term = std::getenv("TERM");
    return isatty(fileno(stdout)) && term && std::strcmp(term, "dumb") != 0;
#endif
}

ColorMode colorModeFromEnv() {
    const char* value = std::getenv("TRAIN_COLOR");
    if (value && std::strcmp(value, "always") == 0) return ColorMode::Always;
    if (value && std::strcmp(value, "never") == 0) return ColorMode::Never;
    return ColorMode::Auto;
}

void setupConsole(ColorMode mode) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
    const bool terminal = terminalSupportsColor();
    colorEnabled() = mode == ColorMode::Always || (mode == ColorMode::Auto && terminal);
    clearEnabled() = terminal;
}

void clearScreen() {
    if (clearEnabled()) std::fputs("\033[2J\033[3J\033[H", stdout);
}

std::string paint(const std::string& text, Style style) {
    if (!colorEnabled()) return text;
    static const char* codes[] = {"\033[1;36m", "\033[32m", "\033[33m", "\033[1;31m", "\033[90m"};
    return codes[static_cast<int>(style)] + text + "\033[0m";
}

} // namespace core::io

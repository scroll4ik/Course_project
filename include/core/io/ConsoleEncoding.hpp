// include/core/io/ConsoleEncoding.hpp
#pragma once

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

#ifdef _WIN32
#include <io.h>
#include <windows.h>
#else
#include <unistd.h>
#endif

namespace core::io {

// Смысловые стили вывода; цвет только подчёркивает подпись, смысл передаёт сам текст
enum class Style { Heading, Success, Warning, Error, Muted };
// Auto - цвет только в настоящем терминале; Always/Never - принудительно
enum class ColorMode { Auto, Always, Never };

inline bool& colorEnabled() {
    static bool enabled = false;
    return enabled;
}

// Очистка экрана разрешена только в настоящем терминале: в файл коды не попадают
inline bool& clearEnabled() {
    static bool enabled = false;
    return enabled;
}

// Есть ли у stdout терминал, понимающий ANSI-последовательности
inline bool terminalSupportsColor() {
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

// Режим берётся из переменной окружения TRAIN_COLOR=auto|always|never (по умолчанию auto)
inline ColorMode colorModeFromEnv() {
    const char* value = std::getenv("TRAIN_COLOR");
    if (value && std::strcmp(value, "always") == 0) return ColorMode::Always;
    if (value && std::strcmp(value, "never") == 0) return ColorMode::Never;
    return ColorMode::Auto;
}

inline void setupConsole(ColorMode mode) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
    const bool terminal = terminalSupportsColor();
    colorEnabled() = mode == ColorMode::Always || (mode == ColorMode::Auto && terminal);
    clearEnabled() = terminal;
}

// Стирает экран и историю прокрутки, курсор в начало
inline void clearScreen() {
    if (clearEnabled()) std::fputs("\033[2J\033[3J\033[H", stdout);
}

// Окрашенный фрагмент; стиль сбрасывается сразу после него. Без цвета - тот же текст
inline std::string paint(const std::string& text, Style style) {
    if (!colorEnabled()) return text;
    static const char* codes[] = {"\033[1;36m", "\033[32m", "\033[33m", "\033[1;31m", "\033[90m"};
    return codes[static_cast<int>(style)] + text + "\033[0m";
}

} // namespace core::io

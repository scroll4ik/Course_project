// include/core/io/ConsoleEncoding.hpp
#pragma once

#include <string>

namespace core::io {

// Смысловые стили вывода; цвет только подчёркивает подпись, смысл передаёт сам текст
enum class Style { Heading, Success, Warning, Error, Muted };

// Auto - цвет только в настоящем терминале; Always/Never - принудительно
enum class ColorMode { Auto, Always, Never };

bool& colorEnabled();
// Очистка экрана разрешена только в настоящем терминале: в файл коды не попадают
bool& clearEnabled();

// Есть ли у stdout терминал, понимающий ANSI-последовательности
bool terminalSupportsColor();
// Режим берётся из переменной окружения TRAIN_COLOR=auto|always|never (по умолчанию auto)
ColorMode colorModeFromEnv();
// Кодировка UTF-8 и выбор цвета/очистки
void setupConsole(ColorMode mode);
// Стирает экран и историю прокрутки, курсор в начало
void clearScreen();
// Окрашенный фрагмент; стиль сбрасывается сразу после него. Без цвета - тот же текст
std::string paint(const std::string& text, Style style);

} // namespace core::io

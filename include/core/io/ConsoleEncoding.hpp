// include/core/io/ConsoleEncoding.hpp
#pragma once

#ifdef _WIN32
#include <windows.h>
#endif

namespace core::io {

inline void setupUtf8Console() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
}

} // namespace core::io
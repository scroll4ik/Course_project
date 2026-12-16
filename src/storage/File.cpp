// src/storage/File.cpp
#include "storage/File.hpp"

#include <filesystem>
#include <limits>

namespace storage {

namespace fs = std::filesystem;

File::File(std::string path) : filePath(std::move(path)) {}

File::~File() { close(); }

bool File::exists(const std::string& path) { return fs::exists(path); }

void File::openRead() {
    close();
    file.open(filePath, std::ios::in);
    if (!file.is_open()) {
        throw core::FileException("Не удалось открыть файл для чтения: " + filePath,
                                  core::ErrorCode::FileOpenFailed, "File::openRead");
    }
}

void File::openWrite() {
    close();
    const fs::path parent = fs::path(filePath).parent_path();
    if (!parent.empty()) fs::create_directories(parent);

    file.open(filePath, std::ios::out | std::ios::trunc);
    if (!file.is_open()) {
        throw core::FileException("Не удалось открыть файл для записи: " + filePath,
                                  core::ErrorCode::FileOpenFailed, "File::openWrite");
    }
    file.precision(std::numeric_limits<double>::max_digits10);  // double сохраняется без потерь
}

void File::close() noexcept {
    if (file.is_open()) file.close();
    file.clear();
}

bool File::isOpen() const noexcept { return file.is_open(); }

void File::requireOpen() const {
    if (!file.is_open()) {
        throw core::FileException("Файл не открыт: " + filePath,
                                  core::ErrorCode::FileOpenFailed, "File::requireOpen");
    }
}

void File::checkStream(const char* action) const {
    if (file.fail()) throwCorrupted(action);
}

void File::throwCorrupted(const char* what) const {
    throw core::FileException(std::string("Файл повреждён (") + what + "): " + filePath,
                              core::ErrorCode::FileCorrupted, "File");
}

const std::string& File::path() const noexcept { return filePath; }

std::fstream& File::stream() {
    requireOpen();
    return file;
}

void File::check(const char* action) const { checkStream(action); }

} // namespace storage
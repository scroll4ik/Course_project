#include "storage/File.hpp"

#include <filesystem>

namespace storage {

namespace fs = std::filesystem;

File::File(std::string path) : filePath(std::move(path)) {}

File::~File() { close(); }

bool File::exists(const std::string& path) { return fs::exists(path); }

void File::openRead() {
    close();
    stream.open(filePath, std::ios::in);
    if (!stream.is_open()) {
        throw core::FileException("Не удалось открыть файл для чтения: " + filePath,
                                  core::ErrorCode::FileOpenFailed, "File::openRead");
    }
}

void File::openWrite() {
    close();
    const fs::path parent = fs::path(filePath).parent_path();
    if (!parent.empty()) fs::create_directories(parent);

    stream.open(filePath, std::ios::out | std::ios::trunc);
    if (!stream.is_open()) {
        throw core::FileException("Не удалось открыть файл для записи: " + filePath,
                                  core::ErrorCode::FileOpenFailed, "File::openWrite");
    }
}

void File::close() noexcept {
    if (stream.is_open()) stream.close();
    stream.clear();
}

bool File::isOpen() const noexcept { return stream.is_open(); }

void File::requireOpen() const {
    if (!stream.is_open()) {
        throw core::FileException("Файл не открыт: " + filePath,
                                  core::ErrorCode::FileOpenFailed, "File::requireOpen");
    }
}

void File::checkStream(const char* action) const {
    if (stream.fail()) throwCorrupted(action);
}

void File::throwCorrupted(const char* what) const {
    throw core::FileException(std::string("Файл повреждён (") + what + "): " + filePath,
                              core::ErrorCode::FileCorrupted, "File");
}

} // namespace storage
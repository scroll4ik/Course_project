// src/storage/File.cpp
#include "storage/File.hpp"

#include "core/exceptions/Exceptions.hpp"

namespace storage {

File::File(std::string path) : path(std::move(path)) {}

File::~File() noexcept { close(); }

const std::string& File::getPath() const noexcept { return path; }

bool File::isOpen() const noexcept { return stream.is_open(); }

bool File::exists() const {
    std::ifstream probe(path);
    return probe.good();
}

void File:: openRead() {
    close();
    stream.clear();
    stream.open(path, std::ios::in | formatMode());
    if (!stream.is_open()) {
        throw core::FileException("Не удалось открыть файл для чтения: " + path,
                                  core::ErrorCode::FileError, "File::openRead");
    }
}

void File::openWrite(bool append) {
    close();
    stream.clear();
    const std::ios::openmode mode =
        std::ios::out | formatMode() | (append ? std::ios::app : std::ios::trunc);
    stream.open(path, mode);
    if (!stream.is_open()) {
        throw core::FileException("Не удалось открыть файл для записи: " + path,
                                  core::ErrorCode::FileError, "File::openWrite");
    }
}

void File::close() noexcept {
    if (stream.is_open()) stream.close();
}

void File::ensureOpen(const char* operation) const {
    if (!stream.is_open()) {
        throw core::FileException("Файл не открыт: " + path,
                                  core::ErrorCode::FileError, operation);
    }
}

} // namespace storage
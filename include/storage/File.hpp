// include/storage/File.hpp
#pragma once

#include <fstream>
#include <ios>
#include <memory>
#include <string>
#include <type_traits>

namespace storage {

namespace detail {

// Для полиморфных типов (Train) читаем unique_ptr<T>, для обычных — значение T
template <typename T>
using FileItem = std::conditional_t<std::is_polymorphic_v<T>, std::unique_ptr<T>, T>;

} // namespace detail

class File {
public:
    explicit File(std::string path);
    virtual ~File() noexcept;

    File(const File&) = delete;
    File& operator=(const File&) = delete;
    File(File&&) noexcept = default;
    File& operator=(File&&) noexcept = default;

    const std::string& getPath() const noexcept;
    bool isOpen() const noexcept;
    bool exists() const;

    void openRead();
    void openWrite(bool append = false);
    void close() noexcept;

protected:
    // Дополнительный флаг режима: binary для бинарного файла, 0 для текстового
    virtual std::ios::openmode formatMode() const noexcept = 0;

    void ensureOpen(const char* operation) const;

    std::string path;
    std::fstream stream;
};

} // namespace storage
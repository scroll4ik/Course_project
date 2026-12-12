// include/storage/BinaryFile.hpp
#pragma once

#include <functional>
#include <memory>
#include <vector>
#include "core/exceptions/Exceptions.hpp"
#include "storage/File.hpp"

namespace storage {

template <typename T>
class BinaryFile : public File {
public:
    using Item = detail::FileItem<T>;
    using Factory = std::function<std::unique_ptr<T>(int)>;

    explicit BinaryFile(std::string path, Factory factory = nullptr)
        : File(std::move(path)), factory(std::move(factory)) {}

    BinaryFile& operator<<(const T& entity) {
        ensureOpen("BinaryFile::write");
        if constexpr (std::is_polymorphic_v<T>) {
            const int tag = static_cast<int>(entity.kind());
            stream.write(reinterpret_cast<const char*>(&tag), sizeof tag);
        }
        entity.writeBinary(stream);
        if (!stream) fail("Ошибка записи в файл: " + path, "BinaryFile::write");
        return *this;
    }

    BinaryFile& operator>>(T& entity) {
        static_assert(!std::is_polymorphic_v<T>,
                      "Для полиморфных типов используйте operator>>(std::unique_ptr<T>&)");
        ensureOpen("BinaryFile::read");
        entity.readBinary(stream);
        checkRead();
        return *this;
    }

    BinaryFile& operator>>(std::unique_ptr<T>& entity) {
        static_assert(std::is_polymorphic_v<T>,
                      "Для обычных типов используйте operator>>(T&)");
        ensureOpen("BinaryFile::read");
        if (!factory) fail("Не задана фабрика объектов", "BinaryFile::read");

        int tag = 0;
        stream.read(reinterpret_cast<char*>(&tag), sizeof tag);
        checkRead();

        entity = factory(tag);
        if (!entity) fail("Неизвестный тип объекта в файле", "BinaryFile::read");
        entity->readBinary(stream);
        checkRead();
        return *this;
    }

    template <typename Iter>
    void writeAll(Iter first, Iter last) {
        for (; first != last; ++first) {
            *this << derefValue(*first);
        }
    }

    std::vector<Item> readAll() {
        ensureOpen("BinaryFile::readAll");
        std::vector<Item> result;
        while (stream.peek() != std::char_traits<char>::eof()) {
            Item item{};
            *this >> item;
            result.push_back(std::move(item));
        }
        return result;
    }

protected:
    std::ios::openmode formatMode() const noexcept override { return std::ios::binary; }

private:
    void checkRead() const {
        if (!stream) fail("Файл повреждён или закончился: " + path, "BinaryFile::read");
    }

    [[noreturn]] static void fail(const std::string& msg, const char* ctx) {
        throw core::FileException(msg, core::ErrorCode::FileError, ctx);
    }

    template <typename V>
    static const T& derefValue(const V& value) {
        if constexpr (std::is_convertible_v<const V&, const T&>) return value;
        else return *value;
    }

    Factory factory;
};

} // namespace storage
// include/storage/TextFile.hpp
#pragma once

#include <functional>
#include <iterator>
#include <memory>
#include <string>
#include <vector>

#include "core/exceptions/Exceptions.hpp"
#include "storage/File.hpp"

namespace storage {

template <typename T>
class TextFile : public File {
public:
    using Item = detail::FileItem<T>;
    using Factory = std::function<std::unique_ptr<T>(int)>;

    explicit TextFile(std::string path, Factory factory = nullptr)
        : File(std::move(path)), factory(std::move(factory)) {}

    TextFile& operator<<(const T& entity) {
        ensureOpen("TextFile::write");
        if constexpr (std::is_polymorphic_v<T>) {
            stream << static_cast<int>(entity.kind()) << '\n';
        }
        entity.writeText(stream);
        stream << '\n';
        if (!stream) fail("Ошибка записи в файл: " + path, "TextFile::write");
        return *this;
    }

    // Для обычных (неполиморфных) типов
    TextFile& operator>>(T& entity) {
        static_assert(!std::is_polymorphic_v<T>,
                      "Для полиморфных типов используйте operator>>(std::unique_ptr<T>&)");
        ensureOpen("TextFile::read");
        entity.readText(stream);
        checkRead();
        return *this;
    }

    // Для полиморфных типов: тип объекта определяется тегом в файле
    TextFile& operator>>(std::unique_ptr<T>& entity) {
        static_assert(std::is_polymorphic_v<T>,
                      "Для обычных типов используйте operator>>(T&)");
        ensureOpen("TextFile::read");
        if (!factory) fail("Не задана фабрика объектов", "TextFile::read");

        int tag = 0;
        stream >> tag;
        checkRead();

        entity = factory(tag);
        if (!entity) fail("Неизвестный тип объекта в файле", "TextFile::read");
        entity->readText(stream);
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
        ensureOpen("TextFile::readAll");
        std::vector<Item> result;
        while (hasMore()) {
            Item item{};
            *this >> item;
            result.push_back(std::move(item));
        }
        return result;
    }

protected:
    std::ios::openmode formatMode() const noexcept override { return std::ios::openmode{}; }

private:
    bool hasMore() {
        stream >> std::ws;
        return stream.peek() != std::char_traits<char>::eof();
    }

    void checkRead() const {
        if (!stream) fail("Файл повреждён или закончился: " + path, "TextFile::read");
    }

    [[noreturn]] static void fail(const std::string& msg, const char* ctx) {
        throw core::FileException(msg, core::ErrorCode::FileError, ctx);
    }

    // Позволяет передавать в writeAll как значения, так и умные указатели
    template <typename V>
    static const T& derefValue(const V& value) {
        if constexpr (std::is_convertible_v<const V&, const T&>) return value;
        else return *value;
    }

    Factory factory;
};

} // namespace storage
#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <string_view>

class Reader {
public:
    explicit Reader(const std::filesystem::path& path);
    ~Reader() noexcept;

    Reader(const Reader&) = delete;
    Reader& operator=(const Reader&) = delete;

    Reader(Reader&& other) noexcept;
    Reader& operator=(Reader&& other) noexcept;

    const std::uint8_t* data() const noexcept;
    std::size_t size() const noexcept;
    std::string_view view() const noexcept;
    bool valid() const noexcept;
    const std::uint8_t* at(std::size_t offset, std::size_t length) const noexcept;

private:
    void close() noexcept;

    std::uint8_t* data_ = nullptr;
    std::size_t size_ = 0;

#if defined(_WIN32)
    void* file_ = nullptr;
    void* mapping_ = nullptr;
#endif
};

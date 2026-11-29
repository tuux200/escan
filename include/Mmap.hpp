#pragma once

#include <cstddef>
#include <filesystem>
#include <string_view>

class MappedFile {
private:
    void* data_ = nullptr;
    std::size_t size_ = 0;

public:
    explicit MappedFile(const std::filesystem::path& path);
    ~MappedFile() noexcept;

    MappedFile(const MappedFile&) = delete;
    MappedFile& operator=(const MappedFile&) = delete;

    MappedFile(MappedFile&& other) noexcept;
    MappedFile& operator=(MappedFile&& other) noexcept;

    std::string_view data() const noexcept;
};

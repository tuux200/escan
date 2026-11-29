#include "include/Reader.hpp"

#include <stdexcept>
#include <utility>

#if defined(_WIN32)
#include <windows.h>
#else
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

Reader::Reader(const std::filesystem::path& path) {
#if defined(_WIN32)
    HANDLE file = CreateFileW(
        path.wstring().c_str(),
        GENERIC_READ,
        FILE_SHARE_READ,
        nullptr,
        OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL,
        nullptr
    );

    if (file == INVALID_HANDLE_VALUE) {
        throw std::runtime_error("open failed: " + path.string());
    }

    LARGE_INTEGER fileSize{};
    if (!GetFileSizeEx(file, &fileSize)) {
        CloseHandle(file);
        throw std::runtime_error("size failed: " + path.string());
    }

    if (fileSize.QuadPart <= 0) {
        CloseHandle(file);
        return;
    }

    HANDLE mapping = CreateFileMappingW(file, nullptr, PAGE_READONLY, 0, 0, nullptr);
    if (mapping == nullptr) {
        CloseHandle(file);
        throw std::runtime_error("mapping failed: " + path.string());
    }

    void* mapped = MapViewOfFile(mapping, FILE_MAP_READ, 0, 0, 0);
    if (mapped == nullptr) {
        CloseHandle(mapping);
        CloseHandle(file);
        throw std::runtime_error("map view failed: " + path.string());
    }

    file_ = file;
    mapping_ = mapping;
    data_ = static_cast<std::uint8_t*>(mapped);
    size_ = static_cast<std::size_t>(fileSize.QuadPart);
#else
    int fd = ::open(path.c_str(), O_RDONLY);
    if (fd < 0) {
        throw std::runtime_error("open failed: " + path.string());
    }

    struct stat info{};
    if (::fstat(fd, &info) < 0) {
        ::close(fd);
        throw std::runtime_error("fstat failed: " + path.string());
    }

    if (!S_ISREG(info.st_mode)) {
        ::close(fd);
        throw std::runtime_error("not a regular file: " + path.string());
    }

    size_ = static_cast<std::size_t>(info.st_size);
    if (size_ == 0) {
        ::close(fd);
        return;
    }

    void* mapped = ::mmap(nullptr, size_, PROT_READ, MAP_PRIVATE, fd, 0);
    ::close(fd);

    if (mapped == MAP_FAILED) {
        throw std::runtime_error("mmap failed: " + path.string());
    }

    data_ = static_cast<std::uint8_t*>(mapped);
    ::madvise(data_, size_, MADV_SEQUENTIAL);
#endif
}

Reader::~Reader() noexcept {
    close();
}

Reader::Reader(Reader&& other) noexcept {
    *this = std::move(other);
}

Reader& Reader::operator=(Reader&& other) noexcept {
    if (this != &other) {
        close();
        data_ = std::exchange(other.data_, nullptr);
        size_ = std::exchange(other.size_, 0);
#if defined(_WIN32)
        file_ = std::exchange(other.file_, nullptr);
        mapping_ = std::exchange(other.mapping_, nullptr);
#endif
    }
    return *this;
}

const std::uint8_t* Reader::data() const noexcept {
    return data_;
}

std::size_t Reader::size() const noexcept {
    return size_;
}

std::string_view Reader::view() const noexcept {
    if (data_ == nullptr) {
        return {};
    }
    return {reinterpret_cast<const char*>(data_), size_};
}

bool Reader::valid() const noexcept {
    return data_ != nullptr && size_ != 0;
}

const std::uint8_t* Reader::at(std::size_t offset, std::size_t length) const noexcept {
    if (data_ == nullptr || offset > size_ || length > size_ - offset) {
        return nullptr;
    }
    return data_ + offset;
}

void Reader::close() noexcept {
#if defined(_WIN32)
    if (data_ != nullptr) {
        UnmapViewOfFile(data_);
        data_ = nullptr;
    }
    if (mapping_ != nullptr) {
        CloseHandle(static_cast<HANDLE>(mapping_));
        mapping_ = nullptr;
    }
    if (file_ != nullptr) {
        CloseHandle(static_cast<HANDLE>(file_));
        file_ = nullptr;
    }
#else
    if (data_ != nullptr) {
        ::munmap(data_, size_);
        data_ = nullptr;
    }
#endif
    size_ = 0;
}

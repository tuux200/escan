#include "include/Mmap.hpp"
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

#include <stdexcept>
#include <utility>

MappedFile::MappedFile(const std::filesystem::path& path) {
    int fd = ::open(path.c_str(), O_RDONLY);
    if (fd < 0) {
        throw std::runtime_error("open failed: " + path.string());
    }

    struct stat st{};
    if (::fstat(fd, &st) < 0) {
        ::close(fd);
        throw std::runtime_error("fstat error");
    }

    if (!S_ISREG(st.st_mode)) {
        ::close(fd);
        throw std::runtime_error("not a regular file: " + path.string());
    }

    size_ = static_cast<std::size_t>(st.st_size);
    if (size_ == 0) {
        ::close(fd);
        return;
    }

    void* mapped = ::mmap(nullptr, size_, PROT_READ, MAP_PRIVATE, fd, 0);
    ::close(fd);

    if (mapped == MAP_FAILED) {
        throw std::runtime_error("mmap failed");
    }

    data_ = mapped;
    ::madvise(data_, size_, MADV_SEQUENTIAL);
}

MappedFile::~MappedFile() noexcept {
    if (data_ != nullptr) {
        ::munmap(data_, size_);
    }
}

MappedFile::MappedFile(MappedFile&& other) noexcept
    : data_(std::exchange(other.data_, nullptr)),
      size_(std::exchange(other.size_, 0)) {}

MappedFile& MappedFile::operator=(MappedFile&& other) noexcept {
    if (this != &other) {
        if (data_ != nullptr) {
            ::munmap(data_, size_);
        }
        data_ = std::exchange(other.data_, nullptr);
        size_ = std::exchange(other.size_, 0);
    }
    return *this;
}

std::string_view MappedFile::data() const noexcept {
    return {static_cast<const char*>(data_), size_};
}

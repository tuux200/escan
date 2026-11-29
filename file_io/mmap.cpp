#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#include <vector>
#include <cstring>
#include <filesystem>
#include <stdexcept>
#include <string_view>
#include <utility>
#include <iostream>
#include "include/Elf.hpp"

class MappedFile {
private:
    void* data_ = nullptr;
    size_t size_ = 0;

public:
    explicit MappedFile(const std::filesystem::path& path) {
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

        size_ = static_cast<size_t>(st.st_size);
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

    ~MappedFile() noexcept {
        if (data_ != nullptr) {
            ::munmap(data_, size_);
        }
    }

    MappedFile(const MappedFile&) = delete;
    MappedFile& operator=(const MappedFile&) = delete;

    MappedFile(MappedFile&& other) noexcept
        : data_(std::exchange(other.data_, nullptr)),
          size_(std::exchange(other.size_, 0)) {}

    MappedFile& operator=(MappedFile&& other) noexcept {
        if (this != &other) {
            if (data_ != nullptr) {
                ::munmap(data_, size_);
            }
            data_ = std::exchange(other.data_, nullptr);
            size_ = std::exchange(other.size_, 0);
        }
        return *this;
    }

    std::string_view data() const noexcept {
        return {static_cast<const char*>(data_), size_};
    }

    size_t get_size() const noexcept { return size_; }

    
    void parseStrings() const {
        for (size_t i = 0;i < size_; ++i) {
            if (data()[i] == '\0') {
                std::cout << '\n';
            } else {
                std::cout << data()[i];
            }
        }
    }

};

int main() {
  try {
      std::filesystem::path p;
      if (!(std::cin >> p)) {
	std::cerr << "Ошибка чтения  путь к файлу" << '\n';
      } 

      MappedFile mmap_file(p);
      mmap_file.parseStrings();
   } catch (const std::exception& e) {
	   std::cerr << "Ошибка: " << e.what() << '\n';
	   return 1;
   }

  return 0;
}

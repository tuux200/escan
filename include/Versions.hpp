#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include "include/Elf.hpp"
#include "include/Reader.hpp"

namespace elf {

struct VersionName {
    std::string name;
    bool hidden = false;
};

}

template <typename Shdr, typename Versym>
std::vector<std::vector<elf::VersionName>> readVersionNames(
    const Reader& reader,
    const std::vector<Shdr>& sections,
    elf::ByteOrder order
);

extern template std::vector<std::vector<elf::VersionName>>
readVersionNames<elf::Elf32_Shdr, elf::Elf64_Half>(
    const Reader& reader,
    const std::vector<elf::Elf32_Shdr>& sections,
    elf::ByteOrder order
);

extern template std::vector<std::vector<elf::VersionName>>
readVersionNames<elf::Elf64_Shdr, elf::Elf64_Half>(
    const Reader& reader,
    const std::vector<elf::Elf64_Shdr>& sections,
    elf::ByteOrder order
);

template <typename Ehdr>
void parseVersions(const Reader& reader, const Ehdr& header, elf::ByteOrder order);

extern template void parseVersions<elf::Elf32_Ehdr>(
    const Reader& reader,
    const elf::Elf32_Ehdr& header,
    elf::ByteOrder order
);

extern template void parseVersions<elf::Elf64_Ehdr>(
    const Reader& reader,
    const elf::Elf64_Ehdr& header,
    elf::ByteOrder order
);

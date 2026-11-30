#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include "include/Elf.hpp"
#include "include/Reader.hpp"
#include "include/Versions.hpp"

bool checkSections(const elf::Elf64_Half e_shnum, const elf::Elf64_Off e_shoff);

template <typename Shdr>
std::vector<Shdr> readSectionHeaders(
    const Reader& reader,
    elf::Elf64_Off offset,
    elf::Elf64_Half count,
    elf::Elf64_Half entrySize,
    elf::ByteOrder order
);

template <typename Shdr>
std::string readStringTable(
    const Reader& reader,
    const std::vector<Shdr>& sections,
    std::size_t index,
    elf::ByteOrder order
);

template <typename Shdr>
void printSectionsNames(const std::vector<Shdr>& sections, const std::string& shstrtab);

template <typename Shdr, typename Sym>
void printSymbols(
    const Reader& reader,
    const std::vector<Shdr>& sections,
    elf::ByteOrder order,
    const std::string& shstrtab,
    const std::vector<std::vector<elf::VersionName>>& versions
);

template <typename Shdr, typename Sym>
void printFunctionsNames(
    const Reader& reader,
    const std::vector<Shdr>& sections,
    elf::ByteOrder order
);

template <typename Ehdr>
void parseSections(const Reader& reader, const Ehdr& header, elf::ByteOrder order);

extern template std::vector<elf::Elf32_Shdr> readSectionHeaders<elf::Elf32_Shdr>(
    const Reader& reader,
    elf::Elf64_Off offset,
    elf::Elf64_Half count,
    elf::Elf64_Half entrySize,
    elf::ByteOrder order
);

extern template std::vector<elf::Elf64_Shdr> readSectionHeaders<elf::Elf64_Shdr>(
    const Reader& reader,
    elf::Elf64_Off offset,
    elf::Elf64_Half count,
    elf::Elf64_Half entrySize,
    elf::ByteOrder order
);

extern template std::string readStringTable<elf::Elf32_Shdr>(
    const Reader& reader,
    const std::vector<elf::Elf32_Shdr>& sections,
    std::size_t index,
    elf::ByteOrder order
);

extern template std::string readStringTable<elf::Elf64_Shdr>(
    const Reader& reader,
    const std::vector<elf::Elf64_Shdr>& sections,
    std::size_t index,
    elf::ByteOrder order
);

extern template void parseSections<elf::Elf32_Ehdr>(
    const Reader& reader,
    const elf::Elf32_Ehdr& header,
    elf::ByteOrder order
);

extern template void parseSections<elf::Elf64_Ehdr>(
    const Reader& reader,
    const elf::Elf64_Ehdr& header,
    elf::ByteOrder order
);

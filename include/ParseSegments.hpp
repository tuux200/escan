#pragma once

#include <cstddef>
#include <vector>

#include "include/Elf.hpp"
#include "include/Reader.hpp"

bool checkSegments(const elf::Elf64_Half e_phnum, const elf::Elf64_Off e_phoff);

template <typename Phdr>
std::vector<Phdr> readProgramHeaders(
    const Reader& reader,
    elf::Elf64_Off offset,
    elf::Elf64_Half count,
    elf::Elf64_Half entrySize,
    elf::ByteOrder order
);

template <typename Phdr>
bool vaddrToOffset(
    const std::vector<Phdr>& segments,
    elf::Elf64_Addr vaddr,
    elf::Elf64_Off& offset
);

template <typename Phdr>
void printSegments(const Reader& reader, const std::vector<Phdr>& segments);

template <typename Phdr, typename Dyn>
void printDynamicLibs(
    const Reader& reader,
    const std::vector<Phdr>& segments,
    elf::ByteOrder order
);

template <typename Ehdr>
void parseSegments(const Reader& reader, const Ehdr& header, elf::ByteOrder order);

extern template std::vector<elf::Elf32_Phdr> readProgramHeaders<elf::Elf32_Phdr>(
    const Reader& reader,
    elf::Elf64_Off offset,
    elf::Elf64_Half count,
    elf::Elf64_Half entrySize,
    elf::ByteOrder order
);

extern template std::vector<elf::Elf64_Phdr> readProgramHeaders<elf::Elf64_Phdr>(
    const Reader& reader,
    elf::Elf64_Off offset,
    elf::Elf64_Half count,
    elf::Elf64_Half entrySize,
    elf::ByteOrder order
);

extern template bool vaddrToOffset<elf::Elf32_Phdr>(
    const std::vector<elf::Elf32_Phdr>& segments,
    elf::Elf64_Addr vaddr,
    elf::Elf64_Off& offset
);

extern template bool vaddrToOffset<elf::Elf64_Phdr>(
    const std::vector<elf::Elf64_Phdr>& segments,
    elf::Elf64_Addr vaddr,
    elf::Elf64_Off& offset
);

extern template void printDynamicLibs<elf::Elf32_Phdr, elf::Elf32_Dyn>(
    const Reader& reader,
    const std::vector<elf::Elf32_Phdr>& segments,
    elf::ByteOrder order
);

extern template void printDynamicLibs<elf::Elf64_Phdr, elf::Elf64_Dyn>(
    const Reader& reader,
    const std::vector<elf::Elf64_Phdr>& segments,
    elf::ByteOrder order
);

extern template void parseSegments<elf::Elf32_Ehdr>(
    const Reader& reader,
    const elf::Elf32_Ehdr& header,
    elf::ByteOrder order
);

extern template void parseSegments<elf::Elf64_Ehdr>(
    const Reader& reader,
    const elf::Elf64_Ehdr& header,
    elf::ByteOrder order
);

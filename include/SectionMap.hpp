#pragma once

#include "include/Elf.hpp"
#include "include/Reader.hpp"

template <typename Ehdr>
void parseSectionMap(const Reader& reader, const Ehdr& header, elf::ByteOrder order);

extern template void parseSectionMap<elf::Elf32_Ehdr>(
    const Reader& reader,
    const elf::Elf32_Ehdr& header,
    elf::ByteOrder order
);

extern template void parseSectionMap<elf::Elf64_Ehdr>(
    const Reader& reader,
    const elf::Elf64_Ehdr& header,
    elf::ByteOrder order
);

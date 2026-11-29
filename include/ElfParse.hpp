#pragma once

#include "include/Elf.hpp"
#include "include/Reader.hpp"

bool checkMAGIC(const unsigned char ident[elf::EI_NIDENT]);
void printMAGIC(const unsigned char ident[elf::EI_NIDENT]);
void printCLASS(const unsigned char e_ident[elf::EI_NIDENT]);
void printDATA(const unsigned char e_ident[elf::EI_NIDENT]);
void printElfType(const elf::Elf64_Half e_type);
void printElfVersion(const elf::Elf64_Word e_version);
void printOS(const unsigned char e_ident[elf::EI_NIDENT]);
void printARCH(const elf::Elf64_Half e_machine);

template <typename Addr>
void printENTRY(const Addr e_entry);

template <typename Ehdr>
void printHeaderLayout(const Ehdr& header);

template <typename Ehdr>
void readElf(const Reader& reader, const Ehdr& header, elf::ByteOrder order);

extern template void printENTRY<elf::Elf32_Addr>(const elf::Elf32_Addr e_entry);
extern template void printENTRY<elf::Elf64_Addr>(const elf::Elf64_Addr e_entry);

extern template void printHeaderLayout<elf::Elf32_Ehdr>(const elf::Elf32_Ehdr& header);
extern template void printHeaderLayout<elf::Elf64_Ehdr>(const elf::Elf64_Ehdr& header);

extern template void readElf<elf::Elf32_Ehdr>(
    const Reader& reader,
    const elf::Elf32_Ehdr& header,
    elf::ByteOrder order
);

extern template void readElf<elf::Elf64_Ehdr>(
    const Reader& reader,
    const elf::Elf64_Ehdr& header,
    elf::ByteOrder order
);

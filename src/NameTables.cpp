#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

#if defined(_MSC_VER)
#include <dbghelp.h>
#else
#include <cxxabi.h>
#endif

#include "include/Elf.hpp"
#include "include/NameTables.hpp"
#include "include/Reader.hpp"

static std::string demangleName(const char* name) {
#if defined(_MSC_VER)
    char buffer[1024];
    if (UnDecorateSymbolName(name, buffer, sizeof(buffer), UNDNAME_COMPLETE) != 0) {
        return buffer;
    }
    return name;
#else
    int status = 0;
    char* result = abi::__cxa_demangle(name, nullptr, nullptr, &status);
    if (status == 0 && result != nullptr) {
        std::string value(result);
        std::free(result);
        return value;
    }
    return name;
#endif
}

bool checkSections(const elf::Elf64_Half e_shnum, const elf::Elf64_Off e_shoff) {
    return e_shnum != 0 && e_shoff != 0;
}

template <typename Shdr>
std::vector<Shdr> readSectionHeaders(
    const Reader& reader,
    elf::Elf64_Off offset,
    elf::Elf64_Half count,
    elf::Elf64_Half entrySize,
    elf::ByteOrder order
) {
    if (count == 0 || entrySize < sizeof(Shdr)) {
        return {};
    }

    const auto stride = static_cast<std::size_t>(entrySize);
    const auto byteCount64 = static_cast<elf::Elf64_Xword>(count) * stride;
    if (byteCount64 > reader.size()) {
        return {};
    }

    const auto byteCount = static_cast<std::size_t>(byteCount64);
    const auto* raw = reader.at(static_cast<std::size_t>(offset), byteCount);
    if (raw == nullptr) {
        return {};
    }

    std::vector<Shdr> sections;
    sections.reserve(count);

    for (std::size_t i = 0; i < count; ++i) {
        sections.push_back(elf::readObject<Shdr>(raw + i * stride, order));
    }

    return sections;
}

template <typename Shdr>
std::string readStringTable(
    const Reader& reader,
    const std::vector<Shdr>& sections,
    std::size_t index,
    elf::ByteOrder order
) {
    (void)order;

    if (index >= sections.size()) {
        return {};
    }

    const auto& section = sections[index];
    if (section.sh_size == 0) {
        return {};
    }

    if (section.sh_offset > reader.size() || section.sh_size > reader.size() - section.sh_offset) {
        return {};
    }

    const auto* raw = reader.at(
        static_cast<std::size_t>(section.sh_offset),
        static_cast<std::size_t>(section.sh_size)
    );

    if (raw == nullptr) {
        return {};
    }

    return std::string(reinterpret_cast<const char*>(raw), static_cast<std::size_t>(section.sh_size));
}

template <typename Shdr>
void printSectionsNames(const std::vector<Shdr>& sections, const std::string& shstrtab) {
    std::cout << "Sections list:" << '\n';

    for (std::size_t i = 0; i < sections.size(); ++i) {
        std::cout << "  [" << std::setw(2) << i << "] ";

        const auto nameOffset = static_cast<std::size_t>(sections[i].sh_name);
        if (nameOffset >= shstrtab.size()) {
            std::cout << "<invalid offset>";
        } else {
            const char* name = shstrtab.c_str() + nameOffset;
            if (name[0] == '\0') {
                std::cout << "<null>";
            } else {
                std::cout << name;
            }
        }

        std::cout << '\n';
    }
}

template <typename Shdr, typename Sym>
void printFunctionsNames(
    const Reader& reader,
    const std::vector<Shdr>& sections,
    elf::ByteOrder order
) {
    bool foundAny = false;
    std::cout << "Functions list:" << '\n';

    for (const auto& section : sections) {
        if (section.sh_type != elf::SHT_SYMTAB && section.sh_type != elf::SHT_DYNSYM) {
            continue;
        }

        const std::string symStrtab = readStringTable(
            reader,
            sections,
            static_cast<std::size_t>(section.sh_link),
            order
        );

        if (symStrtab.empty()) {
            continue;
        }

        const std::size_t entrySize = section.sh_entsize != 0
            ? static_cast<std::size_t>(section.sh_entsize)
            : sizeof(Sym);

        if (entrySize < sizeof(Sym)) {
            continue;
        }

        if (section.sh_offset > reader.size() || section.sh_size > reader.size() - section.sh_offset) {
            continue;
        }

        const auto* raw = reader.at(
            static_cast<std::size_t>(section.sh_offset),
            static_cast<std::size_t>(section.sh_size)
        );

        if (raw == nullptr) {
            continue;
        }

        const std::size_t symbolCount = static_cast<std::size_t>(section.sh_size) / entrySize;
        std::size_t functionIndex = 0;

        for (std::size_t i = 0; i < symbolCount; ++i) {
            const Sym symbol = elf::readObject<Sym>(raw + i * entrySize, order);

            if (elf::getSymType(symbol.st_info) != elf::STT_FUNC) {
                continue;
            }

            if (symbol.st_name == 0 || symbol.st_name >= symStrtab.size()) {
                continue;
            }

            const char* name = symStrtab.c_str() + symbol.st_name;
            std::cout << "  [" << std::setw(3) << functionIndex++ << "] "
                      << demangleName(name)
                      << " (0x" << std::hex << symbol.st_value << std::dec << ")" << '\n';
            foundAny = true;
        }
    }

    if (!foundAny) {
        std::cout << "  No functions found (binary might be stripped)" << '\n';
    }
}

template <typename Ehdr>
void parseSections(const Reader& reader, const Ehdr& header, elf::ByteOrder order) {
    using Shdr = typename elf::ElfTraits<Ehdr>::Shdr;
    using Sym  = typename elf::ElfTraits<Ehdr>::Sym;

    if (!checkSections(header.e_shnum, header.e_shoff)) {
        std::cerr << "Error: Didn't find any sections" << '\n';
        return;
    }

    std::cout << "Sections quantity: " << header.e_shnum << '\n';

    const std::vector<Shdr> sections = readSectionHeaders<Shdr>(
        reader,
        header.e_shoff,
        header.e_shnum,
        header.e_shentsize,
        order
    );

    if (sections.empty()) {
        std::cerr << "Error: Failed to read section headers" << '\n';
        return;
    }

    const std::string shstrtab = readStringTable(
        reader,
        sections,
        static_cast<std::size_t>(header.e_shstrndx),
        order
    );

    if (shstrtab.empty()) {
        std::cerr << "Error: Failed to read .shstrtab" << '\n';
        return;
    }

    printSectionsNames(sections, shstrtab);
    printFunctionsNames<Shdr, Sym>(reader, sections, order);
}

template void parseSections<elf::Elf32_Ehdr>(
    const Reader& reader,
    const elf::Elf32_Ehdr& header,
    elf::ByteOrder order
);

template void parseSections<elf::Elf64_Ehdr>(
    const Reader& reader,
    const elf::Elf64_Ehdr& header,
    elf::ByteOrder order
);

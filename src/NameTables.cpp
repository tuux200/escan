#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <string>
#include <type_traits>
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

namespace {

const char* sectionTypeName(elf::Elf64_Word type) {
    switch (type) {
        case elf::SHT_NULL: return "NULL";
        case elf::SHT_PROGBITS: return "PROGBITS";
        case elf::SHT_SYMTAB: return "SYMTAB";
        case elf::SHT_STRTAB: return "STRTAB";
        case elf::SHT_RELA: return "RELA";
        case elf::SHT_HASH: return "HASH";
        case elf::SHT_DYNAMIC: return "DYNAMIC";
        case elf::SHT_NOTE: return "NOTE";
        case elf::SHT_NOBITS: return "NOBITS";
        case elf::SHT_REL: return "REL";
        case elf::SHT_DYNSYM: return "DYNSYM";
        case elf::SHT_INIT_ARRAY: return "INIT_ARRAY";
        case elf::SHT_FINI_ARRAY: return "FINI_ARRAY";
        case elf::SHT_PREINIT_ARRAY: return "PREINIT_ARRAY";
        case elf::SHT_GROUP: return "GROUP";
        case elf::SHT_SYMTAB_SHNDX: return "SYMTAB_SHNDX";
        case elf::SHT_RELR: return "RELR";
        case elf::SHT_GNU_SFRAME: return "GNU_SFRAME";
        case elf::SHT_GNU_ATTRIBUTES: return "GNU_ATTRIBUTES";
        case elf::SHT_GNU_HASH: return "GNU_HASH";
        case elf::SHT_GNU_LIBLIST: return "GNU_LIBLIST";
        case elf::SHT_CHECKSUM: return "CHECKSUM";
        case elf::SHT_GNU_verdef: return "GNU_verdef";
        case elf::SHT_GNU_verneed: return "GNU_verneed";
        case elf::SHT_GNU_versym: return "GNU_versym";
        default: return "UNKNOWN";
    }
}

std::string sectionFlags(elf::Elf64_Xword flags) {
    std::string result;

    if ((flags & elf::SHF_WRITE) != 0) result.push_back('W');
    if ((flags & elf::SHF_ALLOC) != 0) result.push_back('A');
    if ((flags & elf::SHF_EXECINSTR) != 0) result.push_back('X');
    if ((flags & elf::SHF_MERGE) != 0) result.push_back('M');
    if ((flags & elf::SHF_STRINGS) != 0) result.push_back('S');
    if ((flags & elf::SHF_INFO_LINK) != 0) result.push_back('I');
    if ((flags & elf::SHF_LINK_ORDER) != 0) result.push_back('L');
    if ((flags & elf::SHF_OS_NONCONFORMING) != 0) result.push_back('O');
    if ((flags & elf::SHF_GROUP) != 0) result.push_back('G');
    if ((flags & elf::SHF_TLS) != 0) result.push_back('T');
    if ((flags & elf::SHF_COMPRESSED) != 0) result.push_back('C');
    if ((flags & elf::SHF_EXCLUDE) != 0) result.push_back('E');

    return result;
}

const char* symbolTypeName(unsigned char type) {
    switch (type) {
        case elf::STT_NOTYPE: return "NOTYPE";
        case elf::STT_OBJECT: return "OBJECT";
        case elf::STT_FUNC: return "FUNC";
        case elf::STT_SECTION: return "SECTION";
        case elf::STT_FILE: return "FILE";
        case elf::STT_COMMON: return "COMMON";
        case elf::STT_TLS: return "TLS";
        default: return "UNKNOWN";
    }
}

const char* symbolBindName(unsigned char bind) {
    switch (bind) {
        case elf::STB_LOCAL: return "LOCAL";
        case elf::STB_GLOBAL: return "GLOBAL";
        case elf::STB_WEAK: return "WEAK";
        default: return "UNKNOWN";
    }
}

const char* symbolVisibilityName(unsigned char visibility) {
    switch (visibility) {
        case elf::STV_DEFAULT: return "DEFAULT";
        case elf::STV_INTERNAL: return "INTERNAL";
        case elf::STV_HIDDEN: return "HIDDEN";
        case elf::STV_PROTECTED: return "PROTECTED";
        default: return "UNKNOWN";
    }
}

std::string sectionIndexName(elf::Elf64_Section index) {
    switch (index) {
        case elf::SHN_UNDEF: return "UND";
        case elf::SHN_ABS: return "ABS";
        case elf::SHN_COMMON: return "COM";
        case elf::SHN_XINDEX: return "XINDEX";
        default: return std::to_string(index);
    }
}

template <typename Shdr>
std::string sectionNameAt(
    const std::vector<Shdr>& sections,
    std::size_t index,
    const std::string& shstrtab
) {
    if (index >= sections.size()) {
        return {};
    }

    const auto offset = static_cast<std::size_t>(sections[index].sh_name);
    if (offset >= shstrtab.size()) {
        return "<invalid offset>";
    }

    const char* name = shstrtab.c_str() + offset;
    if (name[0] == '\0') {
        return "<null>";
    }

    return name;
}

}

const char* entryWord(std::size_t count) {
    return count == 1 ? "entry" : "entries";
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
    const bool is32 = std::is_same_v<Shdr, elf::Elf32_Shdr>;
    const int addressWidth = is32 ? 8 : 16;
    const int offsetWidth = is32 ? 6 : 8;
    const int sizeWidth = is32 ? 6 : 8;

    std::cout << "Sections list:" << '\n';
    std::cout << "  [Nr] " << std::left << std::setw(19) << "Name"
              << std::setw(16) << "Type"
              << std::right << std::setw(addressWidth) << "Address"
              << "  " << std::setw(offsetWidth) << "Off"
              << "  " << std::setw(sizeWidth) << "Size"
              << "  " << std::setw(2) << "ES"
              << " " << std::setw(3) << "Flg"
              << " " << std::setw(2) << "Lk"
              << " " << std::setw(3) << "Inf"
              << " " << std::setw(2) << "Al" << '\n';

    for (std::size_t i = 0; i < sections.size(); ++i) {
        const auto& section = sections[i];

        std::cout << "  [" << std::setw(2) << i << "] "
                  << std::left << std::setw(19)
                  << sectionNameAt(sections, i, shstrtab)
                  << std::setw(16) << sectionTypeName(section.sh_type)
                  << std::right << std::hex << std::setfill('0')
                  << std::setw(addressWidth) << section.sh_addr
                  << "  " << std::setw(offsetWidth) << section.sh_offset
                  << "  " << std::setw(sizeWidth) << section.sh_size
                  << "  " << std::setw(2) << section.sh_entsize
                  << std::dec << std::setfill(' ')
                  << " " << std::left << std::setw(3)
                  << sectionFlags(section.sh_flags)
                  << std::right << " " << std::setw(2) << section.sh_link
                  << " " << std::setw(3) << section.sh_info
                  << " " << std::setw(2) << section.sh_addralign << '\n';
    }
}

template <typename Shdr, typename Sym>
void printSymbols(
    const Reader& reader,
    const std::vector<Shdr>& sections,
    elf::ByteOrder order,
    const std::string& shstrtab,
    const std::vector<std::vector<elf::VersionName>>& versions
) {
    const bool is32 = std::is_same_v<Shdr, elf::Elf32_Shdr>;
    const int valueWidth = is32 ? 8 : 16;

    for (std::size_t sectionIndex = 0; sectionIndex < sections.size(); ++sectionIndex) {
        const auto& section = sections[sectionIndex];

        if (section.sh_type != elf::SHT_SYMTAB && section.sh_type != elf::SHT_DYNSYM) {
            continue;
        }

        const std::string symStrtab = readStringTable(
            reader,
            sections,
            static_cast<std::size_t>(section.sh_link),
            order
        );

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

        const std::size_t count = static_cast<std::size_t>(section.sh_size) / entrySize;
        const std::vector<elf::VersionName>* versionTable = nullptr;

        if (sectionIndex < versions.size() && !versions[sectionIndex].empty()) {
            versionTable = &versions[sectionIndex];
        }

        std::cout << "Symbol table '" << sectionNameAt(sections, sectionIndex, shstrtab)
                  << "' contains " << count << " " << entryWord(count) << ":" << '\n';
        std::cout << "  Num:    Value          Size Type    Bind   Vis      Ndx Name" << '\n';

        for (std::size_t i = 0; i < count; ++i) {
            const Sym symbol = elf::readObject<Sym>(raw + i * entrySize, order);

            std::string name;
            if (symbol.st_name != 0 && symbol.st_name < symStrtab.size()) {
                name = symStrtab.c_str() + symbol.st_name;
            } else if (symbol.st_name != 0) {
                name = "<invalid>";
            }

            if (versionTable != nullptr && i < versionTable->size()) {
                const auto& version = (*versionTable)[i];
                if (!version.name.empty()) {
                    name += version.hidden ? "@" : "@@";
                    name += version.name;
                }
            }

            std::cout << "  [" << std::setw(3) << i << "] "
                      << std::hex << std::setfill('0')
                      << std::setw(valueWidth) << symbol.st_value
                      << std::dec << std::setfill(' ')
                      << " " << std::setw(4) << symbol.st_size
                      << " " << std::left << std::setw(8)
                      << symbolTypeName(elf::getSymType(symbol.st_info))
                      << std::setw(7)
                      << symbolBindName(elf::getSymBind(symbol.st_info))
                      << std::setw(9)
                      << symbolVisibilityName(elf::getSymVisibility(symbol.st_other))
                      << std::right << std::setw(4)
                      << sectionIndexName(symbol.st_shndx)
                      << " " << name << '\n';
        }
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
        std::cout << "Sections: None" << '\n';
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

    const auto versions = readVersionNames<Shdr, elf::Elf64_Half>(reader, sections, order);

    printSectionsNames(sections, shstrtab);
    printSymbols<Shdr, Sym>(reader, sections, order, shstrtab, versions);
    printFunctionsNames<Shdr, Sym>(reader, sections, order);
}

template std::vector<elf::Elf32_Shdr> readSectionHeaders<elf::Elf32_Shdr>(
    const Reader& reader,
    elf::Elf64_Off offset,
    elf::Elf64_Half count,
    elf::Elf64_Half entrySize,
    elf::ByteOrder order
);

template std::vector<elf::Elf64_Shdr> readSectionHeaders<elf::Elf64_Shdr>(
    const Reader& reader,
    elf::Elf64_Off offset,
    elf::Elf64_Half count,
    elf::Elf64_Half entrySize,
    elf::ByteOrder order
);

template std::string readStringTable<elf::Elf32_Shdr>(
    const Reader& reader,
    const std::vector<elf::Elf32_Shdr>& sections,
    std::size_t index,
    elf::ByteOrder order
);

template std::string readStringTable<elf::Elf64_Shdr>(
    const Reader& reader,
    const std::vector<elf::Elf64_Shdr>& sections,
    std::size_t index,
    elf::ByteOrder order
);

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

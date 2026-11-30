#include <cstdint>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <type_traits>
#include <vector>

#include "include/Dynamic.hpp"
#include "include/Elf.hpp"
#include "include/ParseSegments.hpp"
#include "include/Reader.hpp"

namespace {

const char* dynamicTagName(elf::Elf64_Sxword tag) {
    switch (tag) {
        case elf::DT_NULL: return "NULL";
        case elf::DT_NEEDED: return "NEEDED";
        case elf::DT_PLTRELSZ: return "PLTRELSZ";
        case elf::DT_PLTGOT: return "PLTGOT";
        case elf::DT_HASH: return "HASH";
        case elf::DT_STRTAB: return "STRTAB";
        case elf::DT_SYMTAB: return "SYMTAB";
        case elf::DT_RELA: return "RELA";
        case elf::DT_RELASZ: return "RELASZ";
        case elf::DT_RELAENT: return "RELAENT";
        case elf::DT_STRSZ: return "STRSZ";
        case elf::DT_SYMENT: return "SYMENT";
        case elf::DT_INIT: return "INIT";
        case elf::DT_FINI: return "FINI";
        case elf::DT_SONAME: return "SONAME";
        case elf::DT_RPATH: return "RPATH";
        case elf::DT_SYMBOLIC: return "SYMBOLIC";
        case elf::DT_REL: return "REL";
        case elf::DT_RELSZ: return "RELSZ";
        case elf::DT_RELENT: return "RELENT";
        case elf::DT_PLTREL: return "PLTREL";
        case elf::DT_DEBUG: return "DEBUG";
        case elf::DT_TEXTREL: return "TEXTREL";
        case elf::DT_JMPREL: return "JMPREL";
        case elf::DT_BIND_NOW: return "BIND_NOW";
        case elf::DT_INIT_ARRAY: return "INIT_ARRAY";
        case elf::DT_FINI_ARRAY: return "FINI_ARRAY";
        case elf::DT_INIT_ARRAYSZ: return "INIT_ARRAYSZ";
        case elf::DT_FINI_ARRAYSZ: return "FINI_ARRAYSZ";
        case elf::DT_RUNPATH: return "RUNPATH";
        case elf::DT_FLAGS: return "FLAGS";
        case elf::DT_PREINIT_ARRAY: return "PREINIT_ARRAY";
        case elf::DT_PREINIT_ARRAYSZ: return "PREINIT_ARRAYSZ";
        case elf::DT_SYMTAB_SHNDX: return "SYMTAB_SHNDX";
        case elf::DT_RELRSZ: return "RELRSZ";
        case elf::DT_RELR: return "RELR";
        case elf::DT_RELRENT: return "RELRENT";
        case elf::DT_GNU_HASH: return "GNU_HASH";
        case elf::DT_VERSYM: return "VERSYM";
        case elf::DT_VERDEF: return "VERDEF";
        case elf::DT_VERDEFNUM: return "VERDEFNUM";
        case elf::DT_VERNEED: return "VERNEED";
        case elf::DT_VERNEEDNUM: return "VERNEEDNUM";
        case elf::DT_RELACOUNT: return "RELACOUNT";
        case elf::DT_RELCOUNT: return "RELCOUNT";
        case elf::DT_FLAGS_1: return "FLAGS_1";
        case 0x6ffffefa: return "CONFIG";
        case 0x6ffffefb: return "DEPAUDIT";
        case 0x6ffffefc: return "AUDIT";
        case 0x7ffffffd: return "AUXILIARY";
        case 0x7fffffff: return "FILTER";
        default: return "UNKNOWN";
    }
}

const char* entryWord(std::size_t count) {
    return count == 1 ? "entry" : "entries";
}

bool isStringTag(elf::Elf64_Sxword tag) {
    return tag == elf::DT_NEEDED ||
           tag == elf::DT_SONAME ||
           tag == elf::DT_RPATH ||
           tag == elf::DT_RUNPATH ||
           tag == 0x6ffffefa ||
           tag == 0x6ffffefb ||
           tag == 0x6ffffefc ||
           tag == 0x7ffffffd ||
           tag == 0x7fffffff;
}

std::string stringAt(const std::string& table, elf::Elf64_Xword offset) {
    if (offset >= table.size()) {
        return "<invalid>";
    }
    return table.c_str() + offset;
}

std::string dynamicFlags(elf::Elf64_Xword value) {
    std::string result;

    if ((value & elf::DF_ORIGIN) != 0) result += "ORIGIN ";
    if ((value & elf::DF_SYMBOLIC) != 0) result += "SYMBOLIC ";
    if ((value & elf::DF_TEXTREL) != 0) result += "TEXTREL ";
    if ((value & elf::DF_BIND_NOW) != 0) result += "BIND_NOW ";
    if ((value & elf::DF_STATIC_TLS) != 0) result += "STATIC_TLS ";

    if (result.empty()) {
        return "0";
    }

    result.pop_back();
    return result;
}

std::string dynamicFlags1(elf::Elf64_Xword value) {
    std::string result;

    if ((value & elf::DF_1_NOW) != 0) result += "NOW ";
    if ((value & elf::DF_1_GLOBAL) != 0) result += "GLOBAL ";
    if ((value & elf::DF_1_GROUP) != 0) result += "GROUP ";
    if ((value & elf::DF_1_NODELETE) != 0) result += "NODELETE ";
    if ((value & elf::DF_1_LOADFLTR) != 0) result += "LOADFLTR ";
    if ((value & elf::DF_1_INITFIRST) != 0) result += "INITFIRST ";
    if ((value & elf::DF_1_NOOPEN) != 0) result += "NOOPEN ";
    if ((value & elf::DF_1_ORIGIN) != 0) result += "ORIGIN ";
    if ((value & elf::DF_1_DIRECT) != 0) result += "DIRECT ";
    if ((value & elf::DF_1_TRANS) != 0) result += "TRANS ";
    if ((value & elf::DF_1_INTERPOSE) != 0) result += "INTERPOSE ";
    if ((value & elf::DF_1_NODEFLIB) != 0) result += "NODEFLIB ";
    if ((value & elf::DF_1_NODUMP) != 0) result += "NODUMP ";
    if ((value & elf::DF_1_CONFALT) != 0) result += "CONFALT ";
    if ((value & elf::DF_1_ENDFILTEE) != 0) result += "ENDFILTEE ";
    if ((value & elf::DF_1_DISPRELDNE) != 0) result += "DISPRELDNE ";
    if ((value & elf::DF_1_DISPRELPND) != 0) result += "DISPRELPND ";
    if ((value & elf::DF_1_NODIRECT) != 0) result += "NODIRECT ";
    if ((value & elf::DF_1_IGNMULDEF) != 0) result += "IGNMULDEF ";
    if ((value & elf::DF_1_NOKSYMS) != 0) result += "NOKSYMS ";
    if ((value & elf::DF_1_NOHDR) != 0) result += "NOHDR ";
    if ((value & elf::DF_1_EDITED) != 0) result += "EDITED ";
    if ((value & elf::DF_1_NORELOC) != 0) result += "NORELOC ";
    if ((value & elf::DF_1_SYMINTPOSE) != 0) result += "SYMINTPOSE ";
    if ((value & elf::DF_1_GLOBAUDIT) != 0) result += "GLOBAUDIT ";
    if ((value & elf::DF_1_SINGLETON) != 0) result += "SINGLETON ";
    if ((value & elf::DF_1_STUB) != 0) result += "STUB ";
    if ((value & elf::DF_1_PIE) != 0) result += "PIE ";

    if (result.empty()) {
        return "0";
    }

    result.pop_back();
    return result;
}

template <typename Dyn>
std::string dynamicValue(
    const Dyn& entry,
    bool is64,
    const std::string& dynstr
) {
    const auto tag = static_cast<elf::Elf64_Sxword>(entry.d_tag);
    const auto value = static_cast<elf::Elf64_Xword>(entry.d_un.d_val);

    if (isStringTag(tag)) {
        return stringAt(dynstr, value);
    }

    if (tag == elf::DT_FLAGS) {
        return dynamicFlags(value);
    }

    if (tag == elf::DT_FLAGS_1) {
        return dynamicFlags1(value);
    }

    if (tag == elf::DT_PLTREL) {
        if (value == static_cast<elf::Elf64_Xword>(elf::DT_RELA)) {
            return "RELA";
        }
        if (value == static_cast<elf::Elf64_Xword>(elf::DT_REL)) {
            return "REL";
        }
    }

    std::ostringstream stream;
    stream << "0x" << std::hex << value;
    (void)is64;
    return stream.str();
}

}

template <typename Ehdr>
void parseDynamic(const Reader& reader, const Ehdr& header, elf::ByteOrder order) {
    using Phdr = typename elf::ElfTraits<Ehdr>::Phdr;
    using Dyn  = typename elf::ElfTraits<Ehdr>::Dyn;

    if (header.e_phnum == 0 || header.e_phoff == 0) {
        std::cout << "Dynamic section: None (no program headers)" << '\n';
        return;
    }

    const std::vector<Phdr> segments = readProgramHeaders<Phdr>(
        reader,
        header.e_phoff,
        header.e_phnum,
        header.e_phentsize,
        order
    );

    const Phdr* dynamicSegment = nullptr;
    for (const auto& segment : segments) {
        if (segment.p_type == elf::PT_DYNAMIC) {
            dynamicSegment = &segment;
            break;
        }
    }

    if (dynamicSegment == nullptr || dynamicSegment->p_filesz == 0) {
        std::cout << "Dynamic section: None (statically linked)" << '\n';
        return;
    }

    if (dynamicSegment->p_offset > reader.size() ||
        dynamicSegment->p_filesz > reader.size() - dynamicSegment->p_offset) {
        std::cerr << "Error: Failed to read PT_DYNAMIC entries" << '\n';
        return;
    }

    const auto* raw = reader.at(
        static_cast<std::size_t>(dynamicSegment->p_offset),
        static_cast<std::size_t>(dynamicSegment->p_filesz)
    );

    if (raw == nullptr) {
        std::cerr << "Error: Failed to read PT_DYNAMIC entries" << '\n';
        return;
    }

    const std::size_t count = static_cast<std::size_t>(dynamicSegment->p_filesz) / sizeof(Dyn);
    std::vector<Dyn> entries;
    entries.reserve(count);

    elf::Elf64_Addr strtabAddress = 0;
    elf::Elf64_Xword strtabSize = 0;

    for (std::size_t i = 0; i < count; ++i) {
        const Dyn entry = elf::readObject<Dyn>(raw + i * sizeof(Dyn), order);

        if (entry.d_tag == elf::DT_NULL) {
            entries.push_back(entry);
            break;
        }

        if (entry.d_tag == elf::DT_STRTAB) {
            strtabAddress = static_cast<elf::Elf64_Addr>(entry.d_un.d_ptr);
        } else if (entry.d_tag == elf::DT_STRSZ) {
            strtabSize = static_cast<elf::Elf64_Xword>(entry.d_un.d_val);
        }

        entries.push_back(entry);
    }

    std::string dynstr;

    if (strtabAddress != 0 && strtabSize != 0) {
        elf::Elf64_Off strtabOffset = 0;
        if (vaddrToOffset(segments, strtabAddress, strtabOffset) &&
            strtabOffset <= reader.size() &&
            strtabSize <= reader.size() - strtabOffset) {
            const auto* strtab = reader.at(
                static_cast<std::size_t>(strtabOffset),
                static_cast<std::size_t>(strtabSize)
            );

            if (strtab != nullptr) {
                dynstr.assign(
                    reinterpret_cast<const char*>(strtab),
                    static_cast<std::size_t>(strtabSize)
                );
            }
        }
    }

    const bool is64 = std::is_same_v<Ehdr, elf::Elf64_Ehdr>;

    std::cout << "Dynamic section at offset 0x" << std::hex
              << dynamicSegment->p_offset << std::dec
              << " contains " << entries.size() << " "
              << entryWord(entries.size()) << ":" << '\n';
    std::cout << "  Tag          Type                         Name/Value" << '\n';

    for (const auto& entry : entries) {
        const auto tag = static_cast<elf::Elf64_Sxword>(entry.d_tag);
        const auto value = static_cast<elf::Elf64_Xword>(entry.d_un.d_val);

        std::cout << "  0x" << std::hex << std::setw(8) << std::setfill('0')
                  << static_cast<elf::Elf64_Xword>(tag) << std::dec << std::setfill(' ')
                  << "  " << std::left << std::setw(28) << dynamicTagName(tag)
                  << std::right << dynamicValue(entry, is64, dynstr) << '\n';

        if (tag == elf::DT_NULL && value == 0) {
            break;
        }
    }

    printDynamicLibs<Phdr, Dyn>(reader, segments, order);
}

template void parseDynamic<elf::Elf32_Ehdr>(
    const Reader& reader,
    const elf::Elf32_Ehdr& header,
    elf::ByteOrder order
);

template void parseDynamic<elf::Elf64_Ehdr>(
    const Reader& reader,
    const elf::Elf64_Ehdr& header,
    elf::ByteOrder order
);

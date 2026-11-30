#include <cstdint>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

#include "include/Elf.hpp"
#include "include/NameTables.hpp"
#include "include/ParseSegments.hpp"
#include "include/Reader.hpp"
#include "include/SectionMap.hpp"

namespace {

const char* segmentTypeName(elf::Elf64_Word type) {
    switch (type) {
        case elf::PT_NULL: return "NULL";
        case elf::PT_LOAD: return "LOAD";
        case elf::PT_DYNAMIC: return "DYNAMIC";
        case elf::PT_INTERP: return "INTERP";
        case elf::PT_NOTE: return "NOTE";
        case elf::PT_SHLIB: return "SHLIB";
        case elf::PT_PHDR: return "PHDR";
        case elf::PT_TLS: return "TLS";
        case elf::PT_GNU_EH_FRAME: return "GNU_EH_FRAME";
        case elf::PT_GNU_STACK: return "GNU_STACK";
        case elf::PT_GNU_RELRO: return "GNU_RELRO";
        case elf::PT_GNU_PROPERTY: return "GNU_PROPERTY";
        case elf::PT_GNU_SFRAME: return "GNU_SFRAME";
        default:
            if (type >= elf::PT_LOPROC && type <= elf::PT_HIPROC) {
                return "PROC_SPECIFIC";
            }
            return "UNKNOWN";
    }
}

template <typename Shdr>
std::string sectionName(
    const std::vector<Shdr>& sections,
    std::size_t index,
    const std::string& shstrtab
) {
    if (index >= sections.size()) {
        return {};
    }

    const auto offset = static_cast<std::size_t>(sections[index].sh_name);
    if (offset >= shstrtab.size()) {
        return {};
    }

    return std::string(shstrtab.c_str() + offset);
}

}

template <typename Ehdr>
void parseSectionMap(const Reader& reader, const Ehdr& header, elf::ByteOrder order) {
    using Shdr = typename elf::ElfTraits<Ehdr>::Shdr;
    using Phdr = typename elf::ElfTraits<Ehdr>::Phdr;

    if (header.e_shnum == 0 || header.e_shoff == 0 ||
        header.e_phnum == 0 || header.e_phoff == 0) {
        std::cout << "Section to Segment mapping: None" << '\n';
        return;
    }

    const std::vector<Shdr> sections = readSectionHeaders<Shdr>(
        reader,
        header.e_shoff,
        header.e_shnum,
        header.e_shentsize,
        order
    );

    const std::vector<Phdr> segments = readProgramHeaders<Phdr>(
        reader,
        header.e_phoff,
        header.e_phnum,
        header.e_phentsize,
        order
    );

    if (sections.empty() || segments.empty()) {
        std::cout << "Section to Segment mapping: None" << '\n';
        return;
    }

    const std::string shstrtab = readStringTable(
        reader,
        sections,
        static_cast<std::size_t>(header.e_shstrndx),
        order
    );

    std::cout << "Section to Segment mapping:" << '\n';
    std::cout << "  Segment Type               Sections" << '\n';

    for (std::size_t segmentIndex = 0; segmentIndex < segments.size(); ++segmentIndex) {
        const auto& segment = segments[segmentIndex];

        std::cout << "  " << std::setw(2) << std::setfill('0') << segmentIndex
                  << std::setfill(' ') << ' '
                  << std::left << std::setw(18) << segmentTypeName(segment.p_type)
                  << std::right;

        bool first = true;

        for (std::size_t sectionIndex = 1; sectionIndex < sections.size(); ++sectionIndex) {
            const auto& section = sections[sectionIndex];

            if ((section.sh_flags & elf::SHF_ALLOC) == 0) {
                continue;
            }

            const auto segmentStart = static_cast<elf::Elf64_Addr>(segment.p_vaddr);
            const auto segmentSize = static_cast<elf::Elf64_Xword>(segment.p_memsz);
            const auto sectionStart = static_cast<elf::Elf64_Addr>(section.sh_addr);

            if (sectionStart < segmentStart) {
                continue;
            }

            const auto delta = static_cast<elf::Elf64_Xword>(sectionStart - segmentStart);
            if (delta > segmentSize || section.sh_size > segmentSize - delta) {
                continue;
            }

            const std::string name = sectionName(sections, sectionIndex, shstrtab);
            if (name.empty()) {
                continue;
            }

            if (!first) {
                std::cout << ' ';
            }
            std::cout << name;
            first = false;
        }

        std::cout << '\n';
    }
}

template void parseSectionMap<elf::Elf32_Ehdr>(
    const Reader& reader,
    const elf::Elf32_Ehdr& header,
    elf::ByteOrder order
);

template void parseSectionMap<elf::Elf64_Ehdr>(
    const Reader& reader,
    const elf::Elf64_Ehdr& header,
    elf::ByteOrder order
);

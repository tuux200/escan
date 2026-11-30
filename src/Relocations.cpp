#include <cstdint>
#include <iomanip>
#include <iostream>
#include <string>
#include <type_traits>
#include <vector>

#include "include/Elf.hpp"
#include "include/NameTables.hpp"
#include "include/ParseSegments.hpp"
#include "include/Reader.hpp"
#include "include/Relocations.hpp"

namespace {

template <typename Ehdr>
constexpr elf::Elf64_Word relocationSymbolIndex(elf::Elf64_Xword info) {
    if constexpr (std::is_same_v<Ehdr, elf::Elf32_Ehdr>) {
        return static_cast<elf::Elf32_Word>(info) >> 8;
    } else {
        return static_cast<elf::Elf64_Word>(info >> 32);
    }
}

template <typename Ehdr>
constexpr elf::Elf64_Word relocationType(elf::Elf64_Xword info) {
    if constexpr (std::is_same_v<Ehdr, elf::Elf32_Ehdr>) {
        return static_cast<elf::Elf32_Word>(info) & 0xffu;
    } else {
        return static_cast<elf::Elf64_Word>(info & 0xffffffffu);
    }
}

const char* x86RelocationName(elf::Elf64_Word type) {
    switch (type) {
        case 0: return "R_X86_64_NONE";
        case 1: return "R_X86_64_64";
        case 2: return "R_X86_64_PC32";
        case 3: return "R_X86_64_GOT32";
        case 4: return "R_X86_64_PLT32";
        case 5: return "R_X86_64_COPY";
        case 6: return "R_X86_64_GLOB_DAT";
        case 7: return "R_X86_64_JUMP_SLOT";
        case 8: return "R_X86_64_RELATIVE";
        case 9: return "R_X86_64_GOTPCREL";
        case 10: return "R_X86_64_32";
        case 11: return "R_X86_64_32S";
        case 12: return "R_X86_64_16";
        case 13: return "R_X86_64_PC16";
        case 14: return "R_X86_64_8";
        case 15: return "R_X86_64_PC8";
        case 16: return "R_X86_64_DTPMOD64";
        case 17: return "R_X86_64_DTPOFF64";
        case 18: return "R_X86_64_TPOFF64";
        case 19: return "R_X86_64_TLSGD";
        case 20: return "R_X86_64_TLSLD";
        case 21: return "R_X86_64_DTPOFF32";
        case 22: return "R_X86_64_GOTTPOFF";
        case 23: return "R_X86_64_TPOFF32";
        case 24: return "R_X86_64_PC64";
        case 25: return "R_X86_64_GOTOFF64";
        case 26: return "R_X86_64_GOTPC32";
        case 32: return "R_X86_64_SIZE32";
        case 33: return "R_X86_64_SIZE64";
        case 34: return "R_X86_64_GOTPC32_TLSDESC";
        case 35: return "R_X86_64_TLSDESC_CALL";
        case 36: return "R_X86_64_TLSDESC";
        case 37: return "R_X86_64_IRELATIVE";
        case 38: return "R_X86_64_RELATIVE64";
        case 41: return "R_X86_64_GOTPCRELX";
        case 42: return "R_X86_64_REX_GOTPCRELX";
        default: return "R_X86_64_UNKNOWN";
    }
}

const char* i386RelocationName(elf::Elf64_Word type) {
    switch (type) {
        case 0: return "R_386_NONE";
        case 1: return "R_386_32";
        case 2: return "R_386_PC32";
        case 3: return "R_386_GOT32";
        case 4: return "R_386_PLT32";
        case 5: return "R_386_COPY";
        case 6: return "R_386_GLOB_DAT";
        case 7: return "R_386_JMP_SLOT";
        case 8: return "R_386_RELATIVE";
        case 9: return "R_386_GOTOFF";
        case 10: return "R_386_GOTPC";
        case 14: return "R_386_TLS_TPOFF";
        case 15: return "R_386_TLS_IE";
        case 16: return "R_386_TLS_GOTIE";
        case 17: return "R_386_TLS_LE";
        case 18: return "R_386_TLS_GD";
        case 19: return "R_386_TLS_LDM";
        case 20: return "R_386_16";
        case 21: return "R_386_PC16";
        case 22: return "R_386_8";
        case 23: return "R_386_PC8";
        case 32: return "R_386_TLS_LDO_32";
        case 33: return "R_386_TLS_IE_32";
        case 34: return "R_386_TLS_LE_32";
        case 35: return "R_386_TLS_DTPMOD32";
        case 36: return "R_386_TLS_DTPOFF32";
        case 37: return "R_386_TLS_TPOFF32";
        case 38: return "R_386_SIZE32";
        case 39: return "R_386_TLS_GOTDESC";
        case 40: return "R_386_TLS_DESC_CALL";
        case 41: return "R_386_TLS_DESC";
        case 42: return "R_386_IRELATIVE";
        case 43: return "R_386_GOT32X";
        default: return "R_386_UNKNOWN";
    }
}

const char* armRelocationName(elf::Elf64_Word type) {
    switch (type) {
        case 0: return "R_ARM_NONE";
        case 1: return "R_ARM_PC24";
        case 2: return "R_ARM_ABS32";
        case 3: return "R_ARM_REL32";
        case 20: return "R_ARM_COPY";
        case 21: return "R_ARM_GLOB_DAT";
        case 22: return "R_ARM_JUMP_SLOT";
        case 23: return "R_ARM_RELATIVE";
        case 24: return "R_ARM_GOTOFF32";
        case 25: return "R_ARM_BASE_PREL";
        case 26: return "R_ARM_GOT_BREL";
        case 27: return "R_ARM_PLT32";
        case 28: return "R_ARM_CALL";
        case 29: return "R_ARM_JUMP24";
        case 30: return "R_ARM_THM_JUMP24";
        case 31: return "R_ARM_BASE_ABS";
        case 32: return "R_ARM_ALU_PCREL_7_0";
        case 33: return "R_ARM_ALU_PCREL_15_8";
        case 34: return "R_ARM_ALU_PCREL_23_15";
        case 35: return "R_ARM_LDR_SBREL_11_0";
        case 36: return "R_ARM_ALU_SBREL_19_12";
        case 37: return "R_ARM_ALU_SBREL_27_20";
        case 38: return "R_ARM_TARGET1";
        case 39: return "R_ARM_SBREL31";
        case 40: return "R_ARM_V4BX";
        case 41: return "R_ARM_TARGET2";
        case 42: return "R_ARM_PREL31";
        case 43: return "R_ARM_MOVW_ABS_NC";
        case 44: return "R_ARM_MOVT_ABS";
        case 45: return "R_ARM_MOVW_PREL_NC";
        case 46: return "R_ARM_MOVT_PREL";
        case 47: return "R_ARM_THM_MOVW_ABS_NC";
        case 48: return "R_ARM_THM_MOVT_ABS";
        case 49: return "R_ARM_THM_MOVW_PREL_NC";
        case 50: return "R_ARM_THM_MOVT_PREL";
        case 51: return "R_ARM_THM_JUMP19";
        case 52: return "R_ARM_THM_JUMP6";
        case 53: return "R_ARM_THM_ALU_PREL_11_0";
        case 54: return "R_ARM_THM_PC12";
        case 55: return "R_ARM_ABS32_NOI";
        case 56: return "R_ARM_REL32_NOI";
        case 57: return "R_ARM_ALU_PC_G0_NC";
        case 58: return "R_ARM_ALU_PC_G0";
        case 59: return "R_ARM_ALU_PC_G1_NC";
        case 60: return "R_ARM_ALU_PC_G1";
        case 61: return "R_ARM_ALU_PC_G2";
        case 62: return "R_ARM_LDR_PC_G1";
        case 63: return "R_ARM_LDR_PC_G2";
        case 64: return "R_ARM_LDRS_PC_G0";
        case 65: return "R_ARM_LDRS_PC_G1";
        case 66: return "R_ARM_LDRS_PC_G2";
        case 67: return "R_ARM_LDC_PC_G0";
        case 68: return "R_ARM_LDC_PC_G1";
        case 69: return "R_ARM_LDC_PC_G2";
        default: return "R_ARM_UNKNOWN";
    }
}

const char* aarch64RelocationName(elf::Elf64_Word type) {
    switch (type) {
        case 0: return "R_AARCH64_NONE";
        case 257: return "R_AARCH64_ABS64";
        case 258: return "R_AARCH64_ABS32";
        case 259: return "R_AARCH64_ABS16";
        case 260: return "R_AARCH64_PREL64";
        case 261: return "R_AARCH64_PREL32";
        case 262: return "R_AARCH64_PREL16";
        case 274: return "R_AARCH64_ADR_PREL_LO21";
        case 275: return "R_AARCH64_ADR_PREL_PG_HI21";
        case 276: return "R_AARCH64_ADR_PREL_PG_HI21_NC";
        case 277: return "R_AARCH64_ADD_ABS_LO12_NC";
        case 278: return "R_AARCH64_LDST8_ABS_LO12_NC";
        case 279: return "R_AARCH64_TSTBR14";
        case 280: return "R_AARCH64_CONDBR19";
        case 282: return "R_AARCH64_JUMP26";
        case 283: return "R_AARCH64_CALL26";
        case 284: return "R_AARCH64_LDST16_ABS_LO12_NC";
        case 285: return "R_AARCH64_LDST32_ABS_LO12_NC";
        case 286: return "R_AARCH64_LDST64_ABS_LO12_NC";
        case 287: return "R_AARCH64_MOVW_PREL_G0";
        case 288: return "R_AARCH64_MOVW_PREL_G0_NC";
        case 289: return "R_AARCH64_MOVW_PREL_G1";
        case 290: return "R_AARCH64_MOVW_PREL_G1_NC";
        case 291: return "R_AARCH64_MOVW_PREL_G2";
        case 292: return "R_AARCH64_MOVW_PREL_G2_NC";
        case 293: return "R_AARCH64_MOVW_PREL_G3";
        case 299: return "R_AARCH64_LDST128_ABS_LO12_NC";
        case 1024: return "R_AARCH64_COPY";
        case 1025: return "R_AARCH64_GLOB_DAT";
        case 1026: return "R_AARCH64_JUMP_SLOT";
        case 1027: return "R_AARCH64_RELATIVE";
        case 1028: return "R_AARCH64_TLS_DTPREL64";
        case 1029: return "R_AARCH64_TLS_DTPMOD64";
        case 1030: return "R_AARCH64_TLS_TPREL64";
        case 1031: return "R_AARCH64_TLSDESC";
        case 1032: return "R_AARCH64_IRELATIVE";
        default: return "R_AARCH64_UNKNOWN";
    }
}

const char* riscvRelocationName(elf::Elf64_Word type) {
    switch (type) {
        case 0: return "R_RISCV_NONE";
        case 1: return "R_RISCV_32";
        case 2: return "R_RISCV_64";
        case 3: return "R_RISCV_RELATIVE";
        case 4: return "R_RISCV_COPY";
        case 5: return "R_RISCV_JUMP_SLOT";
        case 6: return "R_RISCV_TLS_DTPMOD32";
        case 7: return "R_RISCV_TLS_DTPMOD64";
        case 8: return "R_RISCV_TLS_DTPREL32";
        case 9: return "R_RISCV_TLS_DTPREL64";
        case 10: return "R_RISCV_TLS_TPREL32";
        case 11: return "R_RISCV_TLS_TPREL64";
        case 16: return "R_RISCV_BRANCH";
        case 17: return "R_RISCV_JAL";
        case 18: return "R_RISCV_CALL";
        case 19: return "R_RISCV_CALL_PLT";
        case 20: return "R_RISCV_GOT_HI20";
        case 21: return "R_RISCV_TLS_GOT_HI20";
        case 22: return "R_RISCV_TLS_GD_HI20";
        case 23: return "R_RISCV_PCREL_HI20";
        case 24: return "R_RISCV_PCREL_LO12_I";
        case 25: return "R_RISCV_PCREL_LO12_S";
        case 26: return "R_RISCV_HI20";
        case 27: return "R_RISCV_LO12_I";
        case 28: return "R_RISCV_LO12_S";
        case 29: return "R_RISCV_TPREL_HI20";
        case 30: return "R_RISCV_TPREL_LO12_I";
        case 31: return "R_RISCV_TPREL_LO12_S";
        case 32: return "R_RISCV_TPREL_ADD";
        case 33: return "R_RISCV_ADD8";
        case 34: return "R_RISCV_ADD16";
        case 35: return "R_RISCV_ADD32";
        case 36: return "R_RISCV_ADD64";
        case 37: return "R_RISCV_SUB8";
        case 38: return "R_RISCV_SUB16";
        case 39: return "R_RISCV_SUB32";
        case 40: return "R_RISCV_SUB64";
        case 43: return "R_RISCV_ALIGN";
        case 44: return "R_RISCV_RVC_BRANCH";
        case 45: return "R_RISCV_RVC_JUMP";
        case 46: return "R_RISCV_RVC_LUI";
        case 51: return "R_RISCV_RELAX";
        case 52: return "R_RISCV_SUB6";
        case 53: return "R_RISCV_SET6";
        case 54: return "R_RISCV_SET8";
        case 55: return "R_RISCV_SET16";
        case 56: return "R_RISCV_SET32";
        case 57: return "R_RISCV_32_PCREL";
        case 58: return "R_RISCV_IRELATIVE";
        default: return "R_RISCV_UNKNOWN";
    }
}

const char* relocationTypeName(elf::Elf64_Half machine, elf::Elf64_Word type) {
    switch (machine) {
        case elf::EM_X86_64:
            return x86RelocationName(type);
        case elf::EM_386:
            return i386RelocationName(type);
        case elf::EM_ARM:
            return armRelocationName(type);
        case elf::EM_AARCH64:
            return aarch64RelocationName(type);
        case elf::EM_RISCV:
            return riscvRelocationName(type);
        default:
            return "R_UNKNOWN";
    }
}

elf::Elf64_Word relativeRelocationType(elf::Elf64_Half machine) {
    switch (machine) {
        case elf::EM_X86_64:
        case elf::EM_386:
            return 8;
        case elf::EM_ARM:
            return 23;
        case elf::EM_AARCH64:
            return 1027;
        case elf::EM_RISCV:
            return 3;
        default:
            return 0;
    }
}

const char* entryWord(std::size_t count) {
    return count == 1 ? "entry" : "entries";
}

}

template <typename Shdr>
std::string readSectionName(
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

template <typename Ehdr>
std::uint64_t readRelAddend(
    const Reader& reader,
    const Ehdr& header,
    const std::vector<typename elf::ElfTraits<Ehdr>::Shdr>& sections,
    std::size_t sectionIndex,
    elf::Elf64_Addr offset,
    elf::ByteOrder order,
    bool& valid
) {
    using Addr = std::conditional_t<
        std::is_same_v<Ehdr, elf::Elf32_Ehdr>,
        elf::Elf32_Addr,
        elf::Elf64_Addr
    >;

    valid = false;

    elf::Elf64_Off fileOffset = 0;

    if (header.e_type == elf::ET_REL) {
        const auto& source = sections[sectionIndex];
        if (source.sh_info >= sections.size()) {
            return 0;
        }

        const auto& target = sections[source.sh_info];
        if (offset >= target.sh_size) {
            return 0;
        }

        fileOffset = static_cast<elf::Elf64_Off>(target.sh_offset + offset);
    } else {
        if (header.e_phnum == 0 || header.e_phoff == 0) {
            return 0;
        }

        using Phdr = typename elf::ElfTraits<Ehdr>::Phdr;
        const std::vector<Phdr> segments = readProgramHeaders<Phdr>(
            reader,
            header.e_phoff,
            header.e_phnum,
            header.e_phentsize,
            order
        );

        if (!vaddrToOffset(segments, offset, fileOffset)) {
            return 0;
        }
    }

    const auto* raw = reader.at(static_cast<std::size_t>(fileOffset), sizeof(Addr));
    if (raw == nullptr) {
        return 0;
    }

    valid = true;
    return static_cast<std::uint64_t>(elf::readObject<Addr>(raw, order));
}

template <typename Shdr, typename Sym>
std::vector<Sym> readSymbols(
    const Reader& reader,
    const Shdr& section,
    elf::ByteOrder order
) {
    const std::size_t entrySize = section.sh_entsize != 0
        ? static_cast<std::size_t>(section.sh_entsize)
        : sizeof(Sym);

    if (entrySize < sizeof(Sym)) {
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

    const std::size_t count = static_cast<std::size_t>(section.sh_size) / entrySize;
    std::vector<Sym> symbols;
    symbols.reserve(count);

    for (std::size_t i = 0; i < count; ++i) {
        symbols.push_back(elf::readObject<Sym>(raw + i * entrySize, order));
    }

    return symbols;
}

template <typename Ehdr>
void parseRelocations(const Reader& reader, const Ehdr& header, elf::ByteOrder order) {
    using Shdr = typename elf::ElfTraits<Ehdr>::Shdr;
    using Sym  = typename elf::ElfTraits<Ehdr>::Sym;
    using Rel  = typename elf::ElfTraits<Ehdr>::Rel;
    using Rela = typename elf::ElfTraits<Ehdr>::Rela;
    using Relr = typename elf::ElfTraits<Ehdr>::Relr;

    if (header.e_shnum == 0 || header.e_shoff == 0) {
        std::cout << "Relocations: None (no section headers)" << '\n';
        return;
    }

    const std::vector<Shdr> sections = readSectionHeaders<Shdr>(
        reader,
        header.e_shoff,
        header.e_shnum,
        header.e_shentsize,
        order
    );

    if (sections.empty()) {
        std::cout << "Relocations: None (failed to read section headers)" << '\n';
        return;
    }

    const std::string shstrtab = readStringTable(
        reader,
        sections,
        static_cast<std::size_t>(header.e_shstrndx),
        order
    );

    bool found = false;

    for (std::size_t sectionIndex = 0; sectionIndex < sections.size(); ++sectionIndex) {
        const auto& section = sections[sectionIndex];

        if (section.sh_type != elf::SHT_RELA &&
            section.sh_type != elf::SHT_REL &&
            section.sh_type != elf::SHT_RELR) {
            continue;
        }

        const std::string name = readSectionName(sections, sectionIndex, shstrtab);
        found = true;

        if (section.sh_offset > reader.size() || section.sh_size > reader.size() - section.sh_offset) {
            std::cerr << "Error: Failed to read relocation section " << name << '\n';
            continue;
        }

        const std::size_t entrySize = section.sh_entsize != 0
            ? static_cast<std::size_t>(section.sh_entsize)
            : (section.sh_type == elf::SHT_RELA ? sizeof(Rela)
                : section.sh_type == elf::SHT_REL ? sizeof(Rel) : sizeof(Relr));

        if (entrySize == 0) {
            continue;
        }

        const std::size_t count = static_cast<std::size_t>(section.sh_size) / entrySize;

        std::cout << "Relocation section '" << name << "' at offset 0x"
                  << std::hex << section.sh_offset << std::dec
                  << " contains " << count << " " << entryWord(count) << ":" << '\n';

        const std::size_t offsetWidth = std::is_same_v<Ehdr, elf::Elf32_Ehdr> ? 8 : 16;

        if (section.sh_type == elf::SHT_RELR) {
            const auto* raw = reader.at(
                static_cast<std::size_t>(section.sh_offset),
                static_cast<std::size_t>(section.sh_size)
            );

            if (raw == nullptr) {
                continue;
            }

            std::cout << "    Offset" << '\n';
            std::uint64_t where = 0;
            bool hasBase = false;
            constexpr std::size_t bits = sizeof(Relr::r_entry) * 8;
            constexpr std::uint64_t wordSize = sizeof(Relr::r_entry);

            for (std::size_t i = 0; i < count; ++i) {
                const Relr entry = elf::readObject<Relr>(raw + i * entrySize, order);
                const std::uint64_t value = static_cast<std::uint64_t>(entry.r_entry);

                if ((value & 1u) == 0) {
                    where = value;
                    hasBase = true;
                    std::cout << "    " << std::hex
                              << std::setw(static_cast<int>(offsetWidth))
                              << std::setfill('0') << where << std::dec
                              << " " << relocationTypeName(
                                  header.e_machine,
                                  relativeRelocationType(header.e_machine)
                              ) << '\n';
                    continue;
                }

                if (!hasBase) {
                    continue;
                }

                for (std::size_t bit = 1; bit < bits; ++bit) {
                    if ((value & (std::uint64_t{1} << bit)) != 0) {
                        const std::uint64_t target = where + bit * wordSize;
                        std::cout << "    " << std::hex
                                  << std::setw(static_cast<int>(offsetWidth))
                                  << std::setfill('0') << target << std::dec
                                  << " " << relocationTypeName(
                                      header.e_machine,
                                      relativeRelocationType(header.e_machine)
                                  ) << '\n';
                    }
                }

                where += (bits - 1) * wordSize;
            }

            std::cout << std::setfill(' ');
            continue;
        }

        std::vector<Sym> symbols;
        std::string symStrtab;

        if (section.sh_link < sections.size()) {
            const auto& symSection = sections[section.sh_link];
            if (symSection.sh_type == elf::SHT_SYMTAB || symSection.sh_type == elf::SHT_DYNSYM) {
                symbols = readSymbols<Shdr, Sym>(reader, symSection, order);
                symStrtab = readStringTable(
                    reader,
                    sections,
                    static_cast<std::size_t>(symSection.sh_link),
                    order
                );
            }
        }

        const auto* raw = reader.at(
            static_cast<std::size_t>(section.sh_offset),
            static_cast<std::size_t>(section.sh_size)
        );

        if (raw == nullptr) {
            continue;
        }

        const std::size_t infoWidth = std::is_same_v<Ehdr, elf::Elf32_Ehdr> ? 8 : 16;

        std::cout << "    " << std::setw(static_cast<int>(offsetWidth)) << "Offset"
                  << "  " << std::setw(static_cast<int>(infoWidth)) << "Info"
                  << "  " << std::left << std::setw(28) << "Type"
                  << std::right << std::setw(16) << "Sym. Value"
                  << "  " << "Symbol's Name + Addend" << '\n';

        for (std::size_t i = 0; i < count; ++i) {
            elf::Elf64_Addr offset = 0;
            elf::Elf64_Xword info = 0;
            std::int64_t addend = 0;
            bool hasAddend = false;

            if (section.sh_type == elf::SHT_RELA) {
                const Rela entry = elf::readObject<Rela>(raw + i * entrySize, order);
                offset = static_cast<elf::Elf64_Addr>(entry.r_offset);
                info = static_cast<elf::Elf64_Xword>(entry.r_info);
                addend = static_cast<std::int64_t>(entry.r_addend);
                hasAddend = true;
            } else {
                const Rel entry = elf::readObject<Rel>(raw + i * entrySize, order);
                offset = static_cast<elf::Elf64_Addr>(entry.r_offset);
                info = static_cast<elf::Elf64_Xword>(entry.r_info);

                bool valid = false;
                const auto value = readRelAddend(
                    reader,
                    header,
                    sections,
                    sectionIndex,
                    offset,
                    order,
                    valid
                );

                if (valid) {
                    addend = std::is_same_v<Ehdr, elf::Elf32_Ehdr>
                        ? static_cast<std::int64_t>(static_cast<std::int32_t>(value))
                        : static_cast<std::int64_t>(value);
                    hasAddend = true;
                }
            }

            const auto symIndex = relocationSymbolIndex<Ehdr>(info);

            std::string symbolName;
            elf::Elf64_Addr symbolValue = 0;

            if (symIndex != 0 && symIndex < symbols.size()) {
                const auto& symbol = symbols[symIndex];
                symbolValue = static_cast<elf::Elf64_Addr>(symbol.st_value);

                if (symbol.st_name != 0 && symbol.st_name < symStrtab.size()) {
                    symbolName = symStrtab.c_str() + symbol.st_name;
                } else if (elf::getSymType(symbol.st_info) == elf::STT_SECTION &&
                           symbol.st_shndx < sections.size()) {
                    symbolName = readSectionName(
                        sections,
                        static_cast<std::size_t>(symbol.st_shndx),
                        shstrtab
                    );
                }
            }

            std::cout << "    " << std::hex << std::setfill('0')
                      << std::setw(static_cast<int>(offsetWidth)) << offset
                      << "  " << std::setw(static_cast<int>(infoWidth)) << info
                      << std::dec << std::setfill(' ')
                      << "  " << std::left << std::setw(28)
                      << relocationTypeName(header.e_machine, relocationType<Ehdr>(info))
                      << std::right << "0x" << std::hex << std::setw(12)
                      << std::setfill('0') << symbolValue << std::dec << std::setfill(' ')
                      << "  " << symbolName;

            if (hasAddend) {
                if (addend < 0) {
                    std::cout << " - 0x" << std::hex
                              << static_cast<std::uint64_t>(-addend) << std::dec;
                } else {
                    std::cout << " + 0x" << std::hex
                              << static_cast<std::uint64_t>(addend) << std::dec;
                }
            }

            std::cout << '\n';
        }
    }

    if (!found) {
        std::cout << "Relocations: None" << '\n';
    }
}

template void parseRelocations<elf::Elf32_Ehdr>(
    const Reader& reader,
    const elf::Elf32_Ehdr& header,
    elf::ByteOrder order
);

template void parseRelocations<elf::Elf64_Ehdr>(
    const Reader& reader,
    const elf::Elf64_Ehdr& header,
    elf::ByteOrder order
);

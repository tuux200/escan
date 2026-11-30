#include <algorithm>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <string>
#include <type_traits>
#include <vector>

#include "include/Elf.hpp"
#include "include/NameTables.hpp"
#include "include/Notes.hpp"
#include "include/ParseSegments.hpp"
#include "include/Reader.hpp"

namespace {

struct NoteRange {
    std::uint64_t offset;
    std::uint64_t size;
};

std::uint64_t alignUp(std::uint64_t value, std::uint64_t alignment) {
    return (value + alignment - 1) & ~(alignment - 1);
}

std::string readCString(const std::uint8_t* data, std::size_t size) {
    std::size_t length = 0;
    while (length < size && data[length] != 0) {
        ++length;
    }
    return std::string(reinterpret_cast<const char*>(data), length);
}

std::string hexBytes(const std::uint8_t* data, std::size_t size, std::size_t limit = 64) {
    std::string result;
    const std::size_t count = std::min(size, limit);
    result.reserve(count * 2 + 3);

    const char digits[] = "0123456789abcdef";
    for (std::size_t i = 0; i < count; ++i) {
        if (i != 0) {
            result.push_back(' ');
        }
        result.push_back(digits[data[i] >> 4]);
        result.push_back(digits[data[i] & 0x0f]);
    }

    if (size > count) {
        result += " ...";
    }

    return result;
}

bool hasRange(const std::vector<NoteRange>& ranges, std::uint64_t offset, std::uint64_t size) {
    for (const auto& range : ranges) {
        if (range.offset == offset && range.size == size) {
            return true;
        }
    }
    return false;
}

bool coveredBySection(
    const std::vector<NoteRange>& sections,
    std::uint64_t offset,
    std::uint64_t size
) {
    const std::uint64_t end = offset + size;
    for (const auto& section : sections) {
        const std::uint64_t sectionEnd = section.offset + section.size;
        if (offset < sectionEnd && section.offset < end) {
            return true;
        }
    }
    return false;
}

const char* noteTypeName(elf::Elf64_Word type, const std::string& owner) {
    if (owner == "GNU") {
        switch (type) {
            case elf::NT_GNU_ABI_TAG:
                return "NT_GNU_ABI_TAG";
            case elf::NT_GNU_HWCAP:
                return "NT_GNU_HWCAP";
            case elf::NT_GNU_BUILD_ID:
                return "NT_GNU_BUILD_ID";
            case elf::NT_GNU_GOLD_VERSION:
                return "NT_GNU_GOLD_VERSION";
            case elf::NT_GNU_PROPERTY_TYPE_0:
                return "NT_GNU_PROPERTY_TYPE_0";
            default:
                return "NT_GNU_UNKNOWN";
        }
    }

    switch (type) {
        case 0:
            return "NT_NULL";
        case 1:
            return "NT_NOTE";
        default:
            return "NT_UNKNOWN";
    }
}

const char* abiTagName(elf::Elf64_Word value) {
    switch (value) {
        case elf::NT_ABI_TAG_LINUX:
            return "Linux";
        case elf::NT_ABI_TAG_HURD:
            return "GNU/Hurd";
        case elf::NT_ABI_TAG_SOLARIS:
            return "Solaris";
        case elf::NT_ABI_TAG_FREEBSD:
            return "FreeBSD";
        case elf::NT_ABI_TAG_NETBSD:
            return "NetBSD";
        case elf::NT_ABI_TAG_SYLLABLE:
            return "Syllable";
        case elf::NT_ABI_TAG_NACL:
            return "NaCl";
        default:
            return "Unknown";
    }
}

const char* propertyTypeName(elf::Elf64_Word type) {
    switch (type) {
        case elf::GNU_PROPERTY_STACK_SIZE:
            return "GNU_PROPERTY_STACK_SIZE";
        case elf::GNU_PROPERTY_NO_COPY_ON_PROTECTED:
            return "GNU_PROPERTY_NO_COPY_ON_PROTECTED";
        case elf::GNU_PROPERTY_AARCH64_FEATURE_1_AND:
            return "GNU_PROPERTY_AARCH64_FEATURE_1_AND";
        case elf::GNU_PROPERTY_X86_FEATURE_1_AND:
            return "GNU_PROPERTY_X86_FEATURE_1_AND";
        case elf::GNU_PROPERTY_X86_FEATURE_2_NEEDED:
            return "GNU_PROPERTY_X86_FEATURE_2_NEEDED";
        case elf::GNU_PROPERTY_X86_ISA_1_NEEDED:
            return "GNU_PROPERTY_X86_ISA_1_NEEDED";
        case elf::GNU_PROPERTY_X86_FEATURE_2_USED:
            return "GNU_PROPERTY_X86_FEATURE_2_USED";
        case elf::GNU_PROPERTY_X86_ISA_1_USED:
            return "GNU_PROPERTY_X86_ISA_1_USED";
        default:
            if (type >= elf::GNU_PROPERTY_LOPROC && type <= elf::GNU_PROPERTY_HIPROC) {
                return "GNU_PROPERTY_PROCESSOR";
            }
            if (type >= elf::GNU_PROPERTY_LOUSER && type <= elf::GNU_PROPERTY_HIUSER) {
                return "GNU_PROPERTY_USER";
            }
            return "GNU_PROPERTY_UNKNOWN";
    }
}

void printFeatureBits(
    elf::Elf64_Word type,
    elf::Elf64_Word value,
    elf::Elf64_Half machine
) {
    if (type == elf::GNU_PROPERTY_AARCH64_FEATURE_1_AND) {
        std::cout << "    Features:";
        if ((value & elf::GNU_PROPERTY_AARCH64_FEATURE_1_BTI) != 0) {
            std::cout << " BTI";
        }
        if ((value & elf::GNU_PROPERTY_AARCH64_FEATURE_1_PAC) != 0) {
            std::cout << " PAC";
        }
        if (value == 0) {
            std::cout << " none";
        }
        std::cout << '\n';
        return;
    }

    if (type == elf::GNU_PROPERTY_X86_FEATURE_1_AND) {
        std::cout << "    Features:";
        if ((value & elf::GNU_PROPERTY_X86_FEATURE_1_IBT) != 0) {
            std::cout << " IBT";
        }
        if ((value & elf::GNU_PROPERTY_X86_FEATURE_1_SHSTK) != 0) {
            std::cout << " SHSTK";
        }
        if (value == 0) {
            std::cout << " none";
        }
        std::cout << '\n';
        return;
    }

    if (type == elf::GNU_PROPERTY_X86_ISA_1_NEEDED ||
        type == elf::GNU_PROPERTY_X86_ISA_1_USED) {
        std::cout << "    ISA:";
        if ((value & 1u) != 0) std::cout << " x86-64-baseline";
        if ((value & 2u) != 0) std::cout << " x86-64-v2";
        if ((value & 4u) != 0) std::cout << " x86-64-v3";
        if ((value & 8u) != 0) std::cout << " x86-64-v4";
        if (value == 0) std::cout << " none";
        std::cout << '\n';
        return;
    }

    (void)machine;
    std::cout << "    Value: 0x" << std::hex << value << std::dec << '\n';
}

template <typename Prop>
void printProperties(
    const std::uint8_t* data,
    std::size_t size,
    elf::ByteOrder order,
    elf::Elf64_Half machine,
    std::size_t propertyAlign
) {
    std::size_t offset = 0;

    while (offset + sizeof(Prop) <= size) {
        const Prop property = elf::readObject<Prop>(data + offset, order);
        const std::size_t dataOffset = offset + sizeof(Prop);
        const std::size_t dataSize = static_cast<std::size_t>(property.pr_datasz);

        if (dataOffset > size || dataSize > size - dataOffset) {
            break;
        }

        std::cout << "    Property: " << propertyTypeName(property.pr_type)
                  << " (0x" << std::hex << property.pr_type << std::dec << ")"
                  << ", size " << dataSize << '\n';

        if (property.pr_type == elf::GNU_PROPERTY_STACK_SIZE && dataSize >= 8) {
            const auto stackSize = elf::readObject<elf::Elf64_Xword>(data + dataOffset, order);
            std::cout << "      Stack size: 0x" << std::hex << stackSize << std::dec << '\n';
        } else if (dataSize >= 4) {
            const auto value = elf::readObject<elf::Elf64_Word>(data + dataOffset, order);
            printFeatureBits(property.pr_type, value, machine);
        } else if (dataSize != 0) {
            std::cout << "      Data: " << hexBytes(data + dataOffset, dataSize) << '\n';
        }

        const std::size_t next = static_cast<std::size_t>(
            alignUp(dataOffset + static_cast<std::uint64_t>(dataSize), propertyAlign)
        );

        if (next <= offset) {
            break;
        }

        offset = next;
    }
}

void printAbiTag(
    const std::uint8_t* data,
    std::size_t size,
    elf::ByteOrder order
) {
    if (size < 16) {
        std::cout << "    Data: " << hexBytes(data, size) << '\n';
        return;
    }

    const auto os = elf::readObject<elf::Elf64_Word>(data, order);
    const auto major = elf::readObject<elf::Elf64_Word>(data + 4, order);
    const auto minor = elf::readObject<elf::Elf64_Word>(data + 8, order);
    const auto subminor = elf::readObject<elf::Elf64_Word>(data + 12, order);

    std::cout << "    ABI: " << abiTagName(os) << ' '
              << major << '.' << minor << '.' << subminor << '\n';
}

template <typename Prop>
void printGnuNote(
    elf::Elf64_Word type,
    const std::uint8_t* data,
    std::size_t size,
    elf::ByteOrder order,
    elf::Elf64_Half machine,
    std::size_t propertyAlign
) {
    switch (type) {
        case elf::NT_GNU_ABI_TAG:
            printAbiTag(data, size, order);
            break;
        case elf::NT_GNU_BUILD_ID:
            std::cout << "    Build ID: " << hexBytes(data, size) << '\n';
            break;
        case elf::NT_GNU_GOLD_VERSION:
            std::cout << "    Version: " << readCString(data, size) << '\n';
            break;
        case elf::NT_GNU_PROPERTY_TYPE_0:
            printProperties<Prop>(data, size, order, machine, propertyAlign);
            break;
        default:
            std::cout << "    Data: " << hexBytes(data, size) << '\n';
            break;
    }
}

template <typename Nhdr, typename Prop>
void printNoteRange(
    const std::uint8_t* data,
    std::size_t size,
    elf::ByteOrder order,
    elf::Elf64_Half machine,
    std::size_t descAlign,
    std::size_t propertyAlign
) {
    std::size_t offset = 0;

    while (offset + sizeof(Nhdr) <= size) {
        const Nhdr note = elf::readObject<Nhdr>(data + offset, order);

        const std::size_t nameOffset = offset + sizeof(Nhdr);
        const std::size_t nameSize = static_cast<std::size_t>(note.n_namesz);
        if (nameOffset > size || nameSize > size - nameOffset) {
            break;
        }

        const std::string owner = readCString(data + nameOffset, nameSize);
        const std::size_t descOffset = static_cast<std::size_t>(
            alignUp(nameOffset + static_cast<std::uint64_t>(nameSize), 4)
        );
        const std::size_t descSize = static_cast<std::size_t>(note.n_descsz);

        if (descOffset > size || descSize > size - descOffset) {
            break;
        }

        std::cout << "  Owner: " << (owner.empty() ? "<none>" : owner) << '\n';
        std::cout << "  Type: " << noteTypeName(note.n_type, owner)
                  << " (" << note.n_type << ")" << '\n';
        std::cout << "  Data size: " << descSize << '\n';

        const std::uint8_t* desc = data + descOffset;

        if (owner == "GNU") {
            printGnuNote<Prop>(note.n_type, desc, descSize, order, machine, propertyAlign);
        } else {
            std::cout << "  Description: " << hexBytes(desc, descSize) << '\n';
        }

        const std::size_t next = static_cast<std::size_t>(
            alignUp(descOffset + static_cast<std::uint64_t>(descSize), descAlign)
        );

        if (next <= offset) {
            break;
        }

        offset = next;
    }
}

template <typename Ehdr>
void addSectionRanges(
    const Reader& reader,
    const Ehdr& header,
    elf::ByteOrder order,
    std::vector<NoteRange>& ranges
) {
    using Shdr = typename elf::ElfTraits<Ehdr>::Shdr;

    if (header.e_shnum == 0 || header.e_shoff == 0) {
        return;
    }

    const std::vector<Shdr> sections = readSectionHeaders<Shdr>(
        reader,
        header.e_shoff,
        header.e_shnum,
        header.e_shentsize,
        order
    );

    for (const auto& section : sections) {
        if (section.sh_type != elf::SHT_NOTE || section.sh_size == 0) {
            continue;
        }

        const std::uint64_t offset = static_cast<std::uint64_t>(section.sh_offset);
        const std::uint64_t size = static_cast<std::uint64_t>(section.sh_size);
        if (offset > reader.size() || size > reader.size() - offset) {
            continue;
        }

        if (!hasRange(ranges, offset, size)) {
            ranges.push_back({offset, size});
        }
    }
}

template <typename Ehdr>
void addSegmentRanges(
    const Reader& reader,
    const Ehdr& header,
    elf::ByteOrder order,
    const std::vector<NoteRange>& sections,
    std::vector<NoteRange>& ranges
) {
    using Phdr = typename elf::ElfTraits<Ehdr>::Phdr;

    if (header.e_phnum == 0 || header.e_phoff == 0) {
        return;
    }

    const std::vector<Phdr> segments = readProgramHeaders<Phdr>(
        reader,
        header.e_phoff,
        header.e_phnum,
        header.e_phentsize,
        order
    );

    for (const auto& segment : segments) {
        if (segment.p_type != elf::PT_NOTE && segment.p_type != elf::PT_GNU_PROPERTY) {
            continue;
        }

        if (segment.p_filesz == 0) {
            continue;
        }

        const std::uint64_t offset = static_cast<std::uint64_t>(segment.p_offset);
        const std::uint64_t size = static_cast<std::uint64_t>(segment.p_filesz);
        if (offset > reader.size() || size > reader.size() - offset) {
            continue;
        }

        if (coveredBySection(sections, offset, size) || hasRange(ranges, offset, size)) {
            continue;
        }

        ranges.push_back({offset, size});
    }
}

}

template <typename Ehdr>
void parseNotes(const Reader& reader, const Ehdr& header, elf::ByteOrder order) {
    using Nhdr = typename elf::ElfTraits<Ehdr>::Nhdr;
    using Prop = typename elf::ElfTraits<Ehdr>::Prop;

    std::vector<NoteRange> sectionRanges;
    std::vector<NoteRange> ranges;

    addSectionRanges(reader, header, order, sectionRanges);
    ranges = sectionRanges;
    addSegmentRanges(reader, header, order, sectionRanges, ranges);

    if (ranges.empty()) {
        std::cout << "Notes: None" << '\n';
        return;
    }

    constexpr std::size_t descAlign = std::is_same_v<Ehdr, elf::Elf32_Ehdr> ? 4 : 8;

    for (const auto& range : ranges) {
        const auto* raw = reader.at(
            static_cast<std::size_t>(range.offset),
            static_cast<std::size_t>(range.size)
        );

        if (raw == nullptr) {
            continue;
        }

        std::cout << "Notes at offset 0x" << std::hex << range.offset
                  << " (size 0x" << range.size << std::dec << "):" << '\n';
        printNoteRange<Nhdr, Prop>(
            raw,
            static_cast<std::size_t>(range.size),
            order,
            header.e_machine,
            descAlign,
            descAlign
        );
    }
}

template void parseNotes<elf::Elf32_Ehdr>(
    const Reader& reader,
    const elf::Elf32_Ehdr& header,
    elf::ByteOrder order
);

template void parseNotes<elf::Elf64_Ehdr>(
    const Reader& reader,
    const elf::Elf64_Ehdr& header,
    elf::ByteOrder order
);

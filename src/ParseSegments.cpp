#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

#include "include/Elf.hpp"
#include "include/ParseSegments.hpp"
#include "include/Reader.hpp"

bool checkSegments(
    const elf::Elf64_Half e_phnum,
    const elf::Elf64_Off e_phoff
) {
    return e_phnum != 0 && e_phoff != 0;
}

template <typename Phdr>
std::vector<Phdr> readProgramHeaders(
    const Reader& reader,
    elf::Elf64_Off offset,
    elf::Elf64_Half count,
    elf::Elf64_Half entrySize,
    elf::ByteOrder order
) {
    if (count == 0 || entrySize < sizeof(Phdr)) {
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

    std::vector<Phdr> segments;
    segments.reserve(count);

    for (std::size_t i = 0; i < count; ++i) {
        segments.push_back(elf::readObject<Phdr>(raw + i * stride, order));
    }

    return segments;
}

template <typename Phdr>
bool vaddrToOffset(
    const std::vector<Phdr>& segments,
    elf::Elf64_Addr vaddr,
    elf::Elf64_Off& offset
) {
    for (const auto& segment : segments) {
        if (segment.p_type != elf::PT_LOAD) {
            continue;
        }

        if (vaddr < segment.p_vaddr) {
            continue;
        }

        const elf::Elf64_Addr delta = vaddr - segment.p_vaddr;
        if (delta >= segment.p_filesz) {
            continue;
        }

        offset = static_cast<elf::Elf64_Off>(segment.p_offset) + delta;
        return true;
    }

    return false;
}

template <typename Phdr>
void printSegments(const Reader& reader, const std::vector<Phdr>& segments) {
    std::cout << "Segments list:" << '\n';

    for (std::size_t i = 0; i < segments.size(); ++i) {
        const auto& segment = segments[i];

        std::cout << "  [" << std::setw(2) << i << "] Type: " << std::left << std::setw(13);

        switch (segment.p_type) {
            case elf::PT_NULL:
                std::cout << "NULL";
                break;
            case elf::PT_LOAD:
                std::cout << "LOAD";
                break;
            case elf::PT_DYNAMIC:
                std::cout << "DYNAMIC";
                break;
            case elf::PT_INTERP:
                std::cout << "INTERP";
                break;
            case elf::PT_NOTE:
                std::cout << "NOTE";
                break;
            case elf::PT_SHLIB:
                std::cout << "SHLIB";
                break;
            case elf::PT_PHDR:
                std::cout << "PHDR";
                break;
            case elf::PT_TLS:
                std::cout << "TLS";
                break;
            case elf::PT_GNU_EH_FRAME:
                std::cout << "GNU_EH_FRAME";
                break;
            case elf::PT_GNU_STACK:
                std::cout << "GNU_STACK";
                break;
            case elf::PT_GNU_RELRO:
                std::cout << "GNU_RELRO";
                break;
            case elf::PT_GNU_PROPERTY:
                std::cout << "GNU_PROPERTY";
                break;
            case elf::PT_GNU_SFRAME:
                std::cout << "GNU_SFRAME";
                break;
            default:
                if (segment.p_type >= elf::PT_LOPROC && segment.p_type <= elf::PT_HIPROC) {
                    std::cout << "PROC_SPECIFIC";
                } else {
                    std::cout << "UNKNOWN";
                }
                break;
        }

        std::cout << std::right << " Flags: ";
        std::cout << ((segment.p_flags & elf::PF_R) ? 'R' : '-');
        std::cout << ((segment.p_flags & elf::PF_W) ? 'W' : '-');
        std::cout << ((segment.p_flags & elf::PF_X) ? 'X' : '-');

        std::cout << std::hex << std::setfill('0');
        std::cout << "   Offset: 0x" << std::setw(8) << segment.p_offset;
        std::cout << "   VirtAddr: 0x" << std::setw(16) << segment.p_vaddr;
        std::cout << "   FileSz: 0x" << std::setw(8) << segment.p_filesz;
        std::cout << "   MemSz: 0x" << std::setw(8) << segment.p_memsz;
        std::cout << "   Align: 0x" << segment.p_align;
        std::cout << std::dec << std::setfill(' ') << '\n';

        if (segment.p_type == elf::PT_INTERP && segment.p_filesz > 0) {
            if (segment.p_offset <= reader.size() && segment.p_filesz <= reader.size() - segment.p_offset) {
                const auto* raw = reader.at(
                    static_cast<std::size_t>(segment.p_offset),
                    static_cast<std::size_t>(segment.p_filesz)
                );

                if (raw != nullptr) {
                    std::string interpreter(
                        reinterpret_cast<const char*>(raw),
                        static_cast<std::size_t>(segment.p_filesz)
                    );
                    std::cout << "       Interpreter: " << interpreter.c_str() << '\n';
                }
            }
        }
    }
}

template <typename Phdr, typename Dyn>
void printDynamicLibs(
    const Reader& reader,
    const std::vector<Phdr>& segments,
    elf::ByteOrder order
) {
    const Phdr* dynamicSegment = nullptr;

    for (const auto& segment : segments) {
        if (segment.p_type == elf::PT_DYNAMIC) {
            dynamicSegment = &segment;
            break;
        }
    }

    if (dynamicSegment == nullptr || dynamicSegment->p_filesz == 0) {
        std::cout << "Shared libraries: None (statically linked)" << '\n';
        return;
    }

    if (dynamicSegment->p_offset > reader.size() ||
        dynamicSegment->p_filesz > reader.size() - dynamicSegment->p_offset) {
        std::cerr << "Error: Failed to read PT_DYNAMIC entries" << '\n';
        return;
    }

    const auto* dynamicRaw = reader.at(
        static_cast<std::size_t>(dynamicSegment->p_offset),
        static_cast<std::size_t>(dynamicSegment->p_filesz)
    );

    if (dynamicRaw == nullptr) {
        std::cerr << "Error: Failed to read PT_DYNAMIC entries" << '\n';
        return;
    }

    const std::size_t dynamicCount = static_cast<std::size_t>(dynamicSegment->p_filesz) / sizeof(Dyn);
    elf::Elf64_Addr strtabVaddr = 0;
    elf::Elf64_Xword strtabSize = 0;
    elf::Elf64_Xword sonameOffset = 0;
    std::vector<elf::Elf64_Xword> neededOffsets;

    for (std::size_t i = 0; i < dynamicCount; ++i) {
        const Dyn entry = elf::readObject<Dyn>(dynamicRaw + i * sizeof(Dyn), order);

        if (entry.d_tag == elf::DT_NULL) {
            break;
        } else if (entry.d_tag == elf::DT_STRTAB) {
            strtabVaddr = static_cast<elf::Elf64_Addr>(entry.d_un.d_ptr);
        } else if (entry.d_tag == elf::DT_STRSZ) {
            strtabSize = static_cast<elf::Elf64_Xword>(entry.d_un.d_val);
        } else if (entry.d_tag == elf::DT_NEEDED) {
            neededOffsets.push_back(static_cast<elf::Elf64_Xword>(entry.d_un.d_val));
        } else if (entry.d_tag == elf::DT_SONAME) {
            sonameOffset = static_cast<elf::Elf64_Xword>(entry.d_un.d_val);
        }
    }

    if (neededOffsets.empty() && sonameOffset == 0) {
        std::cout << "Shared libraries: None" << '\n';
        return;
    }

    elf::Elf64_Off strtabOffset = 0;
    if (!vaddrToOffset(segments, strtabVaddr, strtabOffset) || strtabSize == 0) {
        std::cerr << "Error: Failed to locate .dynstr table" << '\n';
        return;
    }

    if (strtabOffset > reader.size() || strtabSize > reader.size() - strtabOffset) {
        std::cerr << "Error: Failed to read .dynstr table" << '\n';
        return;
    }

    const auto* strtabRaw = reader.at(
        static_cast<std::size_t>(strtabOffset),
        static_cast<std::size_t>(strtabSize)
    );

    if (strtabRaw == nullptr) {
        std::cerr << "Error: Failed to read .dynstr table" << '\n';
        return;
    }

    const std::string dynstr(
        reinterpret_cast<const char*>(strtabRaw),
        static_cast<std::size_t>(strtabSize)
    );

    if (!neededOffsets.empty()) {
        std::cout << "Shared libraries (.so):" << '\n';

        for (std::size_t i = 0; i < neededOffsets.size(); ++i) {
            if (neededOffsets[i] < dynstr.size()) {
                std::cout << "  [" << std::setw(2) << i << "] " << dynstr.c_str() + neededOffsets[i] << '\n';
            }
        }
    }

    if (sonameOffset != 0 && sonameOffset < dynstr.size()) {
        std::cout << "Shared object name: " << dynstr.c_str() + sonameOffset << '\n';
    }
}

template <typename Ehdr>
void parseSegments(const Reader& reader, const Ehdr& header, elf::ByteOrder order) {
    using Phdr = typename elf::ElfTraits<Ehdr>::Phdr;

    if (!checkSegments(header.e_phnum, header.e_phoff)) {
        std::cout << "Segments: None" << '\n';
        return;
    }

    std::cout << "Segments quantity: " << header.e_phnum << '\n';

    const std::vector<Phdr> segments = readProgramHeaders<Phdr>(
        reader,
        header.e_phoff,
        header.e_phnum,
        header.e_phentsize,
        order
    );

    if (segments.empty()) {
        std::cerr << "Error: Failed to read program headers" << '\n';
        return;
    }

    (void)reader;
    printSegments(reader, segments);
}

template std::vector<elf::Elf32_Phdr> readProgramHeaders<elf::Elf32_Phdr>(
    const Reader& reader,
    elf::Elf64_Off offset,
    elf::Elf64_Half count,
    elf::Elf64_Half entrySize,
    elf::ByteOrder order
);

template std::vector<elf::Elf64_Phdr> readProgramHeaders<elf::Elf64_Phdr>(
    const Reader& reader,
    elf::Elf64_Off offset,
    elf::Elf64_Half count,
    elf::Elf64_Half entrySize,
    elf::ByteOrder order
);

template bool vaddrToOffset<elf::Elf32_Phdr>(
    const std::vector<elf::Elf32_Phdr>& segments,
    elf::Elf64_Addr vaddr,
    elf::Elf64_Off& offset
);

template bool vaddrToOffset<elf::Elf64_Phdr>(
    const std::vector<elf::Elf64_Phdr>& segments,
    elf::Elf64_Addr vaddr,
    elf::Elf64_Off& offset
);

template void printDynamicLibs<elf::Elf32_Phdr, elf::Elf32_Dyn>(
    const Reader& reader,
    const std::vector<elf::Elf32_Phdr>& segments,
    elf::ByteOrder order
);

template void printDynamicLibs<elf::Elf64_Phdr, elf::Elf64_Dyn>(
    const Reader& reader,
    const std::vector<elf::Elf64_Phdr>& segments,
    elf::ByteOrder order
);

template void parseSegments<elf::Elf32_Ehdr>(
    const Reader& reader,
    const elf::Elf32_Ehdr& header,
    elf::ByteOrder order
);

template void parseSegments<elf::Elf64_Ehdr>(
    const Reader& reader,
    const elf::Elf64_Ehdr& header,
    elf::ByteOrder order
);

#include <iomanip>
#include <fstream>
#include <vector>
#include <string>
#include <iostream>
#include "include/Elf.hpp"

bool checkSegments(
    const elf::Elf64_Half e_phnum,
    const elf::Elf64_Off e_phoff
) {
    if (e_phnum == 0 || e_phoff == 0) {
        return false;
    } else {
        return true;
    }
}

std::vector<elf::Elf64_Phdr> readSegmentsHeaders(
    std::ifstream& file,
    const elf::Elf64_Ehdr& header
) {
    file.clear();
    file.seekg(header.e_phoff, std::ios::beg);
    std::vector<elf::Elf64_Phdr> segments(header.e_phnum);
    file.read(reinterpret_cast<char*>(segments.data()), segments.size() * sizeof(elf::Elf64_Phdr));

    if (file.gcount() == static_cast<std::streamsize>(sizeof(elf::Elf64_Phdr) * segments.size())) {
        return segments;
    } else {
        return {};
    }
}

elf::Elf64_Off vaddrToOffset(
    const std::vector<elf::Elf64_Phdr>& segments,
    elf::Elf64_Addr vaddr
) {
    for (const auto& seg : segments) {
        if (seg.p_type == elf::PT_LOAD &&
            vaddr >= seg.p_vaddr &&
            vaddr < seg.p_vaddr + seg.p_filesz) {
            return seg.p_offset + (vaddr - seg.p_vaddr);
        }
    }
    return 0;
}

void printDynamicLibs(
    std::ifstream& file,
    const std::vector<elf::Elf64_Phdr>& segments
) {
    const elf::Elf64_Phdr* dynSeg = nullptr;
    for (const auto& seg : segments) {
        if (seg.p_type == elf::PT_DYNAMIC) {
            dynSeg = &seg;
            break;
        }
    }

    if (!dynSeg || dynSeg->p_filesz == 0) {
        std::cout << "Shared libraries: None (statically linked)" << '\n';
        return;
    }

    size_t dynCount = dynSeg->p_filesz / sizeof(elf::Elf64_Dyn);
    std::vector<elf::Elf64_Dyn> dynEntries(dynCount);

    file.clear();
    file.seekg(dynSeg->p_offset, std::ios::beg);
    file.read(reinterpret_cast<char*>(dynEntries.data()), dynEntries.size() * sizeof(elf::Elf64_Dyn));

    if (file.gcount() != static_cast<std::streamsize>(dynEntries.size() * sizeof(elf::Elf64_Dyn))) {
        std::cerr << "Error: Failed to read PT_DYNAMIC entries" << '\n';
        return;
    }

    elf::Elf64_Addr strtabVaddr = 0;
    elf::Elf64_Xword strtabSize = 0;
    std::vector<elf::Elf64_Xword> neededOffsets;

    for (const auto& entry : dynEntries) {
        if (entry.d_tag == elf::DT_NULL) {
            break;
        } else if (entry.d_tag == elf::DT_STRTAB) {
            strtabVaddr = entry.d_un.d_ptr;
        } else if (entry.d_tag == elf::DT_STRSZ) {
            strtabSize = entry.d_un.d_val;
        } else if (entry.d_tag == elf::DT_NEEDED) {
            neededOffsets.push_back(entry.d_un.d_val);
        }
    }

    if (neededOffsets.empty()) {
        std::cout << "Shared libraries: None" << '\n';
        return;
    }

    elf::Elf64_Off strtabOffset = vaddrToOffset(segments, strtabVaddr);
    if (strtabOffset == 0 || strtabSize == 0) {
        std::cerr << "Error: Failed to locate .dynstr table" << '\n';
        return;
    }

    std::vector<char> dynstr(strtabSize);
    file.clear();
    file.seekg(strtabOffset, std::ios::beg);
    file.read(dynstr.data(), strtabSize);

    if (file.gcount() != static_cast<std::streamsize>(strtabSize)) {
        std::cerr << "Error: Failed to read .dynstr table" << '\n';
        return;
    }

    std::cout << "Shared libraries (.so):" << '\n';
    for (size_t i = 0; i < neededOffsets.size(); ++i) {
        if (neededOffsets[i] < dynstr.size()) {
            std::cout << "  [" << std::setw(2) << i << "] " << &dynstr[neededOffsets[i]] << '\n';
        }
    }
}

void printSegments(
    std::ifstream& file,
    const std::vector<elf::Elf64_Phdr>& segments
) {
    std::cout << "Segments list:" << '\n';
    for (size_t i = 0; i < segments.size(); ++i) {
        std::cout << "  [" << std::setw(2) << i << "] Type: " << std::left << std::setw(13);
        switch (segments[i].p_type) {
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
            default:
                if (segments[i].p_type >= elf::PT_LOPROC && segments[i].p_type <= elf::PT_HIPROC) {
                    std::cout << "PROC_SPECIFIC";
                } else {
                    std::cout << "UNKNOWN";
                }
                break;
        }
        std::cout << std::right;

        std::cout << " Flags: ";
        if (segments[i].p_flags & elf::PF_R) {
            std::cout << 'R';
        } else {
            std::cout << '-';
        }

        if (segments[i].p_flags & elf::PF_W) {
            std::cout << 'W';
        } else {
            std::cout << '-';
        }

        if (segments[i].p_flags & elf::PF_X) {
            std::cout << 'X';
        } else {
            std::cout << '-';
        }

        std::cout << std::hex << std::setfill('0');
        std::cout << "   Offset: 0x" << std::setw(6) << segments[i].p_offset;
        std::cout << "   VirtAddr: 0x" << std::setw(8) << segments[i].p_vaddr;
        std::cout << "   FileSz: 0x" << std::setw(6) << segments[i].p_filesz;
        std::cout << "   MemSz: 0x" << std::setw(6) << segments[i].p_memsz;
        std::cout << "   Align: 0x" << segments[i].p_align;
        std::cout << std::dec << std::setfill(' ') << '\n';

        if (segments[i].p_type == elf::PT_INTERP && segments[i].p_filesz > 0) {
            std::string interp(segments[i].p_filesz, '\0');
            file.clear();
            file.seekg(segments[i].p_offset, std::ios::beg);
            file.read(interp.data(), segments[i].p_filesz);
            if (file.gcount() == static_cast<std::streamsize>(segments[i].p_filesz)) {
                std::cout << "       Interpreter: " << interp.c_str() << '\n';
            }
        }
    }
}

void parseSegments(std::ifstream& file, const elf::Elf64_Ehdr& header) {
    if (!checkSegments(header.e_phnum, header.e_phoff)) {
        std::cerr << "Error: Didn't find any segments" << '\n';
        return;
    }

    std::cout << "Segments quantity: " << header.e_phnum << '\n';

    std::vector<elf::Elf64_Phdr> segments = readSegmentsHeaders(file, header);
    if (segments.empty()) {
        std::cerr << "Error: Failed to read program headers" << '\n';
        return;
    }

    printSegments(file, segments);
    printDynamicLibs(file, segments);
}

#include <cstddef>
#include <exception>
#include <iostream>
#include <string>

#include "include/Cli.hpp"
#include "include/Elf.hpp"
#include "include/ElfParse.hpp"
#include "include/NameTables.hpp"
#include "include/ParseSegments.hpp"
#include "include/Reader.hpp"

static const char* ESCAN_VERSION = "1.1.0";

static void printUsage(const char* program) {
    std::cout << "Usage: " << program << " [options] <file>" << '\n';
    std::cout << "Options:" << '\n';
    std::cout << "  -A, --analysis   ELF header analysis" << '\n';
    std::cout << "  -S, --sections   sections and name tables" << '\n';
    std::cout << "  -P, --segments   segments and shared objects" << '\n';
    std::cout << "  --version        show version" << '\n';
    std::cout << "  -h, --help       show this help" << '\n';
}

static bool applyShortFlag(
    char flag,
    bool& analysis,
    bool& sections,
    bool& segments
) {
    switch (flag) {
        case 'A':
            analysis = true;
            return true;
        case 'S':
            sections = true;
            return true;
        case 'P':
            segments = true;
            return true;
        default:
            return false;
    }
}

template <typename Ehdr>
static bool readHeader(const Reader& reader, Ehdr& header, elf::ByteOrder order) {
    const auto* raw = reader.at(0, sizeof(Ehdr));
    if (raw == nullptr) {
        return false;
    }

    header = elf::readObject<Ehdr>(raw, order);
    return true;
}

template <typename Ehdr>
static int runReport(
    const Reader& reader,
    elf::ByteOrder order,
    bool analysis,
    bool sections,
    bool segments
) {
    Ehdr header{};

    if (!readHeader(reader, header, order)) {
        std::cerr << "Error: Failed to read ELF header" << '\n';
        return 1;
    }

    if (analysis) {
        readElf(reader, header, order);
    }

    if (sections) {
        parseSections(reader, header, order);
    }

    if (segments) {
        parseSegments(reader, header, order);
    }

    return 0;
}

int runCli(int argc, char** argv) {
    bool analysis = false;
    bool sections = false;
    bool segments = false;
    std::string path;

    for (int i = 1; i < argc; ++i) {
        const std::string argument = argv[i];

        if (argument == "--version") {
            std::cout << "escan " << ESCAN_VERSION << '\n';
            return 0;
        } else if (argument == "-h" || argument == "--help") {
            printUsage(argv[0]);
            return 0;
        } else if (argument == "--analysis") {
            analysis = true;
        } else if (argument == "--sections") {
            sections = true;
        } else if (argument == "--segments") {
            segments = true;
        } else if (argument.size() > 1 && argument[0] == '-' && argument[1] != '-') {
            for (std::size_t j = 1; j < argument.size(); ++j) {
                if (!applyShortFlag(argument[j], analysis, sections, segments)) {
                    std::cerr << "Unknown option: -" << argument[j] << '\n';
                    printUsage(argv[0]);
                    return 1;
                }
            }
        } else if (!argument.empty() && argument[0] == '-') {
            std::cerr << "Unknown option: " << argument << '\n';
            printUsage(argv[0]);
            return 1;
        } else if (path.empty()) {
            path = argument;
        } else {
            std::cerr << "Error: Multiple files specified" << '\n';
            return 1;
        }
    }

    if (path.empty()) {
        printUsage(argv[0]);
        return 1;
    }

    if (!analysis && !sections && !segments) {
        analysis = true;
    }

    try {
        const Reader reader(path);

        if (reader.size() < static_cast<std::size_t>(elf::EI_NIDENT)) {
            std::cerr << "Too small for ELF file!" << '\n';
            return 1;
        }

        const auto* ident = reader.data();

        if (!checkMAGIC(ident)) {
            std::cerr << "This is not an ELF file!" << '\n';
            return 1;
        }

        elf::ByteOrder order = elf::ByteOrder::Little;
        if (ident[elf::EI_DATA] == elf::ELFDATA2LSB) {
            order = elf::ByteOrder::Little;
        } else if (ident[elf::EI_DATA] == elf::ELFDATA2MSB) {
            order = elf::ByteOrder::Big;
        } else {
            std::cerr << "Error: Unsupported ELF data encoding" << '\n';
            return 1;
        }

        if (ident[elf::EI_CLASS] == elf::ELFCLASS32) {
            return runReport<elf::Elf32_Ehdr>(reader, order, analysis, sections, segments);
        }

        if (ident[elf::EI_CLASS] == elf::ELFCLASS64) {
            return runReport<elf::Elf64_Ehdr>(reader, order, analysis, sections, segments);
        }

        std::cerr << "Error: Unsupported ELF class" << '\n';
        return 1;
    } catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << '\n';
        return 1;
    }
}

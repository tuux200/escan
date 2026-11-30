#include <cstddef>
#include <exception>
#include <iostream>
#include <string>

#include "include/Cli.hpp"
#include "include/Dynamic.hpp"
#include "include/Elf.hpp"
#include "include/ElfParse.hpp"
#include "include/NameTables.hpp"
#include "include/Notes.hpp"
#include "include/ParseSegments.hpp"
#include "include/Reader.hpp"
#include "include/Relocations.hpp"
#include "include/SectionMap.hpp"
#include "include/Versions.hpp"

static const char* ESCAN_VERSION = "1.2.0";

struct ReportOptions {
    bool analysis = false;
    bool sections = false;
    bool segments = false;
    bool notes = false;
    bool dynamic = false;
    bool relocations = false;
    bool versions = false;
    bool sectionMap = false;
};

static bool hasReport(const ReportOptions& options) {
    return options.analysis ||
           options.sections ||
           options.segments ||
           options.notes ||
           options.dynamic ||
           options.relocations ||
           options.versions ||
           options.sectionMap;
}

static void enableEverything(ReportOptions& options) {
    options.analysis = true;
    options.sections = true;
    options.segments = true;
}

static void enableAll(ReportOptions& options) {
    enableEverything(options);
    options.notes = true;
    options.dynamic = true;
    options.relocations = true;
    options.versions = true;
    options.sectionMap = true;
}

static void printUsage(const char* program) {
    std::cout << "Usage: " << program << " [options] <file>" << '\n';
    std::cout << "Options:" << '\n';
    std::cout << "  -A, --analysis     ELF header analysis" << '\n';
    std::cout << "  -S, --sections     sections and name tables" << '\n';
    std::cout << "  -P, --segments     program segments" << '\n';
    std::cout << "  -n, --notes        notes and GNU properties" << '\n';
    std::cout << "  -d, --dynamic      dynamic section" << '\n';
    std::cout << "  -r, --relocations  relocation sections" << '\n';
    std::cout << "  -V, --versions     symbol version information" << '\n';
    std::cout << "  -t, --section-map  section to segment mapping" << '\n';
    std::cout << "  -e, --everything   header, sections and segments" << '\n';
    std::cout << "  -a, --all          every report" << '\n';
    std::cout << "  --version          show version" << '\n';
    std::cout << "  -h, --help         show this help" << '\n';
}

static bool applyShortFlag(char flag, ReportOptions& options) {
    switch (flag) {
        case 'A':
            options.analysis = true;
            return true;
        case 'S':
            options.sections = true;
            return true;
        case 'P':
            options.segments = true;
            return true;
        case 'n':
            options.notes = true;
            return true;
        case 'd':
            options.dynamic = true;
            return true;
        case 'r':
            options.relocations = true;
            return true;
        case 'V':
            options.versions = true;
            return true;
        case 't':
            options.sectionMap = true;
            return true;
        case 'e':
            enableEverything(options);
            return true;
        case 'a':
            enableAll(options);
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
    const ReportOptions& options
) {
    Ehdr header{};

    if (!readHeader(reader, header, order)) {
        std::cerr << "Error: Failed to read ELF header" << '\n';
        return 1;
    }

    if (options.analysis) {
        readElf(reader, header, order);
    }

    if (options.sections) {
        parseSections(reader, header, order);
    }

    if (options.segments) {
        parseSegments(reader, header, order);
    }

    if (options.notes) {
        parseNotes(reader, header, order);
    }

    if (options.dynamic) {
        parseDynamic(reader, header, order);
    }

    if (options.relocations) {
        parseRelocations(reader, header, order);
    }

    if (options.versions) {
        parseVersions(reader, header, order);
    }

    if (options.sectionMap) {
        parseSectionMap(reader, header, order);
    }

    return 0;
}

int runCli(int argc, char** argv) {
    ReportOptions options;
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
            options.analysis = true;
        } else if (argument == "--sections") {
            options.sections = true;
        } else if (argument == "--segments") {
            options.segments = true;
        } else if (argument == "--notes") {
            options.notes = true;
        } else if (argument == "--dynamic") {
            options.dynamic = true;
        } else if (argument == "--relocations") {
            options.relocations = true;
        } else if (argument == "--versions") {
            options.versions = true;
        } else if (argument == "--section-map") {
            options.sectionMap = true;
        } else if (argument == "--everything") {
            enableEverything(options);
        } else if (argument == "--all") {
            enableAll(options);
        } else if (argument.size() > 1 && argument[0] == '-' && argument[1] != '-') {
            for (std::size_t j = 1; j < argument.size(); ++j) {
                if (!applyShortFlag(argument[j], options)) {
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

    if (!hasReport(options)) {
        options.analysis = true;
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
            return runReport<elf::Elf32_Ehdr>(reader, order, options);
        }

        if (ident[elf::EI_CLASS] == elf::ELFCLASS64) {
            return runReport<elf::Elf64_Ehdr>(reader, order, options);
        }

        std::cerr << "Error: Unsupported ELF class" << '\n';
        return 1;
    } catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << '\n';
        return 1;
    }
}

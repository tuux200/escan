#include <cstdint>
#include <iomanip>
#include <iostream>
#include <map>
#include <string>
#include <type_traits>
#include <vector>

#include "include/Elf.hpp"
#include "include/NameTables.hpp"
#include "include/Reader.hpp"
#include "include/Versions.hpp"

namespace {

struct VersionAux {
    elf::Elf64_Half index;
    elf::Elf64_Half flags;
    elf::Elf64_Word hash;
    std::string name;
};

struct VersionDefinition {
    elf::Elf64_Half version;
    elf::Elf64_Half flags;
    elf::Elf64_Half index;
    elf::Elf64_Half count;
    elf::Elf64_Word hash;
    std::string name;
    std::vector<std::string> parents;
};

struct VersionNeed {
    elf::Elf64_Half version;
    elf::Elf64_Half count;
    std::string file;
    std::vector<VersionAux> aux;
};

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

const char* entryWord(std::size_t count) {
    return count == 1 ? "entry" : "entries";
}

std::string versionFlags(elf::Elf64_Half flags) {
    std::string result;

    if ((flags & elf::VER_FLG_BASE) != 0) {
        result += "BASE ";
    }
    if ((flags & elf::VER_FLG_WEAK) != 0) {
        result += "WEAK ";
    }
    if ((flags & elf::VER_FLG_INFO) != 0) {
        result += "INFO ";
    }

    if (result.empty()) {
        return "none";
    }

    result.pop_back();
    return result;
}

template <typename Shdr, typename Verdef, typename Verdaux>
std::vector<VersionDefinition> readDefinitions(
    const Reader& reader,
    const std::vector<Shdr>& sections,
    elf::ByteOrder order
) {
    std::vector<VersionDefinition> definitions;

    for (const auto& section : sections) {
        if (section.sh_type != elf::SHT_GNU_verdef || section.sh_size == 0) {
            continue;
        }

        if (section.sh_link >= sections.size()) {
            continue;
        }

        const std::string strings = readStringTable(
            reader,
            sections,
            static_cast<std::size_t>(section.sh_link),
            order
        );

        if (strings.empty()) {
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

        const std::size_t size = static_cast<std::size_t>(section.sh_size);
        std::size_t offset = 0;
        std::size_t guard = 0;

        while (offset + sizeof(Verdef) <= size && guard++ < size) {
            const Verdef definition = elf::readObject<Verdef>(raw + offset, order);

            VersionDefinition info{};
            info.version = static_cast<elf::Elf64_Half>(definition.vd_version);
            info.flags = static_cast<elf::Elf64_Half>(definition.vd_flags);
            info.index = static_cast<elf::Elf64_Half>(definition.vd_ndx);
            info.count = static_cast<elf::Elf64_Half>(definition.vd_cnt);
            info.hash = static_cast<elf::Elf64_Word>(definition.vd_hash);

            if (definition.vd_aux <= size - offset &&
                sizeof(Verdaux) <= size - offset - definition.vd_aux) {
                std::size_t auxOffset = offset + definition.vd_aux;
                std::size_t auxGuard = 0;

                for (std::size_t i = 0; i < info.count && auxGuard++ < info.count; ++i) {
                    if (auxOffset + sizeof(Verdaux) > size) {
                        break;
                    }

                    const Verdaux aux = elf::readObject<Verdaux>(raw + auxOffset, order);
                    const auto nameOffset = static_cast<std::size_t>(aux.vda_name);

                    if (nameOffset < strings.size()) {
                        const std::string name(strings.c_str() + nameOffset);
                        if (i == 0) {
                            info.name = name;
                        } else {
                            info.parents.push_back(name);
                        }
                    }

                    if (aux.vda_next == 0 || aux.vda_next > size - auxOffset) {
                        break;
                    }

                    auxOffset += aux.vda_next;
                }
            }

            definitions.push_back(info);

            if (definition.vd_next == 0 || definition.vd_next > size - offset) {
                break;
            }

            offset += definition.vd_next;
        }
    }

    return definitions;
}

template <typename Shdr, typename Verneed, typename Vernaux>
std::vector<VersionNeed> readNeeds(
    const Reader& reader,
    const std::vector<Shdr>& sections,
    elf::ByteOrder order
) {
    std::vector<VersionNeed> needs;

    for (const auto& section : sections) {
        if (section.sh_type != elf::SHT_GNU_verneed || section.sh_size == 0) {
            continue;
        }

        if (section.sh_link >= sections.size()) {
            continue;
        }

        const std::string strings = readStringTable(
            reader,
            sections,
            static_cast<std::size_t>(section.sh_link),
            order
        );

        if (strings.empty()) {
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

        const std::size_t size = static_cast<std::size_t>(section.sh_size);
        std::size_t offset = 0;
        std::size_t guard = 0;

        while (offset + sizeof(Verneed) <= size && guard++ < size) {
            const Verneed need = elf::readObject<Verneed>(raw + offset, order);

            VersionNeed info{};
            info.version = static_cast<elf::Elf64_Half>(need.vn_version);
            info.count = static_cast<elf::Elf64_Half>(need.vn_cnt);

            const auto fileOffset = static_cast<std::size_t>(need.vn_file);
            if (fileOffset < strings.size()) {
                info.file = strings.c_str() + fileOffset;
            }

            if (need.vn_aux <= size - offset &&
                sizeof(Vernaux) <= size - offset - need.vn_aux) {
                std::size_t auxOffset = offset + need.vn_aux;
                std::size_t auxGuard = 0;

                for (std::size_t i = 0; i < info.count && auxGuard++ < info.count; ++i) {
                    if (auxOffset + sizeof(Vernaux) > size) {
                        break;
                    }

                    const Vernaux aux = elf::readObject<Vernaux>(raw + auxOffset, order);

                    VersionAux auxInfo{};
                    auxInfo.index = static_cast<elf::Elf64_Half>(aux.vna_other);
                    auxInfo.flags = static_cast<elf::Elf64_Half>(aux.vna_flags);
                    auxInfo.hash = static_cast<elf::Elf64_Word>(aux.vna_hash);

                    const auto nameOffset = static_cast<std::size_t>(aux.vna_name);
                    if (nameOffset < strings.size()) {
                        auxInfo.name = strings.c_str() + nameOffset;
                    }

                    info.aux.push_back(auxInfo);

                    if (aux.vna_next == 0 || aux.vna_next > size - auxOffset) {
                        break;
                    }

                    auxOffset += aux.vna_next;
                }
            }

            needs.push_back(info);

            if (need.vn_next == 0 || need.vn_next > size - offset) {
                break;
            }

            offset += need.vn_next;
        }
    }

    return needs;
}

std::map<elf::Elf64_Half, std::string> definitionsByName(
    const std::vector<VersionDefinition>& definitions
) {
    std::map<elf::Elf64_Half, std::string> result;
    for (const auto& definition : definitions) {
        result[definition.index] = definition.name;
    }
    return result;
}

std::map<elf::Elf64_Half, std::string> needsByName(const std::vector<VersionNeed>& needs) {
    std::map<elf::Elf64_Half, std::string> result;
    for (const auto& need : needs) {
        for (const auto& aux : need.aux) {
            result[aux.index] = aux.name;
        }
    }
    return result;
}

}

template <typename Shdr, typename Versym>
std::vector<std::vector<elf::VersionName>> readVersionNames(
    const Reader& reader,
    const std::vector<Shdr>& sections,
    elf::ByteOrder order
) {
    using Verdef  = typename std::conditional_t<
        std::is_same_v<Shdr, elf::Elf32_Shdr>,
        elf::Elf32_Verdef,
        elf::Elf64_Verdef
    >;
    using Verdaux = typename std::conditional_t<
        std::is_same_v<Shdr, elf::Elf32_Shdr>,
        elf::Elf32_Verdaux,
        elf::Elf64_Verdaux
    >;
    using Verneed = typename std::conditional_t<
        std::is_same_v<Shdr, elf::Elf32_Shdr>,
        elf::Elf32_Verneed,
        elf::Elf64_Verneed
    >;
    using Vernaux = typename std::conditional_t<
        std::is_same_v<Shdr, elf::Elf32_Shdr>,
        elf::Elf32_Vernaux,
        elf::Elf64_Vernaux
    >;

    const auto definitions = readDefinitions<Shdr, Verdef, Verdaux>(reader, sections, order);
    const auto needs = readNeeds<Shdr, Verneed, Vernaux>(reader, sections, order);
    const auto defs = definitionsByName(definitions);
    const auto requirementNames = needsByName(needs);

    std::vector<std::vector<elf::VersionName>> result(sections.size());

    for (const auto& section : sections) {
        if (section.sh_type != elf::SHT_GNU_versym || section.sh_size == 0) {
            continue;
        }

        if (section.sh_link >= sections.size()) {
            continue;
        }

        const std::size_t entrySize = section.sh_entsize != 0
            ? static_cast<std::size_t>(section.sh_entsize)
            : sizeof(Versym);

        if (entrySize < sizeof(Versym)) {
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
        auto& table = result[static_cast<std::size_t>(section.sh_link)];
        table.resize(count);

        for (std::size_t i = 0; i < count; ++i) {
            const Versym value = elf::readObject<Versym>(raw + i * entrySize, order);
            const elf::Elf64_Half index = static_cast<elf::Elf64_Half>(
                value & static_cast<Versym>(elf::VER_NDX_VERSION)
            );

            table[i].hidden = (value & static_cast<Versym>(elf::VER_NDX_HIDDEN)) != 0;

            if (index == elf::VER_NDX_LOCAL || index == elf::VER_NDX_GLOBAL) {
                continue;
            }

            auto defIt = defs.find(index);
            if (defIt != defs.end()) {
                table[i].name = defIt->second;
                continue;
            }

            auto needIt = requirementNames.find(index);
            if (needIt != requirementNames.end()) {
                table[i].name = needIt->second;
            }
        }
    }

    return result;
}

template <typename Ehdr>
void parseVersions(const Reader& reader, const Ehdr& header, elf::ByteOrder order) {
    using Shdr    = typename elf::ElfTraits<Ehdr>::Shdr;
    using Verdef  = typename elf::ElfTraits<Ehdr>::Verdef;
    using Verdaux = typename elf::ElfTraits<Ehdr>::Verdaux;
    using Verneed = typename elf::ElfTraits<Ehdr>::Verneed;
    using Vernaux = typename elf::ElfTraits<Ehdr>::Vernaux;
    using Versym  = typename elf::ElfTraits<Ehdr>::Versym;

    if (header.e_shnum == 0 || header.e_shoff == 0) {
        std::cout << "Version information: None (no section headers)" << '\n';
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
        std::cout << "Version information: None (failed to read section headers)" << '\n';
        return;
    }

    const std::string shstrtab = readStringTable(
        reader,
        sections,
        static_cast<std::size_t>(header.e_shstrndx),
        order
    );

    const auto definitions = readDefinitions<Shdr, Verdef, Verdaux>(reader, sections, order);
    const auto needs = readNeeds<Shdr, Verneed, Vernaux>(reader, sections, order);

    bool hasVersym = false;
    for (const auto& section : sections) {
        if (section.sh_type == elf::SHT_GNU_versym) {
            hasVersym = true;
            break;
        }
    }

    if (definitions.empty() && needs.empty() && !hasVersym) {
        std::cout << "Version information: None" << '\n';
        return;
    }

    std::string defSectionName;
    std::string needSectionName;

    for (std::size_t i = 0; i < sections.size(); ++i) {
        if (sections[i].sh_type == elf::SHT_GNU_verdef && defSectionName.empty()) {
            defSectionName = readSectionName(sections, i, shstrtab);
        }
        if (sections[i].sh_type == elf::SHT_GNU_verneed && needSectionName.empty()) {
            needSectionName = readSectionName(sections, i, shstrtab);
        }
    }

    if (!definitions.empty()) {
        std::cout << "Version definition section '"
                  << (defSectionName.empty() ? ".gnu.version_d" : defSectionName)
                  << "' contains " << definitions.size() << " "
                  << entryWord(definitions.size()) << ":" << '\n';

        for (const auto& definition : definitions) {
            std::cout << "  0x" << std::hex << std::setw(4) << std::setfill('0')
                      << definition.index << std::dec << std::setfill(' ')
                      << ": Rev: " << definition.version
                      << "  Flags: " << versionFlags(definition.flags)
                      << "  Index: " << definition.index
                      << "  Cnt: " << definition.count
                      << "  Name: " << definition.name << '\n';

            for (const auto& parent : definition.parents) {
                std::cout << "    Parent: " << parent << '\n';
            }
        }
    }

    if (!needs.empty()) {
        std::cout << "Version needs section '"
                  << (needSectionName.empty() ? ".gnu.version_r" : needSectionName)
                  << "' contains " << needs.size() << " "
                  << entryWord(needs.size()) << ":" << '\n';

        for (const auto& need : needs) {
            std::cout << "  0x" << std::hex << std::setw(4) << std::setfill('0')
                      << (need.aux.empty() ? 0 : need.aux.front().index)
                      << std::dec << std::setfill(' ')
                      << ": Version: " << need.version
                      << "  File: " << need.file
                      << "  Cnt: " << need.count << '\n';

            for (const auto& aux : need.aux) {
                std::cout << "    0x" << std::hex << std::setw(4) << std::setfill('0')
                          << aux.index << std::dec << std::setfill(' ')
                          << ": Name: " << aux.name
                          << "  Flags: " << versionFlags(aux.flags)
                          << "  Version: " << aux.index << '\n';
            }
        }
    }

    for (std::size_t sectionIndex = 0; sectionIndex < sections.size(); ++sectionIndex) {
        const auto& section = sections[sectionIndex];
        if (section.sh_type != elf::SHT_GNU_versym || section.sh_size == 0) {
            continue;
        }

        const std::size_t entrySize = section.sh_entsize != 0
            ? static_cast<std::size_t>(section.sh_entsize)
            : sizeof(Versym);

        if (entrySize < sizeof(Versym)) {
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
        const std::string name = readSectionName(sections, sectionIndex, shstrtab);

        std::cout << "Version symbols section '"
                  << (name.empty() ? ".gnu.version" : name)
                  << "' contains " << count << " " << entryWord(count) << ":" << '\n';

        for (std::size_t i = 0; i < count; ++i) {
            const Versym value = elf::readObject<Versym>(raw + i * entrySize, order);
            const elf::Elf64_Half index = static_cast<elf::Elf64_Half>(
                value & static_cast<Versym>(elf::VER_NDX_VERSION)
            );
            const bool hidden = (value & static_cast<Versym>(elf::VER_NDX_HIDDEN)) != 0;

            std::cout << "  0x" << std::hex << std::setw(4) << std::setfill('0')
                      << i << std::dec << std::setfill(' ') << ": "
                      << index << ' ';

            if (index == elf::VER_NDX_LOCAL) {
                std::cout << "(*local*)";
            } else if (index == elf::VER_NDX_GLOBAL) {
                std::cout << "(*global*)";
            } else {
                std::string versionName;
                for (const auto& definition : definitions) {
                    if (definition.index == index) {
                        versionName = definition.name;
                        break;
                    }
                }
                if (versionName.empty()) {
                    for (const auto& need : needs) {
                        for (const auto& aux : need.aux) {
                            if (aux.index == index) {
                                versionName = aux.name;
                                break;
                            }
                        }
                        if (!versionName.empty()) {
                            break;
                        }
                    }
                }
                if (hidden) {
                    std::cout << "hidden ";
                }
                std::cout << (versionName.empty() ? "<unknown>" : versionName);
            }

            std::cout << '\n';
        }
    }
}

template std::vector<std::vector<elf::VersionName>>
readVersionNames<elf::Elf32_Shdr, elf::Elf64_Half>(
    const Reader& reader,
    const std::vector<elf::Elf32_Shdr>& sections,
    elf::ByteOrder order
);

template std::vector<std::vector<elf::VersionName>>
readVersionNames<elf::Elf64_Shdr, elf::Elf64_Half>(
    const Reader& reader,
    const std::vector<elf::Elf64_Shdr>& sections,
    elf::ByteOrder order
);

template void parseVersions<elf::Elf32_Ehdr>(
    const Reader& reader,
    const elf::Elf32_Ehdr& header,
    elf::ByteOrder order
);

template void parseVersions<elf::Elf64_Ehdr>(
    const Reader& reader,
    const elf::Elf64_Ehdr& header,
    elf::ByteOrder order
);

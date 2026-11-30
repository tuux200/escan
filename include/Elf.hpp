#pragma once

#include <bit>
#include <cstdint>
#include <cstring>
#include <type_traits>

namespace elf {

using Elf32_Half    = std::uint16_t;
using Elf64_Half    = std::uint16_t;

using Elf32_Word    = std::uint32_t;
using Elf32_Sword   = std::int32_t;
using Elf64_Word    = std::uint32_t;
using Elf64_Sword   = std::int32_t;

using Elf32_Xword   = std::uint64_t;
using Elf32_Sxword  = std::int64_t;
using Elf64_Xword   = std::uint64_t;
using Elf64_Sxword  = std::int64_t;

using Elf32_Addr    = std::uint32_t;
using Elf64_Addr    = std::uint64_t;

using Elf32_Off     = std::uint32_t;
using Elf64_Off     = std::uint64_t;

using Elf32_Section = std::uint16_t;
using Elf64_Section = std::uint16_t;

constexpr int EI_NIDENT = 16;

struct Elf32_Ehdr {
    unsigned char e_ident[EI_NIDENT];
    Elf32_Half    e_type;
    Elf32_Half    e_machine;
    Elf32_Word    e_version;
    Elf32_Addr    e_entry;
    Elf32_Off     e_phoff;
    Elf32_Off     e_shoff;
    Elf32_Word    e_flags;
    Elf32_Half    e_ehsize;
    Elf32_Half    e_phentsize;
    Elf32_Half    e_phnum;
    Elf32_Half    e_shentsize;
    Elf32_Half    e_shnum;
    Elf32_Half    e_shstrndx;
};

struct Elf64_Ehdr {
    unsigned char e_ident[EI_NIDENT];
    Elf64_Half    e_type;
    Elf64_Half    e_machine;
    Elf64_Word    e_version;
    Elf64_Addr    e_entry;
    Elf64_Off     e_phoff;
    Elf64_Off     e_shoff;
    Elf64_Word    e_flags;
    Elf64_Half    e_ehsize;
    Elf64_Half    e_phentsize;
    Elf64_Half    e_phnum;
    Elf64_Half    e_shentsize;
    Elf64_Half    e_shnum;
    Elf64_Half    e_shstrndx;
};

constexpr int EI_MAG0 = 0;
constexpr unsigned char ELFMAG0 = 0x7f;

constexpr int EI_MAG1 = 1;
constexpr unsigned char ELFMAG1 = 'E';

constexpr int EI_MAG2 = 2;
constexpr unsigned char ELFMAG2 = 'L';

constexpr int EI_MAG3 = 3;
constexpr unsigned char ELFMAG3 = 'F';

constexpr int EI_CLASS      = 4;
constexpr int ELFCLASSNONE  = 0;
constexpr int ELFCLASS32    = 1;
constexpr int ELFCLASS64    = 2;

constexpr int EI_DATA       = 5;
constexpr int ELFDATANONE   = 0;
constexpr int ELFDATA2LSB   = 1;
constexpr int ELFDATA2MSB   = 2;

constexpr int EI_VERSION    = 6;
constexpr int EV_NONE       = 0;
constexpr int EV_CURRENT    = 1;

constexpr int EI_OSABI          = 7;
constexpr int ELFOSABI_NONE     = 0;
constexpr int ELFOSABI_SYSV     = 0;
constexpr int ELFOSABI_GNU      = 3;
constexpr int ELFOSABI_LINUX    = 3;
constexpr int ELFOSABI_FREEBSD  = 9;

constexpr int EI_ABIVERSION     = 8;
constexpr int EI_PAD            = 9;

constexpr Elf64_Half ET_NONE    = 0;
constexpr Elf64_Half ET_REL     = 1;
constexpr Elf64_Half ET_EXEC    = 2;
constexpr Elf64_Half ET_DYN     = 3;
constexpr Elf64_Half ET_CORE    = 4;

constexpr Elf64_Half EM_NONE    = 0;
constexpr Elf64_Half EM_386     = 3;
constexpr Elf64_Half EM_ARM     = 40;
constexpr Elf64_Half EM_X86_64  = 62;
constexpr Elf64_Half EM_AARCH64 = 183;
constexpr Elf64_Half EM_RISCV   = 243;

struct Elf32_Shdr {
    Elf32_Word sh_name;
    Elf32_Word sh_type;
    Elf32_Word sh_flags;
    Elf32_Addr sh_addr;
    Elf32_Off  sh_offset;
    Elf32_Word sh_size;
    Elf32_Word sh_link;
    Elf32_Word sh_info;
    Elf32_Word sh_addralign;
    Elf32_Word sh_entsize;
};

struct Elf64_Shdr {
    Elf64_Word  sh_name;
    Elf64_Word  sh_type;
    Elf64_Xword sh_flags;
    Elf64_Addr  sh_addr;
    Elf64_Off   sh_offset;
    Elf64_Xword sh_size;
    Elf64_Word  sh_link;
    Elf64_Word  sh_info;
    Elf64_Xword sh_addralign;
    Elf64_Xword sh_entsize;
};

constexpr Elf64_Section SHN_UNDEF     = 0;
constexpr Elf64_Section SHN_LORESERVE = 0xff00;
constexpr Elf64_Section SHN_ABS       = 0xfff1;
constexpr Elf64_Section SHN_COMMON    = 0xfff2;
constexpr Elf64_Section SHN_XINDEX    = 0xffff;

constexpr Elf64_Word SHT_NULL          = 0;
constexpr Elf64_Word SHT_PROGBITS      = 1;
constexpr Elf64_Word SHT_SYMTAB        = 2;
constexpr Elf64_Word SHT_STRTAB        = 3;
constexpr Elf64_Word SHT_RELA          = 4;
constexpr Elf64_Word SHT_HASH          = 5;
constexpr Elf64_Word SHT_DYNAMIC       = 6;
constexpr Elf64_Word SHT_NOTE          = 7;
constexpr Elf64_Word SHT_NOBITS        = 8;
constexpr Elf64_Word SHT_REL           = 9;
constexpr Elf64_Word SHT_DYNSYM        = 11;
constexpr Elf64_Word SHT_INIT_ARRAY    = 14;
constexpr Elf64_Word SHT_FINI_ARRAY    = 15;
constexpr Elf64_Word SHT_PREINIT_ARRAY = 16;
constexpr Elf64_Word SHT_GROUP         = 17;
constexpr Elf64_Word SHT_SYMTAB_SHNDX  = 18;
constexpr Elf64_Word SHT_RELR          = 19;
constexpr Elf64_Word SHT_GNU_SFRAME     = 0x6ffffff4;
constexpr Elf64_Word SHT_GNU_ATTRIBUTES = 0x6ffffff5;
constexpr Elf64_Word SHT_GNU_HASH       = 0x6ffffff6;
constexpr Elf64_Word SHT_GNU_LIBLIST    = 0x6ffffff7;
constexpr Elf64_Word SHT_CHECKSUM       = 0x6ffffff8;
constexpr Elf64_Word SHT_GNU_verdef     = 0x6ffffffd;
constexpr Elf64_Word SHT_GNU_verneed    = 0x6ffffffe;
constexpr Elf64_Word SHT_GNU_versym     = 0x6fffffff;

constexpr Elf64_Xword SHF_WRITE     = (1 << 0);
constexpr Elf64_Xword SHF_ALLOC     = (1 << 1);
constexpr Elf64_Xword SHF_EXECINSTR = (1 << 2);
constexpr Elf64_Xword SHF_MERGE     = (1 << 4);
constexpr Elf64_Xword SHF_STRINGS   = (1 << 5);
constexpr Elf64_Xword SHF_INFO_LINK = (1 << 6);
constexpr Elf64_Xword SHF_LINK_ORDER = (1 << 7);
constexpr Elf64_Xword SHF_OS_NONCONFORMING = (1 << 8);
constexpr Elf64_Xword SHF_GROUP     = (1 << 9);
constexpr Elf64_Xword SHF_TLS       = (1 << 10);
constexpr Elf64_Xword SHF_COMPRESSED = (1 << 11);
constexpr Elf64_Xword SHF_EXCLUDE   = (1ull << 31);

struct Elf32_Sym {
    Elf32_Word    st_name;
    Elf32_Addr    st_value;
    Elf32_Word    st_size;
    unsigned char st_info;
    unsigned char st_other;
    Elf32_Section st_shndx;
};

struct Elf64_Sym {
    Elf64_Word    st_name;
    unsigned char st_info;
    unsigned char st_other;
    Elf64_Section st_shndx;
    Elf64_Addr    st_value;
    Elf64_Xword   st_size;
};

constexpr unsigned char getSymBind(unsigned char info) { return info >> 4; }
constexpr unsigned char getSymType(unsigned char info) { return info & 0xf; }
constexpr unsigned char getSymVisibility(unsigned char other) { return other & 0x03; }

constexpr unsigned char STB_LOCAL  = 0;
constexpr unsigned char STB_GLOBAL = 1;
constexpr unsigned char STB_WEAK   = 2;

constexpr unsigned char STT_NOTYPE  = 0;
constexpr unsigned char STT_OBJECT  = 1;
constexpr unsigned char STT_FUNC    = 2;
constexpr unsigned char STT_SECTION = 3;
constexpr unsigned char STT_FILE    = 4;
constexpr unsigned char STT_COMMON  = 5;
constexpr unsigned char STT_TLS     = 6;

constexpr unsigned char STV_DEFAULT   = 0;
constexpr unsigned char STV_INTERNAL  = 1;
constexpr unsigned char STV_HIDDEN    = 2;
constexpr unsigned char STV_PROTECTED = 3;

struct Elf32_Phdr {
    Elf32_Word p_type;
    Elf32_Off  p_offset;
    Elf32_Addr p_vaddr;
    Elf32_Addr p_paddr;
    Elf32_Word p_filesz;
    Elf32_Word p_memsz;
    Elf32_Word p_flags;
    Elf32_Word p_align;
};

struct Elf64_Phdr {
    Elf64_Word  p_type;
    Elf64_Word  p_flags;
    Elf64_Off   p_offset;
    Elf64_Addr  p_vaddr;
    Elf64_Addr  p_paddr;
    Elf64_Xword p_filesz;
    Elf64_Xword p_memsz;
    Elf64_Xword p_align;
};

constexpr Elf64_Word PT_NULL         = 0;
constexpr Elf64_Word PT_LOAD         = 1;
constexpr Elf64_Word PT_DYNAMIC      = 2;
constexpr Elf64_Word PT_INTERP       = 3;
constexpr Elf64_Word PT_NOTE         = 4;
constexpr Elf64_Word PT_SHLIB        = 5;
constexpr Elf64_Word PT_PHDR         = 6;
constexpr Elf64_Word PT_TLS          = 7;
constexpr Elf64_Word PT_LOPROC       = 0x70000000;
constexpr Elf64_Word PT_HIPROC       = 0x7fffffff;
constexpr Elf64_Word PT_GNU_EH_FRAME = 0x6474e550;
constexpr Elf64_Word PT_GNU_STACK    = 0x6474e551;
constexpr Elf64_Word PT_GNU_RELRO    = 0x6474e552;
constexpr Elf64_Word PT_GNU_PROPERTY = 0x6474e553;
constexpr Elf64_Word PT_GNU_SFRAME   = 0x6474e554;

constexpr Elf64_Word PF_X = (1 << 0);
constexpr Elf64_Word PF_W = (1 << 1);
constexpr Elf64_Word PF_R = (1 << 2);

struct Elf32_Dyn {
    Elf32_Sword d_tag;
    union {
        Elf32_Word d_val;
        Elf32_Addr d_ptr;
    } d_un;
};

struct Elf64_Dyn {
    Elf64_Sxword d_tag;
    union {
        Elf64_Xword d_val;
        Elf64_Addr  d_ptr;
    } d_un;
};

constexpr Elf64_Sxword DT_NULL            = 0;
constexpr Elf64_Sxword DT_NEEDED          = 1;
constexpr Elf64_Sxword DT_PLTRELSZ        = 2;
constexpr Elf64_Sxword DT_PLTGOT          = 3;
constexpr Elf64_Sxword DT_HASH            = 4;
constexpr Elf64_Sxword DT_STRTAB          = 5;
constexpr Elf64_Sxword DT_SYMTAB          = 6;
constexpr Elf64_Sxword DT_RELA            = 7;
constexpr Elf64_Sxword DT_RELASZ          = 8;
constexpr Elf64_Sxword DT_RELAENT         = 9;
constexpr Elf64_Sxword DT_STRSZ           = 10;
constexpr Elf64_Sxword DT_SYMENT          = 11;
constexpr Elf64_Sxword DT_INIT            = 12;
constexpr Elf64_Sxword DT_FINI            = 13;
constexpr Elf64_Sxword DT_SONAME          = 14;
constexpr Elf64_Sxword DT_RPATH           = 15;
constexpr Elf64_Sxword DT_SYMBOLIC        = 16;
constexpr Elf64_Sxword DT_REL             = 17;
constexpr Elf64_Sxword DT_RELSZ           = 18;
constexpr Elf64_Sxword DT_RELENT          = 19;
constexpr Elf64_Sxword DT_PLTREL          = 20;
constexpr Elf64_Sxword DT_DEBUG           = 21;
constexpr Elf64_Sxword DT_TEXTREL         = 22;
constexpr Elf64_Sxword DT_JMPREL          = 23;
constexpr Elf64_Sxword DT_BIND_NOW        = 24;
constexpr Elf64_Sxword DT_INIT_ARRAY      = 25;
constexpr Elf64_Sxword DT_FINI_ARRAY      = 26;
constexpr Elf64_Sxword DT_INIT_ARRAYSZ    = 27;
constexpr Elf64_Sxword DT_FINI_ARRAYSZ    = 28;
constexpr Elf64_Sxword DT_RUNPATH         = 29;
constexpr Elf64_Sxword DT_FLAGS           = 30;
constexpr Elf64_Sxword DT_RELACOUNT       = 0x6ffffff9;
constexpr Elf64_Sxword DT_RELCOUNT        = 0x6ffffffa;
constexpr Elf64_Sxword DT_FLAGS_1         = 0x6ffffffb;
constexpr Elf64_Sxword DT_PREINIT_ARRAY   = 32;
constexpr Elf64_Sxword DT_PREINIT_ARRAYSZ = 33;
constexpr Elf64_Sxword DT_SYMTAB_SHNDX    = 34;
constexpr Elf64_Sxword DT_RELRSZ          = 35;
constexpr Elf64_Sxword DT_RELR            = 36;
constexpr Elf64_Sxword DT_RELRENT         = 37;
constexpr Elf64_Sxword DT_GNU_HASH        = 0x6ffffef5;
constexpr Elf64_Sxword DT_VERSYM          = 0x6ffffff0;
constexpr Elf64_Sxword DT_VERDEF          = 0x6ffffffc;
constexpr Elf64_Sxword DT_VERDEFNUM       = 0x6ffffffd;
constexpr Elf64_Sxword DT_VERNEED         = 0x6ffffffe;
constexpr Elf64_Sxword DT_VERNEEDNUM      = 0x6fffffff;

constexpr Elf64_Xword DF_ORIGIN     = 0x00000001;
constexpr Elf64_Xword DF_SYMBOLIC   = 0x00000002;
constexpr Elf64_Xword DF_TEXTREL    = 0x00000004;
constexpr Elf64_Xword DF_BIND_NOW   = 0x00000008;
constexpr Elf64_Xword DF_STATIC_TLS = 0x00000010;

constexpr Elf64_Xword DF_1_NOW        = 0x00000001;
constexpr Elf64_Xword DF_1_GLOBAL     = 0x00000002;
constexpr Elf64_Xword DF_1_GROUP      = 0x00000004;
constexpr Elf64_Xword DF_1_NODELETE   = 0x00000008;
constexpr Elf64_Xword DF_1_LOADFLTR   = 0x00000010;
constexpr Elf64_Xword DF_1_INITFIRST  = 0x00000020;
constexpr Elf64_Xword DF_1_NOOPEN     = 0x00000040;
constexpr Elf64_Xword DF_1_ORIGIN     = 0x00000080;
constexpr Elf64_Xword DF_1_DIRECT     = 0x00000100;
constexpr Elf64_Xword DF_1_TRANS      = 0x00000200;
constexpr Elf64_Xword DF_1_INTERPOSE  = 0x00000400;
constexpr Elf64_Xword DF_1_NODEFLIB   = 0x00000800;
constexpr Elf64_Xword DF_1_NODUMP     = 0x00001000;
constexpr Elf64_Xword DF_1_CONFALT    = 0x00002000;
constexpr Elf64_Xword DF_1_ENDFILTEE  = 0x00004000;
constexpr Elf64_Xword DF_1_DISPRELDNE = 0x00008000;
constexpr Elf64_Xword DF_1_DISPRELPND = 0x00010000;
constexpr Elf64_Xword DF_1_NODIRECT   = 0x00020000;
constexpr Elf64_Xword DF_1_IGNMULDEF  = 0x00040000;
constexpr Elf64_Xword DF_1_NOKSYMS    = 0x00080000;
constexpr Elf64_Xword DF_1_NOHDR      = 0x00100000;
constexpr Elf64_Xword DF_1_EDITED     = 0x00200000;
constexpr Elf64_Xword DF_1_NORELOC    = 0x00400000;
constexpr Elf64_Xword DF_1_SYMINTPOSE = 0x00800000;
constexpr Elf64_Xword DF_1_GLOBAUDIT  = 0x01000000;
constexpr Elf64_Xword DF_1_SINGLETON  = 0x02000000;
constexpr Elf64_Xword DF_1_STUB       = 0x04000000;
constexpr Elf64_Xword DF_1_PIE        = 0x08000000;

constexpr Elf64_Word VER_DEF_NONE    = 0;
constexpr Elf64_Word VER_DEF_CURRENT = 1;
constexpr Elf64_Half VER_FLG_BASE    = 0x1;
constexpr Elf64_Half VER_FLG_WEAK    = 0x2;
constexpr Elf64_Half VER_FLG_INFO    = 0x4;
constexpr Elf64_Half VER_NDX_LOCAL   = 0;
constexpr Elf64_Half VER_NDX_GLOBAL  = 1;
constexpr Elf64_Half VER_NDX_LORESERVE = 0xff00;
constexpr Elf64_Half VER_NDX_ELIMINATE = 0xff01;
constexpr Elf64_Half VER_NDX_HIDDEN  = 0x8000;
constexpr Elf64_Half VER_NDX_VERSION = 0x7fff;

constexpr Elf64_Word NT_GNU_ABI_TAG         = 1;
constexpr Elf64_Word NT_GNU_HWCAP           = 2;
constexpr Elf64_Word NT_GNU_BUILD_ID        = 3;
constexpr Elf64_Word NT_GNU_GOLD_VERSION    = 4;
constexpr Elf64_Word NT_GNU_PROPERTY_TYPE_0 = 5;

constexpr Elf64_Word GNU_PROPERTY_STACK_SIZE           = 1;
constexpr Elf64_Word GNU_PROPERTY_NO_COPY_ON_PROTECTED = 2;
constexpr Elf64_Word GNU_PROPERTY_LOPROC               = 0xc0000000;
constexpr Elf64_Word GNU_PROPERTY_HIPROC               = 0xdfffffff;
constexpr Elf64_Word GNU_PROPERTY_LOUSER               = 0xe0000000;
constexpr Elf64_Word GNU_PROPERTY_HIUSER               = 0xffffffff;
constexpr Elf64_Word GNU_PROPERTY_AARCH64_FEATURE_1_AND = 0xc0000000;
constexpr Elf64_Word GNU_PROPERTY_X86_FEATURE_1_AND     = 0xc0000002;
constexpr Elf64_Word GNU_PROPERTY_X86_FEATURE_2_NEEDED  = 0xc0008001;
constexpr Elf64_Word GNU_PROPERTY_X86_ISA_1_NEEDED      = 0xc0008002;
constexpr Elf64_Word GNU_PROPERTY_X86_FEATURE_2_USED    = 0xc0010001;
constexpr Elf64_Word GNU_PROPERTY_X86_ISA_1_USED        = 0xc0010002;

constexpr Elf64_Word GNU_PROPERTY_AARCH64_FEATURE_1_BTI = 1;
constexpr Elf64_Word GNU_PROPERTY_AARCH64_FEATURE_1_PAC = 2;
constexpr Elf64_Word GNU_PROPERTY_X86_FEATURE_1_IBT      = 1;
constexpr Elf64_Word GNU_PROPERTY_X86_FEATURE_1_SHSTK    = 2;

constexpr Elf64_Word NT_ABI_TAG_LINUX   = 0;
constexpr Elf64_Word NT_ABI_TAG_HURD    = 1;
constexpr Elf64_Word NT_ABI_TAG_SOLARIS = 2;
constexpr Elf64_Word NT_ABI_TAG_FREEBSD = 3;
constexpr Elf64_Word NT_ABI_TAG_NETBSD  = 4;
constexpr Elf64_Word NT_ABI_TAG_SYLLABLE = 5;
constexpr Elf64_Word NT_ABI_TAG_NACL    = 6;

struct Elf32_Nhdr {
    Elf32_Word n_namesz;
    Elf32_Word n_descsz;
    Elf32_Word n_type;
};

struct Elf64_Nhdr {
    Elf64_Word n_namesz;
    Elf64_Word n_descsz;
    Elf64_Word n_type;
};

struct Elf32_Prop {
    Elf32_Word pr_type;
    Elf32_Word pr_datasz;
};

struct Elf64_Prop {
    Elf64_Word pr_type;
    Elf64_Word pr_datasz;
};

struct Elf32_Rel {
    Elf32_Addr r_offset;
    Elf32_Word r_info;
};

struct Elf64_Rel {
    Elf64_Addr r_offset;
    Elf64_Xword r_info;
};

struct Elf32_Rela {
    Elf32_Addr  r_offset;
    Elf32_Word  r_info;
    Elf32_Sword r_addend;
};

struct Elf64_Rela {
    Elf64_Addr   r_offset;
    Elf64_Xword  r_info;
    Elf64_Sxword r_addend;
};

struct Elf32_Relr {
    Elf32_Word r_entry;
};

struct Elf64_Relr {
    Elf64_Xword r_entry;
};

constexpr Elf64_Word getRelSym(Elf32_Word info) { return info >> 8; }
constexpr Elf64_Word getRelSym(Elf64_Xword info) { return static_cast<Elf64_Word>(info >> 32); }
constexpr Elf64_Word getRelType(Elf32_Word info) { return info & 0xffu; }
constexpr Elf64_Word getRelType(Elf64_Xword info) { return static_cast<Elf64_Word>(info & 0xffffffffu); }

struct Elf32_Verdef {
    Elf32_Half vd_version;
    Elf32_Half vd_flags;
    Elf32_Half vd_ndx;
    Elf32_Half vd_cnt;
    Elf32_Word vd_hash;
    Elf32_Word vd_aux;
    Elf32_Word vd_next;
};

struct Elf64_Verdef {
    Elf64_Half vd_version;
    Elf64_Half vd_flags;
    Elf64_Half vd_ndx;
    Elf64_Half vd_cnt;
    Elf64_Word vd_hash;
    Elf64_Word vd_aux;
    Elf64_Word vd_next;
};

struct Elf32_Verdaux {
    Elf32_Word vda_name;
    Elf32_Word vda_next;
};

struct Elf64_Verdaux {
    Elf64_Word vda_name;
    Elf64_Word vda_next;
};

struct Elf32_Verneed {
    Elf32_Half vn_version;
    Elf32_Half vn_cnt;
    Elf32_Word vn_file;
    Elf32_Word vn_aux;
    Elf32_Word vn_next;
};

struct Elf64_Verneed {
    Elf64_Half vn_version;
    Elf64_Half vn_cnt;
    Elf64_Word vn_file;
    Elf64_Word vn_aux;
    Elf64_Word vn_next;
};

struct Elf32_Vernaux {
    Elf32_Word vna_hash;
    Elf32_Half vna_flags;
    Elf32_Half vna_other;
    Elf32_Word vna_name;
    Elf32_Word vna_next;
};

struct Elf64_Vernaux {
    Elf64_Word vna_hash;
    Elf64_Half vna_flags;
    Elf64_Half vna_other;
    Elf64_Word vna_name;
    Elf64_Word vna_next;
};

enum class ByteOrder {
    Little,
    Big
};

constexpr ByteOrder hostByteOrder() noexcept {
    return std::endian::native == std::endian::little ? ByteOrder::Little : ByteOrder::Big;
}

template <typename T>
constexpr T byteSwap(T value) noexcept {
    using U = std::make_unsigned_t<T>;
    U raw = static_cast<U>(value);

    if constexpr (sizeof(T) == 2) {
        raw = static_cast<U>((raw >> 8) | (raw << 8));
    } else if constexpr (sizeof(T) == 4) {
        raw = static_cast<U>(((raw & 0x000000ffu) << 24) |
                             ((raw & 0x0000ff00u) << 8) |
                             ((raw & 0x00ff0000u) >> 8) |
                             ((raw & 0xff000000u) >> 24));
    } else if constexpr (sizeof(T) == 8) {
        raw = static_cast<U>(((raw & 0x00000000000000ffull) << 56) |
                             ((raw & 0x000000000000ff00ull) << 40) |
                             ((raw & 0x0000000000ff0000ull) << 24) |
                             ((raw & 0x00000000ff000000ull) << 8) |
                             ((raw & 0x000000ff00000000ull) >> 8) |
                             ((raw & 0x0000ff0000000000ull) >> 24) |
                             ((raw & 0x00ff000000000000ull) >> 40) |
                             ((raw & 0xff00000000000000ull) >> 56));
    }

    return static_cast<T>(raw);
}

inline void normalize(Elf32_Ehdr& value, ByteOrder order) {
    if (order == hostByteOrder()) return;
    value.e_type      = byteSwap(value.e_type);
    value.e_machine   = byteSwap(value.e_machine);
    value.e_version   = byteSwap(value.e_version);
    value.e_entry     = byteSwap(value.e_entry);
    value.e_phoff     = byteSwap(value.e_phoff);
    value.e_shoff     = byteSwap(value.e_shoff);
    value.e_flags     = byteSwap(value.e_flags);
    value.e_ehsize    = byteSwap(value.e_ehsize);
    value.e_phentsize = byteSwap(value.e_phentsize);
    value.e_phnum     = byteSwap(value.e_phnum);
    value.e_shentsize = byteSwap(value.e_shentsize);
    value.e_shnum     = byteSwap(value.e_shnum);
    value.e_shstrndx  = byteSwap(value.e_shstrndx);
}

inline void normalize(Elf64_Ehdr& value, ByteOrder order) {
    if (order == hostByteOrder()) return;
    value.e_type      = byteSwap(value.e_type);
    value.e_machine   = byteSwap(value.e_machine);
    value.e_version   = byteSwap(value.e_version);
    value.e_entry     = byteSwap(value.e_entry);
    value.e_phoff     = byteSwap(value.e_phoff);
    value.e_shoff     = byteSwap(value.e_shoff);
    value.e_flags     = byteSwap(value.e_flags);
    value.e_ehsize    = byteSwap(value.e_ehsize);
    value.e_phentsize = byteSwap(value.e_phentsize);
    value.e_phnum     = byteSwap(value.e_phnum);
    value.e_shentsize = byteSwap(value.e_shentsize);
    value.e_shnum     = byteSwap(value.e_shnum);
    value.e_shstrndx  = byteSwap(value.e_shstrndx);
}

inline void normalize(Elf32_Shdr& value, ByteOrder order) {
    if (order == hostByteOrder()) return;
    value.sh_name      = byteSwap(value.sh_name);
    value.sh_type      = byteSwap(value.sh_type);
    value.sh_flags     = byteSwap(value.sh_flags);
    value.sh_addr      = byteSwap(value.sh_addr);
    value.sh_offset    = byteSwap(value.sh_offset);
    value.sh_size      = byteSwap(value.sh_size);
    value.sh_link      = byteSwap(value.sh_link);
    value.sh_info      = byteSwap(value.sh_info);
    value.sh_addralign = byteSwap(value.sh_addralign);
    value.sh_entsize   = byteSwap(value.sh_entsize);
}

inline void normalize(Elf64_Shdr& value, ByteOrder order) {
    if (order == hostByteOrder()) return;
    value.sh_name      = byteSwap(value.sh_name);
    value.sh_type      = byteSwap(value.sh_type);
    value.sh_flags     = byteSwap(value.sh_flags);
    value.sh_addr      = byteSwap(value.sh_addr);
    value.sh_offset    = byteSwap(value.sh_offset);
    value.sh_size      = byteSwap(value.sh_size);
    value.sh_link      = byteSwap(value.sh_link);
    value.sh_info      = byteSwap(value.sh_info);
    value.sh_addralign = byteSwap(value.sh_addralign);
    value.sh_entsize   = byteSwap(value.sh_entsize);
}

inline void normalize(Elf32_Sym& value, ByteOrder order) {
    if (order == hostByteOrder()) return;
    value.st_name  = byteSwap(value.st_name);
    value.st_value = byteSwap(value.st_value);
    value.st_size  = byteSwap(value.st_size);
    value.st_shndx = byteSwap(value.st_shndx);
}

inline void normalize(Elf64_Sym& value, ByteOrder order) {
    if (order == hostByteOrder()) return;
    value.st_name  = byteSwap(value.st_name);
    value.st_shndx = byteSwap(value.st_shndx);
    value.st_value = byteSwap(value.st_value);
    value.st_size  = byteSwap(value.st_size);
}

inline void normalize(Elf32_Phdr& value, ByteOrder order) {
    if (order == hostByteOrder()) return;
    value.p_type   = byteSwap(value.p_type);
    value.p_offset = byteSwap(value.p_offset);
    value.p_vaddr  = byteSwap(value.p_vaddr);
    value.p_paddr  = byteSwap(value.p_paddr);
    value.p_filesz = byteSwap(value.p_filesz);
    value.p_memsz  = byteSwap(value.p_memsz);
    value.p_flags  = byteSwap(value.p_flags);
    value.p_align  = byteSwap(value.p_align);
}

inline void normalize(Elf64_Phdr& value, ByteOrder order) {
    if (order == hostByteOrder()) return;
    value.p_type   = byteSwap(value.p_type);
    value.p_flags  = byteSwap(value.p_flags);
    value.p_offset = byteSwap(value.p_offset);
    value.p_vaddr  = byteSwap(value.p_vaddr);
    value.p_paddr  = byteSwap(value.p_paddr);
    value.p_filesz = byteSwap(value.p_filesz);
    value.p_memsz  = byteSwap(value.p_memsz);
    value.p_align  = byteSwap(value.p_align);
}

inline void normalize(Elf32_Dyn& value, ByteOrder order) {
    if (order == hostByteOrder()) return;
    value.d_tag = byteSwap(value.d_tag);
    value.d_un.d_ptr = byteSwap(value.d_un.d_ptr);
}

inline void normalize(Elf64_Dyn& value, ByteOrder order) {
    if (order == hostByteOrder()) return;
    value.d_tag = byteSwap(value.d_tag);
    value.d_un.d_ptr = byteSwap(value.d_un.d_ptr);
}

inline void normalize(Elf32_Nhdr& value, ByteOrder order) {
    if (order == hostByteOrder()) return;
    value.n_namesz = byteSwap(value.n_namesz);
    value.n_descsz = byteSwap(value.n_descsz);
    value.n_type   = byteSwap(value.n_type);
}

inline void normalize(Elf64_Nhdr& value, ByteOrder order) {
    if (order == hostByteOrder()) return;
    value.n_namesz = byteSwap(value.n_namesz);
    value.n_descsz = byteSwap(value.n_descsz);
    value.n_type   = byteSwap(value.n_type);
}

inline void normalize(Elf32_Prop& value, ByteOrder order) {
    if (order == hostByteOrder()) return;
    value.pr_type   = byteSwap(value.pr_type);
    value.pr_datasz = byteSwap(value.pr_datasz);
}

inline void normalize(Elf64_Prop& value, ByteOrder order) {
    if (order == hostByteOrder()) return;
    value.pr_type   = byteSwap(value.pr_type);
    value.pr_datasz = byteSwap(value.pr_datasz);
}

inline void normalize(Elf32_Rel& value, ByteOrder order) {
    if (order == hostByteOrder()) return;
    value.r_offset = byteSwap(value.r_offset);
    value.r_info   = byteSwap(value.r_info);
}

inline void normalize(Elf64_Rel& value, ByteOrder order) {
    if (order == hostByteOrder()) return;
    value.r_offset = byteSwap(value.r_offset);
    value.r_info   = byteSwap(value.r_info);
}

inline void normalize(Elf32_Rela& value, ByteOrder order) {
    if (order == hostByteOrder()) return;
    value.r_offset = byteSwap(value.r_offset);
    value.r_info   = byteSwap(value.r_info);
    value.r_addend = byteSwap(value.r_addend);
}

inline void normalize(Elf64_Rela& value, ByteOrder order) {
    if (order == hostByteOrder()) return;
    value.r_offset = byteSwap(value.r_offset);
    value.r_info   = byteSwap(value.r_info);
    value.r_addend = byteSwap(value.r_addend);
}

inline void normalize(Elf32_Relr& value, ByteOrder order) {
    if (order == hostByteOrder()) return;
    value.r_entry = byteSwap(value.r_entry);
}

inline void normalize(Elf64_Relr& value, ByteOrder order) {
    if (order == hostByteOrder()) return;
    value.r_entry = byteSwap(value.r_entry);
}

inline void normalize(Elf32_Verdef& value, ByteOrder order) {
    if (order == hostByteOrder()) return;
    value.vd_version = byteSwap(value.vd_version);
    value.vd_flags   = byteSwap(value.vd_flags);
    value.vd_ndx     = byteSwap(value.vd_ndx);
    value.vd_cnt     = byteSwap(value.vd_cnt);
    value.vd_hash    = byteSwap(value.vd_hash);
    value.vd_aux     = byteSwap(value.vd_aux);
    value.vd_next    = byteSwap(value.vd_next);
}

inline void normalize(Elf64_Verdef& value, ByteOrder order) {
    if (order == hostByteOrder()) return;
    value.vd_version = byteSwap(value.vd_version);
    value.vd_flags   = byteSwap(value.vd_flags);
    value.vd_ndx     = byteSwap(value.vd_ndx);
    value.vd_cnt     = byteSwap(value.vd_cnt);
    value.vd_hash    = byteSwap(value.vd_hash);
    value.vd_aux     = byteSwap(value.vd_aux);
    value.vd_next    = byteSwap(value.vd_next);
}

inline void normalize(Elf32_Verdaux& value, ByteOrder order) {
    if (order == hostByteOrder()) return;
    value.vda_name = byteSwap(value.vda_name);
    value.vda_next = byteSwap(value.vda_next);
}

inline void normalize(Elf64_Verdaux& value, ByteOrder order) {
    if (order == hostByteOrder()) return;
    value.vda_name = byteSwap(value.vda_name);
    value.vda_next = byteSwap(value.vda_next);
}

inline void normalize(Elf32_Verneed& value, ByteOrder order) {
    if (order == hostByteOrder()) return;
    value.vn_version = byteSwap(value.vn_version);
    value.vn_cnt     = byteSwap(value.vn_cnt);
    value.vn_file    = byteSwap(value.vn_file);
    value.vn_aux     = byteSwap(value.vn_aux);
    value.vn_next    = byteSwap(value.vn_next);
}

inline void normalize(Elf64_Verneed& value, ByteOrder order) {
    if (order == hostByteOrder()) return;
    value.vn_version = byteSwap(value.vn_version);
    value.vn_cnt     = byteSwap(value.vn_cnt);
    value.vn_file    = byteSwap(value.vn_file);
    value.vn_aux     = byteSwap(value.vn_aux);
    value.vn_next    = byteSwap(value.vn_next);
}

inline void normalize(Elf32_Vernaux& value, ByteOrder order) {
    if (order == hostByteOrder()) return;
    value.vna_hash  = byteSwap(value.vna_hash);
    value.vna_flags = byteSwap(value.vna_flags);
    value.vna_other = byteSwap(value.vna_other);
    value.vna_name  = byteSwap(value.vna_name);
    value.vna_next  = byteSwap(value.vna_next);
}

inline void normalize(Elf64_Vernaux& value, ByteOrder order) {
    if (order == hostByteOrder()) return;
    value.vna_hash  = byteSwap(value.vna_hash);
    value.vna_flags = byteSwap(value.vna_flags);
    value.vna_other = byteSwap(value.vna_other);
    value.vna_name  = byteSwap(value.vna_name);
    value.vna_next  = byteSwap(value.vna_next);
}

template <typename T>
constexpr std::enable_if_t<std::is_arithmetic_v<T>> normalize(T& value, ByteOrder order) {
    if (order != hostByteOrder()) {
        value = byteSwap(value);
    }
}

template <typename T>
T readObject(const void* source, ByteOrder order) {
    T value{};
    std::memcpy(&value, source, sizeof(T));
    normalize(value, order);
    return value;
}

template <typename Ehdr>
struct ElfTraits;

template <>
struct ElfTraits<Elf32_Ehdr> {
    using Shdr    = Elf32_Shdr;
    using Phdr    = Elf32_Phdr;
    using Sym     = Elf32_Sym;
    using Dyn     = Elf32_Dyn;
    using Nhdr    = Elf32_Nhdr;
    using Prop    = Elf32_Prop;
    using Rel     = Elf32_Rel;
    using Rela    = Elf32_Rela;
    using Relr    = Elf32_Relr;
    using Versym  = Elf32_Half;
    using Verdef  = Elf32_Verdef;
    using Verdaux = Elf32_Verdaux;
    using Verneed = Elf32_Verneed;
    using Vernaux = Elf32_Vernaux;
};

template <>
struct ElfTraits<Elf64_Ehdr> {
    using Shdr    = Elf64_Shdr;
    using Phdr    = Elf64_Phdr;
    using Sym     = Elf64_Sym;
    using Dyn     = Elf64_Dyn;
    using Nhdr    = Elf64_Nhdr;
    using Prop    = Elf64_Prop;
    using Rel     = Elf64_Rel;
    using Rela    = Elf64_Rela;
    using Relr    = Elf64_Relr;
    using Versym  = Elf64_Half;
    using Verdef  = Elf64_Verdef;
    using Verdaux = Elf64_Verdaux;
    using Verneed = Elf64_Verneed;
    using Vernaux = Elf64_Vernaux;
};

}

<div align="center">

# escan

**Быстрый кросс-платформенный анализатор ELF — современная альтернатива `readelf`.**

[![C++20](https://img.shields.io/badge/C%2B%2B-20-00599C?logo=cplusplus&logoColor=white)](https://isocpp.org/)
[![CMake](https://img.shields.io/badge/CMake-3.20%2B-064F8C?logo=cmake&logoColor=white)](https://cmake.org/)
[![Linux](https://img.shields.io/badge/platform-Linux-FCC624?logo=linux&logoColor=black)](https://www.kernel.org/)
[![macOS](https://img.shields.io/badge/platform-macOS-000000?logo=apple&logoColor=white)](https://www.apple.com/macos/)
[![Windows](https://img.shields.io/badge/platform-Windows-0078D6?logo=windows&logoColor=white)](https://www.microsoft.com/windows/)
[![License: MIT](https://img.shields.io/badge/license-MIT-green.svg)](../LICENSE)
[![Version](https://img.shields.io/badge/version-1.2.0-blue.svg)](https://github.com/tuux200/escan/releases)

[English](../README.md) | **Русский** | [English (en/)](../en/README.md)

</div>

## Оглавление

1. [О проекте](#1-о-проекте)
2. [Возможности](#2-возможности)
3. [Требования](#3-требования)
4. [Сборка](#4-сборка)
5. [Использование](#5-использование)
6. [Структура проекта](#6-структура-проекта)
7. [Лицензия](#7-лицензия)

## 1. О проекте

`escan` — консольный инструмент для чтения и анализа ELF-файлов: исполняемых
бинарников, разделяемых библиотек (`.so`, `.dylib`, `.dll`) и объектных
файлов (`.o`). Он покрывает повседневные задачи GNU `readelf` и поставляется
в виде одного портируемого бинарника.

В отличие от `readelf`, `escan`:

- читает **ELF32 и ELF64** одной сборкой, без вариантов `-m` и привязки к
  архитектуре хоста;
- корректно разбирает **little-endian и big-endian** файлы независимо от
  порядка байтов хоста;
- работает на **Linux, macOS и Windows** — один CMake-проект собирается на
  всех платформах;
- отображает файл через `mmap` (`MapViewOfFile` на Windows) и не копирует
  содержимое в буферы `std::ifstream`;
- деманглит имена C++-символов, так что вместо `_ZN3Foo3barEv` выводится
  `Foo::bar()`;
- не имеет сторонних зависимостей — только стандартная библиотека C++ и
  платформенный API отображения файлов.

## 2. Возможности

| Флаг | Отчёт |
| ---- | ----- |
| `-A`, `--analysis` | Анализ заголовка ELF: magic, class, data encoding, version, OS/ABI, type, machine, entry point и layout |
| `-S`, `--sections` | Таблица секций и таблицы имён (демангленные имена функций и символов) |
| `-P`, `--segments` | Программные сегменты и флаги сегментов |
| `-n`, `--notes` | Notes, build ID, ABI-теги и GNU properties |
| `-d`, `--dynamic` | Динамическая секция, теги и зависимости от разделяемых объектов |
| `-r`, `--relocations` | Секции релокаций (`REL`, `RELA`, `RELR`) |
| `-V`, `--versions` | Определения, требования и индексы версий символов |
| `-t`, `--section-map` | Отображение секций на сегменты |
| `-e`, `--everything` | Заголовок, секции и сегменты |
| `-a`, `--all` | Все отчёты |
| `-h`, `--help` | Справка по использованию |
| `--version` | Версия программы |

Дополнительно:

- автоматическое определение класса ELF (`ELFCLASS32` / `ELFCLASS64`) и
  вызов соответствующего парсера;
- автоматическое определение порядка байтов (`ELFDATA2LSB` / `ELFDATA2MSB`)
  и декодирование полей с учётом endianness;
- notes, GNU build ID, ABI-теги и GNU property-флаги;
- динамические теги, типы релокаций и аннотации версий символов;
- отображение секций на программные сегменты;
- вычисление смещений адресов сегментов в файле для таблиц динамических строк;
- корректная обработка stripped и статически слинкованных бинарников;
- объединённые короткие флаги, например `-ASP` и `-anV`;
- запуск одной командой `escan`: подключите входящий в репозиторий `bashrc`.

## 3. Требования

| Компонент | Версия |
| --------- | ------- |
| CMake | 3.20 или новее |
| Компилятор C++ | GCC 10+, Clang 12+, MSVC 2019+ (C++20) |
| Сторонние библиотеки | не требуются |

## 4. Сборка

```sh
git clone https://github.com/tuux200/escan.git
cd escan
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
```

Итоговый бинарник: `build/escan` (`build\escan.exe` на Windows).

Сборка полностью офлайн: при конфигурации ничего не скачивается.

## 5. Использование

```
escan [опции] <файл>
```

### Опции

| Опция | Описание |
| ----- | -------- |
| `-A`, `--analysis` | Анализ заголовка ELF |
| `-S`, `--sections` | Секции и таблицы имён |
| `-P`, `--segments` | Сегменты и флаги сегментов |
| `-n`, `--notes` | Notes и GNU properties |
| `-d`, `--dynamic` | Динамическая секция и разделяемые объекты |
| `-r`, `--relocations` | Секции релокаций |
| `-V`, `--versions` | Информация о версиях символов |
| `-t`, `--section-map` | Отображение секций на сегменты |
| `-e`, `--everything` | Заголовок, секции и сегменты |
| `-a`, `--all` | Все отчёты |
| `-h`, `--help` | Показать справку |
| `--version` | Показать версию |

Флаги можно комбинировать в любом порядке или объединять (`-ASP`). Если не
указан ни один отчёт, используется `-A`.

### Примеры

```sh
escan -A /bin/ls          # анализ заголовка
escan -S /bin/ls          # секции и имена функций
escan -P /bin/ls          # сегменты
escan -n /bin/ls          # notes и GNU properties
escan -d /bin/ls          # динамическая секция и зависимости .so
escan -r /bin/ls          # релокации
escan -V /bin/ls          # версии символов
escan -t /bin/ls          # отображение секций на сегменты
escan -A -S -P ./a.out    # заголовок, секции и сегменты
escan -ASP ./a.out        # объединённая форма
escan -a ./a.out          # все отчёты
escan --version
```

### Интеграция с оболочкой

Подключите `bashrc` из репозитория, чтобы запускать `escan` как обычную команду:

```sh
source ./bashrc
escan -A /bin/ls
```

Чтобы включить это навсегда, добавьте строку `source` в свой `~/.bashrc`.

Пример вывода `-A`:

```
Magic: 7f E L F
Class: ELF64
Data: 2's complement, little endian
Version: 1 (current)
OS/ABI: UNIX - System V
Type: DYN (Shared object file / PIE)
Machine: AMD x86-64
Entry point address: 0x6d30
Start of program headers: 64 (bytes into file)
Start of section headers: 140328 (bytes into file)
Flags: 0x0
Size of this header: 64 (bytes)
Size of program headers: 56 (bytes)
Number of program headers: 13
Size of section headers: 64 (bytes)
Number of section headers: 31
Section header string table index: 30
```

## 6. Структура проекта

```
escan/
├── CMakeLists.txt          портируемая сборка без сторонних зависимостей
├── bashrc                  shell-функция для команды escan
├── include/
│   ├── Elf.hpp             структуры ELF32 / ELF64, константы и endian-хелперы
│   ├── ElfParse.hpp        API анализа заголовка
│   ├── NameTables.hpp      API секций и таблиц имён
│   ├── ParseSegments.hpp   API сегментов
│   ├── Dynamic.hpp         API динамической секции
│   ├── Notes.hpp           API notes и GNU properties
│   ├── Relocations.hpp     API секций релокаций
│   ├── Versions.hpp        API версий символов
│   ├── SectionMap.hpp      API отображения секций на сегменты
│   ├── Reader.hpp          кросс-платформенный mmap-reader
│   └── Cli.hpp             точка входа CLI
└── src/
    ├── ElfParse.cpp        отчёт -A
    ├── NameTables.cpp      отчёт -S
    ├── ParseSegments.cpp   отчёт -P
    ├── Dynamic.cpp         отчёт -d
    ├── Notes.cpp           отчёт -n
    ├── Relocations.cpp     отчёт -r
    ├── Versions.cpp        отчёт -V
    ├── SectionMap.cpp      отчёт -t
    ├── Reader.cpp          реализация mmap / MapViewOfFile
    ├── cli.cpp             разбор опций и диспетчеризация
    └── main.cpp
```

Код намеренно процедурный: свободные функции, простые структуры и шаблоны
над 32- и 64-битными раскладками ELF.

## 7. Лицензия

Проект распространяется под [лицензией MIT](../LICENSE).

---

<div align="center">

[![GitHub](https://img.shields.io/badge/GitHub-tuux200%2Fescan-181717?logo=github&logoColor=white)](https://github.com/tuux200/escan)

</div>

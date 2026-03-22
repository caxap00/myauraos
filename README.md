# Aura OS

**Aura OS** — это простая операционная система, написанная на C и ассемблере. Она разработана для архитектуры x86 и включает в себя базовое ядро, драйверы устройств, файловую систему, пользовательский интерфейс и даже порт игры DOOM.

Проект скомпилирован с использованием GCC и NASM.

## 🚀 Возможности

- **Ядро**: Базовое ядро с поддержкой прерываний, системных вызовов и управления памятью.
- **Драйверы**: Поддержка VGA, клавиатуры, мыши, PIC, IDT, RTC, GFX, ATA, сети и PIT.
- **Файловая система**: AuraFS — простая файловая система.
- **Пользовательский интерфейс**: Десктоп, панель задач, оболочка (shell), обои и иконки.
- **Игры**: Встроенный порт DOOM с использованием WAD-файла.
- **Библиотеки**: Стандартные функции для работы со строками, математикой, вводом-выводом и т.д.

## 📋 Требования

- **Компилятор**: GCC (с поддержкой 32-битного режима)
- **Ассемблер**: NASM
- **Эмулятор**: QEMU (для тестирования)
- **ОС**: Linux или MSYS2 на Windows

### Установка зависимостей (на Linux)

```bash
sudo apt update
sudo apt install nasm qemu-system-x86 gcc-multilib
```

### Установка зависимостей (в MSYS2 MINGW64 на Windows)

В MSYS2 MINGW64 терминале выполните:

```bash
pacman -S --needed nasm mingw-w64-x86_64-gcc mingw-w64-x86_64-binutils mingw-w64-x86_64-qemu make
```

Или запустите скрипт `dependencies.sh` для автоматической проверки и установки:

```bash
./dependencies.sh
```

## 🛠 Сборка

1. Клонируйте репозиторий:
   ```bash
   git clone https://github.com/caxap00/myauraos.git
   cd myauraos
   ```

2. Соберите проект:
   ```bash
   make
   ```

   Это создаст образ диска `build/auraos.img`.

## ▶ Запуск

Запустите ОС в QEMU:

```bash
qemu-system-i386 -drive file=build/auraos.img,format=raw
```

Или используйте скрипт `qemu.bat` 

## 📁 Структура проекта

- `boot/` — Загрузчик (boot.asm)
- `kernel/` — Основные файлы ядра
  - `core/` — Вход в ядро, ISR, основной код ядра
  - `drivers/` — Драйверы устройств (VGA, клавиатура, мышь и т.д.)
  - `fs/` — Файловая система AuraFS
  - `ui/` — Пользовательский интерфейс (десктоп, shell, DOOM)
  - `lib/` — Библиотеки (строки, иконки, настройки)
  - `assets/` — Ресурсы (WAD для DOOM, иконки, обои)
- `build/` — Скомпилированные файлы и образ диска
- `Makefile` — Скрипт сборки
- `linker.ld` — Скрипт линкера
- `qemu.bat` — Скрипт для запуска в QEMU (для Windows)

## 🤝 Вклад

Если вы хотите внести вклад в проект, создайте pull request или issue на GitHub.


## 📞 Контакты

Автор: caxap00  
Репозиторий: [https://github.com/caxap00/myauraos](https://github.com/caxap00/myauraos)

## 📂 Полная структура проекта

<details>
<summary>Развернуть структуру проекта</summary>

```
myauraos/
├── boot/
│   └── boot.asm
├── build/
├── kernel/
│   ├── assets/
│   │   ├── games/
│   │   │   └── DOOM.WAD
│   │   └── icons/
│   │       ├── Flags/
│   │       ├── Standart/
│   │       └── Новая папка/
│   ├── core/
│   │   ├── isr.asm
│   │   ├── kernel_entry.asm
│   │   └── kernel.c
│   ├── drivers/
│   │   ├── ata.c
│   │   ├── ata.h
│   │   ├── gfx.c
│   │   ├── gfx.h
│   │   ├── idt.c
│   │   ├── idt.h
│   │   ├── keyboard.c
│   │   ├── keyboard.h
│   │   ├── mouse.c
│   │   ├── mouse.h
│   │   ├── net.c
│   │   ├── net.h
│   │   ├── pic.c
│   │   ├── pic.h
│   │   ├── pit.c
│   │   ├── pit.h
│   │   ├── rtc.c
│   │   ├── rtc.h
│   │   ├── vga.c
│   │   └── vga.h
│   ├── fs/
│   │   ├── fs.c
│   │   └── fs.h
│   ├── lib/
│   │   ├── assert.h
│   │   ├── ctype.h
│   │   ├── errno.h
│   │   ├── fcntl.h
│   │   ├── font.h
│   │   ├── icons.c
│   │   ├── icons.h
│   │   ├── inttypes.h
│   │   ├── klibc.c
│   │   ├── limits.h
│   │   ├── math.h
│   │   ├── settings.c
│   │   ├── settings.h
│   │   ├── stdarg.h
│   │   ├── stdbool.h
│   │   ├── stdint.h
│   │   ├── stdio.h
│   │   ├── stdlib.h
│   │   ├── string.c
│   │   ├── string.h
│   │   ├── strings.h
│   │   ├── types.h
│   │   ├── unistd.h
│   │   └── sys/
│   │       ├── stat.h
│   │       └── types.h
│   └── ui/
│       ├── desktop.c
│       ├── desktop.h
│       ├── doom_wad.c
│       ├── doom_wad.h
│       ├── doom.c
│       ├── doom.h
│       ├── shell.c
│       ├── shell.h
│       ├── taskbar.c
│       ├── taskbar.h
│       ├── wallpaper.c
│       ├── wallpaper.h
│       └── doom_src/
│           ├── am_map.c
│           ├── am_map.h
│           ├── config.h
│           ├── d_englsh.h
│           ├── d_event.c
│           ├── d_event.h
│           ├── d_items.c
│           ├── d_items.h
│           ├── d_iwad.c
│           ├── d_iwad.h
│           ├── d_loop.c
│           ├── d_loop.h
│           ├── d_main.c
│           ├── d_main.h
│           ├── d_mode.c
│           ├── d_mode.h
│           ├── d_net.c
│           ├── d_player.h
│           ├── d_textur.h
│           ├── d_think.h
│           ├── d_ticcmd.h
│           ├── deh_main.h
│           ├── deh_misc.h
│           ├── deh_str.h
│           ├── doom.h
│           ├── doomdata.h
│           ├── doomdef.c
│           ├── doomdef.h
│           ├── doomfeatures.h
│           ├── doomgeneric_allegro.c
│           ├── doomgeneric_auraos.c
│           ├── doomgeneric_emscripten.c
│           ├── doomgeneric_linuxvt.c
│           ├── doomgeneric_sdl.c
│           ├── doomgeneric_soso.c
│           ├── doomgeneric_sosox.c
│           ├── doomgeneric_win.c
│           ├── doomgeneric_xlib.c
│           ├── doomgeneric.c
│           ├── doomgeneric.h
│           ├── doomkeys.h
│           ├── doomstat.c
│           ├── doomstat.h
│           ├── doomtype.h
│           ├── dstrings.c
│           ├── dstrings.h
│           ├── dummy.c
│           ├── f_finale.c
│           ├── f_finale.h
│           ├── f_wipe.c
│           ├── f_wipe.h
│           ├── g_game.c
│           ├── g_game.h
│           ├── gusconf.c
│           ├── gusconf.h
│           ├── hu_lib.c
│           ├── hu_lib.h
│           ├── hu_stuff.c
│           ├── hu_stuff.h
│           ├── i_allegromusic.c
│           ├── i_allegrosound.c
│           ├── i_cdmus.c
│           ├── i_cdmus.h
│           ├── i_endoom.c
│           └── ... (и другие файлы)
├── dependencies.sh
├── linker.ld
├── Makefile
├── qemu.bat
└── README.md
```

</details>

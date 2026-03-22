#!/bin/bash

# Проверка и установка зависимостей для Aura OS в MSYS2 MINGW64

echo "Проверка и установка зависимостей..."

# Список пакетов
packages=("mingw-w64-x86_64-gcc" "nasm" "mingw-w64-x86_64-binutils" "mingw-w64-x86_64-qemu" "make")

# Проверка и установка каждого пакета
for pkg in "${packages[@]}"; do
    if ! pacman -Q "$pkg" > /dev/null 2>&1; then
        echo "Устанавливаю $pkg..."
        pacman -S --needed "$pkg"
    else
        echo "$pkg уже установлен."
    fi
done

echo "Все зависимости проверены и установлены."
@echo off
setlocal enabledelayedexpansion

set IMG_PATH=%USERPROFILE%\Downloads\auraos.img
if not exist "%IMG_PATH%" (
    echo Ошибка: файл %IMG_PATH% не найден.
    echo Пожалуйста, убедитесь, что auraos.img находится в папке Загрузки.
    pause
    exit /b 1
)

echo Найден образ: %IMG_PATH%

:: Проверка доступности qemu-system-x86_64
where qemu-system-x86_64 >nul 2>nul
if errorlevel 1 (
    echo QEMU не найден в PATH.
    echo Попробуйте указать полный путь к qemu-system-x86_64.exe в переменной QEMU_PATH ниже.
    echo Например: set QEMU_PATH=C:\Program Files\qemu\qemu-system-x86_64.exe
    echo Или добавьте папку QEMU в PATH и перезапустите.
    pause
    exit /b 1
)

set QEMU_CMD=qemu-system-x86_64

:: Память (можно изменить)
set MEM=512

:: Параметры ускорения: пробуем WHPX (Windows Hyper-V Platform)
set ACCEL=
qemu-system-x86_64 -accel help | findstr /i "whpx" >nul
if not errorlevel 1 (
    set ACCEL=-accel whpx
    echo Используется ускорение WHPX.
) else (
    echo WHPX не поддерживается, запуск без аппаратного ускорения.
)

:: Запуск
echo Запуск QEMU с образом %IMG_PATH% и памятью %MEM% МБ...
%QEMU_CMD% -drive file="%IMG_PATH%",format=raw -m %MEM% %ACCEL% -boot order=c

:: Если QEMU завершился с ошибкой, показать сообщение
if errorlevel 1 (
    echo QEMU завершился с ошибкой.
    pause
)
@echo off
setlocal
cd /d "%~dp0"
if not exist out mkdir out
python embed.py || exit /b 1
set CFLAGS=-std=c11 -Os -m64 -mno-red-zone -fshort-wchar -fno-stack-protector -ffreestanding -nostdlib -mwindows -Wl,-e,start -Wl,--high-entropy-va,--dynamicbase,--nxcompat -Wl,--stack,8388608 -s
windres icon.rc -O coff -o out/icon.o || exit /b 1
set LIBS=out/icon.o -luser32 -limm32 -lgdiplus -lgdi32 -lshell32 -lole32 -lkernel32 -lmsvcrt -lgcc
gcc %CFLAGS% main.c -o AIHub-054.exe %LIBS% || exit /b 1
python -c "from pathlib import Path; Path('out/app.inc').write_text(','.join(map(str,Path('AIHub-054.exe').read_bytes())))" || exit /b 1
gcc %CFLAGS% setup.c -o AIHub-054-Setup.exe %LIBS% || exit /b 1
echo Build complete.

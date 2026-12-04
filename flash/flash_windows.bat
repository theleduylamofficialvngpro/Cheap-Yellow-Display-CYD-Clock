@echo off
chcp 65001 >nul
echo === CYD Clock - flash firmware ===
set /p PORT=Nhap cong COM cua CYD (vi du COM5): 
python -m pip install --quiet esptool
python -m esptool --chip esp32 --port %PORT% --baud 460800 write_flash 0x0 "%~dp0..\firmware\CYD_Clock_FULL_0x0.bin"
echo.
echo Xong. Nhan phim bat ky de thoat.
pause >nul

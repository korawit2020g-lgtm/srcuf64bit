@echo off
chcp 65001 >nul
setlocal EnableDelayedExpansion
cd /d "%~dp0"

set "TARGET=%~1"

if not defined TARGET (
    echo.
    echo ========================================
    echo   UF CRC Generator - MiniA.exe
    echo ========================================
    echo.
    echo  วิธีใช้:
    echo    1. ลาก MiniA.exe มาวางบน ufcrcgen.bat
    echo    2. หรือกด Enter เพื่อเลือกไฟล์จากหน้าต่าง
    echo    3. หรือรัน: ufcrcgen.bat "D:\path\MiniA.exe"
    echo.
    set /p "PICK=กด Enter เพื่อเลือกไฟล์ หรือพิมพ์ path ของ MiniA.exe: "
    if defined PICK set "TARGET=!PICK!"
)

if not defined TARGET (
    for /f "usebackq delims=" %%I in (`powershell -NoProfile -STA -Command "Add-Type -AssemblyName System.Windows.Forms; $d = New-Object System.Windows.Forms.OpenFileDialog; $d.Filter = 'Executable (*.exe)|*.exe|All files (*.*)|*.*'; $d.Title = 'Select MiniA.exe'; if ($d.ShowDialog() -eq 'OK') { Write-Output $d.FileName }"`) do set "TARGET=%%I"
)

if not defined TARGET (
    echo.
    echo [ERROR] ไม่ได้เลือกไฟล์
    goto DONE
)

if not exist "%TARGET%" (
    echo.
    echo [ERROR] ไม่พบไฟล์: %TARGET%
    goto DONE
)

set "PY="
where py >nul 2>&1 && set "PY=py"
if not defined PY where python >nul 2>&1 && set "PY=python"

if not defined PY (
    echo.
    echo [ERROR] ไม่พบ Python
    echo         ติดตั้ง Python จาก python.org หรือรัน: py --version
    goto DONE
)

echo.
echo ไฟล์: %TARGET%
echo กำลังคำนวณ CRC...
echo.

"%PY%" "%~dp0ufcrcgen.py" "%TARGET%"
set "RC=%ERRORLEVEL%"

if not "%RC%"=="0" (
    echo.
    echo [ERROR] คำนวณ CRC ไม่สำเร็จ ^(code %RC%^)
)

:DONE
echo.
pause
endlocal
exit /b 0

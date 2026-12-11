@echo off
echo ============================================
echo  Capacitive Keyboard Visualizer - Build
echo ============================================
echo.

REM Check if venv exists
if not exist "venv\Scripts\activate.bat" (
    echo Creating virtual environment...
    py -m venv venv
)

echo Activating virtual environment...
call venv\Scripts\activate.bat

echo Installing dependencies...
pip install -r requirements.txt
pip install pyinstaller

echo.
echo Building executable...
pyinstaller --onefile --windowed --name "KeyboardVisualizer" keyboard_visualizer.py

echo.
echo ============================================
echo  Build complete!
echo  Executable: dist\KeyboardVisualizer.exe
echo ============================================
pause

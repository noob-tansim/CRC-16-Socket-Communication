@echo off
echo =========================================
echo Compiling CRC-16 Socket Communication
echo =========================================
echo.

echo Compiling sender.cpp...
g++ -o sender.exe sender.cpp -lws2_32 -std=c++11
if %errorlevel% neq 0 (
    echo Failed to compile sender.cpp
    pause
    exit /b 1
)
echo sender.exe created successfully!
echo.

echo Compiling receiver.cpp...
g++ -o receiver.exe receiver.cpp -lws2_32 -std=c++11
if %errorlevel% neq 0 (
    echo Failed to compile receiver.cpp
    pause
    exit /b 1
)
echo receiver.exe created successfully!
echo.

echo Compiling test_sender.cpp...
g++ -o test_sender.exe test_sender.cpp -lws2_32 -std=c++11
if %errorlevel% neq 0 (
    echo Failed to compile test_sender.cpp
    pause
    exit /b 1
)
echo test_sender.exe created successfully!
echo.

echo =========================================
echo All programs compiled successfully!
echo =========================================
echo.
echo To run the programs:
echo   1. Open one terminal and run: receiver.exe
echo   2. Open another terminal and run: test_sender.exe
echo.
echo Or for interactive mode:
echo   1. Open one terminal and run: receiver.exe
echo   2. Open another terminal and run: sender.exe
echo.
pause

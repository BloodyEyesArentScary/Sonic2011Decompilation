@echo off
setlocal enabledelayedexpansion

if exist "build" (
	echo A build folder already exists.
	set /p "choose=Do you want to remove it to recompile again? Y/N: "
	if /i "!choose!"=="Y" (
		echo Removing build folder...
		rmdir /s /q "build"
	) else (
		echo Keeping the folder and updating its contents.
	)
)

if not exist "build" (
	echo Build folder created^^!
    mkdir "build"
)

cd "build"
echo.
echo Setting up MinGW:
cmake -G "MinGW Makefiles" ..

if %ERRORLEVEL% neq 0 (
    echo.
    echo Couldnt set up MinGW.
    pause
    exit /b %ERRORLEVEL%
)

echo.
echo Compiling:
cmake --build .

if %ERRORLEVEL% neq 0 (
    echo.
    echo Couldnt compile.
    pause
    exit /b %ERRORLEVEL%
)

echo.
echo Finished^^!
pause
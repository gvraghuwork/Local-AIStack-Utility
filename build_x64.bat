@echo off
REM Build script for Local AI Stack Utility - x64 Release
REM Builds in ./build folder, outputs to ./release folder

set PROJECT_NAME=LocalAIStackUtility
set SRC_DIR=%~dp0
set BUILD_DIR=%SRC_DIR%build
set RELEASE_DIR=%SRC_DIR%release
set CL_PATH=C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\MSVC\14.52.37025\bin\Hostx64\x64
set VC_LIB=C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\MSVC\14.52.37025\lib\x64
set WINSDK_UM=C:\Program Files (x86)\Windows Kits\10\Lib\10.0.28000.0\um\x64
set WINSDK_UCRT=C:\Program Files (x86)\Windows Kits\10\Lib\10.0.28000.0\ucrt\x64
set WINSDK_BIN=C:\Program Files (x86)\Windows Kits\10\bin\10.0.28000.0\x64

echo Building %PROJECT_NAME% (x64 Release)...
echo Source: %SRC_DIR%
echo Build:  %BUILD_DIR%
echo Output: %RELEASE_DIR%

pushd "%BUILD_DIR%"

set "SRCS=%SRC_DIR%%PROJECT_NAME%.cpp %SRC_DIR%src\Macros.cpp %SRC_DIR%src\Config.cpp %SRC_DIR%src\Tts.cpp %SRC_DIR%src\Server.cpp %SRC_DIR%src\Ui.cpp"

for %%f in (%SRCS%) do (
    "%CL_PATH%\cl.exe" /W4 /WX /EHsc /DUNICODE /D_UNICODE /O2 /GL /I"%SRC_DIR%include" "%%f" /Fo"%BUILD_DIR%\\" /c
    if errorlevel 1 (
        echo Compilation failed: %%f
        popd
        exit /b 1
    )
)

"%WINSDK_BIN%\rc.exe" /r /fo"%BUILD_DIR%\%PROJECT_NAME%.res" "%SRC_DIR%Res\LocalAIStackUtility.rc"
if errorlevel 1 (
    echo Resource compilation failed
    popd
    exit /b 1
)

"%CL_PATH%\link.exe" /SUBSYSTEM:WINDOWS /OUT:"%RELEASE_DIR%\%PROJECT_NAME%.exe" ^
    /LIBPATH:"%VC_LIB%" /LIBPATH:"%WINSDK_UM%" /LIBPATH:"%WINSDK_UCRT%" ^
    user32.lib shell32.lib gdi32.lib gdiplus.lib comctl32.lib kernel32.lib ole32.lib ^
    "%BUILD_DIR%\%PROJECT_NAME%.obj" ^
    "%BUILD_DIR%\Macros.obj" ^
    "%BUILD_DIR%\Config.obj" ^
    "%BUILD_DIR%\Tts.obj" ^
    "%BUILD_DIR%\Server.obj" ^
    "%BUILD_DIR%\Ui.obj" ^
    "%BUILD_DIR%\%PROJECT_NAME%.res"
if errorlevel 1 (
    echo Linking failed
    popd
    exit /b 1
)

popd

echo.
echo Build successful!
echo Executable: %RELEASE_DIR%\%PROJECT_NAME%.exe

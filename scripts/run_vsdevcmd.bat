@if not defined _echo echo off

rem Finds Visual Studio with VS Locator and sets up its Developer Command Prompt.
rem https://github.com/microsoft/vswhere/wiki/Start-Developer-Command-Prompt

cd /D "%~dp0"

for /f "usebackq delims=" %%i in (`vswhere.exe -products * -prerelease -latest -property installationPath`) do (
  if exist "%%i\Common7\Tools\vsdevcmd.bat" (
    call "%%i\Common7\Tools\vsdevcmd.bat" %*
    exit /b 0
  )
)

echo Could not find Visual Studio. Install Visual Studio 2022 or its Build Tools with the components in .vsconfig.
exit /b 2

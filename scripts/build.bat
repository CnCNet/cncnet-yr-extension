@if not defined _echo echo off

rem Builds the given configuration: Debug, Nightly or Release.

call "%~dp0run_vsdevcmd.bat" || exit /b

cd /D "%~dp0.."
msbuild CnCNet-YR-Extension.sln /maxCpuCount /consoleloggerparameters:NoSummary /property:Configuration=%1

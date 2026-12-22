@if not defined _echo echo off

rem Deletes the build folders.

cd /D "%~dp0.."

if exist Debug\ rmdir /S /Q Debug\
if exist Nightly\ rmdir /S /Q Nightly\
if exist Release\ rmdir /S /Q Release\

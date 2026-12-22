@if not defined _echo echo off

rem Builds CnCNet-YR-Extension.dll in the Nightly configuration.

call "%~dp0build.bat" Nightly

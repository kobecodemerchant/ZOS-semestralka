@echo off
setlocal
if not exist build mkdir build
if errorlevel 1 exit /b 1
cl /nologo /std:c++17 /EHsc /utf-8 /W4 /Febuild\fatfs.exe /Fobuild\ src\*.cpp
exit /b %errorlevel%

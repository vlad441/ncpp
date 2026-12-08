::@echo off
::rundll32 sysdm.cpl,EditEnvironmentVariables - открыть переменные среды

:: Для всей системы (нужен Администратор)
::setx /M PATH "%PATH%;C:\MyTools"

:: Для текущего пользователя
::setx GCC3_PATH "path"
::setx GCC4_PATH "path"
::setx GCC10_PATH "path"
::setx GCC15_X64_PATH "path"
::setx GCC15_X32_PATH "path"
::setx CLANG8_PATH "path"
::setx CLANG9_PATH "path"
::setx CLANG21_PATH "path"

:: Удалить пользовательскую переменную
::reg delete "HKCU\Environment" /v MY_VAR /f

:: Удалить системную переменную (нужен Администратор)
::reg delete "HKLM\SYSTEM\CurrentControlSet\Control\Session Manager\Environment" /v MY_VAR /f


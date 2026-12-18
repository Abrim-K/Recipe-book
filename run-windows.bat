@echo off
setlocal
cd /d "%~dp0dist\windows"
if not exist RecipeBook.exe (
    echo [Ошибка] Не найден dist\windows\RecipeBook.exe
    pause
    exit /b 1
)
start "" "%~dp0dist\windows\RecipeBook.exe"

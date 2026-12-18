# Recipe Book

Кроссплатформенное Qt/C++ приложение «Кулинарная книга» (вариант 14).

## Возможности

- CRUD рецептов: название, ингредиенты, шаги, категория и фото;
- поиск по названию и ингредиентам;
- SQLite-хранилище;
- импорт/экспорт JSON и экспорт CSV;
- настройки окна и темы через QSettings;
- кастомная диаграмма категорий на `QPainter`;
- HTTP-запросы к TheMealDB;
- асинхронная загрузка сетевых данных;
- темы оформления, меню, панели инструментов, статус-бар.

## Сборка

Требуются Qt 5.15/6.x, CMake 3.16+ и C++17.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

Запуск исполняемого файла находится в `build/RecipeBook` (Linux) или `build/Release/RecipeBook.exe` (Windows).

### Запуск готовой Windows-версии

Не запускайте `build\RecipeBook.exe` непосредственно из каталога сборки: рядом с этой копией
нет Qt DLL и плагины могут не находиться. Запускайте дистрибутив из репозитория:

```powershell
.\run-windows.bat
```

либо откройте `dist\windows\` и запустите `RecipeBook.exe`. Все DLL и папки плагинов должны
лежать рядом с исполняемым файлом. Не копируйте только `RecipeBook.exe` в другое место.

## Тесты

```bash
ctest --test-dir build --output-on-failure
```

## Документация

- [Руководство пользователя](docs/user-guide.md)
- [Руководство разработчика](docs/developer-guide.md)
- [История изменений](CHANGELOG.md)

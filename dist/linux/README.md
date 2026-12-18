# Linux дистрибутив

В текущей рабочей среде отсутствует Linux-окружение, поэтому готовый Linux-бинарник не создан.
На Linux Ubuntu 20.04+ соберите приложение:

```bash
sudo apt-get update
sudo apt-get install -y build-essential cmake ninja-build qt6-base-dev libqt6sql6 libqt6network6
cmake -S . -B build/linux -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build/linux --parallel
```

Для самостоятельного дистрибутива с Qt-зависимостями используйте `linuxdeployqt` или пакетный
способ своей системы; каталог этого дистрибутива должен содержать исполняемый файл `RecipeBook`
и необходимые библиотеки/плагин qt.

# Как собрать

Собирается только в Windows x64. Проще всего ничего не собирать самому: GitHub делает это при каждом
изменении (`.github/workflows/build.yml`) и кладёт архив в Releases.

Если всё-таки нужно на своём компьютере:

1. Поставьте Visual Studio 2022 Build Tools с набором «Разработка классических приложений на C++»
   (MSVC x64/x86, Windows SDK 10.0.26100, CMake) и Ninja.
2. Откройте «x64 Native Tools Command Prompt for VS 2022» в папке проекта и выполните:

```bat
chcp 65001
cd native-rebuild
cmake --preset windows-release
cmake --build --preset windows-release --target lume-minimize-animation-payload
cmake --build --preset windows-release --target LumeLauncher LumeShell LumeIconHost LumeMinimizeHost lume-mpv-stream lume-ui-assets lume-taskbar-assets
```

Программа появится в `build-artifacts/native-rebuild/release/`. Рядом с `LumeShell.exe` нужны ещё две папки:
`included-wallpapers` (копия `wallpapers` без `source`) и `wallpaper-runtime` с `mpv.exe`.

Проверки: `cmake --build --preset windows-release --target lume-core-tests`, затем `ctest --preset windows-release`.
Тесты интерфейса: `node --test tests/*.test.js` в папке `native-rebuild/ui`.

Обои рисует программа `wallpapers/source/wallpapers.c`, запуск описан в `render.sh`.
Список городов собирает `native-rebuild/tools/generate-weather-cities.py`.

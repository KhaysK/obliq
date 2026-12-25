# Общие части виджетов: меню, выбор цвета, положение

- `LumeWidgetMenu.cpp/.h`, `StdAfx.h`, `resource.h` взяты автором из
  `src/lume-electron-shell/widgets/widget-menu-source/` программы Lume 1.0.1.
- `LumeWidgetColorPicker.cpp/.h` и `LumeWidgetPositionEditor.cpp/.h` взяты из
  `third_party/lume-widget-host/patches/0001-lume-widget-host.patch`.
- Лицензия GPL этой части лежит рядом, в файле `LICENSE`.
- `widget_snap_controller.h` и `core/widget/snap_geometry.h` повторяют прилипание
  окон из `widget-snap.js` и `runtime.js` той же программы.

В этой версии тексты переведены на русский и английский. Исходные записи автора лежат в ветке `main` этого репозитория.

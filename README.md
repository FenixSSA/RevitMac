# RevitMac

Эксперимент по запуску Autodesk Revit на Apple Silicon через Wine. Цель первой сборки — Revit 2027 с учётной записью Autodesk, редактированием модели и рабочим окном 3D. Подключение к существующему Revit Server проверяется отдельно после локальной модели.

- [Исследование и источники](docs/research.md)
- [Журнал проверок](docs/results.md)
- [Этапы и критерии приёмки](docs/superpowers/plans/2026-12-24-revit-wine.md)

Скрипт `scripts/wine-run.sh` запускает команды Wine только в выделенных префиксах проекта. Установщики, префиксы и локальные логи хранятся в `local/`, исключённом из Git. Для лицензионной проверки требуется собственный аккаунт Autodesk с назначенным Revit. Доступ к Revit Server и рабочие модели предоставляются отдельно.

## Повторить проверку

1. Распаковать [Wine Staging 11.23 для macOS](https://github.com/Gcenx/macOS_Wine_builds/releases/tag/11.23) и указать абсолютный путь к его бинарнику в `REVITMAC_STAGING_WINE`. Для проверки встроенного Wine Highball выбрать `highball`.
2. Создать префикс командой `./scripts/wine-run.sh staging wineboot.exe -i`. Выполнить проверку из журнала.
3. Запустить `./scripts/fetch-revit-2027.sh` для загрузки двух частей установщика Autodesk. Основной архив занимает около 10,8 ГБ.

# RevitMac

Эксперимент по запуску Autodesk Revit на Apple Silicon через Wine. Цель первой сборки — Revit 2027 с учётной записью Autodesk, редактированием модели и рабочим окном 3D. Подключение к существующему Revit Server проверяется отдельно после локальной модели.

- [Исследование и источники](docs/research.md)
- [Перенос Wine на macOS и обработчик входа](docs/wine-port.md)
- [Подписи ADIX и сборка Wine с поддержкой P7X](docs/p7x.md)
- [Сборка Wine для ADIX и Autodesk Licensing](docs/native-wine.md)
- [Windows PowerShell для действий установщика Revit](docs/powershell.md)
- [Журнал проверок](docs/results.md)
- [Этапы и критерии приёмки](docs/superpowers/plans/2026-12-24-revit-wine.md)

Скрипт `scripts/wine-run.sh` запускает команды Wine только в выделенных префиксах проекта. Установщики, префиксы, файлы сборки и локальные журналы хранятся в `local/`. Git игнорирует эту папку. Для лицензионной проверки требуется собственный аккаунт Autodesk с назначенным Revit. Доступ к Revit Server и рабочие модели предоставляются отдельно.

## Текущее состояние

Revit 2027.0.4.412 установлен под Wine 11.23 на Apple Silicon с русскими библиотеками и запуском `/language RUS`. Подтверждён штатный вход Autodesk через браузер и сохранение пользовательской лицензии при повторном запуске. Подписи ленты восстановлены. Штатный образец Pacific Continental Residence открывается, титульный лист отрисовывается. Вид `{3D}` активируется и экспортируется в PNG с геометрией. В рабочем окне отрисовка модели пока нестабильна. «Главная» и диспетчер проекта открываются с пустым содержимым. [Журнал](docs/results.md)

## Повторить проверку

1. Распаковать [Wine Staging 11.23 для macOS](https://github.com/Gcenx/macOS_Wine_builds/releases/tag/11.23) в `local/runtimes/`. Для другого расположения задать абсолютный путь к бинарнику в `REVITMAC_STAGING_WINE`. Для проверки встроенного Wine Highball выбрать `highball`.
2. Создать префикс командой `./scripts/wine-run.sh staging wineboot.exe -i`. Выполнить проверку из журнала.
3. Запустить `./scripts/fetch-revit-2027.sh` для загрузки двух частей установщика Autodesk. Основной архив занимает около 10,8 ГБ.
4. Распаковать основной архив командой `7zz x local/downloads/RVT_2027_NA_win_db_002_002.7z -olocal/media/revit-2027`. Запустить проверенный этап загрузчика через `./scripts/install-revit-2027.sh staging local/media/revit-2027`. Статус установки Revit указан в журнале.

# Перенос Linux-исправлений Wine на macOS

Исходная точка — [Autodesk-Revit-Wine, 83d8533](https://github.com/Exon833/Autodesk-Revit-Wine/tree/83d853360f55a067c3e945ee0792ddad254783bc) и [Gcenx Wine Staging 11.23 для macOS](https://github.com/Gcenx/macOS_Wine_builds/releases/tag/11.23). Одиннадцать патчей Linux-проекта последовательно накладываются на чистые исходники Wine 11.23. Linux AppImage содержит исполняемые файлы ELF, а на Mac требуется собственный комплект Wine. Это проверка применимости исходников. Для каждого компонента ниже указан фактически проверенный результат.

| Компонент в Linux-сборке | Результат на Mac |
| --- | --- |
| `shell-url-parsing.patch` в `shdocvw` | Собраны i386 и x86_64. В двух раздельных префиксах проверен `SHParseDisplayName`. Исходный движок вернул `E_FAIL` для HTTPS и `CLD://`. Исправленный движок вернул `S_OK` для обоих URL. Локальный каталог прошёл проверку в обоих случаях. Это путь для облачных моделей. |
| Linux-обработчик возврата из браузера | Реализован обработчик Apple Events для `adskidmgr:` и `adsk.idmgr:`. Он выбирает установленный Identity Manager в явно выбранном префиксе и передаёт исходный URI одним аргументом. Проверен через LaunchServices на тестовом приложении с имитацией получателя. Оба URI дошли без изменения, из двух версий Identity Manager выбрана более новая, посторонняя HTTPS-ссылка отклонена. |
| RichEdit TOM и геометрия ячеек | Исходники двух последовательных патчей собраны для i386 и x86_64. Перенос курсора на следующий абзац проверен в i386 и x86_64. Штатный Wine вернул `E_NOTIMPL`, исправленные библиотеки вернули `S_OK`, перемещение на один абзац и позицию 4. |
| DXGI Present1, перерисовка дочерних окон и печать | Патчи наложились на исходники. Изменения для X11 зависят от графического драйвера. Поведение на Cocoa и DXMT требует окна приложения. |
| RegLoadAppKey, дополнительные библиотеки, PowerShell и WebView2 | Отдельные предпосылки установки и интерфейса. ODIS и Identity Manager уже запускаются на Mac. Прокси Linux-сборки и параметры WebView2 в портированное окружение пока не внесены. |
| Диспетчер служб, SID, токены и именованные каналы | Wine на Mac запускает `services.exe` в сессии 1. Оригинальная служба Autodesk при старте через SCM даёт 1053. [Серия WineHQ про сессию 0](https://gitlab.winehq.org/wine/wine/-/merge_requests/9843) затрагивает токены и оконные станции, требует переноса на Wine 11.23 и в показанном изменении помещает в сессию 0 дочерние службы. Отдельно требуется проверка сессии самого диспетчера. |
| Подписанные пакеты ADIX | Официальные подписи и временные метки приняты независимой проверкой. Для установки нужен совместимый путь штатной проверки P7X через `WinVerifyTrust`. Эта поддержка в проверенном Wine отсутствует. |

## Локальная сборка библиотек

Подготовьте инструменты Xcode, Bison 3 в `PATH`, Flex, pkg-config и [LLVM-MinGW для macOS](https://github.com/mstorsjo/llvm-mingw). На Apple Silicon с Rosetta проверена чистая сборка: `shdocvw`, `riched20` и `msftedit` собраны для i386 и x86_64. Источники — [Wine 11.23](https://github.com/wine-mirror/wine/tree/wine-11.23). Патчи берутся из зафиксированного коммита Linux-проекта.

```bash
./scripts/build-ported-wine-modules.sh "/абсолютный/путь/к/llvm-mingw"
./scripts/prepare-ported-staging.sh local/build-ported-wine/objects
./scripts/build-signin-bridge.sh staging-ported
```

Экспериментальный Wine находится в `local/runtimes/Wine Staging RevitMac.app` и использует префикс `local/prefixes/staging-11.23-ported-2027`. Нативный обработчик находится в `local/RevitMac Sign-In.app`. Скрипт сборки создаёт и подписывает его локально. Системная ассоциация схем потребуется, когда установленный Revit откроет браузер для входа.

Для сравнения можно выполнить `probes/shell-url.c` в `staging` и `staging-ported`. Проверка `probes/richedit-paragraph.c` использует те же префиксы. Команды и итог установки приведены в [журнале](results.md).

## Проверки

Обе небольшие пробы собираются тем же LLVM-MinGW. Укажите i686 или x86_64 в имени компилятора.

```bash
x86_64-w64-mingw32-clang -std=c11 -Wall -Wextra -Werror \
  probes/shell-url.c -o local/shell-url.exe -lole32 -lshell32

x86_64-w64-mingw32-clang -std=c11 -Wall -Wextra -Werror \
  probes/richedit-paragraph.c -o local/richedit-paragraph.exe -lole32 -luser32

./scripts/wine-run.sh staging-ported "$PWD/local/shell-url.exe"
./scripts/wine-run.sh staging-ported "$PWD/local/richedit-paragraph.exe"
```

Нативный обработчик запускает Identity Manager с отключённым выводом Wine и передаёт URI без преобразования. После пробы с синтетическими ссылками этот же обработчик принял штатный возврат из браузера, и Revit подтвердил пользовательскую лицензию в префиксе `wine-11.23-winps`.

Если macOS уже связывает схемы `adskidmgr:` и `adsk.idmgr:` с другой копией Autodesk Identity Manager, перед входом сохраните текущие обработчики. На время проверки выберите для обеих схем собранное приложение `RevitMac Sign-In.app`. После подтверждения лицензии восстановите прежние настройки. [Ход испытания](results.md#вход-autodesk-и-запуск-главного-окна)

## Повторная установка

Официальная сборка Revit 2027.0.4.412 дошла до ODIS в отдельном префиксе с портированным `shdocvw`. Пакет Geospatial Coordinate Systems вернул 4005 / `0x8BAD0042`. ODIS начал откат, `Revit.exe` не появился. Внешний `Setup.exe` при этом вернул 0, поэтому результат берётся из журнала ODIS и состояния префикса. После этого локальная сборка получила проверенные модули RichEdit. Штатный вызов проверки P7X в итоговом варианте по-прежнему вернул `0x57`, а Wine зарегистрировал `SoftpubLoadMessage unimplemented for 3`.

[Журнал исходных установок](results.md) · [Разбор ошибки MSIX в Microsoft Learn](https://learn.microsoft.com/en-us/windows/msix/desktop/managing-your-msix-deployment-troubleshooting) · [Проверка P7X в Microsoft MSIX SDK](https://github.com/microsoft/msix-packaging/blob/master/src/msix/PAL/Signature/Win32/SignatureValidator.cpp)

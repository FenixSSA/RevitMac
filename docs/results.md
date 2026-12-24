# Журнал проверок

## 24 декабря 2026

Платформа — MacBook Pro, Apple M5 Pro, 24 ГБ, macOS 27.2.1 (26B131). Rosetta 2 запускает x86_64.

| Проверка | Результат |
| --- | --- |
| Отдельный префикс Highball 0.10.31, движок `x64-crossover26.3-r29` | Wine сообщает версию 11.0. `cmd.exe` вывел контрольную строку и Windows 10.0.19045, вернул код 0. После выхода Wine реестр сохранён. |
| Отдельный префикс Gcenx Wine Staging 11.23 | Архив пакета совпал с SHA-256 релиза. `cmd.exe` вывел контрольную строку и Windows 10.0.19045, вернул код 0. Реестр сохранён. |
| Подпись первой части установщика | `osslsigncode 2.16` подтвердил контрольную сумму Authenticode, отметку времени 11 марта 2026 и цепочку Autodesk, Inc., через DigiCert. Промежуточный сертификат DigiCert добавлен только в файл для локальной проверки и подтверждён системным корнем macOS. |
| Запуск официального загрузчика в Wine Staging | SFX распаковал bootstrap Autodesk 2.21.0.11. Bootstrap запустился, прочитал конфигурацию и дошёл до ожидаемой проверки наличия второй части. В этот момент архив ещё скачивался. |
| Microsoft .NET Desktop Runtime 10.0.0 x64 | В отдельном диагностическом префиксе Gcenx установщик Microsoft вернул 0. `dotnet --list-runtimes` показал `Microsoft.NETCore.App 10.0.0` и `Microsoft.WindowsDesktop.App 10.0.0`. SHA-512 совпал с опубликованным Microsoft. |
| Direct3D 11 в Gcenx и штатном WineD3D Highball | В обеих конфигурациях проба аппаратного `D3D11CreateDevice` вернула `0x80004005`. |
| Direct3D 11 в Highball с DXMT | Проба завершилась с 0. Уровень функций `0xb100` (11.1), поддержка 4× и 8× MSAA сообщена для RGBA8 и D24S8, из отрисованной текстуры прочитан ожидаемый пиксель `RGBA(0, 255, 0, 255)`. Проверка относится к внеэкранной текстуре. |
| Установка Revit, запуск и лицензия | Ожидают проверки после загрузки второй части. |
| Работа 2D/3D и Revit Server | Ожидает установленного клиента. |

Команда для проверки диагностического префикса:

```bash
./scripts/wine-run.sh highball cmd.exe /d /c 'echo REVITMAC_WINE_OK & ver & exit /b 0'
./scripts/wine-run.sh staging cmd.exe /d /c 'echo REVITMAC_WINE_OK & ver & exit /b 0'
```

Для второго вызова переменная `REVITMAC_STAGING_WINE` должна указывать на исполняемый файл `Wine Staging.app/Contents/Resources/wine/bin/wine` из [Gcenx 11.23](https://github.com/Gcenx/macOS_Wine_builds/releases/tag/11.23). SHA-256 архива `a0ed1eb91bdb90e255c62c4ad60521ac4b7b88bbb8759775c61d8921ef5eed63`.

SHA-256 первой части Autodesk `0ecb8fdd115084cbe3705dd88ae50cc682794ee2bea82e237acde05f64525cf9`. Для второй части скрипт сверяет значение из [пакета Chocolatey](https://community.chocolatey.org/packages/revit2027). Размер и имя второй части также указаны внутри подписанного bootstrap.

### Повторить пробу Direct3D 11

Проба собрана компилятором [LLVM-MinGW 20261215 для macOS](https://github.com/mstorsjo/llvm-mingw/releases/tag/20261215). Исполняемый файл сохраняется в `local/`.

```bash
mkdir -p local
x86_64-w64-mingw32-clang -std=c11 -Wall -Wextra -Werror probes/d3d11.c -o local/d3d11-probe.exe -ld3d11
./scripts/wine-run.sh highball-dxmt "$PWD/local/d3d11-probe.exe"
```

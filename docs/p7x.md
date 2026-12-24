# Проверка подписей ADIX в Wine 11.23

Autodesk ODIS передаёт файл `AppxSignature.p7x` с заголовком `PKCX` в `WinVerifyTrust` через `WTD_CHOICE_BLOB`. Wine 11.23 возвращал `ERROR_INVALID_PARAMETER (0x57)` для этого запроса. ODIS останавливал установку подписанных пакетов ADIX с ошибкой `4005 / 0x8BAD0042`. [Вызов WinVerifyTrust в Microsoft MSIX SDK](https://github.com/microsoft/msix-packaging/blob/master/src/msix/PAL/Signature/Win32/SignatureValidator.cpp)

[Патч Wine](../patches/wine-11.23-wintrust-p7x.patch) добавляет обработку одного формата BLOB, Appx P7X, для `WINTRUST_ACTION_GENERIC_VERIFY_V2`. Он проверяет CMS-подпись и дайджест её содержимого, назначение сертификата и цепочку доверия. Если присутствует отметка RFC 3161, проверяются подпись службы времени, её цепочка и привязка к подписи пакета. Проверка использует штатное хранилище доверия Wine и параметры отзыва, переданные вызывающей программой. Связь подписи с файлами пакета проверяет MSIX SDK. [RFC 3161](https://www.rfc-editor.org/rfc/rfc3161.html), [RFC 5816](https://www.rfc-editor.org/rfc/rfc5816.html)

## Сборка и проверка

На Apple Silicon нужны Rosetta, Xcode с выбранным SDK, Bison 3.x, pkg-config и LLVM-MinGW для macOS. Распакуйте [Gcenx Wine Staging 11.23](https://github.com/Gcenx/macOS_Wine_builds/releases/tag/11.23) в `local/runtimes/`. Скачайте и распакуйте официальные материалы по [инструкциям проекта](../README.md). Скрипт собирает 32- и 64-битные модули из исходников Wine фиксированной версии.

```bash
./scripts/build-ported-wine-modules.sh /absolute/path/to/llvm-mingw p7x
./scripts/prepare-ported-staging.sh local/build-p7x-wine/objects p7x
```

Параметр `--odis-p7x` у пробы передаёт флаги, зафиксированные у ODIS, включая работу с локальным кэшем. Параметр `--appx-signature` запрашивает проверку отзыва по цепочке. Проверяйте подлинную подпись из исходного архива.

```bash
media="$PWD/local/media/revit-2027"
unzip -p "$media/Content/ADSKMaterials/CM/MaterialLibrary5.adix" AppxSignature.p7x > local/materials.p7x
x86_64-w64-mingw32-clang -std=c11 -Wall -Wextra -Werror -municode \
  probes/win-verify-trust.c -o local/win-verify-trust.exe -lwintrust
signature="Z:${PWD//\//\\}\\local\\materials.p7x"
./scripts/wine-run.sh staging-p7x "$PWD/local/win-verify-trust.exe" --odis-p7x "$signature"
./scripts/install-revit-2027.sh staging-p7x "$media"
```

Итог установки определяется по `Install.log` в `AppData/Local/Autodesk/ODIS` внутри префикса и по наличию `Revit.exe`. В испытаниях внешний `Setup.exe` мог вернуть 0 после отката. [Журнал испытаний](results.md)

# Сборка Wine для реестра ADIX и Autodesk Licensing

[Патч Wine 11.23](../patches/wine-11.23-app-hives-and-scm.patch) загружает двоичный `Registry.dat` через `RegLoadAppKeyW` в отдельное дерево, доступное через возвращённый дескриптор. Реализовано чтение, запрашиваемое ODIS с `KEY_READ`. Проба сравнила два подлинных реестра с результатами отдельного чтения hivex и проверила отказ в открытии корня на запись. [Документация RegLoadAppKeyW](https://learn.microsoft.com/en-us/windows/win32/api/winreg/nf-winreg-regloadappkeyw)

Тот же патч запускает единственный Service Control Manager в сессии 0. Установка сессии требует права `TOKEN_ADJUST_SESSIONID` и включённой привилегии `SeTcbPrivilege`. Событие готовности SCM общее для сессий и регистрируется до запуска процесса, поэтому одновременная инициализация префикса использует тот же диспетчер. Каждый дочерний сервис получает сессию по токену запустившего его диспетчера. [Условия IsWindowsService в Go](https://github.com/golang/sys/blob/master/windows/svc/security.go), [работа WineHQ над Session 0](https://gitlab.winehq.org/wine/wine/-/merge_requests/9843)

## Собрать

Нужны инструменты из [инструкции по P7X](p7x.md), x86_64-библиотека hivex 1.3.26, заголовки GnuTLS и FreeType, а также штатный Gcenx Wine Staging 11.23 в `local/runtimes/`. Сборка использует локальные динамические библиотеки Gcenx для шрифтов и TLS. В испытании использованы заголовки GnuTLS 3.8.14 и FreeType 2.15.0 из пакетов MacPorts. [GnuTLS](https://packages.macports.org/gnutls/), [FreeType](https://packages.macports.org/freetype/)

Архив hivex 1.3.26 с контрольной суммой `e9ddc6dac63146b8ad9aa19ad80bd5a2f72b2a3f1f95abcafffe6d97c620915f` берётся из официального каталога. Сборка должна выполняться для x86_64, как и Wine под Rosetta. [Архивы hivex](https://download.libguestfs.org/hivex/)

```bash
# После распаковки hivex в local/deps/hivex-1.3.26
hivex_source="$PWD/local/deps/hivex-1.3.26"
hivex_install="$PWD/local/deps/hivex"
(
  cd "$hivex_source"
  arch -x86_64 /usr/bin/env CC='/usr/bin/clang -arch x86_64' ./configure \
    --disable-nls --without-readline --disable-perl --disable-python \
    --disable-ocaml --disable-ruby --disable-shared --prefix="$hivex_install"
  arch -x86_64 /usr/bin/make -C gnulib/lib -j6
  arch -x86_64 /usr/bin/make -C lib -j6 install
)
export REVITMAC_HIVEX_INCLUDE="$hivex_source/include"
export REVITMAC_HIVEX_STATIC="$hivex_install/lib/libhivex.a"
export REVITMAC_NATIVE_HEADERS="$PWD/local/deps/ports-headers/opt/local/include"
./scripts/build-ported-wine-modules.sh /absolute/path/to/llvm-mingw native
```

`REVITMAC_NATIVE_HEADERS` указывает на каталог `include`, в который извлечены `gnutls` и `freetype2` из пакетов MacPorts. Скрипт устанавливает Wine в `local/build-native-wine/runtime`. Сборка связывает с FreeType два Unix-модуля. `win32u.so` обслуживает GDI, а `dwrite.so` растеризует глифы для DirectWrite и WPF. Переменная `REVITMAC_NATIVE_WINE` принимает абсолютный путь к `bin/wine` уже собранной версии. `REVITMAC_NATIVE_PREFIX` принимает имя отдельной бутылки внутри `local/prefixes/`.

## Инициализировать и проверить

Перед полным Setup проверьте, что в префиксе доступен Wine Mono 11.3.0. Он нужен для отдельных действий установщика Revit, собранных под .NET Framework. В испытании использован официальный [MSI WineHQ](https://dl.winehq.org/wine/wine-mono/11.3.0/wine-mono-11.3.0-x86.msi) с SHA-256 `df2dfc1665c2511882e7cabd56eafd0c0a3d94e5a7e86f969277f6c189d418d3`. Состояние проверки полной установки записано в [журнале](results.md).

```bash
WINEDLLOVERRIDES='mscoree,mshtml=d' ./scripts/wine-run.sh revitmac-native wineboot.exe -u
./scripts/wine-run.sh revitmac-native 'C:\windows\syswow64\cmd.exe' /d /c ver
```

Если на первом запуске `SysWOW64` остался пустым, запустите стандартную секцию `Wow64Install` с 32-битным `rundll32.exe` того же билда, затем повторите команду `ver`.

```bash
runtime="$PWD/local/build-native-wine/runtime"
inf="$runtime/share/wine/wine.inf"
win_inf="Z:${inf//\//\\}"
./scripts/wine-run.sh revitmac-native "$runtime/lib/wine/i386-windows/rundll32.exe" \
  setupapi,InstallHinfSection Wow64Install 128 "$win_inf"
```

```bash
media="$PWD/local/media/revit-2027"
./scripts/wine-run.sh revitmac-native "$media/x86/Licensing/AdskLicensing-installer.exe" \
  --mode unattended --unattendedmodeui none
./scripts/wine-run.sh revitmac-native sc.exe query AdskLicensingService
./scripts/install-revit-2027.sh revitmac-native "$media" --noupdate
```

У работающей лицензирующей службы SCM показывает `STATE 4 RUNNING`. Проверка `AdskLicensingInstHelper.exe list` подтверждает доступность службы. Список продуктов заполняется после их регистрации установщиком. Флаг `--noupdate` оставляет ODIS из локального дистрибутива. [Проверка службы Autodesk](https://www.autodesk.com/support/technical/article/caas/sfdcarticles/sfdcarticles/How-to-check-the-status-of-Autodesk-Desktop-Licensing-Service.html), [команда автономной установки Autodesk](https://www.autodesk.com/support/technical/article/caas/sfdcarticles/sfdcarticles/How-to-install-Autodesk-Software-offline-using-the-New-Install-Experience.html)

## Проверить чтение пакета ADIX

Сборка `native` также включает [исправление MSXML из WineHQ](https://github.com/wine-mirror/wine/commit/00bebd7f5468ef818b37493e61806140d99278fe). Оно сохраняет UTF-8 символы на границе фрагментов входного XML. Каждый языковой пакет из исходного дистрибутива проверен тем же SDK Autodesk, который использует ODIS.

После установки ODIS проба загружает его `msix.dll` и вызывает `IAppxFactory::CreatePackageReader` с полной валидацией. Передайте путь к пакету из распакованного официального дистрибутива. Для контрольного прогона замените `RCLERUS` на `RCLEENG`.

```bash
x86_64-w64-mingw32-clang -std=c11 -Wall -Wextra -Werror -municode \
  probes/msix-reader.c -lole32 -o local/msix-reader.exe
media="$PWD/local/media/revit-2027"
package="$media/x64/RCLERUS/RCLERUS.adix"
windows_package="Z:${package//\//\\}"
setup='C:\Program Files\Autodesk\AdODIS\V1\Setup'
WINEPATH="$setup;C:\Program Files\Autodesk\AdODIS\V1" \
  ./scripts/wine-run.sh revitmac-native "$PWD/local/msix-reader.exe" \
    "$setup\msix.dll" "$windows_package"
```

[Контракт `CreatePackageReader`](https://learn.microsoft.com/en-us/windows/win32/api/appxpackaging/nf-appxpackaging-iappxfactory-createpackagereader), [заголовок MSIX SDK](https://github.com/microsoft/msix-packaging/blob/master/src/inc/public/AppxPackaging.hpp)

## DXMT и проверка Direct2D

Для диагностики Revit использована x86_64-сборка DXMT 0.81 из официального релиза. Архив `dxmt-v0.81.tar.gz` проверен по SHA-256 `476e59eccd974c3dc74510ea8a9d8d923684414ff1a67c3c76d919cc05eccbe3`. [Релиз DXMT 0.81](https://github.com/3Shain/dxmt/releases/tag/v0.81)

Сборка `native` экспортирует из `winemac.so` таблицу `macdrv_functions` для DXMT 0.81. Драйвер создаёт поверхность окна Wine по запросу и освобождает её при закрытии окна. При обновлении ранее собранного движка нужны оба Unix-модуля из одной сборки, `winemac.so` и `win32u.so`. [Патч драйвера](../patches/wine-11.23-dxmt-window.patch), [контракт DXMT 0.81](https://github.com/3Shain/dxmt/blob/v0.81/src/winemetal/unix/winemetal_unix.c#L1655-L1738)

В `wineserver` сборка `native` также применяет проверку принадлежности окна к Z-порядку перед переходом к соседям. Чтобы применить её к работающей бутылке, перезапустите её с новым сервером. [Патч перечисления окон](../patches/wine-11.23-window-z-order.patch), [WineHQ #60349](https://list.winehq.org/hyperkitty/list/wine-bugs%40list.winehq.org/thread/6YORUCVE3R4DX74I2KHJQI6FLK7K2SVT/)

Вызов `SetDialogControlDpiChangeBehavior` при открытии 3D-окна получает штатный отказ `ERROR_CALL_NOT_IMPLEMENTED`. Переопределение DPI в Wine требует отдельной реализации. [Патч User32](../patches/wine-11.23-dialog-control-dpi.patch), [документация Win32](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-setdialogcontroldpichangebehavior)

Используйте отдельную копию локального движка Wine. В каталогах `lib/wine/x86_64-windows` и `lib/wine/i386-windows` разместите соответствующие `d3d10core.dll`, `d3d11.dll`, `dxgi.dll` и `winemetal.dll` из архива. Нативная `winemetal.so` из `x86_64-unix` помещается в `lib/wine/x86_64-unix`. В проверенном префиксе `winemetal.dll` также находится в `drive_c/windows/system32` для x86_64 и в `drive_c/windows/syswow64` для i386. Для текущей установленной бутылки достаточно сменить локальный движок и эти две DLL. Сохраните исходные файлы перед заменой.

В проверке абсолютный путь к движку передан в `REVITMAC_NATIVE_WINE`, имя бутылки — в `REVITMAC_NATIVE_PREFIX`. `WINEDLLPATH` указывает на `lib/wine` этой сборки. Диагностическую пробу можно собрать и запустить тем же движком:

```bash
x86_64-w64-mingw32-clang++ -std=c++17 -Wall -Wextra -Werror -static \
  probes/d2d-interop.cpp -o local/d2d-interop.exe -ld3d11 -ld2d1 -ldxgi -luuid
./scripts/wine-run.sh revitmac-native "$PWD/local/d2d-interop.exe"
```

При успешной проверке `IDXGISurface`, `CreateBitmapFromDxgiSurface` и `EndDraw` возвращают `0x00000000`, а чтение центра текстуры даёт `BGRA 0,255,0,255`. [Результаты проверки](results.md#лента-и-совместимость-с-dxmt-081)

Отдельная проба проверяет создание цепочки кадров и вывод в обычное и вложенное окно.

```bash
x86_64-w64-mingw32-clang++ -std=c++17 -Wall -Wextra -Werror -static \
  probes/dxgi-present.cpp -o local/dxgi-present.exe -ld3d11 -ldxgi -luuid
./scripts/wine-run.sh revitmac-native "$PWD/local/dxgi-present.exe"
```

Для обоих окон `CreateSwapChainForHwnd` и два вызова `Present` должны вернуть `0x00000000`.

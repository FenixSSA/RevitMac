# Журнал проверок

## 24 декабря 2026

Платформа — MacBook Pro, Apple M5 Pro, 24 ГБ, macOS 27.2.1 (26B131). Rosetta 2 запускает x86_64.

| Проверка | Результат |
| --- | --- |
| Отдельный префикс Highball 0.10.31, движок `x64-crossover26.3-r29` | Wine сообщает версию 11.0. `cmd.exe` вывел контрольную строку и Windows 10.0.19045, вернул код 0. После выхода Wine реестр сохранён. |
| Отдельный префикс Gcenx Wine Staging 11.23 | Архив пакета совпал с SHA-256 релиза. `cmd.exe` вывел контрольную строку и Windows 10.0.19045, вернул код 0. Реестр сохранён. |
| Подпись первой части установщика | `osslsigncode 2.16` подтвердил контрольную сумму Authenticode, отметку времени 11 марта 2026 и цепочку Autodesk, Inc., через DigiCert. Промежуточный сертификат DigiCert добавлен только в файл для локальной проверки и подтверждён системным корнем macOS. |
| Запуск официального загрузчика в Wine Staging | SFX распаковал bootstrap Autodesk 2.21.0.11. Bootstrap запустился, прочитал конфигурацию и дошёл до ожидаемой проверки наличия второй части. В этот момент архив ещё скачивался. |
| Microsoft .NET Desktop Runtime 10.0.0 x64 | В отдельных диагностических префиксах Gcenx и Highball установщик Microsoft вернул 0. `dotnet --list-runtimes` показал `Microsoft.NETCore.App 10.0.0` и `Microsoft.WindowsDesktop.App 10.0.0`. SHA-512 совпал с опубликованным Microsoft. |
| Direct3D 11 в Gcenx и штатном WineD3D Highball | В обеих конфигурациях проба аппаратного `D3D11CreateDevice` вернула `0x80004005`. |
| Direct3D 11 в Highball с DXMT | Проба завершилась с 0. Уровень функций `0xb100` (11.1), поддержка 4× и 8× MSAA сообщена для RGBA8 и D24S8, отрисовка в текстуру с 8× MSAA, resolve и чтение вернули ожидаемый пиксель `RGBA(0, 255, 0, 255)`. Проверка относится к внеэкранной текстуре. |
| Autodesk ODIS и Identity Manager | Компоненты из Revit 2027 прошли проверку Authenticode. ODIS в Wine Staging и Identity Manager 1.17.0.4 на обоих движках установились с кодом 0. Проверены файлы `Installer.exe` и `AdskIdentityManager.exe`. |
| Autodesk Desktop Licensing Service | Установщик 16.1.0.14849 распаковал файлы и зарегистрировал службу в обоих движках. Запуск через Service Control Manager завершился ошибкой 1053, повторный `sc start` в Wine Staging воспроизвёл её. Проба Win32 показала `services.exe` в сессии 1 на обоих движках. |
| Прямой диагностический запуск Licensing Service | Подписанный `AdskLicensingService.exe` в диагностическом префиксе Wine Staging поднял локальный HTTP-сервер и вернул 200. После проверки процесс завершён. Аккаунт, права на продукт и работа службы в префиксе Revit пока не проверены. |
| Основной архив Revit 2027 | Загружено 10 809 102 502 байт. SHA-256 совпал со значением из Chocolatey. MD5 совпал со значением из подписанного пакета Autodesk. Манифест указывает сборку `27.0.4.412`. |
| Запуск `Setup.exe` | Из распакованной поставки Wine сначала вернула `c0000135`, указав три зависимости ODIS. После добавления `ODIS/odis.bs.wx` и `ODIS/odis.bs.win` в `WINEPATH`, официальный Setup запустился, получил HTTP 200 для запроса манифеста и начал скачивание обновления ODIS. |
| Полная установка в Wine Staging и Highball | В обоих префиксах ODIS дошёл до установки пакетов и начал откат. Минимум три пакета завершились ошибкой 4005 с результатом MSIX `0x8BAD0042`: Geospatial Coordinate Systems, Autodesk Material Library 5 и Autodesk Material Library Base Resolution Image Library 5. `Revit.exe` отсутствует в обоих префиксах. |
| Проверка подписей MSIX | Подписи и отметки времени пакетов принял `osslsigncode 2.16` на macOS. При вызове `WinVerifyTrust` для исходной подписи P7X оба Wine-движка вернули `0x57` и записали `SoftpubLoadMessage unimplemented for 3`. Это значение `WTD_CHOICE_BLOB`, которое MSIX использует при проверке подписи. Установщик на Highball вернул код 165 в macOS, младший байт ошибки Windows 4005. |
| Вход Autodesk, работа 2D/3D и Revit Server | Ожидают установленного клиента. Доступность Direct3D 11 проверена отдельно в пробе DXMT. |

Команда для проверки диагностического префикса:

```bash
./scripts/wine-run.sh highball cmd.exe /d /c 'echo REVITMAC_WINE_OK & ver & exit /b 0'
./scripts/wine-run.sh staging cmd.exe /d /c 'echo REVITMAC_WINE_OK & ver & exit /b 0'
```

Второй вызов ищет `Wine Staging.app` в `local/runtimes/`. Переменная `REVITMAC_STAGING_WINE` позволяет задать абсолютный путь к другому расположению бинарника из [Gcenx 11.23](https://github.com/Gcenx/macOS_Wine_builds/releases/tag/11.23). SHA-256 архива `a0ed1eb91bdb90e255c62c4ad60521ac4b7b88bbb8759775c61d8921ef5eed63`.

SHA-256 первой части Autodesk `0ecb8fdd115084cbe3705dd88ae50cc682794ee2bea82e237acde05f64525cf9`. Для второй части скрипт сверяет значение из [пакета Chocolatey](https://community.chocolatey.org/packages/revit2027). Размер и имя второй части также указаны внутри подписанного bootstrap.

### Повторить пробу Direct3D 11

Проба собрана компилятором [LLVM-MinGW 20261215 для macOS](https://github.com/mstorsjo/llvm-mingw/releases/tag/20261215). Исполняемый файл сохраняется в `local/`.

```bash
mkdir -p local
x86_64-w64-mingw32-clang -std=c11 -Wall -Wextra -Werror probes/d3d11.c -o local/d3d11-probe.exe -ld3d11
./scripts/wine-run.sh highball-dxmt "$PWD/local/d3d11-probe.exe"
```

### Проверить номер сессии Service Control Manager

```bash
x86_64-w64-mingw32-clang -std=c11 -Wall -Wextra -Werror probes/scm-session.c -o local/scm-session.exe
./scripts/wine-run.sh staging "$PWD/local/scm-session.exe"
./scripts/wine-run.sh highball "$PWD/local/scm-session.exe"
```

Исходник сверяет фактический номер сессии `services.exe` через Win32. Служебная сессия Windows и условие её обнаружения описаны в [WineHQ](https://gitlab.winehq.org/wine/wine/-/merge_requests/9843) и [исходниках Go](https://github.com/golang/sys/blob/master/windows/svc/security.go).

### Повторить проверку совместимости MSIX

Проба передаёт штатному Windows API запрос на проверку подписи, цепочки и отзыва сертификатов. Нужен неизменённый пакет из официального архива.

```bash
media="$PWD/local/media/revit-2027"
mkdir -p local
unzip -p "$media/Content/ADSKMaterials/CM/MaterialLibrary5.adix" AppxSignature.p7x > local/autodesk-material-signature.p7x
x86_64-w64-mingw32-clang -std=c11 -Wall -Wextra -Werror -municode probes/win-verify-trust.c -o local/win-verify-trust.exe -lwintrust
windows_signature="Z:${PWD//\//\\}\\local\\autodesk-material-signature.p7x"
WINEDEBUG=+wintrust ./scripts/wine-run.sh staging "$PWD/local/win-verify-trust.exe" --appx-signature "$windows_signature"
WINEDEBUG=+wintrust ./scripts/wine-run.sh highball "$PWD/local/win-verify-trust.exe" --appx-signature "$windows_signature"
```

[Расшифровка ошибки MSIX](https://learn.microsoft.com/en-us/windows/msix/desktop/managing-your-msix-deployment-troubleshooting) · [Проверка P7X в Microsoft MSIX SDK](https://github.com/microsoft/msix-packaging/blob/master/src/msix/PAL/Signature/Win32/SignatureValidator.cpp) · [Обработчик Wine 11.23](https://github.com/wine-mirror/wine/blob/wine-11.23/dlls/wintrust/softpub.c)

## Повторная проверка после переноса

На macOS собраны и испытаны перенесённые `shdocvw` и RichEdit. Нативный обработчик принял обе синтетические схемы Autodesk и передал URI в выбранный префикс. Проверки выполнены без входа в аккаунт.

В отдельном префиксе `staging-11.23-ported-2027` повторили установку официальной сборки `27.0.4.412`. ODIS вернул 4005 / `0x8BAD0042` для Geospatial Coordinate Systems и инициировал откат. Файл `Revit.exe` отсутствует. Итоговая локальная сборка с перенесёнными библиотеками прошла пробы URL и RichEdit. Проба P7X по-прежнему фиксирует неподдерживаемый `WTD_CHOICE_BLOB`. [Сводка по переносу и сборке](wine-port.md)

## Проверка P7X и повторный запуск ODIS

Сборка для испытаний использует Wine Staging 11.23 от Gcenx. Модули WinTrust собраны для i686 и x86_64. Формат P7X, команды сборки и диагностическая проба описаны отдельно. [Проверка подписей ADIX](p7x.md)

В двух новых префиксах ODIS принял P7X и установил Geospatial Coordinate Systems. Установщик дошёл до применения реестра Autodesk Material Library 5 и Base Resolution Image Library 5. Оба пакета остановились с `4000`, поскольку `RegLoadAppKeyW` вернул недействительный дескриптор. По трассе ODIS открывает двоичный `Registry.dat` с доступом `KEY_READ (0x20019)`, параметрами 0 и зарезервированным аргументом 0. Следом `WriteAdIXRegistry` получил `0x80070006` при работе с корнем дерева. Модули Autodesk Shared Components также вернули ошибку 18 в первом прогоне. ODIS выполнил откат, `Revit.exe` после него отсутствовал. [Контракт RegLoadAppKeyW](https://learn.microsoft.com/en-us/windows/win32/api/winreg/nf-winreg-regloadappkeyw)

Проба `--odis-p7x` приняла все 47 уникальных P7X из официального дистрибутива `27.0.4.412` на каждой архитектуре, i686 и x86_64. На обеих архитектурах контроль с изменённой подписью отметки времени вернул `0x80096005`, с неверным заголовком `0x800B0003`, с изменённым подписанным содержимым `0x80096010`.

## Двоичный реестр ADIX и запуск Autodesk Licensing

В нативной сборке Wine 11.23 проба совпала с отдельным чтением hivex. В `Registry.dat` Autodesk Material Library обнаружено 6 ключей и 5 значений. В RealDWG — 2825 ключей и 4247 значений. Открытие корня на запись отклонено. Повреждённый hive вернул 1009, отсутствующий файл — 2.

Инициализация `SysWOW64` штатной секцией `Wow64Install` того же билда восстановила запуск 32-битных программ. После перехода SCM в сессию 0 повторный bootstrap сначала создавал несколько `services.exe`, которые использовали общий номер управляющего канала `ServiceCurrent`. Перенос регистрации глобального события готовности до создания процесса оставил один диспетчер в префиксе. [Сборка нативного Wine](native-wine.md)

После перезапуска префикса исходный `AdskLicensingService.exe` версии 16.1.0.14849 запустился дочерним процессом SCM. Два запроса `sc.exe query AdskLicensingService` вернули `STATE 4 RUNNING`. `AdskLicensingInstHelper.exe list` завершился с кодом 0 и вернул пустой список продуктов до завершения установки Revit. [Проверка состояния Autodesk Desktop Licensing Service](https://www.autodesk.com/support/technical/article/caas/sfdcarticles/sfdcarticles/How-to-check-the-status-of-Autodesk-Desktop-Licensing-Service.html)

В следующем запуске официального установщика с `--noupdate` ODIS сообщил успешную установку Autodesk Material Library 5, Base Resolution Image Library 5 и Autodesk Shared Components. Эти компоненты прерывали предыдущий прогон.

## Установка основного пакета и действия .NET Framework

После восстановления WoW64 и запуска одного SCM штатный ODIS установил пакеты Revit 2027, RealDWG, Autodesk Identity Manager и Edge WebView2. В префиксе появились `Revit.exe` и `DesktopMFC.dll`. Полный bundle затем откатился из-за ошибок последующих действий, поэтому наличие файлов в ходе прогона ещё не подтверждает завершённую установку.

Первый отказ в основном пакете пришёлся на `Revit_DictionaryPermissions.exe`. Wine зарегистрировал отсутствие Mono. В префикс установили Wine Mono 11.3.0 из официального MSI WineHQ с SHA-256 `df2dfc1665c2511882e7cabd56eafd0c0a3d94e5a7e86f969277f6c189d418d3` и выбрали профиль Windows 11 через `winecfg`. После этого оригинальные действия настройки словаря и атрибутов примеров загрузили CLR и запросили `System.Management.Automation, Version=3.0.0.0, PublicKeyToken=31bf3856ad364e35`. Проверенные варианты этой сборки с сервера Microsoft не прошли штатную проверку strong name в Mono GAC. [Требования Revit 2027](https://www.autodesk.com/support/technical/article/caas/sfdcarticles/sfdcarticles/System-requirements-for-Revit-2027-products.html), [назначение утилит Autodesk](https://www.autodesk.com.cn/support/technical/article/caas/sfdcarticles/sfdcarticles/CHS/Purpose-of-Revit-DictionaryPermissions-exe-and-Revit2027-SamplesAttributes-exe-in-Revit-2027-Deployments.html)

Из официальных пакетов Windows Management Framework 5.1 для Windows 7 и 8.1 восстановили одинаковую сборку `System.Management.Automation.dll`. SHA-256 `ccb182f04e0c3228ab1c354b9726433f987f9de6f371afc07d4548d5d1c4870e` совпадает с контрольной суммой файла в метаданных Microsoft. Штатный `gacutil -i` Wine Mono завершился с кодом 1 и ошибкой `Strong name cannot be verified for delay-signed assembly`. Утилиты установщика по-прежнему не могут загрузить Windows PowerShell. [Windows Management Framework](https://learn.microsoft.com/powershell/scripting/windows-powershell/wmf/setup/install-configure)

### Чтение языковых пакетов

Русский пакет `RCLERUS.adix` прошёл отдельную проверку P7X. При полной проверке оригинальным `msix.dll` из ODIS вызовы `CoCreateAppxFactory` и `CreateStreamOnFileUTF16` вернули `S_OK` для всех 15 языковых пакетов `RCLE*` из дистрибутива. `CreatePackageReader` вернул `S_OK` для 14 пакетов. Только `RCLERUS.adix` вернул `0x80070002` с сообщением `File described in blockmap not contained in OPC container`. Все 138 записей таблицы блоков русского пакета совпали с именами в исходном ZIP после декодирования. Какое имя SDK не смог сопоставить, пока не установлено. [Команды для повторной проверки](native-wine.md#проверить-чтение-пакета-adix)

### Состояние после отката

После завершения отката `Revit.exe` отсутствовал, а SCM сообщал, что `AdskLicensingService` не зарегистрирован. Повторная установка службы из исходного дистрибутива Autodesk вернула `STATE 4 RUNNING` и код службы 0. Единственный `services.exe` запустил исходный `AdskLicensingService.exe`. Штатная команда `AdskLicensingInstHelper.exe list` завершилась с кодом 0 и вернула `[]`. Вход Autodesk из Revit и запуск Revit остаются непроверенными.

## 25 декабря 2026

### Исправление чтения русского пакета

`RCLERUS.adix` содержит русские шаблоны и библиотеки Revit. Дистрибутив `27.0.4.412` также содержит ресурсы русской локали. При обычной установке Autodesk выбирает основной язык по региональным настройкам Windows. В Custom Install доступен параметр «Язык для запуска Revit». После установки официальный параметр `Revit.exe /language RUS` выбирает русский интерфейс. [Язык для Revit](https://help.autodesk.com/cloudhelp/2027/RUS/Revit-Installation/files/GUID-AD97DF47-9620-44DB-9956-0540056DAE39.htm), [параметр `/language`](https://help.autodesk.com/view/rvt/2027/enu/?guid=GUID-BD09C1B4-5520-475D-BE7E-773642EEBD6C)

MSIX SDK читает `AppxBlockMap.xml` через MSXML. При отказе Wine 11.23 передал ему имя `Метри��еская система, заголовок уровня.rft`. В исходном XML у буквы `ч` по смещению 126974 находятся корректные байты `D1 87`. Дефект MSXML разрезал многобайтовый символ при обработке очередного фрагмента. Перенесён коммит WineHQ `00bebd7f5468ef818b37493e61806140d99278fe`, собраны модули i386 и x86_64. [WineHQ #60943](https://bugs.winehq.org/show_bug.cgi?id=60943), [исходный патч Wine](https://github.com/wine-mirror/wine/commit/00bebd7f5468ef818b37493e61806140d99278fe)

После обновления `msxml3.dll` исходный `RCLERUS.adix` вернул `S_OK` при полной валидации `CreatePackageReader`. Все 15 пакетов `RCLE*` из поставки дали тот же результат. SHA-256 исходного русского пакета `217e82dcba78b7c017ce0eedafb1c7cd2208540b1dbfbaf8c68bd69b9dd5250f`. Служба Autodesk в исходном префиксе после проверки была в состоянии `RUNNING`.

### Microsoft .NET Framework и Windows PowerShell

SHA-256 подпись Microsoft и отметка времени установщика .NET Framework 4.8 из дистрибутива Revit прошли проверку Authenticode. В отдельном префиксе установщик вернул код 0. В обеих архитектурах появились `clr.dll` и `fusion.dll`, а ключ `NDP\v4\Full` показал `Release=528049`.

Проверены подпись каталога официального WMF 5.1 для Windows 8.1 и SHA-256 его манифеста `update.mum`. Штатный `wusa.exe` в профиле Windows 8.1 остановился на этапе предварительной проверки с `Assembly Microsoft.WSMan.Management not found`. Windows PowerShell 5.1 в этом префиксе не установлен. [Windows Management Framework](https://learn.microsoft.com/powershell/scripting/windows-powershell/wmf/setup/install-configure), [параметры WUSA](https://learn.microsoft.com/troubleshoot/windows-client/installing-updates-features-roles/command-line-switches-deploy-update-packages)


В полном прогоне с локалью Windows `ru-RU` ODIS сообщил `Installation of package: Essential RUS Content for Revit 2027 is successful`. При откате основной установки ODIS затем удалил и этот пакет. Журнал подтверждает установку русского содержимого через обычный Setup.

Исходный Microsoft CLR принял подпись `System.Management.Automation.dll`. Контрольное изменение одного байта в копии файла было отклонено с `0x8013141A`. Девять исходных сборок из WMF 5.1 прошли принудительную проверку strong name и штатную регистрацию через Microsoft Fusion. Оригинальные загрузчики `mscoree.dll` из опубликованного Microsoft .NET Framework 4 прошли проверку Authenticode вместе с отметками времени.

Управляемая проба в Microsoft .NET Framework показала CLR `4.0.30319.42000`, Windows PowerShell `5.1.14409.1005` и `System.Security.AccessControl.DirectorySecurity` от `Get-Acl`. Код выхода 0. Так подтверждена работа PowerShell внутри процесса .NET, необходимая действиям Autodesk. [Команды и состав компонентов](powershell.md)


### Полная установка и первый запуск на русском

Повторный `Setup.exe -q --noupdate` стартовал в профиле Windows 11 с локалью `ru-RU`. ODIS установил основной Revit, русские библиотеки `RCLERUS` и оба пакета, в которых запускаются `Revit_DictionaryPermissions.exe` и `Revit2027_SamplesAttributes.exe`. Эти пакеты получили `INSTALLED`. Bootstrap завершился с кодом 0. После него сохранились `Revit.exe`, каталог `ru-RU` и 96 шаблонов `.rft` в русской папке семейных шаблонов.

Autodesk Desktop Licensing Service был в состоянии `RUNNING`. Штатный `AdskLicensingInstHelper.exe list` вернул зарегистрированный продукт `RVT`, ключ продукта `829S1`, версию регистрации `2027.0.0.F`. Запуск `Revit.exe /language RUS` записал `Actual language code=RUS` и `License initialization complete`, затем дошёл до `manage licensing` и поднял Identity Manager и WebView2. Вход владельца аккаунта пока не подтверждён.


Первое окно управления лицензией в WebView2 103.0.1264.77 открылось пустым на macOS. В журнале Revit после `License initialization complete` последней записью остаётся `manage licensing`. После запуска с программной отрисовкой параметры `--disable-gpu`, `--disable-gpu-compositing`, `--disable-direct-composition` и `--disable-software-rasterizer` дошли до процесса WebView2. В этом прогоне ошибка `GL_INVALID_FRAMEBUFFER_OPERATION` отсутствовала, окно по-прежнему было пустым. [Параметры WebView2 для диагностики](https://learn.microsoft.com/en-us/microsoft-edge/webview2/concepts/webview-features-flags)

Мост Autodesk собран для `wine-11.23-winps`. Синтетическая ссылка `adskidmgr:` дошла до тестового получателя в указанной бутылке без изменений. Проверка только маршрутизации URI завершена. Сеанс Autodesk из Revit ещё не подтверждён.

Первичный архив скачан с серверов Autodesk. Системный журнал macOS показывает подключение Happ перед зафиксированным интервалом загрузки частей. При повторной проверке HTTPS серверы официальных загрузок Autodesk и Microsoft маршрутизировались через интерфейс VPN. Повторный Setup запускался из ранее распакованного архива с `--noupdate`. Сеть для входа Autodesk проверяется отдельно от установки.

### Чёрное окно лицензирования и проверка WebView2

Проверка экрана пользователем дважды подтвердила пустое окно за заставкой Revit. Сначала работал WebView2 103.0.1264.77 из комплекта Revit. Затем официальный подписанный установщик Evergreen установил WebView2 159.0.4402.78, и при повторном запуске Revit использовал его. Журнал снова остановился на `manage licensing`. В той же бутылке штатный Autodesk Access запустился по пути из его ярлыка, и пользователь увидел такое же пустое окно. [Документация Microsoft по WebView2 Evergreen](https://learn.microsoft.com/en-us/microsoft-edge/webview2/concepts/distribution), [рекомендации Autodesk при пустом диалоге](https://help.autodesk.com/view/RVT/2025/ENU/?caas=caas%2Fsfdcarticles%2Fsfdcarticles%2FBlank-Sign-In-dialog-when-launching-an-Autodesk-software.html)

Установщик Autodesk Identity Manager 1.21.2.2 прошёл проверку подписи Autodesk и отметки времени. Обновление командой Autodesk `-q` откатилось после ошибки MSI 1603 в пакете `CER`. После отката осталась версия Identity Manager 1.17.0.4. [Обновление Identity Manager](https://www.autodesk.com/support/technical/article/caas/tsarticles/ts/7zbgTemIhA3ltRs4eACL0g.html), [команда установки](https://help.autodesk.com/view/ACD/2024/ENU/?caas=caas%2Fsfdcarticles%2Fsfdcarticles%2FHow-to-deploy-Identity-Manager-batch-silently.html)

Локальная тестовая страница WebView2 159 прочитала DOM в Wine, однако `CapturePreviewAsync` завершился по тайм-ауту без кадра. В трассировке видны запрос `D3D_DRIVER_TYPE_WARP` и вызов `DCompositionCreateDevice`. Эта функция в сборке RevitMac на базе обычного Wine 11.23 возвращает `0x80004001` (`E_NOTIMPL`). Отдельная проба вернула тот же результат на Highball с DXMT, хотя устройство Direct3D там создаётся. В готовой сборке Gcenx Wine Staging 11.23 вызовы `DCompositionCreateDevice` и `CreateVisual` прошли. WebView2 159 в этом движке дошёл до `SetContent`, где Direct2D вернул `0x80004005`. Такое поведение описано в баге Wine на Apple Silicon. [Wine Staging DirectComposition](https://github.com/wine-staging/wine-staging/tree/9fbb624cd3dccb18237d7069a3ddb638aadaaa73/patches/dcomp-DCompositionCreateDevice2), [Wine #58921](https://list.winehq.org/hyperkitty/list/wine-bugs%40list.winehq.org/message/N5MS6ABMYAAG7XZRU62F7XIF4Z4GK3VX/)

В копии Gcenx с DXMT 0.80 проба создала устройство Direct3D уровня 11.0 и объект DirectComposition. WebView2 159 по-прежнему не вернул кадр. WebView2 103 из комплекта Revit вернул PNG 300×150 в исходном движке RevitMac и в копии Gcenx с DXMT. Это результат для локальной страницы и API захвата кадра. Вход Autodesk и отображение 3D-модели проверяются в самом Revit. [Проба DirectComposition](../probes/dcomp.cpp), [проба WebView2](../probes/webview2-render.cs), [релиз DXMT 0.80](https://github.com/3Shain/dxmt/releases/tag/v0.80)

### Вход Autodesk и запуск главного окна

В основном префиксе `wine-11.23-winps` исходный Wine RevitMac с DXMT 0.80 прошёл пробу Direct3D 11.1. Выделение текстур с 8× MSAA, resolve и чтение вернули ожидаемый зелёный пиксель. Служба `AdskLicensingService` оставалась в состоянии `RUNNING`. В диагностическом клоне с Wine Staging служба вернула `STOPPED`. Этот экземпляр затем закрыт. [Проба Direct3D 11](../probes/d3d11.c)

Запуск Revit с DXMT и штатным WebView2 103 открыл страницу входа Autodesk в браузере macOS. Пользователь вошёл своим аккаунтом. macOS первоначально связывала `adskidmgr:` и `adsk.idmgr:` с установленным Identity Manager для Mac. На время теста оба протокола были связаны с `RevitMac Sign-In.app`, собранным для `wine-11.23-winps`. После повторной попытки со страницы Autodesk исходный Windows Identity Manager принял возврат в той же бутылке. В журнале Revit в 02:05:40 появились `License Update: (reason=1)` и `License mode: User`. Прежние ассоциации macOS восстановлены и проверены.

После входа появилось главное окно Revit с лентой. Журнал указал адаптер Apple M5 Pro, `DEVICE="DX11"`, `Current Mode in Options: DirectX Hardware` и `canUseHardware: YES`. При открытии браузера моделей `ID_REVIT_MODEL_BROWSER_OPEN` приложение получило исключение CLR `0xe0434352`. После сбоя Autodesk CER сообщил, что не нашёл `cer_dialog.exe`. Рабочее открытие модели пока не подтверждено.

Проверка WinHTTP из установленной бутылки без учётных данных получила HTTPS 200 от `accounts.autodesk.com` и `signin.autodesk.com`. Для `native.auth.autodesk.com` вернулся код DNS `12007`. Успешный вход в браузере и подтверждение лицензии в Revit состоялись при этой конфигурации. [Список доменов Autodesk Identity Manager](https://www.autodesk.com/support/technical/article/caas/tsarticles/ts/2GO1P1KDIaLATbYJwgByp6.html)

При следующем запуске в том же префиксе, уже после восстановления обработчиков macOS, в 02:09:34 снова записаны `License Update: (reason=1)` и `License mode: User`. Запроса повторного браузерного входа не было. Классический Home включён официальной настройкой `[Misc] UseUDAHomeAsDefault=0` с резервной копией `Revit.ini`. При этом запуске тот же вызов `ID_REVIT_MODEL_BROWSER_OPEN` завершился исключением CLR `0xe0434352`. [Настройка классического Home](https://www.autodesk.com/support/technical/article/caas/sfdcarticles/sfdcarticles/new-revit-home-shows-only-some-forma-projects-after-a-hub-move-or-merge.html)

В следующем одиночном запуске процесс получил путь к копии `Snowdon Towers Sample HVAC.rvt` из поставки. Лицензия снова подтвердилась. Пользователь увидел русскую строку состояния «Режим ожидания» и дважды вызвал диалог «Открыть» с панели быстрого доступа. Подписи на ленте при этом отсутствовали. При вызове браузера моделей `ID_REVIT_MODEL_BROWSER` снова зарегистрировано исключение CLR `0xe0434352`. Журнал не зафиксировал загрузку образца. Отображение и редактирование модели, 3D и Revit Server остаются без подтверждения.

### Текст интерфейса и открытие штатного примера

В Wine RevitMac модуль `win32u.so` был собран с FreeType, а Unix-модуль `dwrite.so` использовал заглушки FreeType. Поэтому WPF находил семейства Tahoma, Arial и Artifakt Element и рисовал цветные элементы, а маски глифов оставались пустыми. Принудительная программная отрисовка WPF дала тот же результат. Проба DirectWrite на установленных шрифтах получила `0x80004005`.

После пересборки `dwrite.so` с той же библиотекой FreeType проба DirectWrite вернула маски кириллической «Л» для Tahoma, Arial, Microsoft Sans Serif и Artifakt Element. У Tahoma маска содержала 384 ненулевых значения, а контрольная строка WPF заняла 1238 пикселей текста вместо нуля. Сборка теперь включает оба Unix-модуля для растеризации шрифтов. [Проба DirectWrite](../probes/dwrite-glyph.cpp), [сборка Wine](native-wine.md)

После исправления Revit подтвердил сохранённую пользовательскую лицензию и по журналу открыл официальный `Pacific Continental Residence Sample.rvt`. Активировался лист `A0.0 - Cover Sheet`. Сохранение образца не запускалось. На этапе отрисовки листа с DXMT 0.80 появились предупреждения `Unable to create D2D render target` и `Could not obtain ID2D1RenderTarget`. Активация 3D в этом прогоне не зафиксирована. [Открытие файлов Revit](https://help.autodesk.com/view/RVT/2027/ENU/?guid=GUID-E7EB9EDD-4167-4F64-9688-D7E7B7934806)

### Лента и совместимость с DXMT 0.81

Отображение подписей ленты подтверждено в самом Revit. Отдельная проба DXMT 0.80 воспроизвела отказ Direct2D. Запрос интерфейса `IDXGISurface` к текстуре Direct3D 11 вернул `0x80004002`. С той же сборкой Wine и DXMT 0.81 запрос прошёл, Direct2D нарисовал на текстуре контрольный цвет, чтение вернуло пиксель `BGRA(0, 255, 0, 255)`. В 0.81 включена поддержка DXGI-поверхностей, отсутствовавшая в 0.80. [Проба Direct2D](../probes/d2d-interop.cpp), [изменения DXMT](https://github.com/3Shain/dxmt/pull/222)

При повторном открытии Pacific Continental Residence с DXMT 0.81 Revit снова активировал лист `A0.0 - Cover Sheet`. Предупреждение о создании поверхности Direct2D исчезло. В журнале осталась строка `Custom effect failed to load`. В этом запуске рабочий 3D-вид не подтверждён.

При обычном запуске в той же бутылке Revit подтвердил лицензию, выполнил `ID_REVIT_MODEL_BROWSER_OPEN` и перешёл в обычный цикл обработки событий. Прежнего аварийного завершения на этой команде не было. Снимок экрана подтвердил, что клиентская область «Главной» остаётся серой. В этом запуске был загружен WebView2 103.0.1264.77. Причина пустого содержимого ещё требует проверки.

### Вывод кадров DXMT и зависание Wine

Проба с окном Direct3D 11 воспроизвела отказ создания Metal-представления. DXMT не находил функции оконного драйвера Wine. После экспорта `macdrv_functions` DXMT 0.81 создал цепочки кадров для обычного и вложенного окна. Два вызова `Present` в каждом окне вернули `S_OK`. [Проба DXGI](../probes/dxgi-present.cpp), [патч драйвера](../patches/wine-11.23-dxmt-window.patch)

При открытии образца `wineserver` занял почти целое ядро и перестал отвечать на запросы окна. В стеке повторялись `get_window_list` и `get_next_window`. После проверки принадлежности окна к списку Z-порядка и перезапуска той же бутылки Revit подтвердил пользовательскую лицензию, отрисовал `A0.0 - Cover Sheet` и продолжил обрабатывать команды интерфейса. [Патч сервера](../patches/wine-11.23-window-z-order.patch), [WineHQ #60349](https://list.winehq.org/hyperkitty/list/wine-bugs%40list.winehq.org/thread/6YORUCVE3R4DX74I2KHJQI6FLK7K2SVT/)

### 3D и панели в Pacific Continental Residence

Штатный `Pacific Continental Residence Sample.rvt` открылся. `Document.ExportImage` создал PNG вида `{3D}` размером 1200×843. На кадре видны здания, рельеф и растительность. Экспорт выполнен из локальной копии образца без сохранения изменений в модель. [Событие DocumentOpened](https://help.autodesk.com/cloudhelp/2027/ENU/Revit-API-MainReference/files/html/b9415c2d-442e-f61d-aafa-de31cce7959b.htm)

Первое переключение на `{3D}` оборвалось на вызове отсутствующей `SetDialogControlDpiChangeBehavior`. После замены аварийного выхода на штатный отказ User32 Revit вернул `ViewActivated: Succeeded`, выполнил `ZoomToFit` и зарегистрировал прокрутку. Геометрия на снимке активного 3D-вида отсутствует. Пользователь также наблюдал исчезновение содержимого титульного листа после работы с 3D. Отмена инструмента через Escape пока требует проверки. [Патч User32](../patches/wine-11.23-dialog-control-dpi.patch)

Панель «Свойства» показала параметры листа, 3D-вида и выбранного элемента. Содержимое диспетчера проекта и панели Autodesk Assistant осталось пустым. При отдельной проверке «Главная» тоже открылась с серой областью. Autodesk описывает тот же симптом для диспетчера и домашней страницы при проблемах с WebView2. [Материал Autodesk](https://www.autodesk.com/support/technical/article/caas/sfdcarticles/sfdcarticles/The-project-browser-and-the-home-page-are-blank-in-Revit.html)

Revit показывал `0`, `1` и `r` на кнопках окна, а крестики вкладок выглядели как `r`. Проба подтвердила отсутствие Marlett в исходной коллекции DirectWrite. В префикс добавлен `fonts/marlett.ttf` из Wine 11.23 с регистрацией `Marlett (TrueType)` в системном разделе шрифтов. Повторная проба DirectWrite обнаружила семейство. Отображение значков после перезапуска Revit ещё предстоит проверить. В открытом окне по-прежнему использовалась рамка Revit.

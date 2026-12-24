# Windows PowerShell для Revit 2027

`Revit_DictionaryPermissions.exe` и `Revit2027_SamplesAttributes.exe` запускают управляемый Windows PowerShell через сборку `System.Management.Automation` версии `3.0.0.0`. Для этого в испытании использованы подлинный Microsoft .NET Framework 4.8 и компоненты Windows PowerShell 5.1. [Windows PowerShell Host Quickstart](https://learn.microsoft.com/powershell/scripting/developer/hosting/windows-powershell-host-quickstart)

## Подготовить CLR

1. В отдельной бутылке Wine с обоими разрядами запустите официальный `3rdParty/dotNetFramework/48/dotNetFx48_Full_x86_x64.exe /q /norestart` из дистрибутива Revit. В испытании для этого использовался профиль Windows 7. Установщик вернул 0, а ключ `HKLM\Software\Microsoft\NET Framework Setup\NDP\v4\Full` получил `Release=528049`.
2. Возьмите загрузчики `mscoree.dll` из официального `dotNetFx40_Full_x86_x64.exe` с SHA-256 `65e064258f2e418816b304f646ff9e87af101e4c9552ab064bb74d281c38659f`. Внутри `netfx_Core.mzz` находятся `_003_mscoree_dll_amd64` и `_003_mscoree_dll_x86`. Проверьте подписи обоих файлов и установщика вместе с отметками времени. Установите `amd64` как `drive_c/windows/system32/mscoree.dll` и `x86` как `drive_c/windows/syswow64/mscoree.dll` в этой бутылке. [Официальный .NET Framework 4](https://www.microsoft.com/en-us/download/details.aspx?id=17718), [официальный .NET Framework 4.8](https://dotnet.microsoft.com/en-us/download/dotnet-framework/net48)
3. Выберите `native` для `mscoree` в `HKCU\Software\Wine\DllOverrides`. В двух представлениях `HKLM\Software\Microsoft\.NETFramework` укажите `InstallRoot` в `C:\windows\Microsoft.NET\Framework64\` для x64 и `C:\windows\Microsoft.NET\Framework\` для x86. Перед Revit Setup выберите профиль Windows 11.

## Подготовить сборки PowerShell

В испытании использованы [Windows Management Framework 5.1 для Windows 8.1 и Windows 7](https://learn.microsoft.com/powershell/scripting/windows-powershell/wmf/setup/install-configure) и их оригинальные CAB. В CAB с индексом `_manifest_.cix.xml` восстановите файлы из дельт PA30 с учётом базового файла `Delta/Basis`. Сверьте SHA-256 каждого восстановленного файла по полю `Hash`. Для чтения этого формата доступны [декодер trex](https://github.com/tinyrange/trex/tree/6b527388eb11/windows/msdelta) и [пример разбора индекса WMF](https://github.com/Exon833/Autodesk-Revit-Wine/blob/83d853360f55a067c3e945ee0792ddad254783bc/backend/tools/wmfextract.cs).

Из WMF для Windows 8.1 нужны `System.Management.Automation.dll`, `Microsoft.PowerShell.Commands.Diagnostics.dll`, `Microsoft.PowerShell.Commands.Management.dll`, `Microsoft.PowerShell.Commands.Utility.dll`, `Microsoft.PowerShell.ConsoleHost.dll`, `Microsoft.PowerShell.Security.dll`, `Microsoft.WSMan.Management.dll` и `Microsoft.WSMan.Runtime.dll`. `Microsoft.Management.Infrastructure.dll` взят из WMF для Windows 7.

Подготовьте каталог `WindowsPowerShell\v1.0` в `system32` и `syswow64` бутылки. Файлы `*.ps1xml` из компонентов `microsoft-windows-powershell` и `microsoft.windows.powershell.v3.common` относятся к корню каталога. Манифесты модулей `*.psd1` относятся к подкаталогам `Modules\<имя-модуля>`. В испытании форматы и манифесты взяты из пакета для Windows 7 и дополнены версиями `types.ps1xml` и `typesv3.ps1xml` для Windows 8.1.

Проба регистрации загружает `clr.dll` и `fusion.dll` из `Framework64\v4.0.30319`. Она передаёт каждый файл в `IAssemblyCache::InstallAssembly` только после положительной принудительной проверки strong name этим CLR. Укажите пути к девяти исходным DLL в формате Windows. [Microsoft Fusion](https://learn.microsoft.com/en-us/dotnet/framework/unmanaged-api/fusion/iassemblycache-installassembly-method)

```bash
export REVITMAC_NATIVE_PREFIX=wine-11.23-winps
x86_64-w64-mingw32-clang -std=c11 -Wall -Wextra -Werror -municode \
  probes/install-verified-gac.c -o local/install-verified-gac.exe
./scripts/wine-run.sh revitmac-native "$PWD/local/install-verified-gac.exe" \
  'Z:\path\to\System.Management.Automation.dll'
```

Для проверки скомпилируйте `probes/powershell-host.cs` установленным `csc.exe`. Укажите ссылки на `mscorlib.dll`, `System.dll`, `System.Core.dll` и исходный `System.Management.Automation.dll`. Проба вызывает PowerShell так же, как это делает управляемое действие установщика. Критерий проверки — версия `5.1.14409.1005`, результат `System.Security.AccessControl.DirectorySecurity` от `Get-Acl` и код 0.


## Запустить установку на русском

В тестовой бутылке выставлены `LocaleName=ru-RU` и `Locale=00000419` в `HKCU\Control Panel\International`. Среда Wine запущена с `LC_ALL=ru_RU.UTF-8`. ODIS подтвердил `OS-Locale : ru-RU`. Запуск из локальной поставки оставляет на месте все языковые пакеты по умолчанию.

```bash
export REVITMAC_NATIVE_PREFIX=wine-11.23-winps
export LC_ALL=ru_RU.UTF-8
./scripts/install-revit-2027.sh revitmac-native local/media/revit-2027 --noupdate
./scripts/wine-run.sh revitmac-native 'C:\Program Files\Autodesk\Revit 2027\Revit.exe' /language RUS
```

Для возврата из браузера в эту бутылку соберите обработчик входа с тем же `REVITMAC_NATIVE_PREFIX`. Он передаёт исходный URI запущенному из неё Autodesk Identity Manager. [Обработчик входа](wine-port.md)

# Revit под Wine на Apple Silicon

## Результаты, опубликованные другими

| Источник | Что подтверждает |
| --- | --- |
| [Exon833/Autodesk-Revit-Wine, 83d8533](https://github.com/Exon833/Autodesk-Revit-Wine/tree/83d853360f55a067c3e945ee0792ddad254783bc) | Автор сообщает о запуске Revit 2027 и входе Autodesk под Linux через модифицированный Wine Staging 11.23. Опубликованы изображения интерфейса и заметки о проверках открытия, правки, сохранения и экспорта. |
| [Ограничения Linux-сборки](https://github.com/Exon833/Autodesk-Revit-Wine/blob/83d853360f55a067c3e945ee0792ddad254783bc/known_limitations.txt) | На Linux для отрисовки видов потребовался DXVK. Автор описывает отдельные проблемы WebView2, мерцания, текста, печати и Steel Connections. |
| [cryinkfly/Autodesk-Revit-for-Linux](https://github.com/cryinkfly/Autodesk-Revit-for-Linux) | Архивный эксперимент. В README описаны сбои установки, включая 1603. |
| [CodeWeavers, Revit 2024](https://www.codeweavers.com/compatibility/crossover/autodesk-revit-2024) | Карточка без результата на Mac. Запись по Linux относится к CrossOver 24.0.4 и сообщает об ошибке установки. |
| [Autodesk, Revit на Mac](https://www.autodesk.com/support/technical/article/caas/sfdcarticles/sfdcarticles/Autodesk-Revit-2017-on-Mac-OS-X.html) | В документации Autodesk описан запуск через виртуализированную Windows. Подтверждённый результат этой инструкции относится к Windows. |

Linux-сборка использует ELF, glibc, X11/XWayland и графический стек Linux. Для macOS сравниваем имеющийся движок Highball и [сборку Wine Staging 11.23 от Gcenx](https://github.com/Gcenx/macOS_Wine_builds/releases/tag/11.23). На Mac DXMT уже прошёл диагностическую пробу Direct3D 11 на Highball. Тесты и наблюдения из Linux помогают определить следующие проверки. Их результаты для macOS требуется подтвердить заново.

## Установка и лицензия

- Первый эксперимент проводится на базовой поставке Revit 2027, той же основной версии, что и в отчёте Exon833. Нужны части `RVT_2027_NA_win_db_001_002.exe` и `RVT_2027_NA_win_db_002_002.7z`. Отдельный пакет `Revit_2027_0_1.exe` устанавливает обновление поверх базовой поставки, что подтверждено его `setup.xml`. Для скачивания через аккаунт Autodesk доступен способ Direct Download. [Раздача Autodesk](https://forums.autodesk.com/t5/installation-licensing-forum/2027-product-download-links/m-p/14083016) · [Direct Download](https://www.autodesk.com/support/technical/article/caas/sfdcarticles/sfdcarticles/How-to-get-a-direct-download-link-rather-than-web-install-file-for-Autodesk-software.html)
- Проверяем отдельно Autodesk ODIS, Autodesk Desktop Licensing Service и Autodesk Identity Manager. При наличии окна входа владелец аккаунта проходит его в браузере и возвращается в Revit. Нужны фактическая лицензия программы, загрузка модели и повторный запуск с сохранённой сессией. Microsoft WebView2 и возврат из браузера имеют самостоятельные проверки. [Диагностика входа Autodesk](https://www.autodesk.com/support/technical/article/caas/tsarticles/ts/4ngKX13DPuGGYfKp7rnGzx.html)
- Полный пакет Revit 2027 содержит .NET Desktop 10.0.0, .NET Framework 4.8, Microsoft Edge WebView2, Autodesk Identity Manager и Autodesk Desktop Licensing Service. Официальный Windows-установщик .NET Desktop 10.0.0 проверен в отдельных диагностических префиксах Wine Staging и Highball. [Пакеты .NET от Microsoft](https://dotnet.microsoft.com/en-us/download/dotnet/10.0)
- План графических проб начинается с обычного окна 3D и сравнением доступных рендереров. Accelerated Graphics проверяется отдельной пробой после стабильного обычного вида. В FAQ Autodesk для Accelerated Graphics указан минимум DirectX 11. [FAQ Autodesk](https://help.autodesk.com/cloudhelp/2027/ENU/Revit-DocumentPresent/files/GUID-1514E319-7DAB-422E-9BA3-142D135B5EBB.htm)

В Revit 2027 Autodesk убрала встроенный Viewer Mode. Проверка вида в выбранном выпуске проводится после штатного входа Autodesk. [Изменение в Revit 2027](https://help.autodesk.com/cloudhelp/2027/ENU/Revit-WhatsNew/files/GUID-2D1C3667-B5F0-4243-B050-DBD9D7CFAC65.htm)

## Revit Server

Поздний этап. Требуются основной выпуск Revit Server, адрес тестового Host или Accelerator и разрешённый доступ к тестовой центральной модели. Настройка клиента использует `C:\ProgramData\Autodesk\Revit Server 2027\Config\RSN.ini` с именами или IP-адресами Host. При необходимости указывается совместимый Accelerator. [Расположение RSN.ini](https://www.autodesk.com/support/technical/article/caas/sfdcarticles/sfdcarticles/When-clicking-on-Revit-Server-Network-icon-while-open-or-save-project-Revit-Server-will-not-show-up-in-the-list-in-Revit.html) После проверки имени и маршрута клиент должен показать список серверных моделей, открыть тестовую модель и выполнить синхронизацию с центральной. Для рабочего проекта подбирается клиент той же основной версии. [Установка Revit Server](https://help.autodesk.com/cloudhelp/2027/ENU/Revit-Installation/files/GUID-9EA4C532-2029-4B2E-BBE5-4E18A66ECC79.htm) · [RSN.ini](https://www.autodesk.com/support/technical/article/caas/sfdcarticles/sfdcarticles/What-is-the-correct-format-of-an-RSN-ini-file-in-a-Revit-Server.html)

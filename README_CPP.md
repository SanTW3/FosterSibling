# FuhPuh: C++ gameplay

Основная карта: `/Game/RetroPrototype/Maps/L_Prototype`. Открыть `FuhPuh.uproject`, затем Play. Управление: WASD, мышь, E — взаимодействие/закрытие записки, R — перезапуск текущего уровня, Space — прыжок, Esc — выход. Для ввода в Play щёлкните в игровом окне.

## Где находится логика

`Source/FuhPuh/RetroGameplay.h` содержит доступные редактору классы и параметры; реализация — `RetroGameplay.cpp`.

- `RetroCharacter`: постоянная камера от первого лица, тонкие руки в рукавах, скрытые в покое и при ходьбе, с жестами взаимодействия, движение и созданный в C++ Enhanced Input mapping context.
- `RetroPlayerController`: привязки E/R/Esc, вызов взаимодействия и перезагрузка уровня.
- `RetroPuzzleDirector`: проверка лучом, состояния записки/рычагов, открытие ворот, отложенное событие и финал.
- `RetroInteractionComponent`: компонент интерактивного объекта. Director добавляет его указанным объектам при запуске; его также можно добавить вручную в редакторе.
- `RetroHUD`: интерфейс через Canvas.
- `RetroGameMode`: выбор нативных классов персонажа, контроллера и HUD.

В Outliner выберите **Prototype Director (C++)**. В Details доступны ссылки на Note, Lever Sun/Moon/Eye, Door, Apparition; дальность взаимодействия, смещение/скорость двери, задержка звука и координата выхода. В режиме Play там же видны состояния загадки. Сами меши, материалы и свет редактируются как прежде.

Blueprint-подклассы можно создавать от нативных классов для настройки параметров. Старые `BP_PrototypeDirector`, `BP_PrototypeHUD`, `BP_PrototypeGameMode` и шаблон FirstPerson сохранены, но основная карта использует C++ GameMode и Director. Старые карты `Tests/L_Automation` и `Tests/L_InputCheck` проверяют прежние Blueprint-классы; для C++ используйте тест ниже.

## Сборка и проверка

Сборка редактора из PowerShell (редактор предварительно закрыть):

```powershell
& 'C:\Program Files\Epic Games\UE_5.8\Engine\Build\BatchFiles\Build.bat' FuhPuhEditor Win64 Development '-Project=C:\Users\rapos\Documents\Unreal Projects\FuhPuh 5.8\FuhPuh.uproject' -WaitMutex -NoHotReloadFromIDE
```

Для игровой цели замените `FuhPuhEditor` на `FuhPuh`. Сборка цели не заменяет упаковку контента через Package Project.

Интеграционный тест (в отдельном процессе, сам завершится):

```powershell
& 'C:\Program Files\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor-Cmd.exe' 'C:\Users\rapos\Documents\Unreal Projects\FuhPuh 5.8\FuhPuh.uproject' /Game/RetroPrototype/Maps/L_Prototype -game -RetroSmokeTest -unattended -nullrhi '-abslog=C:\Rendevouz\NativeMigration\smoke_test.log'
```

Тест подаёт события клавиш в PlayerController, проверяет движение, дальность, открытие/закрытие записки, блокировку/возврат управления, неправильную и правильную комбинации, анимацию ворот, событие, финал и два перезапуска через R. Успех: `RETRO_TEST ALL PASSED`, код выхода 0. В обычной игре и Shipping тест не запускается.

Не запускайте старый `build_prototype.py` поверх текущей карты: он пересоздаёт уровень. Резервная копия перед миграцией хранится в `Saved/BeforeCppMigration_<дата_время>`.

## Лес и руки

После ворот пещера выходит на лесную тропу с лёгким туманом. Автоматический финал отключён: лес можно исследовать свободно. Исходники и настройка окружения: ArtSource/Forest/README_FOREST.md. Актуальные руки и текстура рукавов: ArtSource/SleeveArms/README_SLEEVE_ARMS.md.

# Техническая архитектура

Проверено по текстовым исходникам и конфигурации 28 ноября 2026. Наличие кода/настроек отделено от результата конкретного запуска: актуальные подтверждения сборки и MCP должны сопровождаться логами.

## Проект и каталоги

- Активный `.uproject`: `C:/Users/rapos/Documents/Unreal Projects/FuhPuh 5.8 5.9/FuhPuh.uproject`.
- `EngineAssociation=5.9`; установленный `Engine/Build/Build.version` — **5.9.0**, changelist `61469031`. Движок `C:/Users/rapos/Epic Games/UE_5.9`.
- Один Runtime-модуль `FuhPuh`; цели `FuhPuh` (Game) и `FuhPuhEditor` (Editor).
- `Source/FuhPuh/RetroGameplay.h/.cpp` — рабочие классы; `RetroSmokeTest.h/.cpp` — интеграционный сценарий.
- `Content/RetroPrototype/` — `Audio`, `Core`, `Forest`, `ForestLife`, `Hero`, `Maps`, `Materials`, `Tests`, `Textures`.
- `Content/FirstPerson`, `Input`, `Characters`, `LevelPrototyping` и прежние Blueprint-ассеты сохранены. Не удалять как «лишние» по одному имени папки.
- `ArtSource/` хранит Blender/FBX, текстуры и исторические генераторы. `Scripts/` — операционная автоматизация; `Docs/` — постоянный контекст.

Основная карта и карта запуска редактора: `/Game/RetroPrototype/Maps/L_Prototype`. Глобальный GameMode: `/Script/FuhPuh.RetroGameMode`; используется стандартный `Engine.GameInstance`.

## Текущие зависимости

`FuhPuh.Build.cs`: `Core`, `CoreUObject`, `Engine`, `InputCore`, `EnhancedInput`. Дополнительного Editor-модуля игры нет.

В `.uproject` включены `ModelingToolsEditorMode` (Editor), `GameplayStateTree`, `EnhancedInput`, `ModelContextProtocol`, `AllToolsets`. C++ игровой логики StateTree не обнаружено. Плагины MCP включены в описании проекта; фактическое подключение, список доступных инструментов и результат чтения редактора фиксируются отдельно в [MCP_SETUP](MCP_SETUP.md).

## Ответственность классов

| Класс | Фактическая ответственность |
|---|---|
| `ARetroGameMode` | Назначает Character, Controller и HUD; в не-Shipping режиме создаёт smoke-актор по `-RetroSmokeTest` |
| `ARetroCharacter` | Capsule/CharacterMovement, фиксированная FP-камера, Enhanced Input движения/обзора, прыжок, два меша рук и краткие жесты |
| `ARetroPlayerController` | GameOnly input, привязки E/R/Esc, перезапуск уровня; установка двух параметров ретро-рендера |
| `URetroInteractionComponent` | `Kind` и ссылка на Director; перенаправляет `Interact()` в обработчик загадки |
| `ARetroPuzzleDirector` | Ссылки на интерактивные акторы, trace, состояние записки/рычагов/ворот, таймер события, подсказки и необязательный финал |
| `ARetroHUD` | Отрисовка текста, прицела, записки и финального экрана через Canvas |
| `ARetroSmokeTest` | Ввод клавиш, проверки состояния/коллизий и перезапуски; завершение процесса с результатом |

Поток взаимодействия: `E` → Controller → первый найденный Director → trace из камеры по `ECC_Visibility` → компонент на акторе или его attach-parent → `HandleInteraction(Kind)`. Это компонентный контракт конкретного прототипа, а не уже созданный универсальный `BPI_Interactable` из старого концепта.

Director добавляет/настраивает компоненты при `BeginPlay`. Ссылки на Note, LeverSun/Moon/Eye, Door, Apparition назначаются экземпляру в карте. Игра рассчитана на локального игрока 0 и один Director. Сетевой репликации нет.

## C++ и Blueprint

Текущие механики живут в C++; классы и параметры открыты редактору через reflection. Blueprint-подклассы подходят для настройки параметров, эффектов и сценарной композиции. Не копировать механики в параллельную Blueprint-реализацию без причины.

По отдельному запросу новые повторно используемые системы могут стать Actor Components/Interfaces с делегатами. Не создавать заранее менеджеры инвентаря, сохранений или универсальную иерархию: этих задач сейчас нет. Текущий компактный Director допустим для одной загадки; выделение частей оправдано реальным вторым применением.

Tick сейчас используется у Character для жеста и у Director для двери, подсказки и проверки координаты. Хоррор-событие использует таймер; при `EndPlay` он очищается, управление запиской освобождается. Общая рекомендация использовать события не означает, что текущий Tick уже устранён.

## Рендер и содержимое

`DefaultEngine.ini` задаёт Windows DX12/SM6, Lumen, virtual shadows, Nanite, mesh distance fields; также включены настройки ray tracing. Наличие флага не доказывает фактическую стоимость или поддержку конкретным GPU. Motion Blur и AA отключены. Controller при запуске локального игрока задаёт `r.ScreenPercentage 80` и `r.AntiAliasingMethod 0`, переопределяя часть проектных значений.

Управление построено смешанно: движение и мышь — созданный в C++ Enhanced Input mapping context; E/R/Esc/Space — `BindKey`. UI — Canvas, не UMG; тексты сейчас английские `FString/TEXT` прямо в исходнике.

Геометрия и материалы леса описаны в `ArtSource/ForestLife/README.md`. Активные руки — `Hero/SM_StickArmRight` и `SM_StickArmLeft`, исходник `ArtSource/SleeveArms/StickSleeveArms.blend`. Полый вход — `ArtSource/OrganicEntry`; геометрию прохода и коллизию нельзя заменять сплошной convex-оболочкой, перекрывающей отверстие.

## Проверки и изменения

Сборка Editor не заменяет cook/package игры. Native smoke — отдельный игровой процесс с `-RetroSmokeTest`; это не зарегистрированный набор Unreal Automation Framework. Старые карты `Tests/L_Automation` и `L_InputCheck` относятся к прежним Blueprint-классам. Полный порядок и роль визуальной проверки: [WORKFLOW](WORKFLOW.md).

Бинарные ассеты изменяются через редактор/API. Для отражаемого C++ закрывать редактор и собирать обычным UBT, для командлетов сохранения освобождать файлы карты. Исторические генераторы не являются миграциями с гарантированной повторяемостью. Подробности ограничений: [KNOWN_ISSUES](KNOWN_ISSUES.md).

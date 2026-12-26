# Отчёт настройки AI-разработки

Дата: **28 ноября 2026**, Windows 11 Pro, UE **5.8.4**. Активный проект — `FuhPuh 5.8`; основной игровой код и бинарные ассеты в рамках этой задачи не переписывались.

## Что установлено

- Компактный корневой `AGENTS.md`; семь документов `Docs/GDD`, `ARCHITECTURE`, `ROADMAP`, `SYSTEMS`, `WORKFLOW`, `MCP_SETUP`, `KNOWN_ISSUES` и этот отчёт.
- `Scripts/Build.ps1`, `Test.ps1`, `Logs.ps1`, `ValidateAssets.ps1`, `ValidateBlueprints.ps1`, `Package.ps1`, `ProbeMCP.ps1`; общие функции `Common.ps1` и Unreal Python `ValidateProject.py`.
- Семь навыков в `.agents/skills`: `ue-gameplay`, `ue-blueprint`, `ue-debug`, `ue-build-test`, `ue-level-design`, `ue-optimization`, `ue-review`. Формат всех семи прошёл официальный `quick_validate.py`.
- Git инициализирован на `main`, Git LFS настроен локально; `.gitignore` исключает генерируемые данные и локальные секреты, `.gitattributes` назначает LFS бинарным ассетам и lockable для UE/Blender. Коммитов, staging и push нет; удалённый репозиторий не добавлялся. `Plugins/.gitkeep` оставляет каталог для будущих проектных плагинов.
- Документирован простой workflow пяти ролей без дополнительной системы оркестрации; один владелец бинарных ассетов.
- Существующий официальный MCP Epic сохранён. `FuhPuh.uproject` ограничивает `ModelContextProtocol` и `AllToolsets` target-ом `Editor`; `Config/DefaultEditorPerProjectUserSettings.ini` включает автозапуск/поиск toolsets. В `DefaultEngine.ini` listener явно loopback, ненужный Android File Server/network выключен, токен пуст.
- В `Config/DefaultGame.ini` автосканирование `GameFeatureData` ограничено редактором: это зависимость editor toolsets, соответствующего runtime-плагина и gameplay-системы в игре нет.
- Исходная конфигурация сохранена в `Saved/SetupBackup/20261128_030046` и исключена из Git. Общие настройки Codex и версия UE не менялись. В `C:/Rendevouz/AGENTS.md` добавлена ссылка на правила активного проекта.

## Среда

Git 2.55.0, Git LFS 3.7.1, VS 2026 Community/MSVC 14.52.37029, Windows SDK 10.0.28000, .NET SDK 10.0.401; UBT использует собственный bundled .NET. Python-командлеты используют встроенный Python UE; установка системного Python не требуется. Отдельная проверка синтаксиса выполнена для Windows PowerShell 5.1 и Python, проверены пути с пробелами и ненулевые коды выхода.

## Проверки

Все пути ниже относительны `Saved/Automation` активного проекта. Логи не включаются в Git; этот документ хранит итог и границы проверки.

| Проверка | Результат и свидетельство |
|---|---|
| Исходная сборка Editor до настройки | UBT Succeeded, `MCP/SetupBaselineBuild.log` |
| `Build.ps1` Editor | PASS, exit 0, `20261128_030101_018_Build_2168/Status.json` |
| `Test.ps1` native smoke | PASS, `RETRO_TEST ALL PASSED`, exit 0, без error records; `20261128_144331_902_Test_8424/Status.json` |
| `ValidateAssets.ps1 -RequireDataValidation` | PASS: 104 ассета `/Game/RetroPrototype`, 59 пакетов hard dependencies основной карты; `20261128_144517_751_ValidateAssets_13084/Status.json` |
| `ValidateAssets.ps1 -AssetRoot /Game -RequireDataValidation` | PASS: выбрано 342 registry assets, UE валидировал 278 основных ассетов и 64 связанных external objects через владельцев; 0 invalid/warnings/unable; `20261128_144647_774_ValidateAssets_9056/Status.json` |
| `ValidateBlueprints.ps1` | PASS: все 21 Blueprint под `/Game`, подтверждена compile-запись каждого; `20261128_144604_463_ValidateBlueprints_14112/Status.json` |
| `Test.ps1 -AutomationFilter System.Core.Misc.Guid` | PASS: один реально выполненный Automation test и стартовые smoke-тесты без ошибок при `-culture=en`; `20261128_145318_063_Test_18320/Status.json` |
| `ProbeMCP.ps1` | PASS: handshake, catalogue, уровень, PlayerStart, компоненты и логи; `MCP/probe.json` |
| `Package.ps1` — итоговая сборка | PASS: UBT/UAT BuildCookRun Win64 Development, exit 0, `BUILD SUCCESSFUL`; `20261128_201948_539_Package_26400/Status.json` |
| `Test.ps1 -PackagedExecutable ...` | PASS: настоящая итоговая игра, `RETRO_TEST ALL PASSED`, exit 0, 0 error records; `20261128_202130_847_Test_25324/Status.json` |
| `Logs.ps1` | PASS, exit 0: автоматически выбраны Console/Unreal logs последнего завершённого packaged smoke; 0 ошибок, 0 предупреждений, отдельно показан Status.json |

Играбельная сборка: `Saved/Packages/Win64_Development_20261128_201948/FuhPuh.exe`. Для передачи другу нужна **вся папка** `Win64_Development_20261128_201948`, а не один exe. Предыдущие проверочные пакеты сохранены отдельно; используйте именно указанный итоговый каталог.

Native smoke проверяет движение и ввод E/R, повторное открытие записки, блокировку/возврат управления, неправильную/правильную комбинацию, ворота, хоррор-событие, видимость рук, реальный выход по W в лес, capsule clearance тропы и отсутствие прежнего автофинала. Это не новый gameplay-код: автоматизирован существовавший сценарий.

## Исправления, найденные проверками

1. UE Python-командлет повторно разбирает raw command line: путь с пробелами должен иметь кавычки вокруг значения `-script`, а Windows-путь — прямые слеши, иначе `\r` интерпретировался как escape. Исправлено в обёртках, подтверждено реальными commandlet-запусками.
2. Native `-game` не имеет editor-only toolset-классов. Для этого smoke отключается Python-инициализация; ошибки не фильтруются и не скрываются. Editor Python проверки работают отдельно.
3. Стартовый `FStructuredLogFormatTest` на русской локали ожидал формат с точкой и выдавал две ошибки. Тестовый процесс получает `-culture=en`; повторный запуск успешен. Другую культуру можно явно задать `-AutomationCulture`.
4. Простое удаление `SecurityToken` приводило к генерации нового токена Android File Server. Теперь явно задано пустое значение при выключенном сервере; повторный запуск не создаёт секрет.
5. Только запуск упакованной игры выявил `Failed to load class /Script/GameFeatures.GameFeatureData`: Asset Manager пытался сканировать тип редакторского toolset при отсутствии runtime-плагина. Для этой записи установлен `bIsEditorOnly=True`; игровая логика не менялась. После изменения потребовались новая упаковка и повторный запуск настоящего бинарника.

Первые неуспешные логи сохранены рядом с успешными. Скрипты правильно вернули ненулевые статусы; их не заменяли маркером успеха.

## Что остаётся вручную

**Подключение текущего клиента Codex:** локальный Unreal MCP отвечает и проверен, но в этом чате Unreal-инструменты не загружены; CLI пока не обнаружил проектную запись. Открыть папку `FuhPuh 5.8` как доверенный проект Codex, открыть Unreal, перезапустить MCP/новую сессию и повторить чтение уровня. Точные шаги и 53 обнаруженных набора инструментов — в [MCP_SETUP](MCP_SETUP.md). Никакие глобальные разрешения автоматически не ослаблялись.

**Визуальная проверка:** NullRHI не оценивает освещение, тени, качество материалов и FPS. Нужен обычный запуск полученной сборки и маршрут из [WORKFLOW](WORKFLOW.md). В этой задаче художественные изменения не выполнялись.

**Версии:** UBT предупреждает о более новом, чем предпочитаемый, MSVC. Компиляция работает; обновления/замены движка и компилятора не выполнялись. Для работы с командой нужен выбранный вами remote/LFS-host и первый просмотренный коммит; автоматически ничего не опубликовано.

Начинать дальнейшую задачу с [WORKFLOW](WORKFLOW.md); достаточно формулировки результата и имени подходящего навыка. Список будущих механик остаётся планом в [ROADMAP](ROADMAP.md).

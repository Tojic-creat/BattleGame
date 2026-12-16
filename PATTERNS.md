# Паттерны проектирования в Project War

В текущей версии проекта обязательно реализованы все восемь требуемых паттернов:

1. Command — команда;
2. Memento — хранитель;
3. Observer — наблюдатель;
4. Prototype — прототип;
5. Decorator — декоратор;
6. Adapter — адаптер модуля «Гуляй-город»;
7. Factory Method — фабричный метод;
8. Abstract Factory — абстрактная фабрика.

Дополнительно сохранён ранее использовавшийся Singleton для настроек приложения.

---

## 1. Command — команда

**Файлы:**

- `src/war/game_command.hpp`
- `src/war/game_command.cpp`
- `src/qt_gui.hpp`
- `src/war/console_game.hpp`

**Назначение:** представить действие игрока отдельным объектом. Графический интерфейс не вызывает игровую логику напрямую, а передаёт объект команды исполнителю.

**Участники:**

- `IGameCommand` — общий интерфейс команды с методом `execute(GameSession&)`;
- `NextRoundCommand` — выполняет следующий раунд;
- `UndoGameCommand` — просит игровую сессию отменить действие;
- `RedoGameCommand` — повторяет отменённое действие;
- `ChangeFormationCommand` — меняет боевое построение;
- `GameCommandInvoker` — получает команду и запускает её.

Пример вызова:

```cpp
war::GameCommandInvoker invoker;
invoker.execute(session, std::make_unique<war::NextRoundCommand>());
```

Команды используются кнопками «Следующий ход», «Отмена», «Повтор», «Сменить построение» и таймером автобоя в Qt-интерфейсе, а также меню действий консольной версии.

**Связь с Memento:** Command отвечает за запуск действия, а Memento — за сохранение состояния, необходимое для отмены и повтора. Это две разные обязанности.

## 2. Memento — хранитель

**Файлы:**

- `src/war/game_memento.hpp`
- `src/war/game_session.hpp`
- `src/war/game_session.cpp`
- `src/war/save_system.hpp`
- `src/war/save_system.cpp`

**Назначение:** сохранять состояние игры перед изменениями и восстанавливать его без ручного отката каждого изменения здоровья, состава армий, построения и номера раунда.

**Участники:**

- `GameSession` — Originator: создаёт снимки текущего состояния и восстанавливает их;
- `GameMemento` — Memento: хранит снимок состояния в виде сериализованного JSON;
- `GameHistory` — Caretaker: хранит снимки в стеках Undo и Redo.

`GameSession::remember()` создаёт снимок до изменения. Методы `undo()` и `redo()` получают нужный снимок из `GameHistory` и восстанавливают состояние через `deserializeGame()`.

## 3. Observer — наблюдатель

**Файлы:**

- `src/war/game_observer.hpp`
- `src/war/game_session.hpp`
- `src/war/game_session.cpp`
- `src/qt_gui.hpp`

**Назначение:** уведомлять подписчиков об изменениях игрового состояния. Благодаря этому игровая логика не должна напрямую зависеть от конкретных графических виджетов.

**Участники:**

- `IGameObserver` — интерфейс подписчика;
- `GameEvent` и `GameEventType` — описание события;
- `GameSession` — источник событий: хранит подписчиков и рассылает уведомления;
- `ProjectWarWindow` — конкретный наблюдатель, обновляющий графическую сцену и журнал после уведомления.

Игровая сессия отправляет события после завершения раунда, восстановления состояния и смены построения. Интерфейс подписывается через `addObserver(this)` и получает уведомления в `onGameEvent()`.

## 4. Prototype — прототип

**Файлы:**

- `src/war/units.hpp`
- `src/war/unit_prototype_registry.hpp`
- `src/war/unit_prototype_registry.cpp`
- `src/war/battlefield.hpp`

**Назначение:** создавать новый объект копированием уже существующего объекта-прототипа, не выбирая конкретный класс юнита в логике мага.

`Unit` объявляет виртуальный метод `clone()`. `LightInfantry` и `Archer` реализуют его. `UnitPrototypeRegistry` хранит зарегистрированные образцы разрешённых для клонирования типов. Во время способности мага боевой движок передаёт текущего подходящего бойца как прототип, получает его копию и устанавливает копии такое же текущее здоровье.

Реестр разрешает только `LightInfantry` и `Archer`, поэтому тяжёлая пехота, маги, лекари и Гуляй-город не клонируются. Клонирование реального объекта, а не только стандартного образца из реестра, также сохраняет параметры лучника, если они отличаются от значений по умолчанию.

## 5. Decorator — декоратор

**Файлы:**

- `src/war/buff_decorator.hpp`
- `src/war/buff_decorator.cpp`
- `src/war/battlefield.hpp`

**Назначение:** динамически добавлять юниту дополнительные характеристики, не создавая отдельный класс для каждой возможной комбинации базового юнита и усилений.

`BuffDecorator` наследуется от `Unit`, хранит внутри `std::shared_ptr<Unit>` и перенаправляет ему базовые операции. Конкретные декораторы добавляют бонусы:

- `ShieldBuff` — +3 к защите;
- `HelmBuff` — +2 к защите;
- `HorseBuff` — +2 к атаке и +1 к защите;
- `SpearBuff` — +3 к атаке.

Пример:

```cpp
std::shared_ptr<war::Unit> unit = std::make_shared<war::HeavyInfantry>();
unit = war::makeBuff(war::BuffType::Shield, unit);
```

Декорированный юнит остаётся совместимым с интерфейсом `Unit` и может использоваться боевым движком как обычный юнит.

## 6. Adapter — адаптер модуля «Гуляй-город»

**Файлы:**

- `src/war/legacy/gulyay_gorod.hpp`
- `src/war/legacy/gulyay_gorod.cpp`
- `src/war/gulyay_gorod_adapter.hpp`
- `src/war/gulyay_gorod_adapter.cpp`
- `src/war/unit_factory.cpp`

**Назначение:** подключить отдельный модуль «Гуляй-город» к игровому интерфейсу `Unit`, не заставляя старый модуль изменять свой интерфейс.

**Участники:**

- `legacy::GulyayGorodModule` — Adaptee: отдельный компонент с собственными методами `getHitPoints()`, `getArmourValue()` и `receiveImpact()`;
- `Unit` — Target: интерфейс, который ожидает игровой движок;
- `GulyayGorodAdapter` — Adapter: реализует `Unit` и преобразует вызовы игрового движка в вызовы отдельного модуля.

Например, когда боевой движок вызывает `takeDamage()`, адаптер перенаправляет урон в `GulyayGorodModule::receiveImpact()`. Когда движок запрашивает `health()`, адаптер получает значение через `getHitPoints()`.

**Важное ограничение исходных материалов:** в предоставленном архиве не было исходного кода или бинарного файла `MedievalRussia.dll`, который упоминался в исходной документации. Поэтому в проект добавлен отдельный C++-модуль `legacy::GulyayGorodModule` с известными характеристиками (200 HP, 10 защиты, 0 атаки, стоимость 50) и прежней приближённой формулой урона. Adapter уже подключён к этому отдельному модулю. Если будет предоставлена настоящая DLL или исходный файл Гуляй-города, реализацию Adaptee можно заменить, сохранив интерфейс адаптера.

## 7. Factory Method — фабричный метод

**Файлы:**

- `src/war/factory_method.hpp`
- `src/war/factory_method.cpp`
- `src/war/unit_factory.hpp`
- `src/war/unit_factory.cpp`

**Назначение:** вынести создание конкретных типов юнитов в отдельные классы-создатели. Общий код работает с абстрактным `UnitCreator`, а конкретный создатель выбирает класс создаваемого объекта.

**Участники:**

- `UnitCreator` — базовый создатель с фабричной операцией `createUnit()`;
- `LightInfantryCreator`, `HeavyInfantryCreator`, `ArcherCreator`, `HealerCreator`, `WizardCreator`, `GulyayGorodCreator` — конкретные создатели;
- `UnitFactory` — точка выбора конкретного создателя по идентификатору типа.

Например, `UnitFactory::create("Archer")` выбирает `ArcherCreator`, а тот создаёт объект `Archer` через свою фабричную операцию. Ручная сборка и загрузка JSON используют этот механизм.

## 8. Abstract Factory — абстрактная фабрика

**Файлы:**

- `src/war/army_unit_abstract_factory.hpp`
- `src/war/army_unit_abstract_factory.cpp`
- `src/war/unit_factory.cpp`
- `src/qt_gui.hpp`

**Назначение:** создавать семейства связанных юнитов в соответствии с выбранной доктриной армии. В отличие от Factory Method, здесь выбирается не один конкретный создатель одного юнита, а семейство фабричных методов для целого набора продуктов.

**Участники:**

- `IArmyUnitFamilyFactory` — общий интерфейс абстрактной фабрики;
- `BalancedArmyFactory` — сбалансированное семейство: базовые значения атаки лучника, лечения и шанса мага;
- `DefensiveArmyFactory` — оборонительное семейство с усиленными параметрами лучника, лекаря и мага;
- `ArmyComposer` — собирает случайную армию, используя продукты выбранной фабрики.

В конструкторе армий Qt есть выбор «Сбалансированная доктрина» или «Оборонительная доктрина». Кнопка случайной сборки использует выбранную фабрику. Консольная случайная сборка использует сбалансированную фабрику по умолчанию. Обе фабрики создают совместимое семейство: лёгкую и тяжёлую пехоту, лучника, лекаря, мага и Гуляй-город.

## Дополнительный Singleton — настройки приложения

**Файлы:**

- `src/war/configuration_manager.hpp`
- `src/war/configuration_manager.cpp`

`ConfigurationManager` предоставляет единый экземпляр настроек логирования урона и звука гибели. Это дополнительный паттерн, не заменяющий восемь обязательных.

---

## Разница между Factory Method и Abstract Factory

| Паттерн | Что создаёт в Project War | Пример |
|---|---|---|
| Factory Method | Один конкретный тип юнита | `ArcherCreator` создаёт `Archer` |
| Abstract Factory | Согласованное семейство юнитов по доктрине | `DefensiveArmyFactory` создаёт продукты оборонительного набора |

## Схема основных связей

```text
Qt кнопки / таймер
       |
       v
GameCommandInvoker ----> IGameCommand
                              |-- NextRoundCommand
                              |-- UndoGameCommand
                              |-- RedoGameCommand
                              `-- ChangeFormationCommand

GameSession (Subject) ----notify----> IGameObserver
       |                                  `-- ProjectWarWindow
       |
       `---- GameHistory ----> GameMemento

UnitFactory ---> UnitCreator (Factory Method)
                    |-- LightInfantryCreator
                    |-- HeavyInfantryCreator
                    |-- ArcherCreator
                    |-- HealerCreator
                    |-- WizardCreator
                    `-- GulyayGorodCreator

IArmyUnitFamilyFactory (Abstract Factory)
       |-- BalancedArmyFactory
       `-- DefensiveArmyFactory
                  |
                  v
              ArmyComposer

Wizard ability ---> UnitPrototypeRegistry ---> Unit::clone()

Battlefield ---> Unit <--- BuffDecorator (Decorator)
                     ^
                     |
             GulyayGorodAdapter (Adapter)
                     |
                     v
          legacy::GulyayGorodModule
```

## Проверка паттернов и сборка

В `tests/ability_rules_smoke.cpp` добавлены проверки Factory Method, Abstract Factory, Prototype, Adapter, Command, Observer и Memento. Проверки Decorator также включены. Собрать и запустить их можно так:

```powershell
cmake -S . -B build-tests -DPROJECT_WAR_ENABLE_QT=OFF -DPROJECT_WAR_BUILD_TESTS=ON
cmake --build build-tests --parallel 4
ctest --test-dir build-tests --output-on-failure
```

Ожидаемый результат: `100% tests passed`.

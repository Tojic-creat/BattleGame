#include "../src/war/war.hpp"

#include <cassert>
#include <iostream>

using namespace war;

static bool containsText(const std::vector<std::string>& logs, const std::string& needle) {
    for (const auto& line : logs) if (line.find(needle) != std::string::npos) return true;
    return false;
}

static Army armyWithFortresses(const std::string& name, int count) {
    Army result(name);
    for (int i = 0; i < count; ++i) result.add(std::make_shared<GulyayGorod>());
    return result;
}


struct TestGameObserver final : IGameObserver {
    std::vector<GameEvent> received;
    void onGameEvent(const GameEvent& event) override { received.push_back(event); }
};

int main() {
    ConfigurationManager::instance().damageLoggingEnabled = false;

    // 1. Light infantry deals the same damage to heavy infantry as to a normal
    // light infantryman (15 attack - 5 regular infantry defence = 10 HP).
    {
        LightInfantry light;
        HeavyInfantry heavy;
        LightInfantry ordinaryTarget;
        const int heavyBefore = heavy.health();
        const int ordinaryBefore = ordinaryTarget.health();
        light.hit(heavy);
        light.hit(ordinaryTarget);
        const int heavyDamage = heavyBefore - heavy.health();
        const int ordinaryDamage = ordinaryBefore - ordinaryTarget.health();
        assert(heavyDamage == 10);
        assert(heavyDamage == ordinaryDamage);

        auto protectedHeavy = makeBuff(BuffType::Shield, std::make_shared<HeavyInfantry>());
        const int protectedBefore = protectedHeavy->health();
        light.hit(*protectedHeavy);
        assert(protectedBefore - protectedHeavy->health() == ordinaryDamage);
    }

    // 2. Every regular attack log identifies attacker team/unit and target team/unit.
    {
        Army attackers("Красная армия");
        attackers.add(std::make_shared<LightInfantry>());
        Army defenders("Синяя армия");
        defenders.add(std::make_shared<HeavyInfantry>());
        Battlefield field(attackers, defenders, FormationType::Wall);
        field.setRound(3);
        field.resolveCombat();
        assert(containsText(field.allLogs(), "команда «Красная армия»"));
        assert(containsText(field.allLogs(), "лёгкий пехотинец №1"));
        assert(containsText(field.allLogs(), "команда «Синяя армия»"));
        assert(containsText(field.allLogs(), "тяжёлый пехотинец №1"));
        assert(containsText(field.allLogs(), "нанес урон 10 HP"));
    }

    // 3. Buff support is not blocked by the formation's front-line gate and
    // selects a heavy one cell away in the three-column formation.
    {
        Army a("A");
        auto light = std::make_shared<LightInfantry>();
        a.add(light);
        a.add(std::make_shared<GulyayGorod>());
        a.add(std::make_shared<GulyayGorod>());
        auto heavy = std::make_shared<HeavyInfantry>();
        a.add(heavy); // index 3: next row, same lane as light at index 0
        Army b = armyWithFortresses("B", 3);
        Battlefield field(a, b, FormationType::WideBridge);
        field.resolveCombat();
        assert(!buffList(a.units()[3]).empty());
    }

    // 3. Healer has a 50% chance. Across independent battles both success and
    // failure should be observable, with a distribution around one half.
    {
        int successes = 0;
        int failures = 0;
        for (int trial = 0; trial < 120; ++trial) {
            Army a("A");
            auto light = std::make_shared<LightInfantry>();
            light->setHealth(50);
            a.add(light);
            a.add(std::make_shared<Healer>());
            Army b = armyWithFortresses("B", 2);
            Battlefield field(a, b, FormationType::Bridge);
            field.resolveCombat();
            successes += containsText(field.allLogs(), "восстановил") ? 1 : 0;
            failures += containsText(field.allLogs(), "попытка не сработала (шанс 50%)") ? 1 : 0;
        }
        assert(successes > 20 && successes < 100);
        assert(failures > 20 && failures < 100);
    }

    // 4. Healer can reach one cell away along the wide bridge's same lane.
    {
        Army a("A");
        a.add(std::make_shared<Healer>());
        a.add(std::make_shared<GulyayGorod>());
        a.add(std::make_shared<GulyayGorod>());
        auto light = std::make_shared<LightInfantry>();
        light->setHealth(35);
        a.add(light); // row 1, lane 0: exactly one cell behind the healer
        Army b = armyWithFortresses("B", 3);
        Battlefield field(a, b, FormationType::WideBridge);
        for (int i = 0; i < 30 && light->health() < light->maxHealth(); ++i) field.resolveCombat();
        assert(light->health() > 35);
    }

    // 5. A healer two cells away on a narrow bridge cannot heal.
    {
        Army a("A");
        auto light = std::make_shared<LightInfantry>();
        light->setHealth(30);
        a.add(light);
        a.add(std::make_shared<GulyayGorod>());
        a.add(std::make_shared<Healer>());
        Army b = armyWithFortresses("B", 2);
        Battlefield field(a, b, FormationType::Bridge);
        for (int i = 0; i < 10; ++i) field.resolveCombat();
        assert(light->health() == 30);
        assert(containsText(field.allLogs(), "нет повреждённого лёгкого пехотинца или лучника"));
    }

    // 6. Healer must not heal a wizard, healer, heavy infantry or Gulyay-Gorod.
    {
        Army a("A");
        a.add(std::make_shared<Wizard>());
        auto healer = std::make_shared<Healer>();
        a.add(healer);
        auto heavy = std::make_shared<HeavyInfantry>();
        a.add(heavy);
        Army b = armyWithFortresses("B", 2);
        Battlefield field(a, b, FormationType::Bridge);
        field.resolveCombat();
        assert(!containsText(field.allLogs(), "восстановил"));
        assert(containsText(field.allLogs(), "нет повреждённого лёгкого пехотинца или лучника"));
    }

    // 7. Wizard clones only adjacent light infantry/archers and preserves HP.
    {
        Army a("A");
        auto light = std::make_shared<LightInfantry>();
        light->setHealth(37);
        a.add(light);
        auto wizard = std::make_shared<Wizard>(100); // deterministic for this test
        a.add(wizard);
        a.add(std::make_shared<Healer>()); // adjacent but not cloneable
        Army b = armyWithFortresses("B", 5);
        Battlefield field(a, b, FormationType::Bridge);
        field.resolveCombat();
        assert(a.units().size() == 4);
        assert(a.units()[1]->typeName() == "LightInfantry");
        assert(a.units()[1]->health() == 37);
        assert(a.units()[2]->baseUnit() == wizard.get());
        assert(containsText(field.allLogs(), "поставил её перед собой"));
    }

    // 8. Wizard cannot clone a light infantryman three cells away.
    {
        Army a("A");
        auto wizard = std::make_shared<Wizard>(100);
        a.add(wizard);
        a.add(std::make_shared<GulyayGorod>());
        a.add(std::make_shared<GulyayGorod>());
        auto light = std::make_shared<LightInfantry>();
        light->setHealth(42);
        a.add(light); // distance 3 from wizard on a narrow bridge
        Army b = armyWithFortresses("B", 5);
        Battlefield field(a, b, FormationType::Bridge);
        field.resolveCombat();
        assert(a.units().size() == 4);
        assert(containsText(field.allLogs(), "рядом нет лёгкого пехотинца или лучника"));
    }

    // 9. Ability header is written every round even without ability-capable units.
    {
        Army a("A"); a.add(std::make_shared<HeavyInfantry>());
        Army b("B"); b.add(std::make_shared<HeavyInfantry>());
        Battlefield field(a, b, FormationType::Wall);
        field.resolveCombat();
        assert(containsText(field.allLogs(), "СПЕЦИАЛЬНЫЕ СПОСОБНОСТИ:"));
        assert(containsText(field.allLogs(), "нет доступных применений"));
    }


    // 10. If an upper lane is empty on the wide bridge, surviving lanes
    // move upward before front-line matching. The two remaining enemy lanes
    // must engage the first two lanes instead of waiting forever in the lower
    // positions and causing a false draw.
    {
        Army a("Верхняя армия");
        a.add(std::make_shared<LightInfantry>()); // lane 0
        a.add(std::make_shared<LightInfantry>()); // lane 1
        a.add(std::make_shared<LightInfantry>()); // lane 2

        Army b("Армия снизу");
        b.add(std::make_shared<HeavyInfantry>()); // lane 0, destroyed before battle
        b.add(std::make_shared<HeavyInfantry>()); // lane 1 -> moves to lane 0
        b.add(std::make_shared<HeavyInfantry>()); // lane 2 -> moves to lane 1
        auto deadUpperLane = b.units()[0];
        deadUpperLane->setHealth(0);

        Battlefield field(a, b, FormationType::WideBridge);
        field.setRound(1);
        field.resolveCombat();

        assert(b.units().size() == 2);
        assert(b.wideLaneAt(0) == 0);
        assert(b.wideLaneAt(1) == 1);
        assert(b.units()[0]->health() < b.units()[0]->maxHealth());
        assert(b.units()[1]->health() < b.units()[1]->maxHealth());
        assert(containsText(field.allLogs(), "ПЕРЕСТРОЕНИЕ"));
        assert(!field.isDraw());
    }

    // 11. In a wall formation, when the top position is empty, the following
    // soldiers advance into it and engage the opposing first row immediately.
    {
        Army a("Синяя армия");
        a.add(std::make_shared<LightInfantry>());
        a.add(std::make_shared<LightInfantry>());
        a.add(std::make_shared<LightInfantry>());

        Army b("Красная армия");
        b.add(std::make_shared<HeavyInfantry>());
        b.add(std::make_shared<HeavyInfantry>());
        b.add(std::make_shared<HeavyInfantry>());
        auto fallenFront = b.units()[0];
        auto nextInLine = b.units()[1];
        fallenFront->setHealth(0);

        Battlefield field(a, b, FormationType::Wall);
        field.setRound(1);
        field.resolveCombat();

        assert(b.units().size() == 2);
        assert(b.units()[0].get() == nextInLine.get());
        assert(b.units()[0]->health() < b.units()[0]->maxHealth());
        assert(containsText(field.allLogs(), "ПЕРЕСТРОЕНИЕ"));
        assert(!field.isDraw());
    }

    // 12. On the wide bridge a clone keeps the wizard's lane and is placed
    // immediately in front of him. The lane information survives JSON save/load.
    {
        Army a("A");
        auto light = std::make_shared<LightInfantry>();
        light->setHealth(33);
        a.add(light); // lane 0
        auto wizard = std::make_shared<Wizard>(100);
        a.add(wizard); // lane 1, same row as light
        a.add(std::make_shared<GulyayGorod>()); // lane 2
        Army b = armyWithFortresses("B", 3);
        Battlefield field(a, b, FormationType::WideBridge);
        field.resolveCombat();
        assert(a.units().size() == 4);
        assert(a.units()[1]->typeName() == "LightInfantry");
        assert(a.units()[1]->health() == 33);
        assert(a.wideLaneAt(1) == 1);
        assert(a.wideLaneAt(2) == 1);
        assert(a.wideDepthAt(1) == 0);
        assert(a.wideDepthAt(2) == 1);

        const std::string saved = serializeGame(a, b, 1, FormationType::WideBridge);
        auto restored = deserializeGame(saved);
        assert(restored.army1.wideLaneAt(1) == 1);
        assert(restored.army1.wideLaneAt(2) == 1);
        assert(restored.army1.wideDepthAt(2) == 1);
    }

    // 13. Removing a buff from the army must not invalidate shared_ptr
    // snapshots of the decorated unit that the current combat round still uses.
    // The old object remains a valid decorator until those snapshots are released.
    {
        Army a("A");
        auto original = std::make_shared<HeavyInfantry>();
        auto decorated = makeBuff(BuffType::Shield, original);
        auto snapshot = decorated; // same kind of snapshot held by frontUnits()
        a.add(decorated);

        auto decorator = std::dynamic_pointer_cast<BuffDecorator>(decorated);
        assert(decorator != nullptr);
        auto undecorated = decorator->inner(); // copy; do not empty decorator
        assert(a.replace(decorated.get(), undecorated));

        assert(snapshot->health() == 120);
        assert(snapshot->defense() == 18);
        assert(a.units()[0]->health() == 120);
        assert(a.units()[0]->defense() == 15);
    }

    // 14. GameSession uses the Memento history to undo and redo a full game state.
    {
        Army a("A");
        a.add(std::make_shared<GulyayGorod>());
        Army b("B");
        b.add(std::make_shared<GulyayGorod>());
        GameSession session(std::move(a), std::move(b), 0, FormationType::Wall);

        session.step();
        assert(session.round == 1);
        assert(session.undo());
        assert(session.round == 0);
        assert(session.redo());
        assert(session.round == 1);
    }

    // 15. Factory Method: each concrete creator returns its requested Unit product.
    {
        assert(UnitFactory::create("LightInfantry")->typeName() == "LightInfantry");
        assert(UnitFactory::create("HeavyInfantry")->typeName() == "HeavyInfantry");
        assert(UnitFactory::create("Archer")->typeName() == "Archer");
        assert(UnitFactory::create("GulyayGorod")->typeName() == "GulyayGorod");
    }

    // 16. Abstract Factory: the two army doctrines provide different compatible
    // product families, and ArmyComposer respects the supplied budget.
    {
        BalancedArmyFactory balanced;
        DefensiveArmyFactory defensive;
        auto balancedArcher = std::dynamic_pointer_cast<Archer>(balanced.createArcher());
        auto defensiveArcher = std::dynamic_pointer_cast<Archer>(defensive.createArcher());
        assert(balancedArcher && defensiveArcher);
        assert(balancedArcher->power() == 25);
        assert(defensiveArcher->power() == 30);
        std::mt19937 rng(12345);
        Army generated = ArmyComposer::createRandomArmy(500, "Abstract Factory", rng, defensive);
        assert(!generated.units().empty());
        assert(generated.totalCost() <= 500);
    }

    // 17. Prototype: the wizard's registry clones an approved unit type and
    // preserves the original unit's health at the moment of cloning.
    {
        UnitPrototypeRegistry registry;
        assert(registry.supports("LightInfantry"));
        assert(registry.supports("Archer"));
        assert(!registry.supports("HeavyInfantry"));
        LightInfantry prototype;
        prototype.setHealth(37);
        auto copy = registry.createClone(prototype, 37);
        assert(copy && copy->typeName() == "LightInfantry");
        assert(copy->health() == 37);
        Wizard nonCloneable;
        assert(!registry.createClone(nonCloneable, 50));
        Archer tunedArcher(31, 14);
        auto archerCopy = std::dynamic_pointer_cast<Archer>(registry.createClone(tunedArcher, 22));
        assert(archerCopy && archerCopy->power() == 31 && archerCopy->range() == 14);
        assert(archerCopy->health() == 22);
    }

    // 18. Adapter: the Unit interface delegates reads and damage to the
    // separate legacy Gulyay-Gorod module; persistence restores its health.
    {
        auto structure = std::make_shared<GulyayGorodAdapter>();
        assert(structure->health() == 200);
        assert(structure->defense() == 10);
        assert(structure->attackDamage() == 0);
        structure->takeDamage(15);
        assert(structure->health() == 195);
        structure->setHealth(170); // read-only legacy contract
        assert(structure->health() == 195);
        structure->restoreHealth(123); // save/load restoration hook
        assert(structure->health() == 123);
        assert(structure->adaptee() != nullptr);
    }

    // 19. Save/load preserves the configurable products created by Abstract
    // Factory and restores health in the adapted Gulyay-Gorod component.
    {
        Army a("Configured family");
        a.add(std::make_shared<Archer>(31, 14));
        a.add(std::make_shared<Healer>(16, 2));
        a.add(std::make_shared<Wizard>(25));
        auto structure = std::make_shared<GulyayGorodAdapter>();
        structure->restoreHealth(123);
        a.add(structure);
        Army b("Enemy");
        b.add(std::make_shared<GulyayGorodAdapter>());
        const auto saved = serializeGame(a, b, 7, FormationType::WideBridge);
        const auto restored = deserializeGame(saved);
        const auto archer = std::dynamic_pointer_cast<Archer>(restored.army1.units()[0]);
        const auto healer = std::dynamic_pointer_cast<Healer>(restored.army1.units()[1]);
        const auto wizard = std::dynamic_pointer_cast<Wizard>(restored.army1.units()[2]);
        const auto restoredStructure = std::dynamic_pointer_cast<GulyayGorodAdapter>(restored.army1.units()[3]);
        assert(archer && archer->power() == 31 && archer->range() == 14);
        assert(healer && healer->power() == 16 && healer->range() == 2);
        assert(wizard && wizard->cloneChance() == 25);
        assert(restoredStructure && restoredStructure->health() == 123);
    }

    // 20. Command and Observer: GUI-style actions are dispatched as commands;
    // GameSession publishes state changes to subscribed observers.
    {
        GameSession session(armyWithFortresses("A", 2), armyWithFortresses("B", 2), 0, FormationType::Bridge);
        TestGameObserver observer;
        session.addObserver(&observer);
        GameCommandInvoker invoker;
        assert(invoker.execute(session, std::make_unique<NextRoundCommand>()));
        assert(session.round == 1);
        assert(!observer.received.empty());
        assert(observer.received.back().type == GameEventType::RoundAdvanced);
        assert(invoker.execute(session, std::make_unique<UndoGameCommand>()));
        assert(session.round == 0);
        assert(observer.received.back().type == GameEventType::StateRestored);
        assert(invoker.execute(session, std::make_unique<RedoGameCommand>()));
        assert(session.round == 1);
        assert(invoker.execute(session, std::make_unique<ChangeFormationCommand>(FormationType::Wall)));
        assert(session.formation == FormationType::Wall);
        assert(observer.received.back().type == GameEventType::FormationChanged);
        session.removeObserver(&observer);
        const auto count = observer.received.size();
        session.step();
        assert(observer.received.size() == count);
    }

    std::cout << "All Project War ability-rule smoke tests passed.\n";
    return 0;
}

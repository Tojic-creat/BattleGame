#pragma once
#include "army.hpp"
#include "buff_decorator.hpp"
#include "configuration_manager.hpp"
#include "formation.hpp"
#include "unit_prototype_registry.hpp"
#include "gulyay_gorod_adapter.hpp"

namespace war {

// Battlefield and formations.
// -----------------------------------------------------------------------------
class Battlefield {
public:
    Battlefield(Army& a, Army& b, FormationType formation = FormationType::Bridge)
        : a_(a), b_(b), formation_(formation), lastTotalHp_(a.totalHealth() + b.totalHealth()) {
        // Armies may have had units removed in the army builder before the
        // battle starts. Close any gaps in the three-column formation now.
        if (formation_ == FormationType::WideBridge) {
            a_.compactWideLanes();
            b_.compactWideLanes();
        }
    }

    FormationType formation() const { return formation_; }
    void setFormation(FormationType value) { formation_ = value; }
    bool isDraw() const { return isDraw_; }
    int roundsWithoutDamage() const { return roundsWithoutDamage_; }
    const std::vector<std::string>& allLogs() const { return allLogs_; }
    const std::vector<std::string>& roundLogs() const { return roundLogs_; }
    void setRound(int value) { currentRound_ = value; }

    void resolveCombat() {
        roundLogs_.clear();
        if (isDraw_) return;

        // First remove any dead units left by a loaded save or a previous
        // interaction. Their places are immediately taken by the next living
        // soldiers before the front lines are paired for combat.
        cleanupDead();
        if (a_.defeated() || b_.defeated()) return;

        auto frontsA = frontUnits(a_);
        auto frontsB = frontUnits(b_);
        const std::size_t lanes = std::max(frontsA.size(), frontsB.size());
        for (std::size_t lane = 0; lane < lanes; ++lane) {
            auto ua = lane < frontsA.size() ? frontsA[lane] : nullptr;
            auto ub = lane < frontsB.size() ? frontsB[lane] : nullptr;
            if (ua && ub && ua->health() > 0 && ub->health() > 0) {
                const int before = ub->health();
                ua->hit(*ub);
                const int after = ub->health();
                const int damage = std::max(0, before - after);
                log("АТАКА: " + describe(a_, ua) + " нанес урон " + std::to_string(damage)
                    + " HP юниту " + describe(b_, ub) + " (здоровье цели: "
                    + std::to_string(before) + " -> " + std::to_string(after) + " HP).");
                if (damage > 0) tryBreakTopBuff(ub);
            }
            if (a_.defeated() || b_.defeated()) { cleanupDead(); return; }
            if (ua && ub && ub->health() > 0 && ua->health() > 0) {
                const int before = ua->health();
                ub->hit(*ua);
                const int after = ua->health();
                const int damage = std::max(0, before - after);
                log("АТАКА: " + describe(b_, ub) + " нанес урон " + std::to_string(damage)
                    + " HP юниту " + describe(a_, ua) + " (здоровье цели: "
                    + std::to_string(before) + " -> " + std::to_string(after) + " HP).");
                if (damage > 0) tryBreakTopBuff(ua);
            }
            if (a_.defeated() || b_.defeated()) { cleanupDead(); return; }
        }

        activateAbilities(a_, b_);
        cleanupDead();
        checkDraw();
    }

private:
    enum class Ability { ArcherShot, Healing, Clone, Support };
    struct PendingAction {
        std::shared_ptr<Unit> owner;
        std::shared_ptr<Unit> target;
        Ability ability;
    };

    Army& a_;
    Army& b_;
    FormationType formation_;
    bool isDraw_{false};
    int roundsWithoutDamage_{0};
    int lastTotalHp_{0};
    int currentRound_{0};
    std::vector<std::string> allLogs_;
    std::vector<std::string> roundLogs_;
    UnitPrototypeRegistry prototypes_;
    static std::mt19937& randomEngine() {
        static std::mt19937 rng(std::random_device{}());
        return rng;
    }
    static double randomUnit() {
        std::uniform_real_distribution<double> dist(0.0, 1.0);
        return dist(randomEngine());
    }
    static std::string timestamp() {
        const auto now = std::chrono::system_clock::now();
        const std::time_t t = std::chrono::system_clock::to_time_t(now);
        std::tm tm{};
#ifdef _WIN32
        localtime_s(&tm, &t);
#else
        localtime_r(&t, &tm);
#endif
        std::ostringstream out; out << std::put_time(&tm, "%H:%M:%S"); return out.str();
    }
    static std::string localizedUnitName(const std::shared_ptr<Unit>& unit) {
        if (!unit) return "неизвестный юнит";
        const Unit* real = unit->baseUnit();
        if (dynamic_cast<const LightInfantry*>(real)) return "лёгкий пехотинец";
        if (dynamic_cast<const HeavyInfantry*>(real)) return "тяжёлый пехотинец";
        if (dynamic_cast<const Archer*>(real)) return "лучник";
        if (dynamic_cast<const Healer*>(real)) return "лекарь";
        if (dynamic_cast<const Wizard*>(real)) return "волшебник";
        if (dynamic_cast<const GulyayGorod*>(real)) return "Гуляй-город";
        return unit->typeName();
    }
    std::string describe(const Army& army, const std::shared_ptr<Unit>& unit) const {
        if (!unit) return "неизвестный юнит";
        std::size_t unitNumber = 0;
        for (std::size_t i = 0; i < army.units().size(); ++i) {
            if (army.units()[i].get() == unit.get()) { unitNumber = i + 1; break; }
        }
        return "команда «" + army.name() + "», " + localizedUnitName(unit)
            + " №" + std::to_string(unitNumber) + " (HP "
            + std::to_string(unit->health()) + "/" + std::to_string(unit->maxHealth()) + ")";
    }
    std::string describe(const std::shared_ptr<Unit>& unit) const {
        if (!unit) return "неизвестный юнит";
        return describe(armyContaining(unit.get()), unit);
    }
    void log(const std::string& message) {
        std::string line = "[Раунд " + std::to_string(currentRound_) + "] " + timestamp() + " " + message;
        roundLogs_.push_back(line);
        allLogs_.push_back(line);
        if (ConfigurationManager::instance().damageLoggingEnabled) {
            std::ofstream file("damage.log", std::ios::app);
            if (file) file << line << '\n';
        }
    }
    std::vector<std::shared_ptr<Unit>> frontUnits(const Army& army) const {
        std::vector<std::shared_ptr<Unit>> result;
        const auto& units = army.units();
        if (formation_ == FormationType::Bridge) {
            for (const auto& unit : units) if (unit && unit->health() > 0) { result.push_back(unit); break; }
            return result;
        }
        if (formation_ == FormationType::WideBridge) {
            result.resize(3);
            for (int column = 0; column < 3; ++column) {
                for (std::size_t i = 0; i < units.size(); ++i) {
                    if (army.wideLaneAt(i) == static_cast<std::size_t>(column)
                        && units[i] && units[i]->health() > 0) {
                        result[column] = units[i];
                        break;
                    }
                }
            }
            return result;
        }
        for (const auto& unit : units) if (unit && unit->health() > 0) result.push_back(unit);
        return result;
    }
    bool canUseSpecialAbility(const Army& own, const Army& enemy, std::size_t index) const {
        if (index >= own.units().size()) return false;
        if (formation_ == FormationType::Bridge) return index > 0;
        if (formation_ == FormationType::WideBridge) {
            const std::size_t column = own.wideLaneAt(index);
            for (std::size_t i = 0; i < index; ++i) {
                if (own.wideLaneAt(i) == column && own.units()[i] && own.units()[i]->health() > 0)
                    return true;
            }
            return false;
        }
        auto enemyFronts = frontUnits(enemy);
        return !(index < enemyFronts.size() && enemyFronts[index] && enemyFronts[index]->health() > 0);
    }
    static bool isHeavy(const std::shared_ptr<Unit>& unit) {
        return unit && dynamic_cast<HeavyInfantry*>(unit->baseUnit()) != nullptr;
    }

    // The positions used here are the same positions used by BattleSceneWidget:
    // Bridge/Wall are one-dimensional lines; WideBridge is a grid of 3 lanes.
    // A one-cell radius includes the eight surrounding cells on the wide bridge.
    bool withinAbilityRange(const Army& army, std::size_t first,
                            std::size_t second, int range) const {
        const std::size_t armySize = army.units().size();
        if (first == second || first >= armySize || second >= armySize || range < 1)
            return false;

        if (formation_ != FormationType::WideBridge) {
            const std::size_t distance = first > second ? first - second : second - first;
            return distance <= static_cast<std::size_t>(range);
        }

        const std::size_t firstRow = army.wideDepthAt(first);
        const std::size_t firstColumn = army.wideLaneAt(first);
        const std::size_t secondRow = army.wideDepthAt(second);
        const std::size_t secondColumn = army.wideLaneAt(second);
        const std::size_t rowDistance = firstRow > secondRow ? firstRow - secondRow : secondRow - firstRow;
        const std::size_t columnDistance = firstColumn > secondColumn
            ? firstColumn - secondColumn : secondColumn - firstColumn;
        return rowDistance <= static_cast<std::size_t>(range)
            && columnDistance <= static_cast<std::size_t>(range);
    }

    static bool isHealable(const std::shared_ptr<Unit>& unit, const Unit* healer, int& missing) {
        if (!unit || unit->health() <= 0 || unit->baseUnit() == healer)
            return false;

        // Only light infantry and archers can be healed. Heavy infantry,
        // wizards, healers and Gulyay-Gorod are deliberately excluded.
        Unit* real = unit->baseUnit();
        if (dynamic_cast<LightInfantry*>(real) == nullptr
            && dynamic_cast<Archer*>(real) == nullptr)
            return false;

        missing = unit->maxHealth() - unit->health();
        return missing > 0;
    }

    std::shared_ptr<Unit> findBestHealTarget(const Army& army, std::size_t healerIndex,
                                            const Healer& healer) const {
        std::shared_ptr<Unit> best;
        int bestMissing = 0;
        for (std::size_t i = 0; i < army.units().size(); ++i) {
            const auto& candidate = army.units()[i];
            int missing = 0;
            if (!isHealable(candidate, &healer, missing)) continue;
            if (!withinAbilityRange(army, healerIndex, i, healer.range())) continue;
            if (missing > bestMissing) {
                bestMissing = missing;
                best = candidate;
            }
        }
        return best;
    }

    std::shared_ptr<Unit> findBestCloneTarget(const Army& army, std::size_t wizardIndex,
                                              const Wizard& wizard) const {
        std::shared_ptr<Unit> best;
        int bestHealth = 0;
        for (std::size_t i = 0; i < army.units().size(); ++i) {
            const auto& unit = army.units()[i];
            if (!unit || unit->health() <= 0 || unit->baseUnit() == &wizard) continue;

            Unit* real = unit->baseUnit();
            // Explicit whitelist: only light infantry and archers are cloneable.
            if (dynamic_cast<LightInfantry*>(real) == nullptr
                && dynamic_cast<Archer*>(real) == nullptr)
                continue;

            if (!withinAbilityRange(army, wizardIndex, i, wizard.range()))
                continue;

            if (unit->health() > bestHealth) {
                bestHealth = unit->health();
                best = unit;
            }
        }
        return best;
    }

    std::shared_ptr<Unit> findAdjacentHeavy(const Army& army, std::size_t lightIndex) const {
        std::shared_ptr<Unit> best;
        std::size_t bestDistance = std::numeric_limits<std::size_t>::max();
        for (std::size_t i = 0; i < army.units().size(); ++i) {
            const auto& candidate = army.units()[i];
            if (!candidate || candidate->health() <= 0 || !isHeavy(candidate)) continue;
            if (!withinAbilityRange(army, lightIndex, i, 1)) continue;

            // Prefer a directly adjacent unit over a diagonal neighbour.
            std::size_t distance = i > lightIndex ? i - lightIndex : lightIndex - i;
            if (formation_ == FormationType::WideBridge) {
                const std::size_t rowA = army.wideDepthAt(lightIndex), colA = army.wideLaneAt(lightIndex);
                const std::size_t rowB = army.wideDepthAt(i), colB = army.wideLaneAt(i);
                const std::size_t dr = rowA > rowB ? rowA - rowB : rowB - rowA;
                const std::size_t dc = colA > colB ? colA - colB : colB - colA;
                distance = dr + dc;
            }
            if (distance < bestDistance) {
                bestDistance = distance;
                best = candidate;
            }
        }
        return best;
    }

    void collectAbilities(Army& attacker, Army& defender, std::vector<PendingAction>& pending) {
        for (std::size_t i = 0; i < attacker.units().size(); ++i) {
            auto owner = attacker.units()[i];
            if (!owner || owner->health() <= 0) continue;
            Unit* real = owner->baseUnit();

            if (auto* archer = dynamic_cast<Archer*>(real)) {
                // Archer positioning rules remain formation-dependent. Queue a null
                // target when unavailable so the attempt is still visible in the log.
                if (!canUseSpecialAbility(attacker, defender, i) || defender.units().empty()) {
                    pending.push_back({owner, nullptr, Ability::ArcherShot});
                    continue;
                }
                const int remainingRange = archer->range() - static_cast<int>(i);
                if (remainingRange < 0) {
                    pending.push_back({owner, nullptr, Ability::ArcherShot});
                    continue;
                }
                const int maxIndex = std::min(remainingRange, static_cast<int>(defender.units().size()) - 1);
                std::vector<std::shared_ptr<Unit>> candidates;
                for (int j = 0; j <= maxIndex; ++j) {
                    const auto& candidate = defender.units()[static_cast<std::size_t>(j)];
                    if (candidate && candidate->health() > 0) candidates.push_back(candidate);
                }
                if (candidates.empty()) {
                    pending.push_back({owner, nullptr, Ability::ArcherShot});
                } else {
                    std::uniform_int_distribution<std::size_t> pick(0, candidates.size() - 1);
                    pending.push_back({owner, candidates[pick(randomEngine())], Ability::ArcherShot});
                }
            } else if (auto* healer = dynamic_cast<Healer*>(real)) {
                // Healing depends only on a valid ally within one cell, not on
                // whether the healer happens to be at the front of a formation.
                pending.push_back({owner, findBestHealTarget(attacker, i, *healer), Ability::Healing});
            } else if (auto* wizard = dynamic_cast<Wizard*>(real)) {
                pending.push_back({owner, findBestCloneTarget(attacker, i, *wizard), Ability::Clone});
            } else if (dynamic_cast<LightInfantry*>(real)) {
                // Light infantry supports an adjacent heavy in every formation.
                auto heavy = findAdjacentHeavy(attacker, i);
                if (heavy) pending.push_back({owner, heavy, Ability::Support});
            }
        }
    }

    Army& armyContaining(Unit* unit) {
        if (a_.contains(unit)) return a_;
        return b_;
    }
    const Army& armyContaining(const Unit* unit) const {
        if (a_.contains(unit)) return a_;
        return b_;
    }

    void activateAbilities(Army& attacker, Army& defender) {
        std::vector<PendingAction> pending;
        collectAbilities(attacker, defender, pending);
        collectAbilities(defender, attacker, pending);

        // This heading is emitted on every round, even if neither army has a
        // unit that can currently use a special ability.
        log("СПЕЦИАЛЬНЫЕ СПОСОБНОСТИ:");
        if (pending.empty()) {
            log("— В этом раунде нет доступных применений.");
            return;
        }

        std::vector<Unit*> processedSupportTargets;
        for (const auto& action : pending) {
            if (!action.owner || action.owner->health() <= 0) continue;
            Unit* realOwner = action.owner->baseUnit();

            if (action.ability == Ability::ArcherShot) {
                auto* archer = dynamic_cast<Archer*>(realOwner);
                if (!archer) continue;
                if (!action.target || action.target->health() <= 0) {
                    log("ВЫСТРЕЛ: " + describe(action.owner) + " — нет доступной цели или позиция закрыта построением.");
                    continue;
                }
                const int before = action.target->health();
                action.target->takeDamage(archer->power());
                const int after = action.target->health();
                const int damage = std::max(0, before - after);
                log("ВЫСТРЕЛ: " + describe(action.owner) + " нанес урон " + std::to_string(damage)
                    + " HP противнику " + describe(action.target) + " (здоровье цели: "
                    + std::to_string(before) + " -> " + std::to_string(after) + " HP).");
                if (damage > 0) tryBreakTopBuff(action.target);

            } else if (action.ability == Ability::Healing) {
                auto* healer = dynamic_cast<Healer*>(realOwner);
                if (!healer) continue;
                if (!action.target || action.target->health() <= 0) {
                    log("ЛЕЧЕНИЕ: " + describe(action.owner)
                        + " — нет повреждённого лёгкого пехотинца или лучника в радиусе 1 клетки.");
                    continue;
                }
                // The healer has a 50% chance to successfully heal each eligible ally.
                if (std::uniform_int_distribution<int>(0, 99)(randomEngine()) >= 50) {
                    log("ЛЕЧЕНИЕ: " + describe(action.owner) + " — попытка не сработала (шанс 50%).");
                    continue;
                }
                if (action.target->health() >= action.target->maxHealth()) {
                    log("ЛЕЧЕНИЕ: выбранный союзник уже восстановил здоровье.");
                    continue;
                }
                const int before = action.target->health();
                const int after = std::min(action.target->maxHealth(), before + healer->power());
                action.target->setHealth(after);
                const int healed = after - before;
                log("ЛЕЧЕНИЕ: " + describe(action.owner) + " восстановил " + std::to_string(healed)
                    + " HP союзнику " + describe(action.target) + ".");

            } else if (action.ability == Ability::Clone) {
                auto* wizard = dynamic_cast<Wizard*>(realOwner);
                if (!wizard) continue;
                if (!action.target || action.target->health() <= 0) {
                    log("КЛОНИРОВАНИЕ: " + describe(action.owner)
                        + " — рядом нет лёгкого пехотинца или лучника для клонирования.");
                    continue;
                }
                if (std::uniform_int_distribution<int>(0, 99)(randomEngine()) < wizard->cloneChance()) {
                    const Unit* clonePrototype = action.target->baseUnit();
                    auto clone = clonePrototype
                        ? prototypes_.createClone(*clonePrototype, action.target->health())
                        : nullptr;
                    if (clone) {
                        const int copiedHealth = action.target->health();
                        Army& ownerArmy = armyContaining(action.owner.get());
                        // Insert immediately before the wizard: the clone takes the
                        // wizard's previous position and therefore stands in front.
                        ownerArmy.insertBefore(action.owner.get(), clone, formation_ == FormationType::WideBridge);
                        log("КЛОНИРОВАНИЕ: " + describe(action.owner) + " создал копию юнита "
                            + localizedUnitName(action.target) + " (исходный юнит: " + describe(action.target)
                            + ") с HP=" + std::to_string(copiedHealth) + " и поставил её перед собой.");
                    } else {
                        log("КЛОНИРОВАНИЕ: не удалось создать копию.");
                    }
                } else {
                    log("КЛОНИРОВАНИЕ: " + describe(action.owner) + " — неудача (шанс "
                        + std::to_string(wizard->cloneChance()) + "%).");
                }

            } else if (action.ability == Ability::Support) {
                if (!action.target || dynamic_cast<LightInfantry*>(realOwner) == nullptr || !isHeavy(action.target)) continue;
                Unit* heavyBase = action.target->baseUnit();
                if (std::find(processedSupportTargets.begin(), processedSupportTargets.end(), heavyBase)
                    != processedSupportTargets.end()) {
                    continue; // One support buff per heavy infantryman per round.
                }
                processedSupportTargets.push_back(heavyBase);
                std::vector<BuffType> available;
                for (BuffType type : {BuffType::Shield, BuffType::Helm, BuffType::Horse, BuffType::Spear}) {
                    if (!hasBuff(action.target, type)) available.push_back(type);
                }
                if (available.empty()) {
                    log("БАФФ: " + describe(action.target) + " уже имеет все доступные усиления.");
                    continue;
                }
                std::uniform_int_distribution<std::size_t> pick(0, available.size() - 1);
                const BuffType chosen = available[pick(randomEngine())];
                auto decorated = makeBuff(chosen, action.target);
                Army& targetArmy = armyContaining(action.target.get());
                if (!targetArmy.replace(action.target.get(), decorated)) {
                    log("БАФФ: не удалось обновить запись тяжёлого пехотинца в армии.");
                    continue;
                }
                const auto [atk, def] = buffBonuses(chosen);
                std::string bonus;
                if (atk > 0) bonus += "+" + std::to_string(atk) + " АТК";
                if (def > 0) {
                    if (!bonus.empty()) bonus += ", ";
                    bonus += "+" + std::to_string(def) + " ЗАЩ";
                }
                log("БАФФ: " + describe(action.owner) + " усилил союзника " + describe(decorated)
                    + ": получен бафф «" + buffName(chosen) + "»"
                    + (bonus.empty() ? std::string{} : " (" + bonus + ")") + ".");
            }
        }
    }
    static std::pair<int, int> buffBonuses(BuffType type) {
        switch (type) {
            case BuffType::Shield: return {0, 3};
            case BuffType::Helm: return {0, 2};
            case BuffType::Horse: return {2, 1};
            case BuffType::Spear: return {3, 0};
        }
        return {0, 0};
    }
    void tryBreakTopBuff(const std::shared_ptr<Unit>& target) {
        auto buff = std::dynamic_pointer_cast<BuffDecorator>(target);
        if (!buff || randomUnit() >= buff->removeChance()) return;
        const std::string targetDescription = describe(target);
        // Do not move the wrapped unit out of the decorator here. resolveCombat()
        // keeps shared_ptr snapshots of the front line for the current round.
        // Those snapshots may still refer to this decorator after it is replaced
        // in the Army. Moving inner_ out would leave the snapshot with a null
        // inner pointer and the next health()/hit() call would crash.
        auto inner = buff->inner(); // take a shared_ptr copy; keep old snapshots valid
        Army& targetArmy = armyContaining(target.get());
        targetArmy.replace(target.get(), std::move(inner));
        log("БАФФ: с юнита " + targetDescription + " снят бафф «" + buffName(buff->buffType()) + "».");
    }
    void cleanupDead() {
        auto removeFrom = [this](Army& army) {
            const auto& beforeUnits = army.units();
            bool deadBeforeLiving = false;
            bool survivorWasBehindDead = false;
            std::array<bool, 3> deadSeenInWideLane{false, false, false};
            bool survivorBehindDeadInWideLane = false;

            for (std::size_t i = 0; i < beforeUnits.size(); ++i) {
                const auto& unit = beforeUnits[i];
                const bool dead = !unit || unit->health() <= 0;
                if (dead) {
                    deadBeforeLiving = true;
                    if (formation_ == FormationType::WideBridge) {
                        const std::size_t lane = army.wideLaneAt(i);
                        if (lane < deadSeenInWideLane.size()) deadSeenInWideLane[lane] = true;
                    }
                    if (unit && unit->health() <= 0) {
                        log("ПОГИБ: " + describe(army, unit) + ".");
                        playDeathSound();
                    }
                    continue;
                }

                if (deadBeforeLiving) survivorWasBehindDead = true;
                if (formation_ == FormationType::WideBridge) {
                    const std::size_t lane = army.wideLaneAt(i);
                    if (lane < deadSeenInWideLane.size() && deadSeenInWideLane[lane])
                        survivorBehindDeadInWideLane = true;
                }
            }

            army.removeDead();
            bool formationAdvanced = survivorWasBehindDead;
            if (formation_ == FormationType::WideBridge) {
                const std::size_t movedToUpperLanes = army.compactWideLanes();
                formationAdvanced = survivorBehindDeadInWideLane || movedToUpperLanes > 0;
            }

            if (formationAdvanced && army.aliveCount() > 0) {
                log("ПЕРЕСТРОЕНИЕ: команда «" + army.name()
                    + "» продвинула бойцов вперёд и заняла освободившиеся передние позиции.");
            }
        };
        removeFrom(a_);
        removeFrom(b_);
    }
    void checkDraw() {
        const int current = a_.totalHealth() + b_.totalHealth();
        if (current != lastTotalHp_) {
            lastTotalHp_ = current;
            roundsWithoutDamage_ = 0;
            return;
        }
        ++roundsWithoutDamage_;
        if (roundsWithoutDamage_ >= 10) {
            isDraw_ = true;
            log("НИЧЬЯ: 10 раундов без изменения суммарного здоровья");
        }
    }
};

// -----------------------------------------------------------------------------

} // namespace war

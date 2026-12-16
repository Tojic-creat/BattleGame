#pragma once
#include "units.hpp"

namespace war {

// Army and factory.
// -----------------------------------------------------------------------------
class Army {
public:
    explicit Army(std::string name = "Army") : name_(std::move(name)) {}
    const std::string& name() const { return name_; }
    void setName(std::string name) { name_ = std::move(name); }
    const std::vector<std::shared_ptr<Unit>>& units() const { return units_; }
    std::vector<std::shared_ptr<Unit>>& units() { return units_; }

    void add(std::shared_ptr<Unit> unit) {
        if (!unit) return;
        wideBridgeLanes_[unit.get()] = units_.size() % 3;
        units_.push_back(std::move(unit));
    }

    // Wide-bridge lane metadata is kept separately from vector order. This
    // allows a wizard to insert a clone immediately in front of itself in the
    // same lane without shifting the wizard into a neighbouring lane.
    std::size_t wideLaneAt(std::size_t index) const {
        if (index >= units_.size() || !units_[index]) return index % 3;
        const auto it = wideBridgeLanes_.find(units_[index].get());
        return it == wideBridgeLanes_.end() ? index % 3 : it->second;
    }

    std::size_t wideDepthAt(std::size_t index) const {
        if (index >= units_.size()) return 0;
        const std::size_t lane = wideLaneAt(index);
        std::size_t depth = 0;
        // Dead units do not occupy a cell. A living unit behind a fallen
        // front-line fighter immediately takes that fighter's depth position.
        for (std::size_t i = 0; i < index; ++i) {
            if (units_[i] && units_[i]->health() > 0 && wideLaneAt(i) == lane) ++depth;
        }
        return depth;
    }

    // Close empty vertical lanes on the wide bridge. Lane 0 is the uppermost
    // lane, so if it becomes empty, the surviving lanes move upward together.
    // Relative order and depth inside each lane are preserved.
    std::size_t compactWideLanes() {
        std::array<bool, 3> occupied{false, false, false};
        for (std::size_t i = 0; i < units_.size(); ++i) {
            if (!units_[i] || units_[i]->health() <= 0) continue;
            const std::size_t lane = wideLaneAt(i);
            if (lane < occupied.size()) occupied[lane] = true;
        }

        std::array<std::size_t, 3> newLane{0, 0, 0};
        std::size_t nextLane = 0;
        for (std::size_t lane = 0; lane < occupied.size(); ++lane) {
            if (occupied[lane]) newLane[lane] = nextLane++;
        }

        std::size_t movedUnits = 0;
        for (std::size_t i = 0; i < units_.size(); ++i) {
            const auto& unit = units_[i];
            if (!unit) continue;
            const std::size_t oldLane = wideLaneAt(i);
            const std::size_t replacementLane = oldLane < newLane.size() ? newLane[oldLane] : 0;
            if (oldLane != replacementLane && unit->health() > 0) ++movedUnits;
            wideBridgeLanes_[unit.get()] = replacementLane;
        }
        return movedUnits;
    }

    void setWideLane(Unit* unit, std::size_t lane) {
        if (unit && lane < 3) wideBridgeLanes_[unit] = lane;
    }

    bool defeated() const { return aliveCount() == 0; }
    int aliveCount() const {
        return static_cast<int>(std::count_if(units_.begin(), units_.end(), [](const auto& u) { return u && u->health() > 0; }));
    }
    int totalCost() const {
        int total = 0; for (const auto& u : units_) if (u) total += u->cost(); return total;
    }
    int totalHealth() const {
        int total = 0; for (const auto& u : units_) if (u && u->health() > 0) total += u->health(); return total;
    }
    bool replace(Unit* oldUnit, std::shared_ptr<Unit> replacement) {
        if (!replacement) return false;
        for (std::size_t i = 0; i < units_.size(); ++i) {
            if (units_[i].get() == oldUnit) {
                const std::size_t lane = wideLaneAt(i);
                wideBridgeLanes_.erase(oldUnit);
                units_[i] = std::move(replacement);
                wideBridgeLanes_[units_[i].get()] = lane;
                return true;
            }
        }
        return false;
    }
    bool insertBefore(Unit* before, std::shared_ptr<Unit> newUnit, bool keepBeforeLane = false) {
        if (!newUnit) return false;
        for (auto it = units_.begin(); it != units_.end(); ++it) {
            if (it->get() == before) {
                const std::size_t index = static_cast<std::size_t>(std::distance(units_.begin(), it));
                const std::size_t lane = keepBeforeLane ? wideLaneAt(index) : index % 3;
                wideBridgeLanes_[newUnit.get()] = lane;
                units_.insert(it, std::move(newUnit));
                return true;
            }
        }
        wideBridgeLanes_[newUnit.get()] = units_.size() % 3;
        units_.push_back(std::move(newUnit));
        return false;
    }
    bool contains(const Unit* unit) const {
        return std::any_of(units_.begin(), units_.end(), [unit](const auto& p) { return p.get() == unit; });
    }
    std::size_t removeDead() {
        const std::size_t before = units_.size();
        for (const auto& unit : units_) {
            if (!unit || unit->health() <= 0) {
                if (unit) wideBridgeLanes_.erase(unit.get());
            }
        }
        units_.erase(std::remove_if(units_.begin(), units_.end(), [](const auto& u) { return !u || u->health() <= 0; }), units_.end());
        return before - units_.size();
    }
private:
    std::string name_;
    std::vector<std::shared_ptr<Unit>> units_;
    std::unordered_map<const Unit*, std::size_t> wideBridgeLanes_;
};


} // namespace war

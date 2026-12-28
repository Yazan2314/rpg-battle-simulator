#ifndef EVENT_H
#define EVENT_H

#include <memory>
#include <string>
#include <vector>

using std::shared_ptr;
using std::string;
using std::vector;

class Encounter {
public:
    virtual ~Encounter() = default;
    virtual string getDescription() const = 0;
    virtual string getType() const = 0;
    virtual int getCombatPower() const { return 0; }
    virtual int getLoot() const { return 0; }
    virtual int getDamage() const { return 0; }
};

/* ---------------------------------- Monsters ---------------------------------- */

class Monster : public Encounter {
protected:
    int combatPower;
    int loot;
    int damage;

    Monster(int combatPower, int loot, int damage)
        : combatPower(combatPower), loot(loot), damage(damage) {}

public:
    int getCombatPower() const override { return combatPower; }
    int getLoot() const override { return loot; }
    int getDamage() const override { return damage; }

    /** Adds 2 combat power for each of the given number of monsters */
    void increaseCombatPower(int num = 1) { combatPower += 2 * num; }

    string getDescription() const override {
        return getType() + " (power " + std::to_string(combatPower) + ", loot " + std::to_string(loot) +
               ", damage " + std::to_string(damage) + ")";
    }
};

class Snail : public Monster {
public:
    Snail() : Monster(5, 2, 10) {}
    string getType() const override { return "Snail"; }
};

class Slime : public Monster {
public:
    Slime() : Monster(12, 5, 25) {}
    string getType() const override { return "Slime"; }
};

class Balrog : public Monster {
public:
    Balrog() : Monster(15, 100, 9001) {}
    string getType() const override { return "Balrog"; }
};

/** A group of monsters that fights as one: its stats are the sum of its members' */
class Pack : public Monster {
    int size;
    vector<shared_ptr<Monster>> monsters;

public:
    /**
     * @param monsters - every monster in the pack, including those of nested packs
     * @param size - number of direct members, where a nested pack counts as one
    */
    Pack(const vector<shared_ptr<Monster>>& monsters, int size)
        : Monster(0, 0, 0), size(size), monsters(monsters) {
        for (const auto& monster : monsters) {
            combatPower += monster->getCombatPower();
            loot += monster->getLoot();
            damage += monster->getDamage();
        }
    }

    const vector<shared_ptr<Monster>>& getMonsters() const { return monsters; }
    string getType() const override { return "Pack"; }
    string getDescription() const override {
        return "Pack of " + std::to_string(size) + " members (power " + std::to_string(combatPower) +
               ", loot " + std::to_string(loot) + ", damage " + std::to_string(damage) + ")";
    }
};

/* ------------------------------- Special events ------------------------------- */

class SpecialEvent : public Encounter {
public:
    string getDescription() const override { return getType(); }
};

class SolarEclipse : public SpecialEvent {
public:
    string getType() const override { return "SolarEclipse"; }
};

class PotionsMerchant : public SpecialEvent {
public:
    string getType() const override { return "PotionsMerchant"; }
};

/* ------------------------------------ Event ----------------------------------- */

class Event {
    shared_ptr<Encounter> encounter;

public:
    explicit Event(const shared_ptr<Encounter>& encounter) : encounter(encounter) {}

    string getDescription() const { return encounter->getDescription(); }
    string getType() const { return encounter->getType(); }
    shared_ptr<Encounter> getEncounter() const { return encounter; }
};

#endif // EVENT_H

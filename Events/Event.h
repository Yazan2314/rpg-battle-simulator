#ifndef EVENT_H
#define EVENT_H

#include <memory>
#include <string>
#include <vector>

using std::shared_ptr;
using std::string;
using std::vector;

class Player;

class Encounter {
public:
    virtual ~Encounter() = default;
    virtual string getDescription() const = 0;
    virtual string getType() const = 0;

    /**
     * Plays the encounter in a single step, the way the text version does
     *
     * @return - a message that says what happened to the player
    */
    virtual string play(Player& player) = 0;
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
    int getCombatPower() const { return combatPower; }
    int getLoot() const { return loot; }
    int getDamage() const { return damage; }

    string play(Player& player) override;

    /** Called when a fight ends with a winner, for monsters that change after every fight */
    virtual void afterFight() {}

    /** @return - the health the monster starts a turn-based battle with */
    virtual int getHealthPoints() const { return 4 * combatPower; }

    /** @return - true if the monster uses its big attack in the given turn of a battle, starting from 1 */
    virtual bool isBigAttack(int turn) const { return turn % 3 == 0; }

    /** @return - how much health the monster's attack takes in the given turn of a battle */
    virtual int getAttack(int turn) const { return isBigAttack(turn) ? damage : combatPower / 2; }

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
    void afterFight() override { combatPower += 2; }
};

/** A group of monsters that fights as one: its stats are the sum of its members' */
class Pack : public Monster {
    vector<shared_ptr<Monster>> monsters;

public:
    /** @param monsters - the members of the pack, which can be packs too */
    explicit Pack(const vector<shared_ptr<Monster>>& monsters) : Monster(0, 0, 0), monsters(monsters) {
        for (const auto& monster : monsters) {
            combatPower += monster->getCombatPower();
            loot += monster->getLoot();
            damage += monster->getDamage();
        }
    }

    const vector<shared_ptr<Monster>>& getMonsters() const { return monsters; }
    string getType() const override { return "Pack"; }
    void afterFight() override {
        combatPower = 0;
        for (const auto& monster : monsters) {
            monster->afterFight();
            combatPower += monster->getCombatPower();
        }
    }
    string getDescription() const override {
        return "Pack of " + std::to_string(monsters.size()) + " members (power " + std::to_string(combatPower) +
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
    string play(Player& player) override;
};

class PotionsMerchant : public SpecialEvent {
public:
    string getType() const override { return "PotionsMerchant"; }
    string play(Player& player) override;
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

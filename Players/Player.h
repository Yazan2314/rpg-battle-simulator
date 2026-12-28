#ifndef PLAYER_H
#define PLAYER_H

#include <string>
#include <memory>

using std::string;

class Battle;
class Player;

/** What a player can do in a turn of a battle */
enum class Move { Attack, Defend, Skill, Potion, Run };

class Character {
public:
    virtual ~Character() = default;
    virtual string getCharacter()=0;

    /** Buys and drinks potions, and returns how many */
    virtual int buyPotions(Player& player)=0;

    /** @return - true to spend coins on a potion to carry, false to spend them on training */
    virtual bool prefersPotion(const Player& player)=0;

    /** Decides what to do in the next turn of a battle */
    virtual Move chooseMove(const Battle& battle)=0;
};

class Responsible : public Character {
    string getCharacter() override {
        return "Responsible";
    }
    int buyPotions(Player& player) override;
    bool prefersPotion(const Player& player) override;
    Move chooseMove(const Battle& battle) override;
};
class RiskTaking : public Character {
    string getCharacter() override{
        return "RiskTaking";
    }
    int buyPotions(Player& player) override;
    bool prefersPotion(const Player& player) override;
    Move chooseMove(const Battle& battle) override;
};

class Job {
public:
    virtual ~Job() = default;
    virtual string getJob()=0;
    virtual string getStrategy() = 0;
    virtual bool usingMagic() = 0;

    virtual int getStartingHealth() const { return 100; }
    virtual int getStartingCoins() const { return 10; }
    virtual int getCombatPower(int force, int level) const { return force + level; }

    /** @return - the health that winning a fight costs */
    virtual int getWinningCost() const { return 0; }

    /* The special skill of the job, which can be used once in every battle */
    virtual string getSkillName() const = 0;
    virtual string getSkillDetails() const = 0;
    virtual void useSkill(Battle& battle, int roll) const = 0;
};
class Warrior : public Job{
    string getJob() override {
        return "Warrior";
    }
    string getStrategy() override {
        return "CloseFighter";
    }
    bool usingMagic() override {
        return false;
    }
    int getStartingHealth() const override { return 150; }
    int getCombatPower(int force, int level) const override { return 2 * force + level; }
    int getWinningCost() const override { return 10; }

    string getSkillName() const override { return "Heavy hit"; }
    string getSkillDetails() const override { return "2x hit"; }
    void useSkill(Battle& battle, int roll) const override;
};
class Archer : public Job{
    string getJob() override {
        return "Archer";
    }
    string getStrategy() override {
        return "DistanceFighter";
    }
    bool usingMagic() override {
        return false;
    }
    int getStartingCoins() const override { return 20; }

    string getSkillName() const override { return "Quick shot"; }
    string getSkillDetails() const override { return "2x, no hit back"; }
    void useSkill(Battle& battle, int roll) const override;
};
class Magician : public Job{
    string getJob() override {
        return "Magician";
    }
    string getStrategy() override {
        return "DistanceFighter";
    }
    bool usingMagic() override {
        return true;
    }

    string getSkillName() const override { return "Fireball"; }
    string getSkillDetails() const override { return "3x hit"; }
    void useSkill(Battle& battle, int roll) const override;
};

class Player {
protected:
    string name;
    int level;
    int force;
    int currentHP;
    int maxHP;
    int coins;
    int potions;

    std::shared_ptr<Job> job;
    std::shared_ptr<Character> character;

public:
    Player(const string& name, const std::shared_ptr<Job>& job, const std::shared_ptr<Character>& character);

    /**
     * Gets the description of the player
     *
     * @return - description of the player
    */
    string getDescription() const;

    /**
     * Gets the name of the player
     *
     * @return - name of the player
    */
    string getName() const;

    /**
     * Gets the current level of the player
     *
     * @return - level of the player
    */
    int getLevel() const;

    /**
     * Gets the of force the player has
     *
     * @return - force points of the player
    */
    int getForce() const;

    /**
     * Gets the amount of health points the player currently has
     *
     * @return - health points of the player
    */
    int getHealthPoints() const;

    /**
     * Gets the amount of coins the player has
     *
     * @return - coins of the player
    */
    int getCoins() const;

    int getMaxHealthPoints() const;

    /** @return - how many potions the player carries */
    int getPotions() const;

    const std::shared_ptr<Job>& getJob() const;

    const std::shared_ptr<Character>& getCharacter() const;

    int getCombatPower() const;

    void updateForce();

    /** Gains a level and the given amount of coins */
    void winFight(int loot);

    void loseHealth(int damage);

    /**
     * Buys a single potion and drinks it, if the player is hurt and can afford it
     *
     * @return - true if a potion was bought
    */
    bool buyPotion();

    /**
     * Buys a potion to carry, for drinking during a battle
     *
     * @return - true if the player could afford it
    */
    bool packPotion();

    /** Drinks one of the potions the player carries */
    void drinkPotion();

    /**
     * Pays coins to gain one force
     *
     * @return - true if the player could afford it
    */
    bool train();

    /** Buys potions the way the player's character would, and returns how many */
    int buyPotions();
};

#endif // PLAYER_H

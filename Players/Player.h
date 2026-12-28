#ifndef PLAYER_H
#define PLAYER_H

#include <string>
#include <memory>

using std::string;

class Encounter;

class Character {
public:
    virtual ~Character() = default;
    virtual string getCharacter()=0;

    /** Decides whether to fight or run, given how many of the six die rolls would win */
    virtual bool wantsToFight(int winningRolls)=0;
};

class Responsible : public Character {
    string getCharacter() override {
        return "Responsible";
    }
    bool wantsToFight(int winningRolls) override {
        return winningRolls >= 4;
    }
};
class RiskTaking : public Character {
    string getCharacter() override{
        return "RiskTaking";
    }
    bool wantsToFight(int winningRolls) override {
        return winningRolls >= 2;
    }
};

class Job {
public:
    virtual ~Job() = default;
    virtual string getJob()=0;
    virtual string getStrategy() = 0;
    virtual bool usingMagic() = 0;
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
};

class Player {
protected:
    string name;
    int level;
    int force;
    int currentHP;
    int maxHP;
    int coins;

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

    const std::shared_ptr<Job>& getJob() const;

    int getCombatPower() const;

    void updateForce();

    /**
     * Buys a single potion, if the player is hurt and can afford it
     *
     * @return - true if a potion was bought
    */
    bool buyPotion();

    /**
     * Pays coins to gain one force
     *
     * @return - true if the player could afford it
    */
    bool train();

    /** Buys potions the way the player's character would, and returns how many */
    int buyPotions();

    /**
     * Fights a monster. The player wins with a combat power higher than the monster's
     *
     * @param roll - die roll added to the combat power, or 0 to fight without a die
     *
     * @return - true if the player won
    */
    bool fight(const std::shared_ptr<Encounter>& monster, int roll = 0);

    /** @return - how many of the rolls 1 to 6 would win a fight against the monster */
    int countWinningRolls(const Encounter& monster) const;

    /** @return - true if the player's character would rather fight the monster than run */
    bool wantsToFight(const Encounter& monster) const;

    string playEncounter(const std::shared_ptr<Encounter>& encounter);

};

#endif // PLAYER_H

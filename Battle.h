#pragma once

#include "Events/Event.h"
#include "Players/Player.h"

/**
 * A turn-based fight between a player and a monster.
 * In every turn the player makes a move, and then the monster attacks.
*/
class Battle {
private:
    Player& player;
    Monster& monster;
    int monsterMaxHealth;
    int monsterHealth;
    int turn = 1;
    bool isSkillUsed = false;
    bool isAttackBlocked = false;
    bool hasPlayerRun = false;
    double hitBoost = 1; // Defending makes the next hit stronger

public:
    Battle(Player& player, Monster& monster);

    const Player& getPlayer() const { return player; }
    int getMonsterHealth() const { return monsterHealth; }
    int getMonsterMaxHealth() const { return monsterMaxHealth; }

    /** @return - how much health the monster's attack in this turn takes */
    int getNextAttack() const { return monster.getAttack(turn); }
    bool isBigAttackNext() const { return monster.isBigAttack(turn); }

    /** @return - the health that normal attacks take from the player until the monster is dead, 0 if one hit is enough */
    int getExpectedDamage() const;

    /** @return - how many times stronger the next hit will be if the player defends now */
    double getDefendBoost() const { return isBigAttackNext() ? 2 : 1.5; }

    /** @return - the damage of a hit, including the boost from defending */
    int getBoostedDamage(int damage) const { return static_cast<int>(damage * hitBoost); }

    /** @return - true if the player won, died or ran */
    bool isOver() const;

    /** @return - false for a potion the player doesn't have or a skill that was already used */
    bool canPlay(Move move) const;

    /**
     * Plays the player's part of the turn
     *
     * @param roll - die roll, which makes attacks and skills stronger
    */
    void playMove(Move move, int roll);

    /** Plays the monster's part of the turn */
    void playMonsterAttack();

    /* What moves and skills are made of */
    void hitMonster(int damage);
    void blockNextAttack() { isAttackBlocked = true; }
};

#include "Battle.h"

#include <algorithm>

Battle::Battle(Player& player, Monster& monster)
    : player(player), monster(monster), monsterMaxHealth(monster.getHealthPoints()), monsterHealth(monsterMaxHealth) {}

int Battle::getExpectedDamage() const {
    const int lowestRoll = 1;
    const int hit = player.getCombatPower() + lowestRoll;
    const int hitsToWin = (monsterHealth + hit - 1) / hit;
    // The monster doesn't get to answer the last hit
    return (hitsToWin - 1) * monster.getAttack(1);
}

bool Battle::isOver() const {
    return monsterHealth == 0 || player.getHealthPoints() == 0 || hasPlayerRun;
}

bool Battle::canPlay(Move move) const {
    if (move == Move::Skill) {
        return !isSkillUsed;
    }
    if (move == Move::Potion) {
        return player.getPotions() > 0 && player.getHealthPoints() < player.getMaxHealthPoints();
    }
    return true;
}

void Battle::playMove(Move move, int roll) {
    switch (move) {
        case Move::Attack:
            hitMonster(player.getCombatPower() + roll);
            break;
        case Move::Defend:
            blockNextAttack();
            hitBoost = getDefendBoost();
            break;
        case Move::Skill:
            isSkillUsed = true;
            player.getJob()->useSkill(*this, roll);
            break;
        case Move::Potion:
            player.drinkPotion();
            break;
        case Move::Run:
            hasPlayerRun = true;
            break;
    }
}

void Battle::playMonsterAttack() {
    if (!isAttackBlocked) {
        player.loseHealth(getNextAttack());
        if (player.getHealthPoints() == 0) {
            monster.afterFight();
        }
    }
    isAttackBlocked = false;
    turn++;
}

void Battle::hitMonster(int damage) {
    monsterHealth = std::max(0, monsterHealth - getBoostedDamage(damage));
    hitBoost = 1;
    if (monsterHealth == 0) {
        player.winFight(monster.getLoot());
        // Unlike in the text version, winning never kills the player
        player.loseHealth(std::min(player.getJob()->getWinningCost(), player.getHealthPoints() - 1));
        monster.afterFight();
    }
}

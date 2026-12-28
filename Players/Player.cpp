#include "Player.h"

#include <algorithm>

#include "../Battle.h"

namespace {

const int POTION_PRICE = 5;
const int TRAINING_PRICE = 10;
const int DRINK_NOW_HEALING = 10;
const int BATTLE_POTION_HEALING = 30;

} // namespace

/* --------------------------------- Characters --------------------------------- */

int Responsible::buyPotions(Player& player) {
    int amount = 0;
    while (player.buyPotion()) {
        amount++;
    }
    return amount;
}

bool Responsible::prefersPotion(const Player& player) {
    return player.getPotions() < 3;
}

Move Responsible::chooseMove(const Battle& battle) {
    if (battle.isBigAttackNext() && battle.getExpectedDamage() > 0) {
        return Move::Defend;
    }
    if (battle.getExpectedDamage() * 3 > battle.getPlayer().getHealthPoints() * 2) {
        return battle.canPlay(Move::Potion) ? Move::Potion : Move::Run;
    }
    return battle.canPlay(Move::Skill) ? Move::Skill : Move::Attack;
}

int RiskTaking::buyPotions(Player& player) {
    return player.getHealthPoints() < 50 && player.buyPotion() ? 1 : 0;
}

bool RiskTaking::prefersPotion(const Player& player) {
    return player.getPotions() < 1;
}

Move RiskTaking::chooseMove(const Battle& battle) {
    if (battle.getExpectedDamage() >= battle.getPlayer().getHealthPoints()) {
        return battle.canPlay(Move::Potion) ? Move::Potion : Move::Run;
    }
    if (battle.getNextAttack() >= battle.getPlayer().getHealthPoints() && battle.getExpectedDamage() > 0) {
        return Move::Defend;
    }
    return battle.canPlay(Move::Skill) ? Move::Skill : Move::Attack;
}

/* ------------------------------------ Jobs ------------------------------------ */

void Warrior::useSkill(Battle& battle, int roll) const {
    battle.hitMonster(2 * battle.getPlayer().getCombatPower() + roll);
}

void Archer::useSkill(Battle& battle, int roll) const {
    battle.hitMonster(2 * battle.getPlayer().getCombatPower() + roll);
    battle.blockNextAttack();
}

void Magician::useSkill(Battle& battle, int roll) const {
    battle.hitMonster(3 * battle.getPlayer().getCombatPower() + roll);
}

/* ----------------------------------- Player ----------------------------------- */

Player::Player(const string& name, const std::shared_ptr<Job>& job, const std::shared_ptr<Character>& character)
    : name(name), level(1), force(5), currentHP(job->getStartingHealth()), maxHP(currentHP),
      coins(job->getStartingCoins()), potions(1), job(job), character(character) {}

string Player::getDescription() const {
    return name + ", " + job->getJob() + " with " + character->getCharacter() + " character (level " +
           std::to_string(level) + ", force " + std::to_string(force) + ")";
}

string Player::getName() const {
    return name;
}

int Player::getLevel() const {
    return level;
}

int Player::getForce() const {
    return force;
}

int Player::getHealthPoints() const {
    return currentHP;
}

int Player::getCoins() const {
    return coins;
}

int Player::getMaxHealthPoints() const {
    return maxHP;
}

int Player::getPotions() const {
    return potions;
}

const std::shared_ptr<Job>& Player::getJob() const {
    return job;
}

const std::shared_ptr<Character>& Player::getCharacter() const {
    return character;
}

int Player::getCombatPower() const {
    return job->getCombatPower(force, level);
}

void Player::updateForce() {
    if (job->usingMagic()) {
        force++;
    } else {
        force = std::max(0, force - 1);
    }
}

void Player::winFight(int loot) {
    level++;
    coins += loot;
}

void Player::loseHealth(int damage) {
    currentHP = std::max(0, currentHP - damage);
}

bool Player::buyPotion() {
    if (currentHP >= maxHP || coins < POTION_PRICE) {
        return false;
    }
    coins -= POTION_PRICE;
    currentHP = std::min(maxHP, currentHP + DRINK_NOW_HEALING);
    return true;
}

bool Player::packPotion() {
    if (coins < POTION_PRICE) {
        return false;
    }
    coins -= POTION_PRICE;
    potions++;
    return true;
}

void Player::drinkPotion() {
    potions--;
    currentHP = std::min(maxHP, currentHP + BATTLE_POTION_HEALING);
}

bool Player::train() {
    if (coins < TRAINING_PRICE) {
        return false;
    }
    coins -= TRAINING_PRICE;
    force++;
    return true;
}

int Player::buyPotions() {
    return character->buyPotions(*this);
}

#include "Player.h"

#include <algorithm>

#include "../Events/Event.h"

namespace {

// Balrogs grow stronger after every fight, whether they fight alone or in a pack.
void strengthenBalrogs(const std::shared_ptr<Encounter>& encounter) {
    if (auto balrog = std::dynamic_pointer_cast<Balrog>(encounter)) {
        balrog->increaseCombatPower();
    } else if (auto pack = std::dynamic_pointer_cast<Pack>(encounter)) {
        int balrogCount = 0;
        for (const auto& monster : pack->getMonsters()) {
            if (monster->getType() == "Balrog") {
                ++balrogCount;
            }
        }
        pack->increaseCombatPower(balrogCount);
    }
}

} // namespace

Player::Player(const string& name, const std::shared_ptr<Job>& job, const std::shared_ptr<Character>& character)
    : name(name), level(1), force(5), job(job), character(character) {
    coins = job->getJob() == "Archer" ? 20 : 10;
    maxHP = job->getJob() == "Warrior" ? 150 : 100;
    currentHP = maxHP;
}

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

const std::shared_ptr<Job>& Player::getJob() const {
    return job;
}

int Player::getCombatPower() const {
    if (job->getJob() == "Warrior") {
        return force * 2 + level;
    }
    return force + level;
}

void Player::updateForce() {
    if (job->usingMagic()) {
        force++;
    } else {
        force = std::max(0, force - 1);
    }
}

bool Player::buyPotion() {
    const int price = 5;
    const int healing = 10;
    if (currentHP >= maxHP || coins < price) {
        return false;
    }
    coins -= price;
    currentHP = std::min(maxHP, currentHP + healing);
    return true;
}

bool Player::train() {
    const int price = 10;
    if (coins < price) {
        return false;
    }
    coins -= price;
    force++;
    return true;
}

int Player::buyPotions() {
    int amount = 0;
    if (character->getCharacter() == "Responsible") {
        while (buyPotion()) {
            amount++;
        }
    } else if (currentHP < 50 && buyPotion()) {
        amount++;
    }
    return amount;
}

bool Player::fight(const std::shared_ptr<Encounter>& monster, int roll) {
    const bool won = getCombatPower() + roll > monster->getCombatPower();
    if (won) {
        level++;
        coins += monster->getLoot();
        if (job->getStrategy() == "CloseFighter") {
            currentHP = std::max(0, currentHP - 10);
        }
    } else {
        currentHP = std::max(0, currentHP - monster->getDamage());
    }
    strengthenBalrogs(monster);
    return won;
}

int Player::countWinningRolls(const Encounter& monster) const {
    const int lowestWinningRoll = monster.getCombatPower() - getCombatPower() + 1;
    return std::clamp(7 - lowestWinningRoll, 0, 6);
}

bool Player::wantsToFight(const Encounter& monster) const {
    return character->wantsToFight(countWinningRolls(monster));
}

string Player::playEncounter(const std::shared_ptr<Encounter>& encounter) {
    const string type = encounter->getType();

    if (type == "SolarEclipse") {
        const int previousForce = force;
        updateForce();
        return std::to_string(force - previousForce);
    }
    if (type == "PotionsMerchant") {
        return std::to_string(buyPotions());
    }

    return fight(encounter) ? "Won" : "Lost";
}

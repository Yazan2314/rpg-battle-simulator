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

int Player::buyPotions() {
    const int price = 5;
    const int healing = 10;
    int amount = 0;
    if (character->getCharacter() == "Responsible") {
        while (currentHP < maxHP && coins >= price) {
            coins -= price;
            currentHP = std::min(maxHP, currentHP + healing);
            amount++;
        }
    } else if (currentHP < 50 && coins >= price) {
        coins -= price;
        currentHP += healing;
        amount++;
    }
    return amount;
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

    const bool won = getCombatPower() > encounter->getCombatPower();
    if (won) {
        level++;
        coins += encounter->getLoot();
        if (job->getStrategy() == "CloseFighter") {
            currentHP = std::max(0, currentHP - 10);
        }
    } else {
        currentHP = std::max(0, currentHP - encounter->getDamage());
    }
    strengthenBalrogs(encounter);
    return won ? "Won" : "Lost";
}

// Tests the rules of the turn-based battles, which the text version doesn't use

#include <iostream>
#include <memory>

#include "Battle.h"

using std::make_shared;
using std::shared_ptr;

static int failures = 0;

static void check(bool condition, const string& name) {
    if (!condition) {
        std::cout << "Failed: " << name << std::endl;
        failures++;
    }
}

static Player createPlayer(const shared_ptr<Job>& job) {
    return Player("Daniel", job, make_shared<Responsible>());
}

static void testMoves() {
    Player player = createPlayer(make_shared<Magician>()); // Power 6
    Slime slime; // Power 12, damage 25
    Battle battle(player, slime);
    check(battle.getMonsterHealth() == 48, "a monster starts with 4 times its power");
    check(!battle.canPlay(Move::Potion), "a healthy player can't drink");

    battle.playMove(Move::Attack, 4);
    check(battle.getMonsterHealth() == 38, "an attack takes power + roll");
    battle.playMonsterAttack();
    check(player.getHealthPoints() == 94, "a normal attack takes half of the monster's power");

    battle.playMove(Move::Potion, 0);
    check(player.getHealthPoints() == 100 && player.getPotions() == 0, "a potion can't heal above the maximum");
    battle.playMonsterAttack();

    check(battle.isBigAttackNext() && battle.getNextAttack() == 25, "the third attack is big");
    battle.playMove(Move::Defend, 0);
    battle.playMonsterAttack();
    check(player.getHealthPoints() == 94, "defending blocks the attack");
    check(!battle.isBigAttackNext(), "the fourth attack is normal");

    battle.playMove(Move::Run, 0);
    check(battle.isOver() && player.getLevel() == 1, "running ends the battle without a level");
}

static void testDefendBoost() {
    Player player = createPlayer(make_shared<Magician>()); // Power 6
    Balrog balrog; // Health 60
    Battle battle(player, balrog);
    battle.playMove(Move::Defend, 0);
    battle.playMonsterAttack();
    battle.playMove(Move::Attack, 4);
    check(battle.getMonsterHealth() == 60 - 15, "a hit after blocking a normal attack is 1.5 times stronger");
    battle.playMonsterAttack();

    battle.playMove(Move::Defend, 0);
    battle.playMonsterAttack();
    battle.playMove(Move::Skill, 1);
    check(battle.getMonsterHealth() == 45 - 38, "a skill after blocking a big attack is 2 times stronger");
    battle.playMonsterAttack();

    battle.playMove(Move::Attack, 0);
    check(battle.getMonsterHealth() == 1, "the boost is for one hit only");
}

static void testSkills() {
    Slime slime;
    Player warrior = createPlayer(make_shared<Warrior>()); // Power 11
    Battle warriorBattle(warrior, slime);
    warriorBattle.playMove(Move::Skill, 1);
    check(warriorBattle.getMonsterHealth() == 48 - 23, "the Warrior hits twice as hard");
    check(!warriorBattle.canPlay(Move::Skill), "a skill can be used once in a battle");

    Player archer = createPlayer(make_shared<Archer>());
    Battle archerBattle(archer, slime);
    archerBattle.playMove(Move::Skill, 1);
    archerBattle.playMonsterAttack();
    check(archerBattle.getMonsterHealth() == 48 - 13, "the Archer hits twice as hard");
    check(archer.getHealthPoints() == 100, "the monster can't answer the Archer's skill");

    Player magician = createPlayer(make_shared<Magician>());
    Battle magicianBattle(magician, slime);
    magicianBattle.playMove(Move::Skill, 1);
    check(magicianBattle.getMonsterHealth() == 48 - 19, "the Magician hits three times as hard");
}

static void testWinning() {
    Player player = createPlayer(make_shared<Warrior>());
    player.loseHealth(145);
    const auto balrog = make_shared<Balrog>();
    Pack pack({make_shared<Snail>(), balrog});
    Battle battle(player, pack);
    battle.playMove(Move::Attack, 1000);
    check(battle.isOver() && player.getLevel() == 2 && player.getCoins() == 112, "winning gives a level and the loot");
    check(player.getHealthPoints() == 1, "winning doesn't kill a Warrior");
    check(pack.getCombatPower() == 22 && balrog->getCombatPower() == 17, "a Balrog in a pack grows after a fight");
}

/** Computer players once defended forever when they had little health left */
static void testCharactersFinish(const shared_ptr<Character>& character) {
    for (int health = 1; health <= 100; ++health) {
        Player player("Regev", make_shared<Archer>(), character);
        player.loseHealth(100 - health);
        Balrog balrog;
        Battle battle(player, balrog);
        int turns = 0;
        while (!battle.isOver() && turns < 100) {
            const Move move = character->chooseMove(battle);
            check(battle.canPlay(move), "computer players only choose legal moves");
            battle.playMove(move, 1);
            if (!battle.isOver()) {
                battle.playMonsterAttack();
            }
            turns++;
        }
        check(battle.isOver(), "computer players finish their battles");
    }
}

int main() {
    testMoves();
    testDefendBoost();
    testSkills();
    testWinning();
    testCharactersFinish(make_shared<Responsible>());
    testCharactersFinish(make_shared<RiskTaking>());
    return failures == 0 ? 0 : 1;
}

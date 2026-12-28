#include "Event.h"

#include "../Utilities.h"

string Monster::play(Player& player) {
    const bool won = player.getCombatPower() > combatPower;
    if (won) {
        player.winFight(loot);
        player.loseHealth(player.getJob()->getWinningCost());
    } else {
        player.loseHealth(damage);
    }
    afterFight();
    return won ? getEncounterWonMessage(player, loot) : getEncounterLostMessage(player, damage);
}

string SolarEclipse::play(Player& player) {
    const int previousForce = player.getForce();
    player.updateForce();
    return getSolarEclipseMessage(player, player.getForce() - previousForce);
}

string PotionsMerchant::play(Player& player) {
    return getPotionsPurchaseMessage(player, player.buyPotions());
}

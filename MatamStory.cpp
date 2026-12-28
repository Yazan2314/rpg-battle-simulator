#include "MatamStory.h"

#include <algorithm>
#include <cctype>
#include <exception>
#include <string>

#include "Utilities.h"

using std::istream;
using std::make_shared;
using std::shared_ptr;
using std::string;
using std::vector;

namespace {

const size_t MIN_EVENTS = 2;
const size_t MIN_PLAYERS = 2;
const size_t MAX_PLAYERS = 6;
const size_t MIN_NAME_LENGTH = 3;
const size_t MAX_NAME_LENGTH = 15;
const int MIN_PACK_SIZE = 2;

class InvalidPlayersFileException : public std::exception {
public:
    const char* what() const noexcept override {
        return "Invalid Players File";
    }
};

class InvalidEventsFileException : public std::exception {
public:
    const char* what() const noexcept override {
        return "Invalid Events File";
    }
};

bool isHigherRanked(const shared_ptr<Player>& player1, const shared_ptr<Player>& player2) {
    if (player1->getLevel() != player2->getLevel()) {
        return player1->getLevel() > player2->getLevel();
    }
    if (player1->getCoins() != player2->getCoins()) {
        return player1->getCoins() > player2->getCoins();
    }
    return player1->getName() < player2->getName();
}

/* ------------------------------- Reading events ------------------------------- */

/** @return - the monster with the given name, or nullptr if there is none */
shared_ptr<Monster> createMonster(const string& name) {
    if (name == "Snail") {
        return make_shared<Snail>();
    }
    if (name == "Slime") {
        return make_shared<Slime>();
    }
    if (name == "Balrog") {
        return make_shared<Balrog>();
    }
    return nullptr;
}

int readPackSize(istream& stream) {
    string word;
    // More than 9 digits might not fit in an int
    if (!(stream >> word) || word.size() > 9 || !std::all_of(word.begin(), word.end(), [](unsigned char c) {
            return std::isdigit(c);
        })) {
        throw InvalidEventsFileException();
    }
    const int size = std::stoi(word);
    if (size < MIN_PACK_SIZE) {
        throw InvalidEventsFileException();
    }
    return size;
}

/**
 * Reads a pack, after the word "Pack" itself was read
 *
 * @param monsters - gets all the monsters of the pack, including those of nested packs
 *
 * @return - the number of direct members, where a nested pack counts as one
*/
int readPack(istream& stream, vector<shared_ptr<Monster>>& monsters) {
    const int size = readPackSize(stream);
    for (int i = 0; i < size; ++i) {
        string word;
        if (!(stream >> word)) {
            throw InvalidEventsFileException();
        }
        if (word == "Pack") {
            readPack(stream, monsters);
        } else if (auto monster = createMonster(word)) {
            monsters.push_back(monster);
        } else {
            throw InvalidEventsFileException();
        }
    }
    return size;
}

/* ------------------------------- Reading players ------------------------------ */

bool isValidName(const string& name) {
    return name.size() >= MIN_NAME_LENGTH && name.size() <= MAX_NAME_LENGTH &&
           std::all_of(name.begin(), name.end(), [](unsigned char c) { return std::isalpha(c); });
}

shared_ptr<Job> createJob(const string& name) {
    if (name == "Warrior") {
        return make_shared<Warrior>();
    }
    if (name == "Archer") {
        return make_shared<Archer>();
    }
    if (name == "Magician") {
        return make_shared<Magician>();
    }
    throw InvalidPlayersFileException();
}

shared_ptr<Character> createCharacter(const string& name) {
    if (name == "Responsible") {
        return make_shared<Responsible>();
    }
    if (name == "RiskTaking") {
        return make_shared<RiskTaking>();
    }
    throw InvalidPlayersFileException();
}

} // namespace

MatamStory::MatamStory(istream& eventsStream, istream& playersStream) : turnIndex(1) {
    string word;
    bool hasMonster = false;
    while (eventsStream >> word) {
        shared_ptr<Encounter> encounter;
        if (word == "SolarEclipse") {
            encounter = make_shared<SolarEclipse>();
        } else if (word == "PotionsMerchant") {
            encounter = make_shared<PotionsMerchant>();
        } else if (word == "Pack") {
            vector<shared_ptr<Monster>> monsters;
            const int size = readPack(eventsStream, monsters);
            encounter = make_shared<Pack>(monsters, size);
            hasMonster = true;
        } else if (auto monster = createMonster(word)) {
            encounter = monster;
            hasMonster = true;
        } else {
            throw InvalidEventsFileException();
        }
        events.push(make_shared<Event>(encounter));
    }
    // Only fights change levels and lower health, so without a monster the game would never end
    if (events.size() < MIN_EVENTS || !hasMonster) {
        throw InvalidEventsFileException();
    }

    string name, job, character;
    while (playersStream >> name) {
        if (!(playersStream >> job >> character) || !isValidName(name)) {
            throw InvalidPlayersFileException();
        }
        players.push_back(make_shared<Player>(name, createJob(job), createCharacter(character)));
    }
    if (players.size() < MIN_PLAYERS || players.size() > MAX_PLAYERS) {
        throw InvalidPlayersFileException();
    }
}

shared_ptr<Event> MatamStory::nextEvent() {
    const shared_ptr<Event> event = events.front();
    events.pop();
    events.push(event);
    return event;
}

void MatamStory::playTurn(Player& player) {
    const shared_ptr<Event> event = nextEvent();
    printTurnDetails(turnIndex, player, *event);

    const shared_ptr<Encounter> encounter = event->getEncounter();
    const string result = player.playEncounter(encounter);
    if (result == "Won") {
        printTurnOutcome(getEncounterWonMessage(player, encounter->getLoot()));
    } else if (result == "Lost") {
        printTurnOutcome(getEncounterLostMessage(player, encounter->getDamage()));
    } else if (event->getType() == "SolarEclipse") {
        printTurnOutcome(getSolarEclipseMessage(player, std::stoi(result)));
    } else {
        printTurnOutcome(getPotionsPurchaseMessage(player, std::stoi(result)));
    }
    turnIndex++;
}

void MatamStory::playRound() {
    printRoundStart();
    for (const auto& player : players) {
        if (player->getHealthPoints() > 0) {
            playTurn(*player);
        }
    }
    printRoundEnd();

    printLeaderBoardMessage();
    unsigned int rank = 1;
    for (const auto& player : getLeaderBoard()) {
        printLeaderBoardEntry(rank++, *player);
    }
    printBarrier();
}

bool MatamStory::isGameOver() const {
    const bool hasWinner = std::any_of(players.begin(), players.end(), [](const shared_ptr<Player>& player) {
        return player->getLevel() == FINAL_LEVEL;
    });
    const bool allDead = std::all_of(players.begin(), players.end(), [](const shared_ptr<Player>& player) {
        return player->getHealthPoints() == 0;
    });
    return hasWinner || allDead;
}

const vector<shared_ptr<Player>>& MatamStory::getPlayers() const {
    return players;
}

vector<shared_ptr<Player>> MatamStory::getLeaderBoard() const {
    vector<shared_ptr<Player>> sorted = players;
    std::sort(sorted.begin(), sorted.end(), isHigherRanked);
    return sorted;
}

void MatamStory::play() {
    printStartMessage();
    unsigned int index = 1;
    for (const auto& player : players) {
        printStartPlayerEntry(index++, *player);
    }
    printBarrier();

    while (!isGameOver()) {
        playRound();
    }

    printGameOver();
    const shared_ptr<Player> leader = getLeaderBoard().front();
    if (leader->getLevel() == FINAL_LEVEL) {
        printWinner(*leader);
    } else {
        printNoWinners();
    }
}

// The visual version of the game: draws the turns of a MatamStory with raylib and lets the user play the hero.
// The rules themselves are in Battle, Player and Event.

#include <algorithm>
#include <cmath>
#include <map>
#include <memory>
#include <random>
#include <sstream>
#include <string>
#include <vector>

#include <raylib.h>
#ifdef __EMSCRIPTEN__
#include <emscripten/emscripten.h>
#endif

#include "Battle.h"
#include "MatamStory.h"
#include "Utilities.h"

using std::shared_ptr;
using std::string;
using std::to_string;
using std::vector;

namespace {

const int WIDTH = 960;
const int HEIGHT = 540;
const float GROUND = 400; // Where the feet of the players and the monsters are
const float PLAYER_X = 190;
const float ENCOUNTER_X = 600;

const float ROLL_SECONDS = 0.6f;
const float STRIKE_SECONDS = 0.35f;
const float MONSTER_WAIT_SECONDS = 0.5f; // Between the player's move and the monster's strike
const float NOTE_SECONDS = 0.9f;
const float RIVAL_DECISION_SECONDS = 0.7f;
const float RIVAL_SPEED = 1.5f;
const float SKIPPING_SPEED = 10;
const float RESULT_SECONDS = 2.2f;
const float CLICK_DELAY_SECONDS = 0.3f; // Ignores extra clicks when the screen has just changed

const Color PANEL = {27, 22, 40, 255};
const Color PANEL_LIGHT = {62, 53, 88, 255};
const Color CREAM = {250, 240, 215, 255};
const Color GOLD_COLOR = {247, 207, 85, 255};
const Color HEALTH = {88, 192, 90, 255};
const Color DANGER = {240, 105, 92, 255};
const Color MUTED = {176, 166, 200, 255};

/* ----------------------------------- Images ----------------------------------- */

const float SPRITE_SIZE = 32;

/** @return - where the sprite with the given name is in assets/sprites.png */
int getSpriteIndex(const string& name) {
    static const vector<string> sprites = {"Warrior", "Archer", "Magician", "Snail", "Slime", "Balrog",
                                           "PotionsMerchant", "Grave", "Coin", "Potion", "Arrow", "Magic"};
    return static_cast<int>(std::find(sprites.begin(), sprites.end(), name) - sprites.begin());
}

/* ----------------------------------- Sounds ----------------------------------- */

/** Creates a short beep that slides from one frequency to another */
Sound createBeep(float fromFrequency, float toFrequency, float seconds) {
    const int sampleRate = 22050;
    const int sampleCount = static_cast<int>(sampleRate * seconds);
    vector<short> samples(sampleCount);
    float phase = 0;
    for (int i = 0; i < sampleCount; ++i) {
        const float progress = static_cast<float>(i) / sampleCount;
        phase += (fromFrequency + (toFrequency - fromFrequency) * progress) / sampleRate;
        const float volume = 5000 * (1 - progress);
        samples[i] = static_cast<short>(std::fmod(phase, 1.0f) < 0.5f ? volume : -volume);
    }
    const Wave wave = {static_cast<unsigned int>(sampleCount), sampleRate, 16, 1, samples.data()};
    return LoadSoundFromWave(wave);
}

/* ---------------------------------- New game ---------------------------------- */

struct Hero {
    string job;
    string rivalName; // The computer plays this job under this name when the user picks another one
    string rivalCharacter;
    string stats;
    string note;
};

const vector<Hero> HEROES = {
    {"Warrior", "Daniel", "RiskTaking", "150 health, 10 coins", "Strong, but wins hurt"},
    {"Archer", "Baraa", "Responsible", "100 health, 20 coins", "Quick shot is safe"},
    {"Magician", "Regev", "RiskTaking", "100 health, 10 coins", "Powerful fireball"},
};

std::mt19937& getRandomGenerator() {
    static std::mt19937 generator(std::random_device{}());
    return generator;
}

/** Creates a game of the user against the two other jobs, with the events in a random order */
std::unique_ptr<MatamStory> createGame(const string& heroJob) {
    // 11 is prime, so the players don't keep getting the same events
    vector<string> events = {"Snail", "Snail", "Slime", "Slime", "Pack 2 Snail Snail", "Pack 2 Snail Slime",
                             "Pack 2 Slime Slime", "Balrog", "SolarEclipse", "PotionsMerchant", "PotionsMerchant"};
    std::shuffle(events.begin(), events.end(), getRandomGenerator());

    std::stringstream eventsStream;
    for (const string& event : events) {
        eventsStream << event << '\n';
    }
    std::stringstream playersStream;
    playersStream << "Hero " << heroJob << " Responsible\n";
    for (const Hero& hero : HEROES) {
        if (hero.job != heroJob) {
            playersStream << hero.rivalName << ' ' << hero.job << ' ' << hero.rivalCharacter << '\n';
        }
    }
    return std::make_unique<MatamStory>(eventsStream, playersStream);
}

} // namespace

/* --------------------------------- Game window -------------------------------- */

class GameWindow {
    enum class Phase { ChoosingJob, Deciding, Rolling, PlayerMove, MonsterAttack, Result, GameOver };

    Texture2D sprites;
    Texture2D background;
    std::map<string, Sound> sounds;
    bool isMuted = false;

    std::unique_ptr<MatamStory> game;
    size_t playerIndex = 0;
    shared_ptr<Encounter> encounter;
    std::unique_ptr<Battle> battle; // Empty when the encounter isn't a monster
    Phase phase = Phase::ChoosingJob;
    float phaseSeconds = 0;

    Move move = Move::Attack;
    int roll = 0;
    string playerNote; // Short notes above the player and the monster, such as "-12"
    string monsterNote;
    bool isSkippingRival = false;
    string message;
    Color messageColor = CREAM;

    Player& getPlayer() const { return *game->getPlayers()[playerIndex]; }
    const Player& getHero() const { return *game->getPlayers().front(); }
    bool isHeroTurn() const { return playerIndex == 0; }
    bool isAttacking() const { return move == Move::Attack || move == Move::Skill; }
    bool isMonsterDead() const { return battle->getMonsterHealth() == 0; }

    int rollDie() const { return std::uniform_int_distribution<int>(1, 6)(getRandomGenerator()); }

    void setPhase(Phase newPhase) {
        phase = newPhase;
        phaseSeconds = 0;
    }

    void play(const string& sound) {
        if (!isMuted) {
            PlaySound(sounds.at(sound));
        }
    }

    /* ---------------------------------- Turns --------------------------------- */

    void startGame(const string& job) {
        game = createGame(job);
        playerIndex = 0;
        startTurn();
    }

    void startTurn() {
        encounter = game->nextEvent()->getEncounter();
        const auto monster = std::dynamic_pointer_cast<Monster>(encounter);
        battle = monster ? std::make_unique<Battle>(getPlayer(), *monster) : nullptr;
        roll = 0;
        playerNote.clear();
        monsterNote.clear();
        isSkippingRival = false;
        setPhase(Phase::Deciding);
        if (encounter->getType() == "SolarEclipse") {
            play("eclipse");
            showResult(encounter->play(getPlayer()), CREAM);
        }
    }

    void startMove(Move newMove) {
        move = newMove;
        if (move == Move::Run) {
            battle->playMove(move, 0);
            play("run");
            showResult(getPlayer().getName() + " ran away", CREAM);
        } else if (isAttacking()) {
            roll = rollDie();
            play("roll");
            setPhase(Phase::Rolling);
        } else {
            setPhase(Phase::PlayerMove);
        }
    }

    void finishMove() {
        const int previousHealth = getPlayer().getHealthPoints();
        const int previousMonsterHealth = battle->getMonsterHealth();
        battle->playMove(move, roll);

        const int healthChange = getPlayer().getHealthPoints() - previousHealth;
        playerNote = healthChange == 0 ? "" : (healthChange > 0 ? "+" : "") + to_string(healthChange);
        monsterNote = isAttacking() ? to_string(battle->getMonsterHealth() - previousMonsterHealth) : "";
        if (isMonsterDead()) {
            play("win");
            const auto monster = std::dynamic_pointer_cast<Monster>(encounter);
            showResult(getEncounterWonMessage(getPlayer(), monster->getLoot()), GOLD_COLOR);
        } else {
            play(isAttacking() ? "hit" : "buy");
            setPhase(Phase::MonsterAttack);
        }
    }

    void finishMonsterAttack() {
        const int previousHealth = getPlayer().getHealthPoints();
        battle->playMonsterAttack();

        const int damage = previousHealth - getPlayer().getHealthPoints();
        playerNote = damage > 0 ? "-" + to_string(damage) : "Blocked";
        monsterNote.clear();
        roll = 0;
        if (getPlayer().getHealthPoints() == 0) {
            play("lose");
            showResult(getEncounterLostMessage(getPlayer(), damage), DANGER);
        } else {
            play(damage > 0 ? "hurt" : "buy");
            setPhase(Phase::Deciding);
        }
    }

    void showResult(const string& text, Color color) {
        message = text;
        messageColor = color;
        setPhase(Phase::Result);
    }

    void playRivalTurn() {
        Player& rival = getPlayer();
        if (battle) {
            startMove(rival.getCharacter()->chooseMove(*battle));
            return;
        }
        const int previousPotions = rival.getPotions();
        const int previousForce = rival.getForce();
        while (rival.getCharacter()->prefersPotion(rival) ? rival.packPotion() : rival.train()) {}
        showResult(rival.getName() + " bought " + to_string(rival.getPotions() - previousPotions) + " potions and " +
                   to_string(rival.getForce() - previousForce) + " force", CREAM);
    }

    void finishTurn() {
        if (game->isGameOver() || getHero().getHealthPoints() == 0) {
            play(getHero().getLevel() == MatamStory::FINAL_LEVEL ? "win" : "lose");
            setPhase(Phase::GameOver);
            return;
        }
        do {
            playerIndex = (playerIndex + 1) % game->getPlayers().size();
        } while (getPlayer().getHealthPoints() == 0);
        startTurn();
    }

    void update() {
        const bool isClicked = IsMouseButtonPressed(MOUSE_BUTTON_LEFT) || IsKeyPressed(KEY_SPACE);
        float speed = 1;
        if (phase != Phase::Result && phase != Phase::GameOver && phase != Phase::ChoosingJob && !isHeroTurn()) {
            isSkippingRival = isSkippingRival || isClicked;
            speed = isSkippingRival ? SKIPPING_SPEED : RIVAL_SPEED;
        }
        phaseSeconds += GetFrameTime() * speed;

        if (phase == Phase::Deciding && !isHeroTurn() && phaseSeconds > RIVAL_DECISION_SECONDS) {
            playRivalTurn();
        } else if (phase == Phase::Rolling && phaseSeconds > ROLL_SECONDS) {
            setPhase(Phase::PlayerMove);
        } else if (phase == Phase::PlayerMove && phaseSeconds > STRIKE_SECONDS) {
            finishMove();
        } else if (phase == Phase::MonsterAttack && phaseSeconds > MONSTER_WAIT_SECONDS + STRIKE_SECONDS) {
            finishMonsterAttack();
        } else if (phase == Phase::Result) {
            if (phaseSeconds > RESULT_SECONDS || (isClicked && phaseSeconds > CLICK_DELAY_SECONDS)) {
                finishTurn();
            }
        }
    }

    /* --------------------------------- Drawing -------------------------------- */

    void drawCentered(const string& text, float x, float y, int size, Color color) const {
        DrawText(text.c_str(), static_cast<int>(x) - MeasureText(text.c_str(), size) / 2, static_cast<int>(y), size,
                 color);
    }

    /** Draws a sprite standing at the given point */
    void drawSprite(const string& name, float x, float feetY, float scale, Color tint = WHITE) const {
        const float size = SPRITE_SIZE * scale;
        const Rectangle source = {getSpriteIndex(name) * SPRITE_SIZE, 0, SPRITE_SIZE, SPRITE_SIZE};
        DrawTexturePro(sprites, source, {x - size / 2, feetY - size, size, size}, {0, 0}, 0, tint);
    }

    /** Draws a button and returns true if it was clicked, or if its number key was pressed */
    bool drawButton(Rectangle area, const string& title, const string& details, int key, bool isEnabled = true) {
        const bool isHovered = isEnabled && CheckCollisionPointRec(GetMousePosition(), area);
        DrawRectangleRec(area, isHovered ? GOLD_COLOR : PANEL_LIGHT);
        DrawRectangleLinesEx(area, 4, isEnabled ? GOLD_COLOR : PANEL_LIGHT);
        const Color color = isHovered ? PANEL : isEnabled ? CREAM : MUTED;
        const float middle = area.x + area.width / 2;
        drawCentered(title, middle, area.y + (details.empty() ? area.height / 2 - 10 : 12), 20, color);
        drawCentered(details, middle, area.y + 40, 20, isHovered ? PANEL : MUTED);
        return isEnabled && phaseSeconds > CLICK_DELAY_SECONDS &&
               ((isHovered && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) || IsKeyPressed(key));
    }

    void drawHealthBar(float x, float y, float width, int points, int maxPoints) const {
        const float health = static_cast<float>(points) / maxPoints;
        DrawRectangleRec({x, y, width, 22}, PANEL_LIGHT);
        DrawRectangleRec({x, y, width * health, 22}, health > 0.3f ? HEALTH : DANGER);
        drawCentered(to_string(points) + "/" + to_string(maxPoints), x + width / 2, y + 1, 20, WHITE);
    }

    void drawPlayerPanel(const Player& player, float x, bool isPlaying) const {
        const bool isDead = player.getHealthPoints() == 0;
        DrawRectangleRec({x, 10, 304, 86}, PANEL);
        DrawRectangleLinesEx({x, 10, 304, 86}, 4, isPlaying ? GOLD_COLOR : PANEL_LIGHT);
        drawSprite(isDead ? "Grave" : player.getJob()->getJob(), x + 42, 86, 2);

        const int left = static_cast<int>(x) + 82;
        DrawText(player.getName().c_str(), left, 20, 20, isPlaying ? GOLD_COLOR : CREAM);
        const string level = "Level " + to_string(player.getLevel());
        DrawText(level.c_str(), static_cast<int>(x) + 292 - MeasureText(level.c_str(), 20), 20, 20, CREAM);

        drawHealthBar(x + 82, 42, 210, player.getHealthPoints(), player.getMaxHealthPoints());

        drawSprite("Coin", x + 90, 92, 1);
        DrawText(to_string(player.getCoins()).c_str(), left + 24, 68, 20, GOLD_COLOR);
        const string force = "Force " + to_string(player.getForce());
        DrawText(force.c_str(), static_cast<int>(x) + 292 - MeasureText(force.c_str(), 20), 68, 20, MUTED);
    }

    void drawPlayer() const {
        float x = PLAYER_X;
        Color tint = WHITE;
        Job& job = *getPlayer().getJob();
        const bool isRunning = battle && move == Move::Run && phase == Phase::Result;
        if (phase == Phase::PlayerMove && isAttacking()) {
            const float progress = phaseSeconds / STRIKE_SECONDS;
            if (job.getStrategy() == "CloseFighter") {
                x += (ENCOUNTER_X - PLAYER_X - 130) * progress;
            } else {
                const float projectileX = PLAYER_X + 90 + (ENCOUNTER_X - PLAYER_X - 90) * progress;
                drawSprite(job.usingMagic() ? "Magic" : "Arrow", projectileX, GROUND - 25,
                           move == Move::Skill ? 5 : 3);
            }
        } else if (isRunning) {
            x -= 700 * phaseSeconds;
        } else if (phase == Phase::Deciding && playerNote[0] == '-' && phaseSeconds < 0.3f) {
            x -= 20;
            tint = DANGER;
        }
        const bool isDead = getPlayer().getHealthPoints() == 0;
        drawSprite(isDead ? "Grave" : job.getJob(), x, GROUND, 5, tint);
        if (!isRunning && !isDead) {
            drawLabel("Power " + to_string(getPlayer().getCombatPower()), PLAYER_X, GROUND - 200, CREAM);
            drawNote(playerNote, PLAYER_X, playerNote[0] == '-' ? DANGER : HEALTH);
        }
    }

    void drawLabel(const string& text, float x, float y, Color color) const {
        const float width = MeasureText(text.c_str(), 20) + 24.0f;
        DrawRectangleRec({x - width / 2, y, width, 30}, PANEL);
        drawCentered(text, x, y + 5, 20, color);
    }

    /** Draws a short note that rises above a player or a monster and disappears */
    void drawNote(const string& note, float x, Color color) const {
        const bool isAfterStrike = phase == Phase::Deciding || phase == Phase::MonsterAttack || phase == Phase::Result;
        if (!note.empty() && isAfterStrike && phaseSeconds < NOTE_SECONDS) {
            drawLabel(note, x, GROUND - 265 - 25 * phaseSeconds, color);
        }
    }

    void drawEncounter() const {
        if (encounter->getType() == "SolarEclipse") {
            DrawRectangle(0, 0, WIDTH, HEIGHT, Fade({20, 10, 50, 255}, 0.6f));
            DrawCircle(785, 144, 44, Fade(GOLD_COLOR, 0.35f));
            DrawCircle(785, 144, 36, PANEL);
            return;
        }
        vector<string> names = {encounter->getType()};
        if (auto pack = std::dynamic_pointer_cast<Pack>(encounter)) {
            names.clear();
            for (const auto& monster : pack->getMonsters()) {
                names.push_back(monster->getType());
            }
        }

        float x = ENCOUNTER_X;
        float opacity = 1;
        if (phase == Phase::MonsterAttack) {
            const float progress = std::max(0.0f, phaseSeconds - MONSTER_WAIT_SECONDS) / STRIKE_SECONDS;
            x -= (ENCOUNTER_X - PLAYER_X - 130) * progress;
        } else if (battle && isMonsterDead()) {
            opacity = std::max(0.0f, 1 - phaseSeconds * 2);
        }
        const float spacing = 150;
        x -= spacing * (names.size() - 1) / 2;
        for (const string& name : names) {
            drawSprite(name, x, GROUND, 5, Fade(WHITE, opacity));
            x += spacing;
        }
        if (battle) {
            drawNote(monsterNote, ENCOUNTER_X, GOLD_COLOR);
        }
        if (battle && phase != Phase::Result) {
            drawHealthBar(ENCOUNTER_X - 80, GROUND - 196, 160, battle->getMonsterHealth(),
                          battle->getMonsterMaxHealth());
            const string attack = battle->isBigAttackNext() ? "BIG attack next: " : "Next attack: ";
            drawLabel(attack + to_string(battle->getNextAttack()), ENCOUNTER_X, GROUND - 230,
                      battle->isBigAttackNext() ? DANGER : CREAM);
        }
    }

    void drawDie() const {
        // While rolling, the die shows a different side every few frames
        const int side = phase == Phase::Rolling ? static_cast<int>(GetTime() * 15) % 6 + 1 : roll;
        const float size = 76;
        const float x = (PLAYER_X + ENCOUNTER_X - size) / 2;
        const float y = 160;
        DrawRectangleRec({x - 4, y - 4, size + 8, size + 8}, PANEL);
        DrawRectangleRec({x, y, size, size}, CREAM);
        const auto drawDot = [&](int column, int row) {
            DrawRectangleRec({x + 10 + column * 22, y + 10 + row * 22, 12, 12}, PANEL);
        };
        if (side % 2 == 1) {
            drawDot(1, 1);
        }
        if (side >= 2) {
            drawDot(0, 0);
            drawDot(2, 2);
        }
        if (side >= 4) {
            drawDot(2, 0);
            drawDot(0, 2);
        }
        if (side == 6) {
            drawDot(0, 1);
            drawDot(2, 1);
        }
    }

    void drawHeroFightChoices() {
        const Player& hero = getPlayer();
        const int power = hero.getCombatPower();
        const bool canUseSkill = battle->canPlay(Move::Skill);
        const auto monster = std::dynamic_pointer_cast<Monster>(encounter);
        drawCentered("Beat the " + encounter->getType() + " to win " + to_string(monster->getLoot()) +
                     " coins and a level", WIDTH / 2.0f, 428, 20, CREAM);

        struct Choice {
            Move move;
            string title;
            string details;
        };
        const vector<Choice> choices = {
            {Move::Attack, "Attack", to_string(battle->getBoostedDamage(power + 1)) + " to " +
                                             to_string(battle->getBoostedDamage(power + 6))},
            {Move::Defend, "Defend", battle->isBigAttackNext() ? "Next hit x2" : "Next hit x1.5"},
            {Move::Skill, hero.getJob()->getSkillName(), canUseSkill ? hero.getJob()->getSkillDetails() : "Used"},
            {Move::Potion, "Potion", "You have " + to_string(hero.getPotions())},
            {Move::Run, "Run", "End the fight"},
        };
        for (size_t i = 0; i < choices.size(); ++i) {
            const Choice& choice = choices[i];
            if (drawButton({10 + 189.0f * i, 456, 184, 70}, to_string(i + 1) + ". " + choice.title, choice.details,
                           KEY_ONE + static_cast<int>(i), battle->canPlay(choice.move))) {
                startMove(choice.move);
                return;
            }
        }
    }

    void drawHeroShopChoices() {
        Player& hero = getPlayer();
        const bool canBuyPotion = hero.getCoins() >= 5;
        drawCentered("Potions heal 30 health during a fight, and training makes you stronger", WIDTH / 2.0f, 428, 20, CREAM);
        if (drawButton({50, 456, 280, 70}, "1. Potion: 5 coins", "You have " + to_string(hero.getPotions()), KEY_ONE,
                       canBuyPotion)) {
            hero.packPotion();
            play("buy");
        } else if (drawButton({340, 456, 280, 70}, "2. Train: 10 coins", "+1 force", KEY_TWO, hero.getCoins() >= 10)) {
            hero.train();
            play("buy");
        } else if (drawButton({630, 456, 280, 70}, "3. Leave", "Next player", KEY_THREE)) {
            finishTurn();
        }
    }

    string getMoveMessage() const {
        const string name = getPlayer().getName();
        if (phase == Phase::MonsterAttack) {
            return "The " + encounter->getType() + " attacks " + name;
        }
        switch (move) {
            case Move::Defend: return name + " defends";
            case Move::Potion: return name + " drinks a potion";
            case Move::Skill: return name + " uses " + getPlayer().getJob()->getSkillName();
            default: return name + " attacks";
        }
    }

    void drawTurn() {
        drawEncounter();
        drawPlayer();
        if (roll > 0 && phase != Phase::Result) {
            drawDie();
        }
        float x = 12;
        for (const auto& player : game->getPlayers()) {
            drawPlayerPanel(*player, x, player.get() == &getPlayer());
            x += 316;
        }

        DrawRectangle(0, 414, WIDTH, HEIGHT - 414, PANEL);
        if (phase == Phase::Result) {
            drawCentered(message, WIDTH / 2.0f, 455, 20, messageColor);
            drawCentered("Click to continue", WIDTH / 2.0f, 490, 20, MUTED);
        } else if (phase != Phase::Deciding) {
            drawCentered(getMoveMessage(), WIDTH / 2.0f, 455, 20, CREAM);
        } else if (!isHeroTurn()) {
            drawCentered(getPlayer().getName() + "'s turn", WIDTH / 2.0f, 455, 20, CREAM);
        } else if (battle) {
            drawHeroFightChoices();
        } else {
            drawHeroShopChoices();
        }
    }

    void drawJobChoice() {
        DrawRectangle(0, 0, WIDTH, HEIGHT, Fade(PANEL, 0.55f));
        drawCentered("RPG Battle Simulator", WIDTH / 2.0f, 36, 50, GOLD_COLOR);
        drawCentered("Be the first to reach level 10. Choose your hero:", WIDTH / 2.0f, 104, 20, CREAM);
        for (size_t i = 0; i < HEROES.size(); ++i) {
            const Hero& hero = HEROES[i];
            const float x = 25 + 310.0f * i;
            const float middle = x + 145;
            DrawRectangleRec({x, 145, 290, 370}, PANEL);
            drawSprite(hero.job, middle, 335, 5);
            drawCentered(hero.stats, middle, 358, 20, CREAM);
            drawCentered(hero.note, middle, 388, 20, MUTED);
            if (drawButton({x + 20, 430, 250, 64}, to_string(i + 1) + ". " + hero.job, "",
                           KEY_ONE + static_cast<int>(i))) {
                play("buy");
                startGame(hero.job);
                return;
            }
        }
    }

    void drawGameOver() {
        DrawRectangle(0, 0, WIDTH, HEIGHT, Fade(PANEL, 0.9f));
        const bool isWinner = getHero().getLevel() == MatamStory::FINAL_LEVEL;
        const shared_ptr<Player> leader = game->getLeaderBoard().front();
        string title = "You won!";
        if (!isWinner) {
            title = getHero().getHealthPoints() == 0 ? "You died" : leader->getName() + " got there first";
        }
        drawCentered(title, WIDTH / 2.0f, 60, 50, isWinner ? GOLD_COLOR : DANGER);

        float y = 150;
        int rank = 1;
        for (const auto& player : game->getLeaderBoard()) {
            const bool isDead = player->getHealthPoints() == 0;
            DrawRectangleRec({230, y, 500, 76}, PANEL);
            DrawRectangleLinesEx({230, y, 500, 76}, 4, player.get() == &getHero() ? GOLD_COLOR : PANEL_LIGHT);
            drawSprite(isDead ? "Grave" : player->getJob()->getJob(), 310, y + 70, 2);
            const int textY = static_cast<int>(y) + 28;
            DrawText(to_string(rank++).c_str(), 252, textY, 20, MUTED);
            DrawText(player->getName().c_str(), 360, textY, 20, CREAM);
            DrawText(("Level " + to_string(player->getLevel())).c_str(), 480, textY, 20, CREAM);
            DrawText((to_string(player->getCoins()) + " coins").c_str(), 600, textY, 20, GOLD_COLOR);
            y += 88;
        }
        if (drawButton({355, 440, 250, 64}, "1. Play again", "", KEY_ONE)) {
            setPhase(Phase::ChoosingJob);
        }
    }

public:
    GameWindow() {
        SetConfigFlags(FLAG_VSYNC_HINT);
        InitWindow(WIDTH, HEIGHT, "RPG Battle Simulator");
        InitAudioDevice();
        sprites = LoadTexture(ASSETS_PATH "/sprites.png");
        background = LoadTexture(ASSETS_PATH "/background.png");
        sounds = {{"roll", createBeep(300, 500, 0.15f)}, {"win", createBeep(400, 1000, 0.4f)},
                  {"lose", createBeep(300, 70, 0.5f)},   {"run", createBeep(600, 300, 0.2f)},
                  {"hit", createBeep(500, 250, 0.12f)},  {"hurt", createBeep(200, 90, 0.2f)},
                  {"buy", createBeep(800, 1200, 0.15f)}, {"eclipse", createBeep(150, 90, 0.8f)}};
    }

    ~GameWindow() {
        for (const auto& sound : sounds) {
            UnloadSound(sound.second);
        }
        UnloadTexture(sprites);
        UnloadTexture(background);
        CloseAudioDevice();
        CloseWindow();
    }

    GameWindow(const GameWindow&) = delete;
    GameWindow& operator=(const GameWindow&) = delete;

    /** Draws a single frame and moves the game forward */
    void playFrame() {
        BeginDrawing();
        DrawTexturePro(background, {0, 0, 240, 135}, {0, 0, WIDTH, HEIGHT}, {0, 0}, 0, WHITE);
        if (phase == Phase::ChoosingJob) {
            drawJobChoice();
        } else {
            drawTurn();
            if (phase == Phase::GameOver) {
                drawGameOver();
            }
        }
        drawCentered(isMuted ? "M: sound off" : "M: sound on", WIDTH - 45, HEIGHT - 14, 10, MUTED);
        EndDrawing();

        if (IsKeyPressed(KEY_M)) {
            isMuted = !isMuted;
        }
        update();
    }
};

int main() {
    // Static, because in the browser main returns while the game is still running
    static GameWindow window;
#ifdef __EMSCRIPTEN__
    emscripten_set_main_loop([] { window.playFrame(); }, 0, false);
#else
    while (!WindowShouldClose()) {
        window.playFrame();
    }
#endif
}

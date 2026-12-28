# RPG Battle Simulator

A role-playing game written in C++. **[Play it in your browser](https://yazan2314.github.io/rpg-battle-simulator/)**

![A few turns of the game](assets/gameplay.gif)

There are two versions, and both use the same game classes:

- **Visual**: you pick a hero and race two computer players to level 10. Each turn you decide
  how to fight, and what to buy. It is drawn with [raylib](https://www.raylib.com).
- **Text**: reads a list of events and a team of players from two files, then plays the whole game by
  itself, round by round, until a player reaches level 10 or everyone has died.

## Build and run

You need CMake 3.16 or newer and a recent C++ compiler (GCC or Clang).

### Text version

```sh
cmake -S . -B build
cmake --build build
./build/MatamStory tests/winner.events tests/winner.players
```

Example of a turn:

```
Turn: 1
Player: Daniel, Warrior with Responsible character (level 1, force 5)
Event: Snail (power 5, loot 2, damage 10)
Daniel won the encounter, gained 2 coins and leveled up!
```

### Visual version

It needs CMake 3.25 or newer. On the desktop (Linux also needs the X11 and OpenGL development packages):

```sh
cmake -S . -B build -DVISUAL=ON
cmake --build build
./build/visual
```

For the browser, with [Emscripten](https://emscripten.org):

```sh
emcmake cmake -S . -B build-web -DVISUAL=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build-web --target visual
python3 -m http.server -d build-web
```

Then open http://localhost:8000.

## How the game works

Each round, every living player faces the next event. Events repeat in the same order.
In the text version a fight is a single step: the player wins if their combat power is higher than the
monster's. Winning gives a level and the monster's loot. Losing costs health.

| Event | Effect |
| --- | --- |
| `Snail` | Monster: power 5, loot 2, damage 10 |
| `Slime` | Monster: power 12, loot 5, damage 25 |
| `Balrog` | Monster: power 15, loot 100, damage 9001. Gains 2 power after every fight |
| `Pack <size> <monsters>` | Several monsters that fight as one. Packs can contain packs |
| `SolarEclipse` | Magicians gain 1 force, other jobs lose 1 |
| `PotionsMerchant` | Sells potions: 5 coins for 10 health |

| Job | Combat power | Health | Coins | Notes |
| --- | --- | --- | --- | --- |
| `Warrior` | 2 × force + level | 150 | 10 | Loses 10 health even when winning a fight |
| `Archer` | force + level | 100 | 20 | |
| `Magician` | force + level | 100 | 10 | |

A `Responsible` player buys as many potions as they need and can afford. A `RiskTaking` player buys
one, and only when below 50 health.

### Turn-based fights in the visual version

A monster starts with 4 health for each point of its power. In every turn you choose one move, and then the
monster attacks:

| Move | Effect |
| --- | --- |
| Attack | Takes your combat power + a die roll from the monster's health |
| Defend | Blocks the monster's next attack and makes your next hit 1.5 times stronger, or 2 times after blocking a big attack |
| Skill | The special skill of your job, once in every fight |
| Potion | Drinks a potion that you carry: 30 health |
| Run | Ends the fight, with no level and no loot |

The monster's attack takes half of its power from your health. Every third attack is a big one that takes its
full damage, so a `Balrog` kills anyone who doesn't defend in time.

| Job | Skill |
| --- | --- |
| `Warrior` | Heavy hit: 2 × combat power + die roll |
| `Archer` | Quick shot: 2 × combat power + die roll, and the monster can't attack back in that turn |
| `Magician` | Fireball: 3 × combat power + die roll |

Every player starts with one potion. The merchant sells potions to carry (5 coins) and training (10 coins for
1 force). A `Responsible` computer player defends from big attacks and stays away from dangerous fights. A
`RiskTaking` one attacks as long as it can survive.

## Input files of the text version

The events file lists at least 2 events, including at least one monster:

```
Snail
Pack 2 Slime Slime
PotionsMerchant
```

The players file lists 2 to 6 players, each with a name (3 to 15 letters), a job and a character:

```
Daniel Warrior Responsible
Regev Magician RiskTaking
```

## Tests

```sh
ctest --test-dir build --output-on-failure
```

Most tests run a full game of the text version and compare the output with an expected file in `tests/`.
`battle_test.cpp` checks the rules of the turn-based fights. GitHub Actions runs them all with GCC and Clang, with the address and undefined-behaviour sanitizers on.

## Code structure

- `MatamStory`: reads the input files and runs the game
- `Players/`: the player, jobs and characters
- `Events/`: monsters, packs and special events
- `Battle`: a turn-based fight
- `Utilities`: printing
- `main.cpp`: the text version
- `visual.cpp`: the visual version, with its images in `assets/`

## Design patterns

```mermaid
classDiagram
    direction LR

    MatamStory o-- Player
    MatamStory o-- Encounter
    Battle --> Player
    Battle --> Monster

    Player o-- Job : Strategy
    Player o-- Character : Strategy
    Job <|-- Warrior
    Job <|-- Archer
    Job <|-- Magician
    Character <|-- Responsible
    Character <|-- RiskTaking

    Encounter <|-- Monster
    Encounter <|-- SpecialEvent
    Monster <|-- Snail
    Monster <|-- Slime
    Monster <|-- Balrog
    Monster <|-- Pack
    Pack o-- Monster : Composite
    SpecialEvent <|-- SolarEclipse
    SpecialEvent <|-- PotionsMerchant

    class MatamStory {
        <<Factory>>
        createMonster()
        createJob()
        createCharacter()
    }
    class Job {
        <<abstract>>
        getCombatPower()
        useSkill()
    }
    class Character {
        <<abstract>>
        buyPotions()
        chooseMove()
    }
    class Encounter {
        <<abstract>>
        play()
    }
    class Monster {
        <<Template Method>>
        play()
        afterFight()
    }
```

| Pattern | Where | Why |
| --- | --- | --- |
| Strategy | `Job`, `Character` | A `Player` doesn't check which job or character it has. The job decides its power and skill, and the character decides what to buy and how to fight. |
| Composite | `Pack` | A pack is a `Monster` made of monsters, so the game fights it like any other, even with packs inside packs. |
| Template Method | `Monster::play` | The steps of a fight are the same for all monsters. Only the `afterFight` step changes, which is how a `Balrog` grows stronger. |
| Factory | `createMonster`, `createJob`, `createCharacter` in `MatamStory.cpp` | Turn a name from the input file into an object, in one place. |

For example, a new monster needs one small class in `Event.h` and one line in `createMonster`. Nothing in `Player` or
`Battle` changes.

## Credits

This started as homework in the Technion course Introduction to Systems Programming (234124).
The course staff supplied the starter code, including the printing functions in `Utilities`, the
skeleton of the main classes and three of the tests (`test1` to `test3`).

The visual version and the turn-based fights were added in 2026, after the course.

# RPG Battle Simulator

A role-playing game written in C++. **[Play it in your browser](https://yazan2314.github.io/rpg-battle-simulator/)**

![A few turns of the game](assets/gameplay.gif)

There are two versions, and both use the same game classes:

- **Visual**: you pick a hero and race two computer players to level 10. Each turn you decide
  whether to fight or run, and what to buy. It is drawn with [raylib](https://www.raylib.com).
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
A player wins a fight when their combat power is higher than the monster's. Winning gives a level
and the monster's loot. Losing costs health.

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

The visual version adds a few rules, so that there is something to decide:

- The player rolls a die in every fight and adds it to their combat power.
- A player can run from a fight. A `Responsible` computer player fights when at least 4 of the 6 rolls
  win, and a `RiskTaking` one when at least 2 do.
- The merchant also trains you: 10 coins for 1 force.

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

Each test runs a full game of the text version and compares the output with an expected file in `tests/`. GitHub Actions
runs them with GCC and Clang, with the address and undefined-behaviour sanitizers on.

## Code structure

- `MatamStory`: reads the input files and runs the game
- `Players/`: the player, jobs and characters
- `Events/`: monsters, packs and special events
- `Utilities`: printing
- `main.cpp`: the text version
- `visual.cpp`: the visual version, with its images in `assets/`

## Credits

This started as homework in the Technion course Introduction to Systems Programming (234124).
The course staff supplied the starter code, including the printing functions in `Utilities`, the
skeleton of the main classes and three of the tests (`test1` to `test3`).

The visual version was added in 2026, after the course.

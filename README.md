# RPG Battle Simulator

A text-based role-playing game simulator written in C++. It reads a list of events and a team of
players from two files, then plays the game round by round until a player reaches level 10 or
everyone has died.

## Build and run

You need CMake 3.16 or newer and a recent C++ compiler (GCC or Clang).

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

## Input files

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

Each test runs a full game and compares the output with an expected file in `tests/`. GitHub Actions
runs them with GCC and Clang, with the address and undefined-behaviour sanitizers on.

## Code structure

- `MatamStory`: reads the input files and runs the game
- `Players/`: the player, jobs and characters
- `Events/`: monsters, packs and special events
- `Utilities`: printing

## Credits

This started as homework in the Technion course Introduction to Systems Programming (234124).
The course staff supplied the starter code, including the printing functions in `Utilities`, the
skeleton of the main classes and three of the tests (`test1` to `test3`).

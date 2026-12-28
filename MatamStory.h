#pragma once

#include <iostream>
#include <memory>
#include <queue>
#include <vector>

#include "Events/Event.h"
#include "Players/Player.h"

class MatamStory {
private:
    std::queue<std::shared_ptr<Event>> events;
    std::vector<std::shared_ptr<Player>> players;
    unsigned int turnIndex;

    /**
     * Plays a single turn for a player: takes the next event and returns it to the end of the queue
     *
     * @param player - the player to play the turn for
    */
    void playTurn(Player& player);

    /** Plays a single round of the game: one turn for each player still alive */
    void playRound();

    /** @return - true if a player reached the final level or all the players died */
    bool isGameOver() const;

    /** @return - the players, ordered from first place to last */
    std::vector<std::shared_ptr<Player>> getLeaderBoard() const;

public:
    /**
     * Reads the events and the players of the game
     *
     * @param eventsStream - events input stream (file)
     * @param playersStream - players input stream (file)
     *
     * @throws std::exception - if one of the files is invalid
    */
    MatamStory(std::istream& eventsStream, std::istream& playersStream);

    /** Plays the entire game */
    void play();
};

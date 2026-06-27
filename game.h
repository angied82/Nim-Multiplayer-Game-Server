#ifndef GAME_H
#define GAME_H

#include "player.h"

// Handle OPEN|name
void open_game(Player *p, const char *name);

// Start game between two players
void start_match(Player *p1, Player *p2);

// Handle MOVE|pile|qty
void move(Player *p, int pile, int qty);

// Handle disconnect (forfeit)
void disconnect(Player *p);

// Check if the name is already used
int name_in_use(const char *name);

#endif
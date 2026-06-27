#include <string.h>
#include <ctype.h>
#include "game.h"
#include "ngp.h"

// Helper functions
static int piles_zero(const int piles[5]) 
{
    for (int i = 0; i < 5; i++) 
    {
        if (piles[i] != 0) return 0;
    }
    return 1;
}

static int pile_index(int pile) 
{
    return (pile >= 0 && pile < 5);
}

static int quantity(const int piles[5], int pile, int qty) 
{
    return qty > 0 && qty <= piles[pile];
}

// OPEN|name

static const char *players[10]; 
static int num_players = 0;

void open(Player *p, const char *name, int fd)
{
    if (p->state != NEW) {
        ngp_FAIL(p, 23, "Already Open");
        return;
    }
    int len = strlen(name);
    if (len == 0 || len > 72 || strchr(name, '|') != NULL) {
        ngp_FAIL(p, 21, "Invalid Name");
        return;
    }
    if (name_in_use(name)) {
        ngp_FAIL(p, 22, "Already Playing");
        return;
    }

    strncpy(p->name, name, sizeof(p->name) - 1);
    p->fd = fd;  // assign socket
    p->state = OPENED;
    ngp_WAIT(p);
    if (num_players < 10) 
    {
        players[num_players++] = p->name;
    }
}

// Start the match
void start_match(Player *p1, Player *p2) 
{
   p1->player_num = 1;
   p2->player_num = 2;
   int initial[5] = {1, 3, 5, 7, 9};
   memcpy(p1->owned_piles, initial, sizeof(initial));
   memcpy(p2->owned_piles, initial, sizeof(initial));
   p1->piles = p1->owned_piles;
   p2->piles = p2->owned_piles;
   p1->state = PLAYING;
   p2->state = PLAYING;
   p1->opponent = p2;
   p2->opponent = p1;
   p1->turn = true;
   p2->turn = false;
   ngp_NAME(p1, 1, p2->name);
   ngp_NAME(p2, 2, p1->name);
   ngp_PLAY(p1, 1, p1->piles);
   ngp_PLAY(p2, 1, p2->piles);
}

// MOVE|pile|qty
void move(Player *p, int pile, int qty) 
{
    if (p->state != PLAYING) {
        ngp_FAIL(p, 24, "Not Playing");
        return;
    }
    if (!p->turn) {
        ngp_FAIL(p, 31, "Not Your Turn");
        return;
    }
    if (!pile_index(pile) || !quantity(p->piles, pile, qty)) {
        ngp_FAIL(p, 32, "Invalid Move");
        return;
    }

    p->piles[pile] -= qty;

    if (piles_zero(p->piles)) {
        ngp_OVER(p, p->player_num, p->piles, "");
        ngp_OVER(p->opponent, p->player_num, p->piles, "");
        p->state = FINISHED;
        p->opponent->state = FINISHED;
        return;
    }

    p->turn = false;
    p->opponent->turn = true;

    int next_player_num = p->opponent->player_num;
    ngp_PLAY(p, next_player_num, p->piles);
    ngp_PLAY(p->opponent, next_player_num, p->piles);
}

// Disconnect / forfeit
void disconnect(Player *p) 
{
    Player *opp = p->opponent;
    if (p->state != PLAYING) {
        p->state = FINISHED;
        return;
    }

    int winner = opp->player_num;
    ngp_OVER(opp, winner, opp->piles, "Forfeit");
    ngp_OVER(p, winner, opp->piles, "Forfeit");
    p->state = FINISHED;
    opp->state = FINISHED;
}

//When the name is already in the game

int name_in_use(const char *name) 
{
    for (int i = 0; i < num_players; i++) {
        if (strcmp(players[i], name) == 0) {
            return 1; 
        }
    }
    return 0;
}
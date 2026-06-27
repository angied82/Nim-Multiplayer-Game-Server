#ifndef NGP_H
#define NGP_H
#include "player.h"

//Network partner implements
void ngp_WAIT(Player *p);
void ngp_NAME(Player *p, int playernum, const char *opponent);
void ngp_PLAY(Player *p, int next_turn, const int piles[5]);
void ngp_OVER(Player *p, int winner, const int piles[5], const char *reason);
void ngp_FAIL(Player *p, int code, const char *msg);

#endif

#ifndef PLAYER_H
#define PLAYER_H
#include <stdbool.h>

typedef enum 
{
    NEW, OPENED, WAITING, PLAYING, FINISHED
} PlayerState;

typedef struct Player 
{
    char name[73];
    int player_num;
    bool turn;
    PlayerState state;
    struct Player *opponent;
    int *piles;
    int owned_piles[5];
    int fd;
} Player;

void player_init(Player *p);

#endif
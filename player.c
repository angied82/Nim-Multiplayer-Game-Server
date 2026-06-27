#include "player.h"
#include <string.h>

void player_init(Player *p) 
{
   memset(p->name, 0, sizeof(p->name));
    p->player_num = 0;
    p->turn = false;
    p->state = NEW;
    p->opponent = NULL;
    p->piles = NULL;
    memset(p->owned_piles, 0, sizeof(p->owned_piles));
    p->fd = -1; 
}
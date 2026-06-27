#include "ngp.h"
#include "protocol.h"
#include <stdio.h>

void ngp_WAIT(Player *p) 
{
    proto_send(p->fd, "WAIT", 0, NULL);
}

void ngp_NAME(Player *p, int playernum, const char *opponent) {
    const char *fields[2];
    char num_str[2];
    snprintf(num_str, sizeof(num_str), "%d", playernum);
    fields[0] = num_str;
    fields[1] = opponent;
    proto_send(p->fd, "NAME", 2, fields);
}

void ngp_PLAY(Player *p, int next_turn, const int piles[5]) {
    const char *fields[2];
    char turn_str[2];
    char board[64];

    snprintf(turn_str, sizeof(turn_str), "%d", next_turn);
    snprintf(board, sizeof(board), "%d %d %d %d %d",
             piles[0], piles[1], piles[2], piles[3], piles[4]);

    fields[0] = turn_str;
    fields[1] = board;

    proto_send(p->fd, "PLAY", 2, fields);
}

void ngp_OVER(Player *p, int winner, const int piles[5], const char *reason) {
    const char *fields[3];
    char winner_str[2];
    char board[64];

    snprintf(winner_str, sizeof(winner_str), "%d", winner);
    snprintf(board, sizeof(board), "%d %d %d %d %d",
             piles[0], piles[1], piles[2], piles[3], piles[4]);

    fields[0] = winner_str;
    fields[1] = board;
    fields[2] = reason ? reason : "";

    proto_send(p->fd, "OVER", 3, fields);
}

void ngp_FAIL(Player *p, int code, const char *msg) {
    char code_str[4];
    snprintf(code_str, sizeof(code_str), "%d", code);
    const char *fields[2] = {code_str, msg};
    proto_send(p->fd, "FAIL", 2, fields);
}
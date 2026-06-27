#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <ctype.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <errno.h>
#include <signal.h>

#include "network.h"
#include "protocol.h"

#define QUEUE_SIZE 8
#define MAX_NAME  64

static volatile sig_atomic_t active = 1;

static void handler(int signum) {
    (void)signum;
    active = 0;
}

static void reap(int signum) {
    (void)signum;
    int pid;
    do {
        pid = waitpid(-1, NULL, WNOHANG);
    } while (pid > 0);
}

static void install_handlers(void) {
    struct sigaction act;
    memset(&act, 0, sizeof(act));
    act.sa_handler = handler;
    sigemptyset(&act.sa_mask);
    act.sa_flags = 0;
    sigaction(SIGINT,  &act, NULL);
    sigaction(SIGHUP,  &act, NULL);
    sigaction(SIGTERM, &act, NULL);
    memset(&act, 0, sizeof(act));
    act.sa_handler = reap;
    sigemptyset(&act.sa_mask);
    act.sa_flags = SA_RESTART;
    sigaction(SIGCHLD, &act, NULL);
}

static int fail_send(int fd, const char *msg) {
    const char *fields[1];
    fields[0] = msg;
    return proto_send(fd, "FAIL", 1, fields);
}

static void board_start(int piles[5]) {
    piles[0] = 1;
    piles[1] = 3;
    piles[2] = 5;
    piles[3] = 7;
    piles[4] = 9;
}

static int board_empty(int piles[5]) {
    int i;
    for (i = 0; i < 5; i++)
        if (piles[i] > 0)
            return 0;
    return 1;
}

static void board_to_string(int piles[5], char *buf, size_t size) {
    snprintf(buf, size, "%d %d %d %d %d",
             piles[0], piles[1], piles[2], piles[3], piles[4]);
}

static int parse_int(const char *str, int *result) {
    char *end;
    long v;

    if (!str || *str == '\0')
        return -1;

    v = strtol(str, &end, 10);
    if (*end != '\0')
        return -1;

    *result = (int)v;
    return 0;
}
static void cleanup_game(int player_fd1, int player_fd2) 
{
    close(player_fd1);
    close(player_fd2);
}

static void play_game(int player_fd1, int player_fd2,
                      const char *player_name1,
                      const char *player_name2)
{
    int piles[5];
    char board[64];
    char buf[NGP_MAX_MESSAGE + 1];
    NPGMessage msg;
    const char *fields[3];
    int player_current = 1;

    board_start(piles);
    {
        char num1[2] = "1";
        char num2[2] = "2";
        fields[0] = num1;
        fields[1] = player_name2;
        proto_send(player_fd1, "NAME", 2, fields);
        fields[0] = num2;
        fields[1] = player_name1;
        proto_send(player_fd2, "NAME", 2, fields);
    }
    while (!board_empty(piles)) {
        int active_fd, other_fd;
        char current_str[2];
        int r;
        if (player_current == 1) {
            active_fd = player_fd1;
            other_fd  = player_fd2;
        } else {
            active_fd = player_fd2;
            other_fd  = player_fd1;
        }

        board_to_string(piles, board, sizeof(board));
        snprintf(current_str, sizeof(current_str), "%d", player_current);

        fields[0] = current_str;
        fields[1] = board;
        proto_send(player_fd1, "PLAY", 2, fields);
        proto_send(player_fd2, "PLAY", 2, fields);

        r = proto_read(active_fd, buf, sizeof(buf), &msg);
        if (r <= 0) {
            const char *winner = (player_current == 1) ? "2" : "1";
            board_to_string(piles, board, sizeof(board));
            fields[0] = winner;
            fields[1] = board;
            fields[2] = "FORFEIT";
            proto_send(other_fd, "OVER", 3, fields);
            cleanup_game(player_fd1, player_fd2);
            return;
        }

        if (strcmp(msg.type, "MOVE") != 0 || msg.field_count != 2) {
            fail_send(active_fd, "10 Invalid");
            {
                const char *winner = (player_current == 1) ? "2" : "1";
                board_to_string(piles, board, sizeof(board));
                fields[0] = winner;
                fields[1] = board;
                fields[2] = "FORFEIT";
                proto_send(other_fd, "OVER", 3, fields);
                cleanup_game(player_fd1, player_fd2);
            }
            return;
        }
        {
            int pile_index;
            int quant;
            int arr_index;

            if (parse_int(msg.fields[0], &pile_index) < 0) {
                fail_send(active_fd, "32 Pile Index");
                continue;
            }
            if (parse_int(msg.fields[1], &quant) < 0) {
                fail_send(active_fd, "33 Quantity");
                continue;
            }

            if (pile_index < 1 || pile_index > 5) {
                fail_send(active_fd, "32 Pile Index");
                continue;
            }

            arr_index = pile_index - 1;

            if (quant < 1 || quant > piles[arr_index]) {
                fail_send(active_fd, "33 Quantity");
                continue;
            }

            piles[arr_index] -= quant;
        }

        if (board_empty(piles)) {
            const char *winner = (player_current == 1) ? "1" : "2";

            board_to_string(piles, board, sizeof(board));
            fields[0] = winner;
            fields[1] = board;
            fields[2] = "";
            proto_send(player_fd1, "OVER", 3, fields);
            proto_send(player_fd2, "OVER", 3, fields);
            cleanup_game(player_fd1, player_fd2);
            return;
        }

        player_current = (player_current == 1) ? 2 : 1;
    }
}

static int handle_open(int sock, char *name_buf, size_t name_sz)
{
    char buf[NGP_MAX_MESSAGE + 1];
    NPGMessage msg;
    int r;

    r = proto_read(sock, buf, sizeof(buf), &msg);
    if (r <= 0){
        close(sock);
        return -1;}

    if (strcmp(msg.type, "OPEN") != 0 || msg.field_count != 1) {
        fail_send(sock, "10 Invalid");
        close(sock);
        return -1;
    }

    {
        const char *name = msg.fields[0];
        size_t len = strlen(name);
        if (len == 0 || len > MAX_NAME) {
            fail_send(sock, "21 Long Name");
            close(sock);
            return -1;
        }

        strncpy(name_buf, name, name_sz - 1);
        name_buf[name_sz - 1] = '\0';
    }

    proto_send(sock, "WAIT", 0, NULL);
    return 0;
}

int main(int argc, char **argv)
{
    int listener;
    int waiting_sock = -1;
    char waiting_name[MAX_NAME + 1];

    if (argc != 2) {
        fprintf(stderr, "Usage: %s PORT\n", argv[0]);
        return EXIT_FAILURE;
    }

    install_handlers();

    listener = open_listener(argv[1], QUEUE_SIZE);
    if (listener < 0) {
        fprintf(stderr, "Cannot open listener on %s\n", argv[1]);
        return EXIT_FAILURE;
    }

    while (active) {
        int sock;
        char name[MAX_NAME + 1];

        sock = net_accept(listener);
        if (sock < 0) {
            if (!active) break;
            continue;
        }

        if (handle_open(sock, name, sizeof(name)) < 0){
            close(sock);
            continue;
        }

        if (waiting_sock < 0) {
            waiting_sock = sock;
            strncpy(waiting_name, name, sizeof(waiting_name) - 1);
            waiting_name[sizeof(waiting_name) - 1] = '\0';
        } else {
            int s1 = waiting_sock;
            int s2 = sock;
            char n1[MAX_NAME + 1];
            char n2[MAX_NAME + 1];
            pid_t pid;

            waiting_sock = -1;

            strncpy(n1, waiting_name, sizeof(n1) - 1);
            n1[sizeof(n1) - 1] = '\0';

            strncpy(n2, name, sizeof(n2) - 1);
            n2[sizeof(n2) - 1] = '\0';

            pid = fork();
            if (pid == 0) {
                close(listener);
                play_game(s1, s2, n1, n2);
                exit(0);
            }

            close(s1);
            close(s2);
        }
    }

    close(listener);
    if (waiting_sock >= 0)
        close(waiting_sock);

    return EXIT_SUCCESS;
}
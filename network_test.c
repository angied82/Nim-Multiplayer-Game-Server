#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/types.h>

#include "network.h"

static void print_result(const char *label, int check)
{
    if (check) {
        printf("[PASS] %s\n", label);
    } else {
        printf("[FAIL] %s\n", label);
    }
}

// Simple short-message test
static int test_short_message(void)
{
    int sockpair[2];
    char buf[64];
    const char *msg = "short test\n";
    ssize_t n;
    int check = 1;

    if (socketpair(AF_UNIX, SOCK_STREAM, 0, sockpair) < 0) {
        perror("socketpair");
        return 0;
    }

    n = net_write(sockpair[0], msg, strlen(msg));
    if (n != (ssize_t)strlen(msg)) {
        printf(" net_write wrote %zd, expected %zu\n", n, strlen(msg));
        close(sockpair[0]);
        close(sockpair[1]);
        return 0;
    }

    n = net_read(sockpair[1], buf, strlen(msg));
    if (n != (ssize_t)strlen(msg)) {
        printf(" net_read read %zd, expected %zu\n", n, strlen(msg));
        close(sockpair[0]);
        close(sockpair[1]);
        return 0;
    }

    buf[n] = '\0';

    if (strcmp(buf, msg) != 0) {
        printf(" Mismatched data: got \"%s\"\n", buf);
        check = 0;
    }

    close(sockpair[0]);
    close(sockpair[1]);
    print_result("short message echo", check);
    return check;
}

// Larger message test
static int test_large_message(void)
{
    int sockpair[2];
    char *sendbuf;
    char *recvbuf;
    size_t len = 4096;
    ssize_t n;
    int check = 1;

    if (socketpair(AF_UNIX, SOCK_STREAM, 0, sockpair) < 0) {
        perror("socketpair");
        return 0;
    }

    sendbuf = malloc(len);
    recvbuf = malloc(len + 1);
    if (!sendbuf || !recvbuf) {
        perror("malloc");
        close(sockpair[0]);
        close(sockpair[1]);
        free(sendbuf);
        free(recvbuf);
        return 0;
    }

    for (size_t i = 0; i < len; i++) {
        sendbuf[i] = (char)('A' + (i % 26));
    }

    n = net_write(sockpair[0], sendbuf, len);
    if (n != (ssize_t)len) {
        printf(" net_write wrote %zd, expected %zu\n", n, len);
        check = 0;
        goto done;
    }

    n = net_read(sockpair[1], recvbuf, len);
    if (n != (ssize_t)len) {
        printf(" net_read read %zd, expected %zu\n", n, len);
        check = 0;
        goto done;
    }

    recvbuf[len] = '\0';

    if (memcmp(sendbuf, recvbuf, len) != 0) {
        printf(" large message data mismatch\n");
        check = 0;
    }

done:
    print_result("large message transfer", check);
    free(sendbuf);
    free(recvbuf);
    close(sockpair[0]);
    close(sockpair[1]);
    return check;
}

int main(void)
{
    int check_all = 1;

    if (!test_short_message()) {
        check_all = 0;
    }
    if (!test_large_message()) {
        check_all = 0;
    }

    if (!check_all) {
        printf("Some network tests FAILED.\n");
        return EXIT_FAILURE;
    }

    printf("All network tests PASSED.\n");
    return EXIT_SUCCESS;
}

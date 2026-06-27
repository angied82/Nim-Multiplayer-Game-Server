#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/types.h>

#include "protocol.h"

static void print_result(const char *label, int check)
{
    if (check) {
        printf("[PASS] %s\n", label);
    } else {
        printf("[FAIL] %s\n", label);
    }
}


static int test_round_trip(const char *label, const char *type,int field_count, const char *fields[])
{
    int sockpair[2];
    char buf[NGP_MAX_MESSAGE + 1];
    NPGMessage msg;
    int check = 1;
    int i;

    if (socketpair(AF_UNIX, SOCK_STREAM, 0, sockpair) < 0) {
        perror("socketpair");
        return 0;
    }

    // send on sockpair[0] 
    if (proto_send(sockpair[0], type, field_count, fields) < 0) {
        printf("  proto_send failed\n");
        check = 0;
        goto done;
    }

    // read on sockpair[1] 
    if (proto_read(sockpair[1], buf, sizeof(buf), &msg) != 1) {
        printf("  proto_read failed or EOF\n");
        check = 0;
        goto done;
    }

    // check type 
    if (strcmp(msg.type, type) != 0) {
        printf("  type mismatch: expected %s, got %s\n", type, msg.type);
        check = 0;
    }

    // check field count 
    if (msg.field_count != field_count) {
        printf("  field_count mismatch: expected %d, got %d\n",
               field_count, msg.field_count);
        check = 0;
    }

    // check fields
    for (i = 0; i < field_count; i++) {
        if (strcmp(msg.fields[i], fields[i]) != 0) {
            printf("  field[%d] mismatch: expected \"%s\", got \"%s\"\n",
                   i, fields[i], msg.fields[i]);
            check = 0;
        }
    }

    done:
        close(sockpair[0]);
        close(sockpair[1]);
        print_result(label, check);
        return check;
}

// Check that proto_send on too-long body.
static int test_too_long(void)
{
    char long_field[NGP_MAX_BODY + 10];
    const char *fields[1];
    int rc;

    memset(long_field, 'A', sizeof(long_field) - 1);
    long_field[sizeof(long_field) - 1] = '\0';

    fields[0] = long_field;

    rc = proto_send(1, "OPEN", 1, fields);

    print_result("Too-long body rejected", (rc < 0));
    return (rc < 0);
}

int main(void)
{
    int check_all = 1;

    // Test 1: OPEN|name 
    {
        const char *fields[] = { "Alice" };
        if (!test_round_trip("OPEN with name", "OPEN", 1, fields)) {
            check_all = 0;
        }
    }

    // Test 2: PLAY|next_turn|piles 
    {
        const char *fields[] = { "1", "1 3 5 7 9" };
        if (!test_round_trip("PLAY with board", "PLAY", 2, fields)) {
            check_all = 0;
        }
    }

    // Test 3: OVER|winner|piles|reason 
    {
        const char *fields[] = { "2", "0 0 1 0 0", "FORFEIT" };
        if (!test_round_trip("OVER with reason", "OVER", 3, fields)) {
            check_all = 0;
        }
    }

    // Test 4: too-long message body
    if (!test_too_long()) {
        check_all = 0;
    }

    if (!check_all) {
        printf("\nSome protocol tests FAILED.\n");
        return EXIT_FAILURE;
    }

    printf("\nAll protocol tests PASSED.\n");
    return EXIT_SUCCESS;
}

#include "protocol.h"

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <errno.h>
#include <ctype.h>

static int write_all(int fd, const char *buf, size_t len){
    size_t sent = 0;
    while (sent < len) {
        ssize_t r = write(fd, buf + sent, len - sent);
        if (r < 0) {
            if (errno == EINTR) continue;
            perror("write");
            return -1; 
        }
        if (r == 0) {
            return -1; 
        }
        sent += (size_t)r;
    }
    return 0;
}


static int read_all(int fd, char *buf, size_t len){
    size_t got = 0;
    while (got < len) {
        ssize_t r = read(fd, buf + got, len - got);
        if (r < 0) {
            if (errno == EINTR) continue;
            perror("read");
            return -1; 
        }
        if (r == 0) {
            return 0; 
        }
        got += (size_t)r;
    }
    return 1;
}


int proto_send(int fd, const char *type, int field_count, const char *fields[]){

    char body[NGP_MAX_BODY + 1];
    char msg[NGP_MAX_MESSAGE];
    int body_len;
    int total_len;
    int i;


    if (!type || (int)strlen(type) != NGP_TYPE_LEN){
        fprintf(stderr, "proto_send\n");
        return -1;
    }

    body[0] = '\0';


    strncat(body, type, sizeof(body) - 1);
    strncat(body, "|", sizeof(body) - strlen(body) - 1);

    for (i = 0; i < field_count; i++) {
        

        if (strlen(body) + strlen(fields[i]) + 1 > NGP_MAX_BODY){
            fprintf(stderr, "proto_send\n");
            return -1;
        }
        strncat(body, fields[i], sizeof(body) - strlen(body) - 1);
        strncat(body, "|", sizeof(body) - strlen(body) - 1);
    }

    body_len = (int)strlen(body);
    if (body_len <= 0 || body_len > NGP_MAX_BODY || body_len > 99) {
        fprintf(stderr, "proto_send");
        return -1;
    }


    total_len = snprintf(msg, sizeof(msg), "%c|%02d|%s", NGP_VERSION_CHAR, body_len, body);
    
    if (total_len < 0 || total_len >= (int)sizeof(msg)) {
        fprintf(stderr, "proto_send\n");
        return - 1;
    }

    if (write_all(fd, msg, (size_t)total_len) < 0) {
        return -1;
    }

    return 0;
}

int proto_read(int fd, char *buf, size_t bufsize, NPGMessage *msg){
    char header[6];
    int r;
    int body_len;
    char *tok;
    int i;

    if (!buf || bufsize < NGP_MAX_MESSAGE + 1 || !msg) {
        fprintf(stderr, "proto_read");
        return -1;
    }

    r = read_all(fd, header, 5);
    if (r <= 0) {
        return r;
    }
    header[5] = '\0';

    if (header[0] != NGP_VERSION_CHAR || header[1] != '|') {
        fprintf(stderr, "proto_read");
        return -1;
    }

    if (!isdigit((unsigned char)header[2]) || !isdigit((unsigned char)header[3]) || header[4] != '|'){
        fprintf(stderr, "proto_read");
        return -1;
    }

    body_len = (header[2] - '0') * 10 + (header[3] - '0');
    if (body_len <= 0 || body_len > NGP_MAX_BODY) {
        fprintf(stderr, "proto_read");
        return -1;
    }

    if (body_len + 1 >= (int)bufsize) {
        fprintf(stderr, "proto_read");
        return -1;
    }

    r = read_all(fd, buf, (size_t)body_len);
    if (r <= 0) {
        return r;
    }
    buf[body_len] = '\0';


    memset(msg->type, 0, sizeof(msg->type));
    msg->field_count = 0;

    for (i = 0; i < NGP_MAX_FIELDS; i++) {
        msg->fields[i] = NULL;
    }

    tok = strtok(buf, "|");
    if (!tok || (int)strlen(tok) != NGP_TYPE_LEN) 
    {
        fprintf(stderr, "proto_read: invalid type\n");
        return -1;
    }
    strcpy(msg->type, tok);
    i = 0;
    while (i < NGP_MAX_FIELDS) 
    {
        tok = strtok(NULL, "|");
        if (!tok) break;
        msg->fields[i] = tok;
        i++;
    }
        msg->field_count = i;
        return 1;
}
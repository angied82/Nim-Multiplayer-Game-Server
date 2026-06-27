#define _GNU_SOURCE
#define _POSIX_C_SOURCE 200112L
#define _DARWIN_C_SOURCE
#include "network.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>

int open_listener(const char *port, int queue_size) {
    struct addrinfo hints, *info_list, *info;
    int listen_sock = -1;
    int opt = 1;

    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_flags = AI_PASSIVE;

    int error = getaddrinfo(NULL, port, &hints, &info_list);
    if (error != 0) {
        fprintf(stderr, "getaddrinfo: %s\n", gai_strerror(error));
        return -1;
    }

    for (info = info_list; info != NULL; info = info->ai_next) {
        listen_sock = socket(info->ai_family, info->ai_socktype, info->ai_protocol);
        if (listen_sock < 0) continue;

        if (setsockopt(listen_sock, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
            perror("setsockopt");
            close(listen_sock);
            listen_sock = -1;
            continue;
        }

        if (bind(listen_sock, info->ai_addr, info->ai_addrlen) == 0) break;

        close(listen_sock);
        listen_sock = -1;
    }

    freeaddrinfo(info_list);

    if (listen_sock < 0) return -1;
    if (listen(listen_sock, queue_size) < 0) {
        perror("listen");
        close(listen_sock);
        return -1;
    }

    return listen_sock;
}

int connect_inet(const char *host, const char *service) {
    struct addrinfo hints, *info_list, *info;
    int sock = -1;

    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;

    int error = getaddrinfo(host, service, &hints, &info_list);
    if (error != 0) {
        fprintf(stderr, "getaddrinfo: %s:%s: %s\n", host, service, gai_strerror(error));
        return -1;
    }

    for (info = info_list; info != NULL; info = info->ai_next) {
        sock = socket(info->ai_family, info->ai_socktype, info->ai_protocol);
        if (sock < 0) continue;

        if (connect(sock, info->ai_addr, info->ai_addrlen) == 0) break;

        close(sock);
        sock = -1;
    }

    freeaddrinfo(info_list);
    return sock;
}

ssize_t net_read(int fd, void *buf, size_t n) {
    size_t total = 0;
    char *p = buf;

    while (total < n) {
        ssize_t r = read(fd, p + total, n - total);
        if (r < 0) {
            if (errno == EINTR) continue;
            return -1;
        }
        if (r == 0) break;
        total += r;
    }
    return total;
}

ssize_t net_write(int fd, const void *buf, size_t n) {
    size_t total = 0;
    const char *p = buf;

    while (total < n) {
        ssize_t r = write(fd, p + total, n - total);
        if (r < 0) {
            if (errno == EINTR) continue;
            return -1;
        }
        if (r == 0) break;
        total += r;
    }
    return total;
}

int net_accept(int listen_fd) {
    int sock;
    while (1) {
        sock = accept(listen_fd, NULL, NULL);
        if (sock >= 0) {
            return sock; 
        }
        if (errno == EINTR) {
            continue; 
        }
        perror("accept");
        return -1; 
    }
}

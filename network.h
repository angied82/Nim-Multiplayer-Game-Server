#ifndef NETWORK_H
#define NETWORK_H

#include <sys/socket.h>
#include <sys/types.h>
#include <netdb.h>

int connect_inet(const char *host, const char *service);
int open_listener(const char *service, int queue_size);
ssize_t net_read(int fd, void *buf, size_t n);
ssize_t net_write(int fd, const void *buf, size_t n);
int net_accept(int listen_fd);

#endif

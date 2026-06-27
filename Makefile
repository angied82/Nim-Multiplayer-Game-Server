CC = gcc
CFLAGS = -Wall -Wextra -std=gnu11 -g

SRCS = nimd.c network.c protocol.c game.c player.c ngp.c
HEADERS = game.h player.h network.h protocol.h ngp.h

PROTO_TEST_SRC = protocol_test.c
NET_TEST_SRC = network_test.c 

PROTO_TEST = protocol_test
NET_TEST   = network_test

TARGET = nimd

all: $(TARGET)


$(TARGET): $(SRCS) $(HEADERS)
	$(CC) $(CFLAGS) -o $(TARGET) $(SRCS)

$(PROTO_TEST): $(PROTO_TEST_SRC) protocol.c network.c
	$(CC) $(CFLAGS) -o $(PROTO_TEST) $(PROTO_TEST_SRC) protocol.c network.c

$(NET_TEST): $(NET_TEST_SRC) network.c
	$(CC) $(CFLAGS) -o $(NET_TEST) $(NET_TEST_SRC) network.c

test: $(PROTO_TEST) $(NET_TEST)
	./$(PROTO_TEST)
	./$(NET_TEST)

clean:
	rm -f $(TARGET) $(PROTO_TEST) $(NET_TEST) *.o
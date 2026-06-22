CC = gcc
CFLAGS = -Wall -Wextra -std=c99
LDFLAGS =
LDLIBS = -lpthread

SRCS = main.c mem_track.c
OBJS = $(SRCS:.c=.o)

TARGET_DEBUG = test_debug
TARGET_RELEASE = test_release

.PHONY: all debug release clean

all: debug release

debug: CFLAGS += -g -DMEM_TRACK_ENABLED
debug: $(TARGET_DEBUG)

release: CFLAGS += -O2
release: $(TARGET_RELEASE)

$(TARGET_DEBUG): $(OBJS)
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $^ $(LDLIBS)

$(TARGET_RELEASE): $(OBJS)
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $^ $(LDLIBS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(TARGET_DEBUG) $(TARGET_RELEASE)

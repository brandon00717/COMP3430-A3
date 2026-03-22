CC = gcc
CFLAGS = -Wall -Wpedantic -Wextra -Werror
TARGET = main

all: $(TARGET)

$(TARGET): main.c
	$(CC) $(CFLAGS) -o $@ $<

clean:
	rm -f $(TARGET)
CC=gcc
CFLAGS=-O2 -Wall -Wextra -std=c11
BIN=netprobe_capture

all: $(BIN)

$(BIN): capture.o parser.o
	$(CC) $(CFLAGS) -o $(BIN) capture.o parser.o

capture.o: capture.c parser.h
	$(CC) $(CFLAGS) -c capture.c

parser.o: parser.c parser.h
	$(CC) $(CFLAGS) -c parser.c

clean:
	rm -f *.o $(BIN)

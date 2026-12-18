.PHONY: all clean test
CC = gcc
TARGET = run
SOURCES = $(wildcard *.c)
OBJS = $(SOURCES:.c=.o)

all: $(OBJS)
	$(CC) -o $(TARGET) $(OBJS)

test: all
	./$(TARGET) text3r.txt 's/[0-9]+/N/'
	./$(TARGET) text3r.txt '/^DEBUG/d'
	./$(TARGET) text3r.txt 's/^/> /'
	./$(TARGET) text3r.txt "s/$$/!/"

clean:
	rm -f $(OBJS) run

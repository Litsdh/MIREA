.PHONY: all clean test
CC = gcc
TARGET = run
SOURCES = $(wildcard *.c)
OBJS = $(SOURCES:.c=.o)

all: $(OBJS)
	$(CC) -o $(TARGET) $(OBJS)

test: all
	./$(TARGET) text.txt 's/[0-9]+/N/'
	./$(TARGET) text.txt '/^DEBUG/d'
	./$(TARGET) text.txt 's/^/> /'
	./$(TARGET) text.txt "s/$$/!/"

clean:
	rm -f $(OBJS) run

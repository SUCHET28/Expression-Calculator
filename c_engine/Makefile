CC = gcc
CFLAGS = -std=c99 -Wall -Wextra -Werror -O2
LDFLAGS = -lm

SRC = stack.c expression.c evaluator.c main.c
TARGET = stackcalc.exe

all: $(TARGET)

$(TARGET): $(SRC) stack.h expression.h evaluator.h
	$(CC) $(CFLAGS) $(SRC) $(LDFLAGS) -o $(TARGET)

clean:
	rm -f $(TARGET)

.PHONY: all clean

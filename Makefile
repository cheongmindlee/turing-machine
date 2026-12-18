CC = gcc
CFLAGS = -Wall -g -pthread

tm: main.c machine.c translator.c scheduler.c threads.c
	$(CC) $(CFLAGS) -o tm main.c machine.c translator.c scheduler.c threads.c

clean:
	rm -f tm
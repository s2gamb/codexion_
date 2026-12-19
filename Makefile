all:
	cc -Wall -Wextra -g -pthread main.c -o app

run:
	./app 3 1000 100 250 350 3 fifo

test:
	valgrind --leak-check=full --show-leak-kinds=all --track-origins=yes ./app


all:
	cc -Wall -Wextra -g -pthread main.c -o app

test:
	valgrind --leak-check=full --show-leak-kinds=all --track-origins=yes ./app


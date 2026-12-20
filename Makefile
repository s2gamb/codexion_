NAME = codexion
SRC = main.c utils.c log_and_sleep.c routines.c coders_utils.c simulation_utils.c parse_utils.c
OBJ = $(SRC:.c=.o)
CC = cc
CFLAGS = -Wall -Werror -Wextra -g -pthread

all: $(NAME)

$(NAME): $(OBJ)
	$(CC) $(CFLAGS) $(OBJ) -o $(NAME)

%.o: %.c
	$(CC) -c $(CFLAGS) $< -o $@

clean:
	rm -f $(OBJ)

fclean: clean
	rm -f $(NAME)

re: fclean all



all:
	cc -Wall -Wextra -g -pthread $(SRC) -o app

run:
	./app 3 420 50 121 37 3 fifo

test:
	valgrind --leak-check=full --show-leak-kinds=all --track-origins=yes ./app


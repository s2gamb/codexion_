NAME = codexion
SRC = main.c utils.c log_and_sleep.c routines.c coders_utils.c simulation_utils.c parse_utils.c dongle_utils.c fifo_utils.c
OBJ = $(SRC:.c=.o)
CC = cc
CFLAGS = -Wall -Werror -Wextra -g -pthread

all: $(NAME)

$(NAME): $(OBJ)
	$(CC) $(CFLAGS) $(OBJ) -o $(NAME)

%.o: %.c codexion.h
	$(CC) -c $(CFLAGS) $< -o $@

clean:
	rm -f $(OBJ)

fclean: clean
	rm -f $(NAME)

re: fclean all

run: $(NAME)
	./$(NAME) 3 420 50 121 37 3 50 fifo

run2: $(NAME)
	./$(NAME) 5 2000 200 200 200 5 200 fifo

test: $(NAME)
	valgrind --leak-check=full --show-leak-kinds=all --track-origins=yes ./$(NAME)

.PHONY: all clean fclean re run run2 test

NAME = malloc
CC = cc
CFLAGS = -Wall -Wextra -Werror
INCLUDES = -Iincludes -Ilibft
LIBFT_DIR = libft
LIBFT = $(LIBFT_DIR)/libft.a
LIBFT_OBJ_DIR = $(CURDIR)/libftOBJ
SRC = main.c ft_malloc.c
OBJ_DIR = obj
OBJ = $(addprefix $(OBJ_DIR)/,$(SRC:.c=.o))

ifdef N_RAW
	CFLAGS += -DN_RAW=$(N_RAW)
endif
ifdef M_RAW
	CFLAGS += -DM_RAW=$(M_RAW)
endif

all: $(NAME)

$(NAME): $(OBJ) $(LIBFT)
	$(CC) $(CFLAGS) $(OBJ) $(LIBFT) -o $(NAME)

$(LIBFT):
	mkdir -p $(LIBFT_OBJ_DIR)
	$(MAKE) -C $(LIBFT_DIR) OBJ_DIR=$(LIBFT_OBJ_DIR)
	find $(LIBFT_DIR) -type f -name '*.o' -exec mv {} $(LIBFT_OBJ_DIR)/ \;

$(OBJ_DIR)/%.o: %.c includes/ft_malloc.h
	mkdir -p $(@D)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

clean:
	rm -rf $(OBJ_DIR)
	rm -rf $(LIBFT_OBJ_DIR)
	$(MAKE) -C $(LIBFT_DIR) clean OBJ_DIR=$(LIBFT_OBJ_DIR)

fclean: clean
	rm -f $(NAME)
	$(MAKE) -C $(LIBFT_DIR) fclean OBJ_DIR=$(LIBFT_OBJ_DIR)

re: fclean all

do: all
	./$(NAME)

val: CFLAGS += -g -DUSE_VALGRIND
val: fclean all
	valgrind --leak-check=full --show-leak-kinds=all --track-origins=yes ./$(NAME)

.PHONY: all clean fclean re do val
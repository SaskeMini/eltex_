CFLAGS=-Wall -Werror -Wextra
NAME_FILE=cross2

all:
	make clean
	make $(NAME_FILE)
	./$(NAME_FILE)
	make clean

$(NAME_FILE):
	gcc $(CFLAGS) $(NAME_FILE).c -o $(NAME_FILE)

clean:
	rm -rf $(NAME_FILE) *.o
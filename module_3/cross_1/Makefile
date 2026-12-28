CFLAGS=-Wall -Werror -Wextra
CHECK=-lcheck -lsubunit -lm -lrt -lpthread
GCOV_FLAGS=-fprofile-arcs -ftest-coverage

server:
	gcc $(CFLAGS) server.c -lrt -o server
	./server

client:
	gcc $(CFLAGS) client.c -lrt -o client

clean:
	rm -rf client server *.o
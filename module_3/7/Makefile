CFLAGS=-Wall -Werror -Wextra
CHECK=-lcheck -lsubunit -lm -lrt -lpthread
GCOV_FLAGS=-fprofile-arcs -ftest-coverage

server:
	gcc $(CFLAGS) -c both_source.c server.c
	gcc both_source.o server.o -o server -lrt
	./server

client:
	gcc $(CFLAGS) -c both_source.c client.c
	gcc both_source.o client.o -o client -lrt
	./client

clean:
	rm -rf client server *.o
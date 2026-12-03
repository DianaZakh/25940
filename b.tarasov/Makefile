CC = gcc
CFLAGS = -std=c99 -Wall -Wextra -O2

all: task1 task2 task3 task4 task5 task6 task7

.PHONY: all task1 task2 task3 task4 task5 task6 task7 clean

task1: task1/program
task2: task2/program
task3: task3/program
task4: task4/program
task5: task5/program
task6: task6/program
task7: task7/program

task1/program: task1/main.c
	$(CC) $(CFLAGS) task1/main.c -o task1/program

task2/program: task2/main.c
	$(CC) $(CFLAGS) task2/main.c -o task2/program

task3/program: task3/main.c
	$(CC) $(CFLAGS) task3/main.c -o task3/program

task4/program: task4/main.c
	$(CC) $(CFLAGS) task4/main.c -o task4/program

task5/program: task5/main.c
	$(CC) $(CFLAGS) -DMODE=5 task5/main.c -o task5/program

task6/program: task6/main.c
	$(CC) $(CFLAGS) -DMODE=6 task6/main.c -o task6/program

task7/program: task7/main.c
	$(CC) $(CFLAGS) -DMODE=7 task7/main.c -o task7/program

clean:
	rm -f task1/program task2/program task3/program task4/program task5/program task6/program task7/program

# Additional assignments

all: task9 task10 task17 task18 task21 task25 task30 task31 task32

.PHONY: task9 task10 task17 task18 task21 task25 task30 task31 task32 clean-extra

task9: task9/program
task10: task10/program
task17: task17/program
task18: task18/program
task21: task21/program
task25: task25/program
task30: task30/server task30/client
task31: task31/server task31/client
task32: task32/server task32/client

task9/program: task9/main.c
	$(CC) $(CFLAGS) task9/main.c -o task9/program

task10/program: task10/main.c
	$(CC) $(CFLAGS) task10/main.c -o task10/program

task17/program: task17/main.c
	$(CC) $(CFLAGS) task17/main.c -o task17/program

task18/program: task18/main.c
	$(CC) $(CFLAGS) task18/main.c -o task18/program

task21/program: task21/main.c
	$(CC) $(CFLAGS) task21/main.c -o task21/program

task25/program: task25/main.c
	$(CC) $(CFLAGS) task25/main.c -o task25/program

task30/server: task30/server.c
	$(CC) $(CFLAGS) task30/server.c -o task30/server -lsocket -lnsl

task30/client: task30/client.c
	$(CC) $(CFLAGS) task30/client.c -o task30/client -lsocket -lnsl

task31/server: task31/server.c
	$(CC) $(CFLAGS) task31/server.c -o task31/server -lsocket -lnsl

task31/client: task31/client.c
	$(CC) $(CFLAGS) task31/client.c -o task31/client -lsocket -lnsl

task32/server: task32/server.c
	$(CC) $(CFLAGS) -D_REENTRANT task32/server.c -o task32/server -lsocket -lnsl -lrt -lpthread

task32/client: task32/client.c
	$(CC) $(CFLAGS) task32/client.c -o task32/client -lsocket -lnsl

clean: clean-extra

clean-extra:
	rm -f task9/program task10/program task17/program task18/program task21/program task25/program
	rm -f task30/server task30/client task31/server task31/client task32/server task32/client

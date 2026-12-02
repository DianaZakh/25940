all:
	gcc -Wall -Wextra -Wpedantic -g task_30_serv.c -o task_30_serv
	gcc -Wall -Wextra -Wpedantic -g task_30_cl.c -o task_30_cl
	./task_30_serv & sleep 1; ./task_30_cl; wait

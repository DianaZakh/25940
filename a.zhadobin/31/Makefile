
all:
	gcc -Wall -Wextra -Wpedantic -g task_31_serv.c -o task_31_serv
	gcc -Wall -Wextra -Wpedantic -g task_31_cl.c -o task_31_cl
	./task_31_serv & SERVER_PID=$$!; sleep 1; ./task_31_cl A & A_PID=$$!; ./task_31_cl B & B_PID=$$!; wait $$A_PID; wait $$B_PID; kill $$SERVER_PID; wait $$SERVER_PID

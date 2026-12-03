all:
	gcc -Wall -Wextra -Wpedantic -g task_32_serv.c -o task_32_serv -lsocket -lnsl
	gcc -Wall -Wextra -Wpedantic -g task_32_cl.c -o task_32_cl -lsocket -lnsl -lrt
	./task_32_serv & SERVER_PID=$$!; sleep 1; ./task_32_cl A & A_PID=$$!; ./task_32_cl B & B_PID=$$!; wait $$A_PID; wait $$B_PID; kill $$SERVER_PID; wait $$SERVER_PID

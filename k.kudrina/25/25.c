#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <ctype.h>
#include <sys/wait.h>

int main(void)
{
    // in и out
    int pipe_streams[2];
    if (pipe(pipe_streams) < 0) {
        perror("pipe");
        return 1;
    }

    pid_t pid = fork();
    if (pid < 0) {
        perror("fork");
        return 1;
    }

    if (pid == 0) {
        // Дочерний процесс только читает
        close(pipe_streams[STDOUT_FILENO]);

        char buf[256];
        int n;
        while ((n = read(pipe_streams[STDIN_FILENO], buf, sizeof(buf))) > 0){
            for (int i = 0; i < n; i++){
                buf[i] = (char)toupper((unsigned char)buf[i]);
            }
            if (write(STDOUT_FILENO, buf, (size_t)n) < 0){
                perror("write");
                break;
            }
        }
        if (n < 0) perror("read");
        close(pipe_streams[STDIN_FILENO]);
        exit(0);
    }
    else{
        // Родительский процесс только пишет
        close(pipe_streams[STDIN_FILENO]);      

        const char* text = "HelLO FrOm PaRenT prOceSs, child! This wAs a MiXeD CaSe TeXt.\n";
        int len = strlen(text);
        if (write(pipe_streams[STDOUT_FILENO], text, len) < 0){
            perror("write");
            close(pipe_streams[STDOUT_FILENO]);
            wait(NULL);
            return 1;
        }
        close(pipe_streams[STDOUT_FILENO]);
        wait(NULL);
        return 0;
    }
}
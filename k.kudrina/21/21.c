#include <stdio.h>
#include <signal.h>
#include <stdlib.h>
#include <unistd.h>
#include <termios.h>
const char bell = 0x07;
const char nxt = '\n';
struct termios ret_to; 
int counter = 0;

void restore_terminal(){
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &ret_to);
    return;
}

void handle_sigint(){
    write(STDOUT_FILENO, &bell, 1);
    counter++;
}

void handle_sigquit(){
    printf("Sounds counted: %d\n", counter);
    restore_terminal();
    exit(EXIT_SUCCESS);
}

int main(void){
    struct termios term;
    tcgetattr(STDIN_FILENO, &term); // Получаем текущие настройки
    ret_to = term;
    term.c_lflag &= ~ECHO & ~ICANON; // Отключаем эхо и каноническую обработку
    term.c_cc[VMIN] = 1;
    term.c_cc[VTIME] = 0;
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &term);
    while(1){
        signal(SIGINT, handle_sigint);
        signal(SIGQUIT, handle_sigquit);
    }
}
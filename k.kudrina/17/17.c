#include <assert.h>
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <termios.h>
#include <signal.h>
#include <unistd.h>
#include <string.h>

#define MAXLEN 40
#define BUFSIZE 100

struct termios ret_to;
const char nxt = '\n';
const char car = '\r';
const char back = '\b';
const char space = ' ';
const char bell = 0x07;

void restore_terminal(){
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &ret_to);
    return;
}

void handle_sigint(){
    restore_terminal();
    write(STDOUT_FILENO, &nxt, 1);
    exit(EXIT_SUCCESS);
}

void erase_simbol(){
    write(STDOUT_FILENO, &back, 1);
    write(STDOUT_FILENO, &space, 1);
    write(STDOUT_FILENO, &back, 1);
}

void show_buffer(char* buf, int size){
    printf("\nBUFFER:\n");
    write(STDOUT_FILENO, buf, size);
    write(STDOUT_FILENO, &car, 1);
    write(STDOUT_FILENO, &nxt, 1);
}

int main() {
    printf("Введите что-то:\n");
    write(STDOUT_FILENO, &nxt, 1);
    // fflush(stdout);
    struct termios term;
    tcgetattr(STDIN_FILENO, &term); // Получаем текущие настройки
    ret_to = term;
    cc_t ctrl_d = term.c_cc[VEOF];
    cc_t ctrl_w = term.c_cc[VWERASE];
    cc_t erase = term.c_cc[VERASE];
    cc_t kill = term.c_cc[VKILL];
    term.c_oflag |= OPOST | ONLCR;
    term.c_lflag &= ~ECHO & ~ICANON; // Отключаем эхо и каноническую обработку
    term.c_cc[VMIN] = 1;
    term.c_cc[VTIME] = 0;
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &term); // Применяем новые настройки
    signal(SIGINT, handle_sigint);
    char buffer[BUFSIZE*MAXLEN] = {};
    int whole_len = 0;
    int len = 0;
    int in_escape = 0;
    char c;
    while(read(STDIN_FILENO, &c, 1) == 1){
        if (len == 0 && c == ctrl_d){
	    write(STDOUT_FILENO, &car, 1);
            write(STDOUT_FILENO, &nxt, 1);
            break;
        }
        if (c == 0x1B) {
            char c2;
            if (read(STDIN_FILENO, &c2, 1) != 1) break;
            if (c2 == '[' || c2 == 'O') {
                // CSI или SS3 — читаем до финального байта 0x40..0x7E
                while (read(STDIN_FILENO, &c2, 1) == 1) {
                    if (c2 >= 0x40 && c2 <= 0x7E) break;
                }
            }
            // иначе c2 — уже второй байт двухбайтовой последовательности, пропускаем
            write(STDOUT_FILENO, &bell, 1);
            continue;
        }
        
        else if (c == erase){
            erase_simbol();
            if (whole_len > 0) whole_len--;
            if (len > 0) len--;
        }
        else if (c == kill){
            for (int i = 0; i < len; ++i) erase_simbol();
            whole_len-=len;
            len = 0;
        }
        else if (c == ctrl_w){
            while (whole_len > 0 && len > 0 && buffer[whole_len-1] == ' '){
                erase_simbol();
                len--;
                whole_len--;
            }
            while (whole_len > 0 && len > 0 && buffer[whole_len-1] != ' '){
                erase_simbol();
                len--;
                whole_len--;
            }
        }
        else if(isalnum((unsigned char) c) || c == ' '){
            write(STDOUT_FILENO, &c, 1);
            buffer[whole_len++] = c;
            len++;
        }
        else{
            write(STDOUT_FILENO, &bell, 1);
        }
        
        if (len >= MAXLEN){
	    write(STDOUT_FILENO, &car, 1);
            write(STDOUT_FILENO, &nxt, 1); 

            buffer[whole_len++] = '\n';
            len = 0;
        } 
    }
    buffer[whole_len++]='\0';
    printf("Whole length: %d", whole_len);
    fflush(stdout);
    show_buffer(buffer, whole_len);
    // Включаем эхо обратно, чтобы терминал работал нормально
    restore_terminal();
    return 0;
}

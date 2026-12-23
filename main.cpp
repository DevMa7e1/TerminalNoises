#include <iostream>
#include <termios.h>
#include <unistd.h>
#include <stdlib.h>
#include <sys/ioctl.h>
#include "AudioFile.h"
#include <vector>
#include <string>

#define co std::cout
#define ci std::cin

struct termios original_termios;

void move_cursor(int row, int column){
    co << (char)0x1b << '[' << row << ';' << column << 'H' << std::flush;
}

void clear_screen(){
    co << (char)0x1b << "[2J" << std::flush;
}

void deinit_terminal(){
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &original_termios);
}

void init_terminal(){
    struct termios raw;
    tcgetattr(STDIN_FILENO, &raw);
    original_termios = raw;
    atexit(deinit_terminal);

    raw.c_lflag &= ~(ECHO | ICANON);
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw);
    clear_screen();
}

void display_error(std::string error){
    co << (char)0x1b << "2A";
    co << ' ' << error << ' ';
    co << (char)0x1b << "2B" << std::flush;
}

void display_error(const char* error){
    co << (char)0x1b << "2A";
    co << ' ' << error << ' ';
    co << (char)0x1b << "2B" << std::flush;
}

void interpret(std::string cmd){
    std::string iden;
    bool iden_full = false;
    std::string args;
    for(int i = 0; i < cmd.size(); i++){
        if(!iden_full){
            if(cmd[i] != ' '){
                iden += cmd[i];
            }
            else{
                iden_full = true;
            }
        }
        else{
            args += cmd[i];
        }
    }
    co << std::endl << iden << std::endl;
    co << args << std::endl;
}

int main(){
    init_terminal();
    struct winsize w;
    ioctl(STDIN_FILENO,  TIOCGWINSZ, &w);

    const char prompt[] = "TerminalNoises> ";

    move_cursor(w.ws_row, 1);
    co << prompt << std::flush;

    char c;
    std::string cmd;
    while(read(STDIN_FILENO, &c, 1) == 1 && c != 27){
        if(c != '\n'){
            cmd += c;
            co << c << std::flush;
        }
        else{
            interpret(cmd);
            co << std::endl << prompt << std::flush;
            cmd.clear();
        }
    }
    return 0;
}
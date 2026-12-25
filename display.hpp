#include <iostream>
#include <termios.h>
#include <unistd.h>
#include <stdlib.h>
#include <sys/ioctl.h>
#include <string>
#include <cmath>

#define co std::cout
#define ci std::cin

struct termios original_termios;
struct winsize term_size;

void move_cursor(int row, int column, bool flush = true){
    co << (char)0x1b << '[' << row << ';' << column << 'H';
    if(flush) co << std::flush;
}

void deinit_terminal(){
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &original_termios);
}

void clear_screen(){
    co << (char)0x1b << "[2J" << std::flush;
}

void init_terminal(){
    struct termios raw;
    tcgetattr(STDIN_FILENO, &raw);
    original_termios = raw;
    atexit(deinit_terminal);

    raw.c_lflag &= ~(ECHO | ICANON);
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw);
    clear_screen();
    ioctl(STDIN_FILENO, TIOCGWINSZ, &term_size);
}

void esc(const char* code){
    co << (char)0x1b << code;
}

void display_error(std::string error){
    esc("7");
    move_cursor(term_size.ws_row-3, 1);
    esc("[2K");
    esc("[31m");
    co << error;
    esc("[39m");
    esc("8");
    co.flush();
}

void display_error(const char* error){
    esc("7");
    move_cursor(term_size.ws_row-3, 1);
    esc("[2K");
    esc("[31m");
    co << error;
    esc("[39m");
    esc("8");
    co.flush();
}

void progress_bar(float progress){
    co << (char)0x1b << "7" << std::flush;
    co << (char)0x1b << "[2A" << (char)0x1b << "[1G" << "[" << (char)0x1b << "[42m";
    int scaled = round(progress*(term_size.ws_col-2));
    for(int i = 0; i < scaled; i++){
        co << " ";
    }
    co << (char) 0x1b << "[49m";
    for(int i = scaled; i < term_size.ws_col-2; i++){
        co << " ";
    }
    co << "]" << (char)0x1b << "8" << std::flush;
}

void clear_progress(){
    co << (char)0x1b << "[2A" << (char)0x1b << "[2K" << (char)0x1b << "[2B" << std::flush;
}

bool check_command(std::string iden, const char* ex_iden, unsigned int size, unsigned int expected1, unsigned int expected2){
    if(iden == ex_iden){
        if(size == expected1 || size == expected2){
            return true;
        }
        else{
            display_error("Syntax error: Too many/little arguments.");
        }
    }
    else{
        return false;
    }
    return false;
}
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

void internal_error(std::string error){
    std::vector<std::string> lines = {""};
    std::string word = "";
    int i = 0;
    while(i < error.size()){
        if(error[i] == ' '){
            if(lines.back().size() + word.size() >= 30){
                lines.push_back(word+' ');
            }
            else{
                lines.back() += word;
                if(lines.back().size() < 29) lines.back() += ' ';
            }
            word.clear();
        }
        else word += error[i];
        i++;
    }
    if(lines.back().size() + word.size() >= 30){
        lines.push_back(word);
    }
    else{
        lines.back() += word;
    }
    move_cursor(term_size.ws_row / 2 - lines.size(), term_size.ws_col / 2 - 30);
    co << "-----------------------------";
    esc("[41m");
    unsigned int cline = 1;
    for(auto line: lines){
        move_cursor(term_size.ws_row / 2 - lines.size() + cline, term_size.ws_col / 2 - 30);
        for(int _ = 0; _ < (30-line.size())/2; _++) co << ' ';
        co << line;
        for(int _ = (30-line.size())/2 + line.size(); _ < 29; _++) co << ' ';
        co << '\n';
        cline++;
    }
    move_cursor(term_size.ws_row / 2 - lines.size() + cline, term_size.ws_col / 2 - 30);
    co << "                      [Ok]   \n";
    cline++;
    move_cursor(term_size.ws_row / 2 - lines.size() + cline, term_size.ws_col / 2 - 30);
    esc("[49m");
    co << "-----------------------------";
    move_cursor(term_size.ws_row / 2 - lines.size() + cline - 1, term_size.ws_col / 2 - 6);
    co << std::flush;
    char c;
    read(STDIN_FILENO, &c, 1);
    clear_screen();
}

void display_error(std::string error){
    esc("7");
    internal_error(error);
    esc("8");
    co.flush();
}

void display_error(const char* error){
    esc("7");
    internal_error(error);
    esc("8");
    co.flush();
}

bool write_lock = false;
void progress_bar(float progress){
    write_lock = true;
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
    write_lock = false;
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
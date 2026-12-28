#include <iostream>
#include <unistd.h>
#include <stdlib.h>
#include <string>
#include <cmath>
#include <thread>

#define co std::cout
#define ci std::cin

struct winsize_uni{
    unsigned int ws_col;
    unsigned int ws_row;
};

struct winsize_uni term_size;
bool* done_spinning_int;
std::thread* spinny_ptr;

void move_cursor(int row, int column){
    co << (char)0x1b << '[' << row << ';' << column << 'H';
    co << std::flush;
}

void move_cursor_no_flush(int row, int column){
    co << (char)0x1b << '[' << row << ';' << column << 'H';
}

#if defined (__WIN32__)
#include <windows.h>
void refresh_terminal_size(){
    CONSOLE_SCREEN_BUFFER_INFO csbi;
    int columns, rows;

    GetConsoleScreenBufferInfo(GetStdHandle(STD_OUTPUT_HANDLE), &csbi);
    columns = csbi.srWindow.Right - csbi.srWindow.Left + 1;
    rows = csbi.srWindow.Bottom - csbi.srWindow.Top + 1;

    term_size.ws_col = columns;
    term_size.ws_row = rows;
}
#else
#include <sys/ioctl.h>
struct winsize term_size_unix;
void refresh_terminal_size(){
    ioctl(STDIN_FILENO, TIOCGWINSZ, &term_size_unix);
    term_size.ws_col = term_size_unix.ws_col;
    term_size.ws_row = term_size_unix.ws_row;
}
#endif

void clear_screen(){
    refresh_terminal_size();
    co << (char)0x1b << "[2J" << std::flush;
}

void pass_spinny(std::thread* spinny_pointer){
    spinny_ptr = spinny_pointer;
}

#if defined (__WIN32__)
#include <conio.h>
#define universal_get_character getch
int init_terminal(bool* done_spinning_internal){
    done_spinning_int = done_spinning_internal;
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    if (hOut == INVALID_HANDLE_VALUE)
    {
        return false;
    }
    HANDLE hIn = GetStdHandle(STD_INPUT_HANDLE);
    if (hIn == INVALID_HANDLE_VALUE)
    {
        return false;
    }

    DWORD dwOriginalOutMode = 0;
    DWORD dwOriginalInMode = 0;
    if (!GetConsoleMode(hOut, &dwOriginalOutMode))
    {
        return false;
    }
    if (!GetConsoleMode(hIn, &dwOriginalInMode))
    {
        return false;
    }

    DWORD dwRequestedOutModes = ENABLE_VIRTUAL_TERMINAL_PROCESSING | DISABLE_NEWLINE_AUTO_RETURN;
    DWORD dwRequestedInModes = ENABLE_VIRTUAL_TERMINAL_INPUT;

    DWORD dwOutMode = dwOriginalOutMode | dwRequestedOutModes;
    if (!SetConsoleMode(hOut, dwOutMode))
    {
        // we failed to set both modes, try to step down mode gracefully.
        dwRequestedOutModes = ENABLE_VIRTUAL_TERMINAL_PROCESSING;
        dwOutMode = dwOriginalOutMode | dwRequestedOutModes;
        if (!SetConsoleMode(hOut, dwOutMode))
        {
            // Failed to set any VT mode, can't do anything here.
            return -1;
        }
    }

    DWORD dwInMode = dwOriginalInMode | dwRequestedInModes;
    if (!SetConsoleMode(hIn, dwInMode))
    {
        // Failed to set VT input mode, can't do anything here.
        return -1;
    }

    return 0;
}
#else
char universal_get_character(){
    char c;
    auto _ = read(STDIN_FILENO, &c, 1);
    return c;
}
#include <termios.h>
struct termios original_termios;
void deinit_terminal(){
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &original_termios);
}

void init_terminal(bool* done_spinning_internal){
    done_spinning_int = done_spinning_internal;
    struct termios raw;
    tcgetattr(STDIN_FILENO, &raw);
    original_termios = raw;
    atexit(deinit_terminal);

    raw.c_lflag &= ~(ECHO | ICANON);
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw);
    clear_screen();
    refresh_terminal_size();
}
#endif

void esc(const char* code){
    co << (char)0x1b << code;
}

void internal_error(std::string error){
    *done_spinning_int = true;
    if(spinny_ptr->joinable()) spinny_ptr->join();
    std::vector<std::string> lines = {""};
    std::string word = "";
    int i = 0;
    while(i < error.size()){
        if(error[i] == ' '){
            if(word.size() > 25){
                std::string new_word;
                for(int _ = 0; _ < 25; _++){
                    new_word += word[_];
                }
                word = new_word + "...";
            }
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
    char _ = universal_get_character();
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
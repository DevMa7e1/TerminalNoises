#include <iostream>
#include <termios.h>
#include <unistd.h>
#include <stdlib.h>
#include <sys/ioctl.h>
#include "AudioFile.h"
#include <vector>
#include <string>
#include <filesystem>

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
    co << (char)0x1b << "[3A";
    co << ' ' << error << ' ';
    co << (char)0x1b << "[3B" << std::flush;
}

void display_error(const char* error){
    co << (char)0x1b << "[3A";
    co << ' ' << error << ' ';
    co << (char)0x1b << "[3B" << std::flush;
}

struct NamedFile {
    AudioFile<double> file;
    std::string name;
};

std::vector<NamedFile> files;

void interpret(std::string cmd){
    std::string iden;
    bool iden_full = false;
    std::vector<std::string> args;
    std::string arg;
    bool inside_quotes = false;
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
            if(cmd[i] == '"') inside_quotes = !inside_quotes;
            if(!arg.empty() && cmd[i] == ' ' && !inside_quotes){
                args.push_back(arg);
                arg.clear();
            }
            else if(cmd[i] != '"') arg += cmd[i];
        }
    }
    if(!arg.empty()) args.push_back(arg);
    
    if(iden == "load"){
        if(args.size() == 2){
            if(std::filesystem::exists(args[0])){
                NamedFile new_file;
                new_file.file.load(args[0]);
                new_file.name = args[1];

                files.push_back(new_file);
            }
            else{
                display_error("Filesystem error: File does not exist.");
            }
        }
        else{
            display_error("Syntax error: Too many/little arguments.");
        }
    }
    else if(iden == "save"){
        if(args.size() == 2){
            NamedFile selected;
            bool found = false;
            for(auto file: files){
                if(file.name == args[0]){
                    selected = file;
                    found = true;
                    break;
                }
            }
            if(!found){
                display_error("Error: File with name " + args[0] + " is not loaded.");
            }
            else{
                selected.file.save(args[1]);
            }
        }
        else{
            display_error("Syntax error: Too many/little arguments.");
        }
    }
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
        if(c == '\n'){
            interpret(cmd);
            co << (char)0x1b << "[2K\r" << prompt << std::flush;
            cmd.clear();
        }
        else if(c == 0x7F){
            if(!cmd.empty()){
                co << (char)0x1b << "[1D" << ' ' << (char)0x1b << "[1D" << std::flush;
                cmd.erase(cmd.size()-1);
            }
        }
        else{
            cmd += c;
            co << c << std::flush;
        }
    }
    return 0;
}
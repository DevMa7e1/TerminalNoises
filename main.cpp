#include <iostream>
#include <termios.h>
#include <unistd.h>
#include <stdlib.h>
#include <sys/ioctl.h>
#include "AudioFile.h"
#include <vector>
#include <unordered_map>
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

struct winsize term_size;

void esc(const char* code){
    co << (char)0x1b << code;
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

std::unordered_map <std::string, AudioFile<double>> files;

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
    
    // Load/save operations
    if(iden == "load"){
        if(args.size() == 2){
            if(std::filesystem::exists(args[0])){
                files.insert(std::pair<std::string, AudioFile<double>>(args[1], AudioFile<double>(args[0])));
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
            if(!files.count(args[0])){
                display_error("Error: Audio with name " + args[0] + " is not loaded.");
            }
            else{
                files[args[0]].save(args[1]);
            }
        }
        else{
            display_error("Syntax error: Too many/little arguments.");
        }
    }

    // Loaded audio operations
    else if(iden == "ls"){
        for(auto [name, file]: files){
            esc("[2K\r");
            esc("[32m");
            co << name;
            esc("[39m");
            co << " - ";
            esc("[34m");
            co << "length: ";
            esc("[39m");
            co << round((float)file.samples[0].size() / (float)file.getSampleRate() * 100) / 100 << "s\n";
        }
        co << std::flush;
    }
    else if(iden == "unload"){
        if(args.size() == 1){
            if(!files.count(args[0]))
                display_error("Error: Audio with name " + args[0] + " is not loaded.");
            else files.erase(args[0]);
        }
        else{
            display_error("Syntax error: Too many/little arguments.");
        }
    }

    // Sound modifiers
    else if(iden == "speed"){
        if(args.size() == 2){
            if(!files.count(args[0])){
                display_error("Error: Audio with name " + args[0] + " is not loaded.");
            }
            else{
                std::vector<std::vector<double>> samples = files[args[0]].samples;
                AudioFile<double>::AudioBuffer new_samples;
                new_samples.resize(samples.size());

                int total_samples = round(1 / std::stof(args[1]) * samples[0].size());
                float f = 1 / std::stof(args[1]);
                for(int i = 0; i < samples.size(); i++) new_samples[i].resize(total_samples);
                
                int cur_sample, last_sample = 0;
                double between, value;
                int iter = 0;
                for(int i = 0; i < total_samples; i++){
                    cur_sample = round(i / f);
                    between = i / f - floor(i / f);
                    for(int j = 0; j < samples.size(); j++){
                        if(cur_sample < samples[j].size()){
                            value = samples[j].at(last_sample) + between * (samples[j].at(cur_sample) - samples[j].at(last_sample));
                            new_samples[j][i] = value;
                            last_sample = cur_sample;
                        }
                    }
                    iter++;
                    if(iter >= 10000){
                        iter = 0;
                        progress_bar((float)i / (float)total_samples);
                    }
                }
                files[args[0]].setAudioBuffer(new_samples);
                clear_progress();
            }
        }
        else{
            display_error("Syntax error: Too many/little arguments.");
        }
    }
    else if(iden == "cut"){
        if(args.size() == 3 || args.size() == 4){
            if(!files.count(args[0])){
                display_error("Error: Audio with name " + args[0] + " is not loaded.");
            }
            else{
                unsigned int start = std::floor(std::stof(args[1]) * files[args[0]].getSampleRate());
                unsigned int end = std::floor(std::stof(args[2]) * files[args[0]].getSampleRate());
                AudioFile<double>::AudioBuffer new_buf = files[args[0]].samples;
                if(args.size() == 4 && args[3] == "-"){
                    if(start >= 0 && end < files[args[0]].samples[0].size()){
                        for(int i = 0; i < new_buf.size(); i++){
                            if(start != 0) new_buf[i].erase(new_buf[i].begin(), new_buf[i].begin()+start);
                            if(end != 0) new_buf[i].erase(new_buf[i].end() - end, new_buf[i].end());
                        }
                        files[args[0]].setAudioBuffer(new_buf);
                    }
                    else{
                        display_error("Error: Arguments are out of bounds.");
                    }
                }
                else{
                    if(start < end){
                        if(start >= 0 && end < files[args[0]].samples[0].size()){
                            for(int i = 0; i < new_buf.size(); i++){
                                if(start != 0) new_buf[i].erase(new_buf[i].begin(), new_buf[i].begin()+start);
                                if(end != files[args[0]].samples[0].size()-1) new_buf[i].erase(new_buf[i].begin() + end, new_buf[i].end());
                            }
                            files[args[0]].setAudioBuffer(new_buf);
                        }
                        else{
                            display_error("Error: Arguments are out of bounds.");
                        }
                    }
                    else{
                        display_error("Error: Argument start is bigger than end.");
                    }
                }
            }
            }
        else{
            display_error("Syntax error: Too many/little arguments.");
        }
    }
    // Misc.
    else if(iden == "clear"){
        clear_screen();
    }
}

int main(){
    init_terminal();
    ioctl(STDIN_FILENO,  TIOCGWINSZ, &term_size);

    const char prompt[] = "TerminalNoises> ";

    move_cursor(term_size.ws_row, 1);
    co << prompt << std::flush;

    char c;
    std::string cmd;
    while(read(STDIN_FILENO, &c, 1) == 1 && c != 27){
        if(c == '\n'){
            if(cmd == "exit") break;
            else interpret(cmd);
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
    co << std::endl;
    return 0;
}
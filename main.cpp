#include <iostream>
#include "AudioFile.h"
#include <vector>
#include <unordered_map>
#include <string>
#include <filesystem>
#include "display.hpp"

#define co std::cout
#define ci std::cin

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
    if(check_command(iden, "load", args.size(), 2, 2)){
        if(std::filesystem::exists(args[0])){
            files.insert(std::pair<std::string, AudioFile<double>>(args[1], AudioFile<double>(args[0])));
        }
        else{
            display_error("Filesystem error: File does not exist.");
        }
    }
    else if(check_command(iden, "save", args.size(), 2, 2)){
        if(!files.count(args[0])){
            display_error("Error: Audio with name " + args[0] + " is not loaded.");
        }
        else{
            files[args[0]].save(args[1]);
        }
    }

    // Loaded audio operations
    else if(check_command(iden, "ls", args.size(), 0, 0)){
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
    else if(check_command(iden, "unload", args.size(), 1, 1)){
        if(!files.count(args[0]))
            display_error("Error: Audio with name " + args[0] + " is not loaded.");
        else files.erase(args[0]);
    }

    // Sound modifiers
    else if(check_command(iden, "speed", args.size(), 2, 2)){
        if(!files.count(args[0])){
            display_error("Error: Audio with name " + args[0] + " is not loaded.");
        }
        else{
            std::vector<std::vector<double>> samples = files[args[0]].samples;
            AudioFile<double>::AudioBuffer new_samples;
            new_samples.resize(samples.size());

            bool is_a_number = false;
            float arg1;
            try{
                arg1 = std::stof(args[1]);
                is_a_number = true;
            }
            catch(const std::invalid_argument){
                display_error("Syntax error: Argument speed is not a number.");
            }

            if(is_a_number){
                int total_samples = round(1 / std::stof(args[1]) * samples[0].size());
                float f = 1 / arg1;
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
    }
    else if(check_command(iden, "cut", args.size(), 3, 4)){
        if(!files.count(args[0])){
            display_error("Error: Audio with name " + args[0] + " is not loaded.");
        }
        else{
            unsigned int start;
            unsigned int end;
            bool are_numbers = false;
            try{
                start = std::floor(std::stof(args[1]) * files[args[0]].getSampleRate());
                end = std::floor(std::stof(args[2]) * files[args[0]].getSampleRate());
                are_numbers = true;
            }
            catch(const std::invalid_argument){
                display_error("Syntax error: Argument start / argument end is not a number.");
            }

            if(are_numbers){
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
                        display_error("Error: Argument start is not smaller than end.");
                    }
                }
            }
        }
    }
    // Misc.
    else if(check_command(iden, "clear", args.size(), 0, 0)){
        clear_screen();
    }
}

int main(){
    init_terminal();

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
    esc("[2J");
    return 0;
}
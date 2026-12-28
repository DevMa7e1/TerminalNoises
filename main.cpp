#include <iostream>
#include "AudioFile.h"
#include <vector>
#include <unordered_map>
#include <string>
#include <filesystem>
#include "display.hpp"
#include "soundout.hpp"
#include "interpolation.hpp"
#include <cmath>
#include <thread>
#include <chrono>
#include <fstream>

#define co std::cout
#define ci std::cin

std::unordered_map <std::string, AudioFile<double>> files;

std::vector<double>* get_at_or_back(std::vector<std::vector<double>>* vptr, unsigned int pos){
    if(pos < vptr->size()){
        return &vptr->at(pos);
    }
    else{
        return &vptr->back();
    }
}

class SampleRateChanger{
    std::vector<std::vector<double>>* samples;
    unsigned int native_sample_rate;
    public:
        SampleRateChanger(std::vector<std::vector<double>>* buffer, unsigned int sample_rate){
            samples = buffer;
            native_sample_rate = sample_rate;
        }
        std::vector<std::vector<double>> change(unsigned int requested_sample_rate){
            std::vector<std::vector<double>> new_samples;
            new_samples.resize(samples->size());

            int total_samples = round((float)samples->at(0).size() / (float)native_sample_rate * (float)requested_sample_rate);
            float f = (float)requested_sample_rate / (float)native_sample_rate;
            for(int i = 0; i < samples->size(); i++) new_samples[i].resize(total_samples);
            double value;
            int i = 0;
            float position;
            float cur_sample = (float)i / f;
            while(cur_sample < 3){
                i++;
                cur_sample = i / f;
            }
            while(cur_sample < samples->at(0).size() - 3){
                cur_sample = (float)i / f;
                position = cur_sample - floor(cur_sample);
                for(int j = 0; j < samples->size(); j++){
                    value = optimal2xInterpolate(position, samples->at(j).begin() + floor(cur_sample - position));
                    if(i >= new_samples[j].size()) co << std::endl << i << ' ' << new_samples[j].size() << std::endl;
                    new_samples[j][i] = value;
                }
                i++;
            }
            return new_samples;
        }
};

bool done_spinning = false;
void spinning_thing(){
    const char stages[4] = {'|', '/', '-', '\\'};
    unsigned short stage = 0;
    using namespace std::chrono_literals;
    {
        while(!done_spinning){
            esc("7");
            while(write_lock);
            move_cursor(term_size.ws_row-1, 1);
            co << stages[stage] << std::flush;
            std::this_thread::sleep_for(100ms);
            stage = (stage + 1) % 4;
            esc("8");
        }
    }
    move_cursor(term_size.ws_row-1, 1);
    co << " ";
    co << std::flush;
    move_cursor(term_size.ws_row, 1);
}

void interpret(std::string cmd){
    done_spinning = false;
    auto spinny = std::thread(spinning_thing);
    pass_spinny(&spinny);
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
            AudioFile<double> new_file;
            if(!new_file.load(args[0])) display_error("Error: File format is not WAVE.");
            files.insert(std::pair<std::string, AudioFile<double>>(args[1], new_file));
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
        done_spinning = true;
        spinny.join();
        for(auto [name, file]: files){
            esc("[2K\r");
            co << " - ";
            esc("[32m");
            co << name;
            esc("[39m");
            co << " - ";
            esc("[34m");
            co << "length: ";
            esc("[39m");
            co << round((float)file.samples[0].size() / (float)file.getSampleRate() * 100) / 100 << "s\n";
        }
    }
    else if(check_command(iden, "unload", args.size(), 1, 1)){
        if(!files.count(args[0]))
            display_error("Error: Audio with name " + args[0] + " is not loaded.");
        else files.erase(args[0]);
    }

    // Sound modifiers
    else if(check_command(iden, "speed", args.size(), 2, 3)){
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

                double value;
                int iter = 0;
                int i = 0;
                float position;
                float cur_sample = (float)i / f;
                while(cur_sample < 3){
                    i++;
                    cur_sample = i / f;
                }
                if(args.size() == 2){
                    while(cur_sample < samples[0].size() - 3){
                        cur_sample = (float)i / f;
                        position = cur_sample - floor(cur_sample);
                        for(int j = 0; j < samples.size(); j++){
                            value = optimal2xInterpolate(position, samples[j].begin() + floor(cur_sample - position));
                            new_samples[j][i] = value;
                        }
                        i++;
                        iter++;
                        if(iter >= 100000){
                            iter = 0;
                            //progress_bar((float)i / (float)total_samples);
                        }
                    }
                }
                else if(args[2] == "32x"){
                    while(cur_sample < samples[0].size() - 3){
                        cur_sample = i / f;
                        position = cur_sample - floor(cur_sample);
                        for(int j = 0; j < samples.size(); j++){
                            value = optimal32xInterpolate(position, samples[j].begin() + floor(cur_sample - position));
                            new_samples[j][i] = value;
                        }
                        i++;
                        iter++;
                        if(iter >= 100000){
                            iter = 0;
                            progress_bar((float)i / (float)total_samples);
                        }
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
    else if(check_command(iden, "padleft", args.size(), 2, 2)){
        if(!files.count(args[0])){
            display_error("Error: Audio with name " + args[0] + " is not loaded.");
        }
        else{
            unsigned int frames;
            bool is_a_number = false;
            try{
                frames = std::stof(args[1]) * files[args[0]].getSampleRate();
                is_a_number = true;
            }
            catch(std::invalid_argument){
                display_error("Syntax error: Argument length is not a number.");
            }
            if(is_a_number){
                AudioFile<double>::AudioBuffer new_buf;
                AudioFile<double>::AudioBuffer* old_buf = &files[args[0]].samples;
                new_buf.resize(old_buf->size());
                for(int i = 0; i < new_buf.size(); i++){
                    new_buf[i].resize(frames + old_buf->at(0).size());
                }
                for(int ch = 0; ch < new_buf.size(); ch++){
                    for(int i = frames; i < new_buf[0].size(); i++){
                        new_buf[ch][i] = old_buf->at(ch)[i-frames];
                    }
                }
                files[args[0]].setAudioBuffer(new_buf);
            }
        }
    }
    else if(check_command(iden, "padright", args.size(), 2, 2)){
        if(!files.count(args[0])){
            display_error("Error: Audio with name " + args[0] + " is not loaded.");
        }
        else{
            unsigned int frames;
            bool is_a_number = false;
            try{
                frames = std::stof(args[1]) * files[args[0]].getSampleRate();
                is_a_number = true;
            }
            catch(std::invalid_argument){
                display_error("Syntax error: Argument length is not a number.");
            }
            if(is_a_number){
                AudioFile<double>::AudioBuffer buf = files[args[0]].samples;
                for(int i = 0; i < buf.size(); i++){
                    buf[i].resize(buf[i].size() + frames);
                }
                files[args[0]].setAudioBuffer(buf);
            }
        }
    }
    else if(check_command(iden, "mix", args.size(), 2, 2)){
        if(!files.count(args[0])){
            display_error("Error: Audio with name " + args[0] + " is not loaded.");
        }
        else if(!files.count(args[1])){
            display_error("Error: Audio with name " + args[1] + " is not loaded.");
        }
        else{
            AudioFile<double>::AudioBuffer* first = &files[args[0]].samples;
            AudioFile<double>::AudioBuffer* second = &files[args[1]].samples;
            if(files[args[0]].getSampleRate() > files[args[1]].getSampleRate()){
                SampleRateChanger second_convert(second, files[args[1]].getSampleRate());
                files[args[1]].setAudioBuffer(second_convert.change(files[args[0]].getSampleRate()));
                files[args[1]].setSampleRate(files[args[0]].getSampleRate());
            }
            else if(files[args[0]].getSampleRate() < files[args[1]].getSampleRate()){
                SampleRateChanger first_convert(first, files[args[0]].getSampleRate());
                files[args[0]].setAudioBuffer(first_convert.change(files[args[1]].getSampleRate()));
                files[args[0]].setSampleRate(files[args[1]].getSampleRate());
            }

            unsigned int smallest = std::min(first->at(0).size(), second->at(0).size());
            unsigned int biggest = std::max(first->at(0).size(), second->at(0).size());
            unsigned short chs = std::max(first->size(), second->size());
            AudioFile<double>::AudioBuffer new_buf;
            new_buf.resize(chs);
            first->resize(chs);
            second->resize(chs);

            for(int ch = 0; ch < chs; ch++){
                new_buf[ch].resize(biggest);
                std::vector<double>* ptr1 = get_at_or_back(first, ch);
                std::vector<double>* ptr2 = get_at_or_back(second, ch);
                for(int i = 0; i < smallest; i++){
                    new_buf[ch][i] = std::max(std::min(ptr1->at(i) + ptr2->at(i), 1.0), -1.0);
                }
            }
            clear_progress();
            if(first->at(0).size() > second->at(0).size()){
                for(int ch = 0; ch < chs; ch++){
                    std::vector<double>* ptr = get_at_or_back(first, ch);
                    for(int i = smallest; i < biggest; i++){
                        new_buf[ch][i] = ptr->at(i);
                    }
                }
            }
            else if(first->at(0).size() < second->at(0).size()){
                for(int ch = 0; ch < chs; ch++){
                    std::vector<double>* ptr = get_at_or_back(second, ch);
                    for(int i = smallest; i < biggest; i++){
                        new_buf[ch][i] = ptr->at(i);
                    }
                }
            }
            AudioFile<double> new_file = files[args[0]];
            new_file.setAudioBuffer(new_buf);
            files.erase(args[0]);
            files.erase(args[1]);
            files.insert(std::pair<std::string, AudioFile<double>>(args[0] + "+" + args[1], new_file));
        }
    }
    else if(check_command(iden, "amp", args.size(), 2, 2)){
        float amplitude;
        bool is_a_number = false;
        try{
            amplitude = std::stof(args[1]);
            is_a_number = true;
        }
        catch(std::invalid_argument){
            display_error("Syntax error: Argument amplitude is not a number.");
        }
        if(is_a_number){
            std::vector<std::vector<double>::iterator> it;
            AudioFile<double>::AudioBuffer samples = files[args[0]].samples;
            it.resize(samples.size());
            for(int i = 0; i < samples.size(); i++){
                it[i] = samples[i].begin();
            }
            for(int i = 0; i < samples[0].size(); i++){
                for(int ch = 0; ch < it.size(); ch++){
                    *it[ch] = std::max(std::min(*it[ch]*amplitude, 1.0), -1.0);
                    it[ch]++;
                }
            }
            files[args[0]].setAudioBuffer(samples);
        }
    }

    // Audio playing
    else if(check_command(iden, "play", args.size(), 1, 1)){
        if(!files.count(args[0])){
            display_error("Error: Audio with name " + args[0] + " is not loaded.");
        }
        else{
            done_spinning = true;
            spinny.join();
            int err;
            if((err = playback(&files[args[0]].samples, files[args[0]].getSampleRate()))){
                display_error("Hardware/OS Error: An error occured while trying to play audio.");
            }
        }
    }

    // Audio generation
    else if(check_command(iden, "sine", args.size(), 3, 4)){
        float seconds, freq;
        int sample_rate = 0;
        bool are_numbers = false;
        std::string name;
        try{
            seconds = std::stof(args[0]);
            freq = std::stof(args[1]);
            if(args.size() == 4){
                sample_rate = std::stoi(args[3]);
            }
            name = args[2];
            are_numbers = true;
        }
        catch(std::invalid_argument){
            display_error("Argument length / frequency is not a number.");
        }
        if(are_numbers){
            if(sample_rate == 0) sample_rate = 48000;
            int samples = round(sample_rate * seconds);
            int factor = (float)sample_rate / freq;
            std::vector<std::vector<double>> new_buf;
            new_buf.resize(1);
            new_buf[0].resize(samples);

            for(int i = 0; i < samples; i++){
                new_buf[0][i] = std::sin((float)i / factor * M_PI * 2);
            }
            AudioFile<double> newfile = AudioFile<double>();
            newfile.setSampleRate(sample_rate);
            newfile.setNumChannels(1);
            newfile.setAudioBuffer(new_buf);
            newfile.setBitDepth(32);
            files.insert(std::pair<std::string, AudioFile<double>>(name, newfile));
        }
    }
    else if(check_command(iden, "square", args.size(), 3, 4)){
        float seconds, freq;
        int sample_rate = 0;
        bool are_numbers = false;
        std::string name;
        try{
            seconds = std::stof(args[0]);
            freq = std::stof(args[1]);
            if(args.size() == 4){
                sample_rate = std::stoi(args[3]);
            }
            name = args[2];
            are_numbers = true;
        }
        catch(std::invalid_argument){
            display_error("Argument length / frequency is not a number.");
        }
        if(are_numbers){
            if(sample_rate == 0) sample_rate = 48000;
            int samples = round(sample_rate * seconds);
            int factor = (int)sample_rate / freq / 2;
            std::vector<std::vector<double>> new_buf;
            new_buf.resize(1);
            new_buf[0].resize(samples);

            bool val = false;
            for(int i = 0; i < samples; i++){
                if(i % factor == 0){
                    val = !val;
                }
                new_buf[0][i] = val * -2 + 1;
            }
            AudioFile<double> newfile = AudioFile<double>();
            newfile.setSampleRate(sample_rate);
            newfile.setNumChannels(1);
            newfile.setAudioBuffer(new_buf);
            newfile.setBitDepth(32);
            files.insert(std::pair<std::string, AudioFile<double>>(name, newfile));
        }
    }

    // Misc.
    else if(check_command(iden, "clear", args.size(), 0, 0)){
        clear_screen();
    }
    else if(check_command(iden, "rename", args.size(), 2, 2)){
        if(!files.count(args[0])){
            display_error("Error: Audio with name " + args[0] + " is not loaded.");
        }
        if(files.count(args[1])){
            display_error("Error: Audio with name " + args[0] + " already exists.");
        }
        else{
            AudioFile<double> file = files[args[0]];
            files.erase(args[0]);
            files.insert(std::pair<std::string, AudioFile<double>>(args[1], file));
        }
    }
    else if(check_command(iden, "copy", args.size(), 2, 2)){
        if(!files.count(args[0])){
            display_error("Error: Audio with name " + args[0] + " is not loaded.");
        }
        else{
            AudioFile<double> file = files[args[0]];
            files.insert(std::pair<std::string, AudioFile<double>>(args[1], file));
        }
    }

    if(!done_spinning){
        done_spinning = true;
    }
    if(spinny.joinable()) spinny.join();
}

int main(int argc, char** argv){
    std::vector<std::string> previous_commands;
    unsigned int current_command = 0;
    init_terminal(&done_spinning);
    refresh_terminal_size();

    const char prompt[] = "TerminalNoises> ";

    if(argc == 2){
        if(std::filesystem::exists(argv[1]) && std::filesystem::is_regular_file(argv[1])){
            std::ifstream script(argv[1]);
            std::string line;
            while(std::getline(script, line)){
                if(line == "exit") return 0;
                else if(line != ""){
                    previous_commands.push_back(line);
                    current_command = previous_commands.size();
                    clear_screen();
                    move_cursor(term_size.ws_row, 1);
                    co << prompt << line << std::flush;
                    interpret(line);
                }
            }
        }
    }

    move_cursor(term_size.ws_row, 1);
    co << prompt << std::flush;

    char c;
    std::string cmd;
    unsigned int modify = 0;
    while(1){
        c = universal_get_character();
        if(c == 3) break;
        else if(c == '\n' || c == '\r'){
            if(cmd == "exit") break;
            else{
                if(cmd != ""){
                    previous_commands.push_back(cmd);
                    current_command = previous_commands.size();
                    clear_screen();
                    refresh_terminal_size();
                    move_cursor(term_size.ws_row, 1);
                    co << prompt << cmd << std::flush;
                    interpret(cmd);
                }
            }
            refresh_terminal_size();
            move_cursor(term_size.ws_row, 1);
            co << (char)0x1b << "[2K\r" << prompt << std::flush;
            cmd.clear();
            modify = 0;
        }
        else if(c == 0x7F || c == 0x08){
            if(modify < cmd.size()){
                if(modify > 0){
                    std::string new_cmd;
                    for(auto it = cmd.begin(); it < cmd.begin()+modify - 1; it++){
                        new_cmd += *it;
                    }
                    esc("[1D");
                    esc("7");
                    esc("[0J");
                    for(auto it = cmd.begin() + modify; it < cmd.end(); it++){
                        new_cmd += *it;
                        co << *it;
                    }
                    esc("8");
                    co << std::flush;
                    cmd = new_cmd;
                    modify--;
                }
            }
            else{
                if(!cmd.empty()){
                    co << (char)0x1b << "[1D" << ' ' << (char)0x1b << "[1D" << std::flush;
                    cmd.erase(cmd.size()-1);
                    modify--;
                }
            }
        }
        #if defined(__WIN32__)
        else if(c == -32){
            c = universal_get_character();
            if(c == 'H' || c == 'P' || c == 'K' || c == 'M'){
            switch (c) {
                case 'H':
                    if(current_command >= 0){
                        if(current_command > 0) current_command--;
                        esc("[2K");
                        co << '\r';
                        co << prompt;
                        co << previous_commands[current_command];
                        co << std::flush;
                        cmd = previous_commands[current_command];
                    }
                    break;
                case 'P':
                    if(current_command < previous_commands.size()){
                        current_command++;
                        if(current_command != previous_commands.size()){
                            esc("[2K");
                            co << '\r' << prompt << previous_commands[current_command] << std::flush;
                            cmd = previous_commands[current_command];
                        }
                        else{
                            esc("[2K");
                            cmd = "";
                            co << '\r' << prompt << std::flush;
                        }
                    }
                    break;
                case 'M':
                    if(modify < cmd.size()){
                        modify++;
                        esc("[1C");
                        co << std::flush;
                    }
                    break;
                case 'K':
                    if(modify > 0){
                        modify--;
                        esc("[1D");
                        co << std::flush;
                    }
                    break;
                default:
                    break;
                }
            }
        }
        #else
        else if(c == 27){
            fd_set set;
            FD_ZERO(&set);
            FD_SET(STDIN_FILENO, &set);
            struct timeval timeout;
            timeout.tv_sec = 0;
            timeout.tv_usec = 0;
            int s = select(1, &set, NULL, NULL, &timeout);
            std::vector<char> seq;
            if(s == 1){
                while(s == 1){
                    auto _ = read(STDIN_FILENO, &c, 1);
                    seq.push_back(c);
                    s = select(1, &set, NULL, NULL, &timeout);
                }
                if(seq.size() > 0 && seq[0] == '['){
                    if(seq.size() == 2){
                        switch (seq[1])
                        {
                        case 'A':
                            if(current_command >= 0){
                                if(current_command > 0) current_command--;
                                esc("[2K");
                                co << '\r';
                                co << prompt;
                                co << previous_commands[current_command];
                                co << std::flush;
                                cmd = previous_commands[current_command];
                            }
                            break;
                        case 'B':
                            if(current_command < previous_commands.size()){
                                current_command++;
                                if(current_command != previous_commands.size()){
                                    esc("[2K");
                                    co << '\r' << prompt << previous_commands[current_command] << std::flush;
                                    cmd = previous_commands[current_command];
                                }
                                else{
                                    esc("[2K");
                                    cmd = "";
                                    co << '\r' << prompt << std::flush;
                                }
                            }
                            break;
                        case 'C':
                            if(modify < cmd.size()){
                                modify++;
                                esc("[1C");
                                co << std::flush;
                            }
                            break;
                        case 'D':
                            if(modify > 0){
                                modify--;
                                esc("[1D");
                                co << std::flush;
                            }
                            break;
                        default:
                            break;
                        }
                    }
                }
            }
            else if(s == 0) break;
        }
        #endif
        else{
            std::string new_cmd;
            if(modify < cmd.size()){
                for(auto it = cmd.begin(); it < cmd.begin()+modify; it++){
                    new_cmd += *it;
                }
                esc("7");
                esc("[0J");
                new_cmd += c;
                co << c;
                for(auto it = cmd.begin() + modify; it != cmd.end(); it++){
                    new_cmd += *it;
                    co << *it;
                }
                esc("8");
                esc("[1C");
                co << std::flush;
                cmd = new_cmd;
            }
            else{
                cmd += c;
                co << c << std::flush;
            }
            modify++;
        }
    }
    co << std::endl;
    esc("[2J");
    return 0;
}
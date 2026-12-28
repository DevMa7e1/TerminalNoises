// Enable audio playback through libsoundio
// Can only be enabled on OSes supported by libsoundio (Linux, Windows, MacOS)
#define SoundoutEnabled true

#ifdef SoundoutEnabled
#include <soundio/soundio.h>
#include <stdlib.h>
#include <string>
#include <vector>
#include <iostream>
#include <thread>

#define co std::cout

class TerminalAudioVisualizationDisplay{
    public:
        std::vector<double>::iterator stop;
        int iter = 0;
        TerminalAudioVisualizationDisplay(std::vector<double>::iterator end){
            stop = end;
        }
        TerminalAudioVisualizationDisplay(){}
        void refresh(std::vector<double>::iterator it){
            iter++;
            #if defined(__WIN32__)
            if(iter > 16){
            #else
            if(iter > 4){
            #endif
                if(term_size.ws_col > 100){
                    iter = 0;
                    refresh_terminal_size();
                    if(it < stop) esc("[2J");
                    for(int i = 1; i <= term_size.ws_col; i += 4){
                        if(it+i < stop){
                            move_cursor_no_flush(round(1.0F + (float)(term_size.ws_row-1) * (1.0F + (float)*(it+i)) / 2.0F), i);
                            if(i+4 < term_size.ws_col)
                                co << 'o' << 'o' << 'o' << 'o';
                            else{
                                for(int t = i; t <= term_size.ws_col; t++) co << 'o';
                                break;
                            }
                        }
                        else break;
                    }
                    move_cursor(term_size.ws_row, 1);
                }
                else{
                    iter = 0;
                    refresh_terminal_size();
                    if(it < stop) esc("[2J");
                    for(int i = 1; i <= term_size.ws_col; i++){
                        if(it+i < stop){
                            move_cursor_no_flush(round(1.0F + (float)(term_size.ws_row-1) * (1.0F + (float)*(it+i)) / 2.0F), i);
                            co << 'o';
                        }
                        else break;
                    }
                    move_cursor(term_size.ws_row, 1);
                }
            }
        }
};

std::vector<std::vector<double>>* samples;
std::vector<unsigned int> iterators;
TerminalAudioVisualizationDisplay screen;
bool paused = false;

static void write_callback(struct SoundIoOutStream* outstream, int frame_count_min, int frame_count_max){
    const struct SoundIoChannelLayout* layout = &outstream->layout;
    float float_sample_rate = outstream->sample_rate;
    struct SoundIoChannelArea *areas;
    int frames_left = frame_count_max;
    int err;
    
    while(frames_left > 0){
        int frame_count = frames_left;

        if((err = soundio_outstream_begin_write(outstream, &areas, &frame_count))){
            fprintf(stderr, "%s\n", soundio_strerror(err));
            exit(1);
        }

        if(!frame_count) break;
        if(samples->size() >= layout->channel_count){
            for(int frame = 0; frame < frame_count; frame++){
                for(int channel = 0; channel < layout->channel_count; channel++){
                    float* ptr = (float*)(areas[channel].ptr + areas[channel].step * frame);
                    if(iterators[channel] < samples->at(channel).size()){
                        *ptr = samples->at(channel)[iterators[channel]];
                        iterators[channel]++;
                    }
                    else{
                        *ptr = 0;
                    }
                }
            }
        }
        else{
            for(int frame = 0; frame < frame_count; frame++){
                for(int channel = 0; channel < layout->channel_count; channel++){
                    float* ptr = (float*)(areas[channel].ptr + areas[channel].step * frame);
                    int act_ch = channel % iterators.size();
                    if(iterators[act_ch] < samples->at(act_ch).size()){
                        *ptr = samples->at(act_ch)[iterators[act_ch]];
                    }
                    else{
                        *ptr = 0;
                    }
                }
                for(int i = 0; i < iterators.size(); i++) iterators[i]++;
            }
        }
        if ((err = soundio_outstream_end_write(outstream))) {
            fprintf(stderr, "%s\n", soundio_strerror(err));
            exit(1);
        }

        screen.refresh(samples->at(0).begin() + iterators[0]);

        frames_left -= frame_count;
    }
}

static void check_for_interaction(struct SoundIoOutStream* outstream, struct SoundIo* soundio){
    char c;
    while(1){
        c = universal_get_character();
        if(c == 27){
            int val = 1;
            outstream->userdata = &val;
            soundio_wakeup(soundio);
            soundio_outstream_destroy(outstream);
            break;
        }
        if(c == ' '){
            paused = !paused;
            int err = soundio_outstream_pause(outstream, paused);
            if(err){
                fprintf(stderr, "Cannot pause: %s", soundio_strerror(err));
            }
        }
    }
}

static int playback(std::vector<std::vector<double>>* _samples, unsigned int sample_rate){
    iterators.clear();
    iterators.resize(_samples->size());
    for(int i = 0; i < iterators.size(); i++) iterators[i] = 0;
    samples = _samples;
    int err;
    struct SoundIo *soundio = soundio_create();
    soundio->app_name = "noises";
    if(!soundio){
        fprintf(stderr, "Out of memory\n");
        return 1;
    }
    if((err = soundio_connect(soundio))){
        fprintf(stderr, "Error connecting: %s", soundio_strerror(err));
        return 1;
    }
    soundio_flush_events(soundio);

    int default_out_sound_device = soundio_default_output_device_index(soundio);
    if(default_out_sound_device < 0){
        fprintf(stderr, "No output device found");
        return 1;
    }

    struct SoundIoDevice *device = soundio_get_output_device(soundio, default_out_sound_device);
    if(!device){
        fprintf(stderr, "Out of memory");
        return 1;
    }

    struct SoundIoOutStream *outstream = soundio_outstream_create(device);
    outstream->format = SoundIoFormatFloat32NE;
    outstream->write_callback = write_callback;
    outstream->sample_rate = sample_rate;
    outstream->name = "TerminalNoises Sound Playback";

    screen = TerminalAudioVisualizationDisplay(_samples->at(0).end());

    if((err = soundio_outstream_open(outstream))){
        fprintf(stderr, "Unable to open device: %s", soundio_strerror(err));
        return 1;
    }
    if(outstream->layout_error){
        fprintf(stderr, "Unable to set channel layout: %s\n", soundio_strerror(outstream->layout_error));
    }
    if((err = soundio_outstream_start(outstream))){
        fprintf(stderr, "Unable to start device: %s", soundio_strerror(err));
        return 1;
    }

    std::thread checker(check_for_interaction, outstream, soundio);

    for(;;){
        soundio_wait_events(soundio);
        if(outstream->userdata != nullptr) break;
    }

    if(outstream->userdata == nullptr) soundio_outstream_destroy(outstream);
    else if(checker.joinable()) checker.join();
    soundio_device_unref(device);
    soundio_destroy(soundio);
    esc("[2J");

    return 0;
}
#else
static int playback(std::vector<std::vector<double>>* _samples, unsigned int sample_rate){
    display_error("This TerminalNoises binary has been build without playback support!");
    return 0;
}
#endif
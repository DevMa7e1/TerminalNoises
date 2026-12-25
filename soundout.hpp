// Enable audio playback through libsoundio
// Can only be enabled on OSes supported by libsoundio (Linux, Windows, MacOS)
#define SoundoutEnabled true

#ifdef SoundoutEnabled
#include <soundio/soundio.h>
#include <stdlib.h>
#include <string>
#include <vector>

std::vector<std::vector<double>>* samples;
std::vector<unsigned int> iterators;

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
        frames_left -= frame_count;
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

    for(;;) soundio_wait_events(soundio);

    soundio_outstream_destroy(outstream);
    soundio_device_unref(device);
    soundio_destroy(soundio);

    return 0;
}

#endif
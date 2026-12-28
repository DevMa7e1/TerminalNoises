# TerminalNoises
<blockquote><i>Ever needed to edit audio from the terminal?</i></blockquote>

TerminalNoises is a command-line utility made for editing audio quickly, in various ways.

<img width="400" src="https://github.com/user-attachments/assets/b6475ca6-09d4-49f5-adb8-66001f7916ba" />

## Download links
* **Windows** (ver. 1607 and later) - [ZIP archive](https://github.com/DevMa7e1/TerminalNoises/releases/download/v1.0.0/TerminalNoises-Windows.zip)
* **Linux** - [ZIP archive](https://github.com/DevMa7e1/TerminalNoises/releases/download/v1.0.0/TerminalNoises-Linux.zip)

### How to run the executable
#### Linux
After unzipping, you will need to open a terminal, go to the location of the binary, and run the command `chmod +x noises`. Now, you can run the program with the command `./noises`.

#### Windows
After unzipping the archive which contains the Windows executable, you're going to have to right click and open the properties of the executable file. In the properties window, click on the checkbox next to Unblock and hit Ok. Now, you can run the program by just double-clicking the exe.

## How to use TerminalNoises
When you first run the program, you're going to be met with a simple prompt at the bottom of the terminal:

    TerminalNoises> 

You can now start inputting commands into the program.

> [!IMPORTANT]  
> TerminalNoises requires a terminal that is at least 8 rows and 60 columns big to display correctly.

To try out the capabilities of the program, you can run the example **c_major.noise** script included with the source code (refer to the **How to run a .noise script** section for instructions) or just copy-paste the commands from below:
    
    sine 1 261.63 C
    amp C 0.3

    sine 1 293.67 D
    amp D 0.3
    padleft D 1

    sine 1 329.63 E
    amp E 0.3
    padleft E 2

    sine 1 349.23 F
    amp F 0.3
    padleft F 3

    sine 1 392 G
    amp G 0.3
    padleft G 4

    sine 1 440 A
    amp A 0.3
    padleft A 5

    sine 1 493.88 B
    amp B 0.3
    padleft B 6

    mix C D
    mix C+D E
    mix C+D+E F
    mix C+D+E+F G
    mix C+D+E+F+G A
    mix C+D+E+F+G+A B
    play C+D+E+F+G+A+B

These commands generate 7 sine waves with the frequencies of the notes of the C major scale, and then mixes them together into one sound.

If you want to save this sound as a file, you can use the command `save C+D+E+F+G+A+B c_major.wav`, c_major.wav being the file name of the exported audio.

> [!IMPORTANT]  
> To stop playback, press Esc.

> [!NOTE]  
> If you are experiencing jitters when playing sound, try reducing the size of the terminal emulator window.

### How to run a .noise script
To run a .noise script, pass it as an argument when running the **noises**(.exe) executable from the command line, or drag it onto the executable. 

**NOTE**: On Linux, dragging a file on top of an executable file won't always create a terminal window. It is very likely that TerminalNoises will start in the background. It can be killed with the command `killall noises`.

# Command reference

> argument -> required argument \
> *argument* -> optional argument

| Command | Arguments | Description |
|--------------|---------------|-----------------|
| **load** | filename, name | Load file **filename** as **name** |
| **save** | name, filename | Save **name** as **filename** |
| **ls** | | Lists all audio loaded into the program |
| **unload** | name | Unloads **name**, freeing RAM space |
| **speed** | name, factor | Speeds up **name** by **factor** times |
| **cut** | name, start, end, *from_end* | Cut **start** seconds from the start of the sound. Cut from **end** seconds to the end of the sound<br>**OR**<br> if - (a minus sign) is passed as *from_end*, cut **end** seconds from the end of the sound. |
| **padleft** | name, length | Pad **name** with **length** seconds of silence from the left |
| **padright** | name, length | Pad **name** with **length** seconds of silence from the right |
| **mix** | name1, name2 | Mix **name1** and **name2** together. The sample rate of the resulting audio is the biggest out of the two. |
| **amp** | name, amplitude | Modify the amplitude of **name** by **amplitude** times |
| **play** | name | Plays **name** (if TerminalNoises has been build with playback support). Pressing the Space bar pauses playback. Pressing Esc stops playback. Once the audio is done playing, Esc still needs to be pressed in order to return to the command line. |
| **sine** | length, frequency, name, *sample rate* | Generates a **length** second(s) long sine wave with the frequency **frequency** as **name**. Optionally, you can specify its sample rate by passing the **sample_rate** parameter. By default, it is 48000 samples per second. |
| **square** | length, frequency, name, *sample rate* | Generates a **length** second(s) long square wave with the frequency **frequency** as **name**. Optionally, you can specify its sample rate by passing the **sample_rate** parameter. By default, it is 48000 samples per second. |
| **clear** | | Clears the terminal |
| **rename** | name, new_name | Renames **name** to **new_name** |
| **copy** | name, new_name | Copies **name** to **new_name** |

> [!IMPORTANT]  
> TerminalNoises only supports loading WAVE files (.wav). TerminalNoises will always save audio as a WAVE file.

## Why I made TerminalNoises
I wanted to try writing a console application in C++ that could perform various operations on the raw frames of an audio file without using a lot of processing power. I also wanted to try to replicate the "feel" of using a command-line utility on an old computer that could only display text on a terminal.

## How to build TerminalNoises
### Linux:
* Install all dependencies
    * Debian (and Debian-based, e.g. Ubuntu):

        `sudo apt-get install build-essential libpulse-dev libasound2-dev libjack-dev`

        Build and install `libsoundio` from source by following the instructions available on the [libsoundio GitHub repo](https://github.com/andrewrk/libsoundio).
    * Void Linux (and distros based on Void)

        `sudo xbps-install gcc alsa-lib-devel pulseaudio-devel jack-devel`
        
        Build and install `libsoundio` from source by following the instructions available on the [libsoundio GitHub repo](https://github.com/andrewrk/libsoundio).
    * Other distros

        Install `gcc`, `libpulse` (PulseAudio) development files, `libasound2` (ALSA) development files, and `libjack` (Jack) development files with the package manager of your distro.
        
        Build and install `libsoundio` from source by following the instructions available on the [libsoundio GitHub repo](https://github.com/andrewrk/libsoundio).
* Download the source code
    * [directly from Github as a zip](https://github.com/DevMa7e1/TerminalNoises/archive/refs/heads/main.zip) and unzip it \
        **OR**
    * with git: `git clone https://github.com/DevMa7e1/TerminalNoises.git`
    * Download **AudioFile.h** from [the AudioFile repository](https://github.com/adamstark/AudioFile) and place it in the folder that contains the source code
* Build TerminalNoises
    * Open a terminal inside of the folder that contains the source code
    * Identify the location of the installed `libsoundio.a` with the command `find /usr -name "libsoundio.a"`. You should either get the path `/usr/local/lib/libsoundio.a` or `/usr/local/lib64/libsoundio.a`
    * After replacing \*libsoundio source code path\* with the path of the folder that contains the libsoundio source code and \*libsoundio.a path\* with the path of the `libsoundio.a` file found at the previous step, run `g++ -O2 main.cpp -I*libsoundio source code path* -Wl,-Bstatic *libsoundio.a path* -Wl,-Bdynamic -lpthread -lm -lasound -lpulse -ljack -o noises`

    The resulting executable is named **noises** and can be found in the folder that contains the source code.
### Windows
* Install dependencies
    * Download and install MSYS2
* Build libsoundio
    * Download its [source code as a zip](https://github.com/andrewrk/libsoundio/archive/refs/heads/master.zip)
    * Unzip the source code
    * Open MSYS2 UCRT64
    * Copy the path of the folder that contains the source code (from Explorer) and run `cd *your path*` inside of the MSYS2 window, replacing \*your path\* with the copied path
    * Run `pacman -Syu` (The program may close itself. Re-open it and follow the step above again)
    * Run `mkdir build && cd build`
    * Run `pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-cmake make`
    * Run `cmake -G "Unix Makefiles" .. -DBUILD_DYNAMIC_LIBS=OFF -DBUILD_STATIC_LIBS=ON -DBUILD_TESTS=OFF -DBUILD_EXAMPLE_PROGRAMS=OFF   -DCMAKE_C_FLAGS="-DSOUNDIO_STATIC_LIBRARY -Wno-error -Wno-misleading-indentation -Wno-unused-const-variable" -DCMAKE_POLICY_VERSION_MINIMUM=3.5`
    * Before compiling, you're going to have to patch the src/wasapi.c file. Run `notepad ../src/wasapi.c` and follow the steps below:

        Add `#ifdef DONOTPATCH` above the line `// And some GUID are never implemented (Ignoring the INITGUID define)`

        From:
            
            // And some GUID are never implemented (Ignoring the INITGUID define)
            ...

        To:

            #ifdef DONOTPATCH
            // And some GUID are never implemented (Ignoring the INITGUID define)
            ...
        
        Add `#endif` above the line `#ifdef __cplusplus`

        From:

            #ifdef __cplusplus
            ...
        
        To:

            #endif
            #ifdef __cplusplus
            ...

    * Run `make`
    * You should now be able to see a file called `libsoundio.a` inside of the build folder (that can be found inside of the source code folder)
* Build TerminalNoises
    * Download [the source code as a zip](https://github.com/DevMa7e1/TerminalNoises/archive/refs/heads/main.zip) and unzip it
    * Download **AudioFile.h** from [the AudioFile repository](https://github.com/adamstark/AudioFile) and place it in the folder that contains the unzipped source code
    * Open MSYS2 UCRT64
    * Copy the path of the folder that contains the source code (from Explorer) and run `cd *your path*` inside of the MSYS2 window, replacing \*your path\* with the copied path
    * After replacing \*libsoundio source code path\* with the path of the folder that contains the source code of libsoundio and \*path of libsoundio.a\* with the path of the `libsoundio.a` file (found in the source code folder, under build\\libsoundio.a), run the command ` g++ -O2 -I*libsoundio source code path* main.cpp -DSOUNDIO_STATIC_LIBRARY *path of libsoundio.a* -lws2_32 -static -static-libgcc -static-libstdc++ -lole32 -lwinmm -lksuser -luuid -o noises.exe`

    The resulting executable is named **noises.exe** and can be found in the folder that contains the source code.
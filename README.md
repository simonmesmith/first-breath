# First Breath

[![An iris lit in gold and blue, just before the camera enters the pupil](images/eye.jpg)](https://github.com/simonmesmith/first-breath/raw/refs/heads/films/First-Breath-Small.mp4)

**[Watch First Breath](https://github.com/simonmesmith/first-breath/raw/refs/heads/films/First-Breath-Small.mp4)** · [Small MP4 · 38 MB](https://github.com/simonmesmith/first-breath/raw/refs/heads/films/First-Breath-Small.mp4) · [Full resolution · 227 MB](https://github.com/simonmesmith/first-breath/raw/refs/heads/films/First-Breath.mp4)

> Before there was life… there was matter.

In 66 seconds, the camera flies from a field of cooling rock to a molecule making its first copy. Cells divide, a body pulses, an eye opens. Somewhere on the other side of that eye, a machine starts designing a mind of its own.

**Written, programmed and rendered by GPT-6.3 Astra in Codex**  
Concept and creative direction by [Simon Smith](https://github.com/simonmesmith)  
Original score, narration and sound effects created with OpenAI Sound

| Matter | One body | Machine intelligence |
| :---: | :---: | :---: |
| ![Rock above a volcanic planet](images/matter.jpg) | ![A luminous jellyfish](images/life.jpg) | ![The machine core](images/machine.jpg) |

## How the film moves

The brief called for one forward journey. A custom C++ renderer uses Embree to trace rays through animated geometry. As the camera crosses scales, the sun behind the rocks becomes a glint on a molecular strand. The iris gives way to a field of neurons. Their signals turn into light running along a circuit board.

At 144 BPM and 24 frames per second, each beat lasts exactly ten frames. The score builds from rolling trance into half-time bass and trap drums. Just before frame 1200, the drums fall away. At 50 seconds the camera crosses the machine core on the downbeat.

Both versions run for 1,584 frames with the same stereo mix and optional English captions. The full film is 1920 × 816 and the smaller copy is 1280 × 544.

## Render

The project renders offline on a CPU. It uses Python 3.9 or later, a C++20 compiler with OpenMP, Embree 4 with its development headers, and FFmpeg with libx264, AAC and ffprobe. The production build ran on Linux with GCC 14 and Embree 4.3.3. On Debian 13, the corresponding packages are python3, g++, libembree-dev and ffmpeg.

```sh
sudo apt install python3 g++ libembree-dev ffmpeg
git clone https://github.com/simonmesmith/first-breath.git
cd first-breath
```

From this directory, render a still first to check the setup.

```sh
python3 film.py --still 34.7 --width 960 -o Iris.png
```

To review a change, render a short clip first. This example covers the last word before the drop and the first two seconds after it.

```sh
python3 film.py --clip 48 52 --width 640 --samples 1 -o Drop.mp4
```

The clip keeps the camera and lighting on the film's timeline. The script rounds both endpoints to the nearest frame, includes the first frame and stops just before the last endpoint. It trims the soundtrack to the same range and includes any overlapping subtitles.

For a small preview and then a full render, run the following commands. The full render traces several billion rays and may take hours.

```sh
python3 film.py --width 640 --samples 1 -o Preview.mp4
python3 film.py -o First-Breath.mp4
```

The script compiles the renderer when its C++ sources change. Pass `--rebuild` to force compilation and `--overwrite` to replace an existing output. Paths are relative to the project directory. Hardware, compiler and encoder differences can change fine details. The supplied film used high-quality intermediate renders for shot review. This script encodes the same timeline directly.

## Shot map

| Seconds | Source | Camera and action |
| --- | --- | --- |
| 0–6.67 | [space.h](src/space.h) | Cross a debris field above a volcanic world |
| 6.67–13.33 | [helix.h](src/helix.h) | Follow a molecular strand as its copy forms |
| 13.33–23.33 | [life.h](src/life.h) | Approach the membrane, follow each division and pass through the cluster |
| 23.33–30 | [sea.h](src/sea.h) | Swim beneath a pulsing jellyfish |
| 30–36.67 | [human.h](src/human.h) | Move from the profile through the opening eye |
| 36.67–40 | [neural.h](src/neural.h) | Cross a field of firing neurons |
| 40–50 | [machine.h](src/machine.h) | Climb from circuits to the collapsing machine core |
| 50–56.67 | [beyond.h](src/beyond.h) | Pass through rotating folds on the drop |
| 56.67–66 | [breath.h](src/breath.h) | See the narrator gather out of particles over the sea |

The sequence and blend lengths are in `src/main.cpp`. Each scene has an `init` function that builds the animated geometry and positions the camera, and a `shade` function that evaluates the light reaching the lens. In each shot, `t` counts seconds from the shot boundary, `timeS` is absolute time, and `beat` is the continuous beat position. The shared geometry, noise and ray queries live in `core.h`. Lens effects, depth of field, glow, grain and tone mapping live in `post.h`.

## Assets

- `FirstBreath.wav` is the finished stereo soundtrack, including the original score, voice and sound effects created with OpenAI Sound and mixed at 48 kHz. This project contains the final mix only.
- `FirstBreath.srt` is the English narration. The subtitles are selectable and off by default.
- `face.bin` is a cropped, subdivided head with open and closed eyelid positions and eyelash guides. It was adapted from the [MakeHuman HM08 base mesh](https://github.com/makehumancommunity/makehuman/blob/master/makehuman/data/3dobjs/base.obj), released under CC0 in September 2020 by its contributors, including Data Collection AB, Joel Palmius and Jonas Hauquier.
- The remaining forms, materials and movements are generated by the renderer. The progression from replication to consciousness is a visual metaphor. The final epochs are speculative.

## Reuse

The renderer, Python script and documentation use the [MIT License](LICENSE). The film, stills, finished soundtrack and captions are available under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). Credit the creators, link the license and indicate changes. The MakeHuman mesh retains its CC0 dedication.

Suggested credit for the media follows.

> [First Breath](https://github.com/simonmesmith/first-breath) by Simon Smith and GPT-6.3 Astra in Codex, with audio created using OpenAI Sound. [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/).

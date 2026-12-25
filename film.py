#!/usr/bin/env python3
"""Build and render First Breath. Requires Python 3.9+, GCC, Embree 4 and FFmpeg."""

import argparse
import json
import os
from pathlib import Path
import re
import subprocess
from tempfile import TemporaryDirectory

ROOT = Path(__file__).resolve().parent
os.chdir(ROOT)
FPS = 24
FRAMES = 66 * FPS
ENGINE = ROOT / "render-film"


def optional_subtitles(filename):
    """Clear only the MP4 subtitle track's enabled flag, leaving it selectable.

    Some FFmpeg releases enable the first track of each type even with
    -disposition:s:0 0. Locate the text handler so audio and video stay intact.
    """
    with open(filename, "r+b") as movie:
        def boxes(start, end):
            while start + 8 <= end:
                movie.seek(start)
                size = int.from_bytes(movie.read(4), "big")
                name = movie.read(4)
                head = 8
                if size == 1:
                    head = 16
                    size = int.from_bytes(movie.read(8), "big")
                elif not size:
                    size = end - start
                if size < head or start + size > end:
                    raise ValueError("Invalid MP4 box length")
                yield name, start + head, start + size
                start += size

        def children(lo, hi, kind):
            return [(a, b) for name, a, b in boxes(lo, hi) if name == kind]

        length = movie.seek(0, os.SEEK_END)
        for lo, hi in children(0, length, b"moov"):
            for a, b in children(lo, hi, b"trak"):
                for c, d in children(a, b, b"mdia"):
                    for handler, _ in children(c, d, b"hdlr"):
                        movie.seek(handler + 8)
                        if movie.read(4) not in (b"sbtl", b"subt", b"text"):
                            continue
                        for header, _ in children(a, b, b"tkhd"):
                            movie.seek(header + 3)
                            flags = movie.read(1)[0]
                            movie.seek(header + 3)
                            movie.write(bytes([flags & ~1]))


def compile_engine(args):
    sources = list((ROOT / "src").glob("*"))
    if ENGINE.exists() and not args.rebuild:
        if ENGINE.stat().st_mtime >= max(s.stat().st_mtime for s in sources):
            return
    cmd = [os.environ.get("CXX", "g++"), "-std=c++20", "-O3", "-ffast-math",
           "-fno-math-errno", "-march=native", "-fopenmp", "src/main.cpp"]
    if args.include:
        cmd.extend(["-I", args.include])
    cmd.extend([args.library, "-o", str(ENGINE)])
    subprocess.run(cmd, check=True)


def timestamp(ms):
    hours, rest = divmod(ms, 3600000)
    minutes, rest = divmod(rest, 60000)
    seconds, millis = divmod(rest, 1000)
    return f"{hours:02d}:{minutes:02d}:{seconds:02d},{millis:03d}"


def milliseconds(code):
    hours, minutes, seconds, millis = map(int, re.split("[:,]", code))
    return ((hours * 60 + minutes) * 60 + seconds) * 1000 + millis


def captions(start, stop, temp):
    """Keep lines that overlap the requested time range, including partial lines."""
    source = ROOT / "FirstBreath.srt"
    if (start, stop) == (0, FRAMES):
        return source
    left = round(start * 1000 / FPS)
    right = left + (stop - start) * 1000 // FPS
    lines = []
    for block in source.read_text(encoding="utf-8").strip().split("\n\n"):
        _, span, text = block.split("\n", maxsplit=2)
        a, b = map(milliseconds, span.split(" --> "))
        a, b = max(a, left), min(b, right)
        if b > a:
            t = f"{timestamp(a - left)} --> {timestamp(b - left)}"
            lines.append(f"{len(lines) + 1}\n{t}\n{text}\n\n")
    if not lines:
        return None
    dest = Path(temp) / "captions.srt"
    dest.write_text("".join(lines), encoding="utf-8")
    return dest


def render(args, first, end, temp):
    width = args.width
    height = 2 * int(width * 816 / 3840 + .5)
    movie = args.still is None
    default = "Clip.mp4" if args.clip else "First-Breath.mp4"
    out = args.output or (default if movie else "Frame.png")
    if Path(out).exists() and not args.overwrite:
        raise SystemExit(f"{out} already exists. Choose another name or pass --overwrite.")
    compile_engine(args)
    flags = ["-y"] if args.overwrite else ["-n"]
    cmd = ["ffmpeg", "-nostdin", "-loglevel", "error", *flags,
           "-f", "rawvideo", "-pixel_format", "rgb24",
           "-video_size", f"{width}x{height}", "-framerate", str(FPS),
           "-i", "pipe:0"]
    if not movie:
        cmd += ["-frames:v", "1", out]
        ranges = [(args.still, 1, args.samples or 4)]
    else:
        sub = captions(first, end, temp)
        cmd += ["-ss", str(first / FPS), "-t", str((end - first) / FPS),
                "-i", "FirstBreath.wav"]
        if sub:
            cmd += ["-i", str(sub)]
        cmd += ["-map", "0:v", "-map", "1:a"]
        if sub:
            cmd += ["-map", "2:s", "-c:s", "mov_text", "-disposition:s:0", "0",
                    "-metadata:s:s:0", "language=eng"]
        cmd += [
            "-vf", "scale=in_range=pc:out_range=tv:out_color_matrix=bt709,format=yuv420p",
            "-color_primaries", "bt709", "-color_trc", "bt709",
            "-colorspace", "bt709", "-color_range", "tv",
            "-fps_mode", "passthrough",
            "-c:v", "libx264", "-preset", "medium", "-crf", "15.5", "-g", "48",
            "-tune", "film", "-movflags", "+faststart", "-c:a", "aac",
            "-b:a", "320k", "-metadata:s:a:0", "language=eng",
            "-metadata", "title=First Breath", out]
        ranges = []
        for a, b, samples in [(0, 704, 3), (704, FRAMES, 4)]:
            a, b = max(a, first), min(b, end)
            if a < b:
                ranges.append((a / FPS, b - a, args.samples or samples))
    with subprocess.Popen(cmd, stdin=subprocess.PIPE) as encoder:
        for start, count, samples in ranges:
            subprocess.run([str(ENGINE), str(width), str(start),
                            str(samples), str(count), str(FPS)],
                           stdout=encoder.stdin, check=True)
        encoder.stdin.close()
        if encoder.wait():
            raise RuntimeError("FFmpeg could not write the requested output")
    if movie:
        if sub:
            optional_subtitles(out)
        result = subprocess.check_output([
            "ffprobe", "-v", "error", "-show_entries",
            "stream=codec_type,nb_frames:stream_disposition=default", "-of", "json", out])
        streams = json.loads(result)["streams"]
        types = [s["codec_type"] for s in streams]
        expected = ["video", "audio"] + (["subtitle"] if sub else [])
        if types != expected or int(streams[0]["nb_frames"]) != end - first:
            raise RuntimeError("Check the duration and tracks of the encoded movie")
        if sub and streams[-1]["disposition"]["default"]:
            raise RuntimeError("Check whether captions are enabled in this FFmpeg build")
    print(f"\nSaved {Path(out).resolve()}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--width", type=int, default=1920)
    parser.add_argument("--samples", type=int, choices=range(1, 5))
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--still", type=float, help="Write one frame at this time in seconds")
    mode.add_argument("--clip", type=float, nargs=2, metavar=("FROM", "TO"),
                      help="Render only this interval in seconds, rounded to frame boundaries")
    parser.add_argument("-o", "--output", help="MP4 filename or PNG filename for a still")
    parser.add_argument("--overwrite", action="store_true")
    parser.add_argument("--rebuild", action="store_true")
    parser.add_argument("--include", help="Directory containing embree4/rtcore.h")
    parser.add_argument("--library", default="-lembree4", help="Embree 4 linker flag or library path")
    options = parser.parse_args()
    if options.width < 320 or options.width % 2:
        parser.error("Use an even width of at least 320 pixels")
    if options.still is not None and not 0 <= options.still < 66:
        parser.error("The still time must be in the range [0, 66)")
    first, end = 0, FRAMES
    if options.clip:
        if not 0 <= options.clip[0] < options.clip[1] <= 66:
            parser.error("Specify a clip inside the 66-second film")
        first, end = (round(t * FPS) for t in options.clip)
        if first == end:
            parser.error("Choose a clip at least one frame long")
    with TemporaryDirectory() as temp:
        render(options, first, end, temp)

"""Generate the title-screen loop (title.wav) with deterministic pure-Python synthesis.

A slow D minor progression (Dm - Bb - Gm - A) with a low drone, soft string-like pads
and a sparse bell-piano line, then a small Schroeder reverb. The loop is seamless:
pads use circular envelopes, notes wrap around the loop end, and the reverb runs over
two passes so the kept pass starts with the previous pass's tail.

Standard library only. Run: python generate_title.py --output title.wav
Output: mono 32000 Hz PCM16 RIFF, level-matched to the room loops (about -21 dBFS RMS).
No external samples or models.
"""

import argparse
import array
import math
import wave

RATE = 32000
CHORD_SECONDS = 8.0
CHORDS = (
    # bass, pad notes (MIDI)
    (38, (50, 53, 57)),  # Dm: D2 / D3 F3 A3
    (34, (50, 53, 58)),  # Bb: Bb1 / D3 F3 Bb3
    (31, (50, 55, 58)),  # Gm: G1 / D3 G3 Bb3
    (33, (49, 52, 57)),  # A:  A1 / C#3 E3 A3
)
# (seconds from loop start, MIDI, velocity)
BELLS = (
    (1.0, 69, .9), (3.0, 65, .7), (5.5, 74, .8),
    (9.0, 65, .8), (11.5, 74, .7), (13.5, 70, .6),
    (17.0, 67, .8), (19.0, 70, .7), (21.5, 74, .8),
    (25.0, 64, .8), (27.0, 73, .7), (29.5, 69, .9),
)
LOOP = int(CHORD_SECONDS * len(CHORDS) * RATE)
TABLE = 8192


def hz(note):
    return 440.0 * 2 ** ((note - 69) / 12)


def wavetable(harmonics):
    table = [0.0] * TABLE
    for number, amplitude in harmonics:
        step = 2 * math.pi * number / TABLE
        for i in range(TABLE):
            table[i] += amplitude * math.sin(step * i)
    peak = max(abs(v) for v in table)
    return [v / peak for v in table]


def oscillate(out, table, frequency, gain, envelope, start=0, length=None, phase=0.0):
    """Add a wavetable voice; envelope(i) gives gain at sample i of the voice."""
    length = LOOP if length is None else length
    increment = frequency * TABLE / RATE
    for i in range(length):
        level = envelope(i)
        if level > 1e-5:
            out[(start + i) % LOOP] += gain * level * table[int(phase) & (TABLE - 1)]
        phase += increment


def chord_weight(chord, i):
    """Circular raised-cosine weight: full inside the chord, 2 s crossfades at the edges."""
    t = (i / RATE - chord * CHORD_SECONDS) % (CHORD_SECONDS * len(CHORDS))
    fade = 2.0
    if t < CHORD_SECONDS - fade / 2:
        return 1.0 if t > fade / 2 else .5 - .5 * math.cos(math.pi * (t + fade / 2) / fade)
    if t < CHORD_SECONDS + fade / 2:
        return .5 + .5 * math.cos(math.pi * (t - (CHORD_SECONDS - fade / 2)) / fade)
    if t > CHORD_SECONDS * len(CHORDS) - fade / 2:
        return .5 - .5 * math.cos(math.pi * (t - (CHORD_SECONDS * len(CHORDS) - fade / 2)) / fade)
    return 0.0


def render():
    out = [0.0] * LOOP
    pad = wavetable([(n, 1 / n ** 1.4) for n in range(1, 8)])
    drone = wavetable([(1, 1.0), (2, .35), (3, .12)])
    bell = wavetable([(1, 1.0), (2, .45), (3, .18), (4.0, .08), (6, .04)])
    loop_seconds = LOOP / RATE
    for index, (bass, notes) in enumerate(CHORDS):
        weight = [chord_weight(index, i) for i in range(LOOP)]
        # A slow 0.11 Hz swell keeps the pad breathing without a pulse; 3 whole cycles per loop.
        swell = [.82 + .18 * math.sin(2 * math.pi * 3 * i / LOOP) for i in range(LOOP)]
        env = lambda i: weight[i] * swell[i]
        oscillate(out, drone, round(hz(bass) * loop_seconds) / loop_seconds, .30, lambda i: weight[i])
        for note in notes:
            for cents, phase in ((-4, 0.0), (4, TABLE / 3)):
                # Round each detuned voice to whole cycles per loop so the seam stays continuous.
                cycles = round(hz(note) * 2 ** (cents / 1200) * loop_seconds)
                oscillate(out, pad, cycles / loop_seconds, .085, env, phase=phase)
    for start, note, velocity in BELLS:
        length = int(4.5 * RATE)
        decay = lambda i: (min(1.0, i / (.006 * RATE))) * math.exp(-i / (1.25 * RATE))
        oscillate(out, bell, hz(note), .16 * velocity, decay, int(start * RATE), length)
    return out


def reverb(dry):
    combs = [(1116, .80), (1188, .79), (1277, .78), (1356, .77)]
    allpasses = [(225, .5), (556, .5)]
    signal = dry + dry  # second pass starts with the first pass's tail
    wet = [0.0] * len(signal)
    for delay, feedback in combs:
        delay = int(delay * RATE / 44100 * 1.6)
        buffer = [0.0] * delay
        store = 0.0
        pos = 0
        for i, x in enumerate(signal):
            y = buffer[pos]
            store = y * .7 + store * .3
            buffer[pos] = x + store * feedback
            pos = pos + 1 if pos + 1 < delay else 0
            wet[i] += y
    for delay, gain in allpasses:
        delay = int(delay * RATE / 44100)
        buffer = [0.0] * delay
        pos = 0
        for i, x in enumerate(wet):
            b = buffer[pos]
            buffer[pos] = x + b * gain
            wet[i] = b - x
            pos = pos + 1 if pos + 1 < delay else 0
    return [dry[i] * .75 + wet[LOOP + i] * .09 for i in range(LOOP)]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", required=True)
    parser.add_argument("--rms-dbfs", type=float, default=-21.0)
    args = parser.parse_args()
    samples = reverb(render())
    # Match both ends over a 16 ms cubic correction, as prepare_loops.py does for the room loops.
    step = samples[0] - samples[-1]
    count = round(.016 * RATE)
    for i in range(count):
        t = i / (count - 1)
        blend = t * t * (3 - 2 * t)
        samples[i] -= step * .5 * (1 - blend)
        samples[LOOP - count + i] += step * .5 * blend
    rms = math.sqrt(sum(v * v for v in samples) / len(samples))
    scale = 10 ** (args.rms_dbfs / 20) / rms
    peak = max(abs(v) for v in samples) * scale
    if peak > .89:
        scale *= .89 / peak
    pcm = array.array("h", (max(-32767, min(32767, round(v * scale * 32768))) for v in samples))
    with wave.open(args.output, "wb") as file:
        file.setparams((1, 2, RATE, len(pcm), "NONE", "not compressed"))
        file.writeframes(pcm.tobytes())
    final_rms = math.sqrt(sum(v * v for v in pcm) / len(pcm)) / 32768
    print(f"{len(pcm) / RATE:.1f} s, RMS {20 * math.log10(final_rms):.2f} dBFS, "
          f"peak {20 * math.log10(max(abs(v) for v in pcm) / 32768):.2f} dBFS, "
          f"seam step {abs(pcm[0] - pcm[-1])} LSB")


if __name__ == "__main__":
    main()

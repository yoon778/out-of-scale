"""Generate all six background loops for 나가도 되나요? with acoustic-style synthesis.

Instruments are modelled to avoid an electronic sound: an inharmonic, two-stage-decay piano
with hammer noise; a detuned, vibrato string ensemble; cello, flute, clarinet and horn voices
with breath or bow noise; pizzicato; and a soft brush. Everything is mixed into one loop
buffer: notes that run past the end wrap to the start and the hall reverb is a circular
convolution, so every file loops without a seam.

Run: python generate_bgm.py --output <music folder>  [--only title,school]
Output: mono 32000 Hz PCM16 WAVs (title, school, military, office, home, finale).
Requires NumPy. No samples, models or network.
"""

import argparse
import math
import wave
from pathlib import Path

import numpy as np

SR = 32000
RNG = np.random.default_rng(20261205)


def hz(note):
    return 440.0 * 2.0 ** ((note - 69) / 12.0)


def name_to_midi(name):
    """'C4', 'F#3', 'Bb2' -> MIDI number."""
    steps = {'C': 0, 'D': 2, 'E': 4, 'F': 5, 'G': 7, 'A': 9, 'B': 11}
    n = steps[name[0]]
    rest = name[1:]
    while rest and rest[0] in '#b':
        n += 1 if rest[0] == '#' else -1
        rest = rest[1:]
    return n + 12 * (int(rest) + 1)


def notes(text):
    return [name_to_midi(x) for x in text.split()]


def lowpass(x, cutoff):
    """One-pole low-pass, vectorised enough for short noise bursts."""
    a = math.exp(-2 * math.pi * cutoff / SR)
    y = np.empty_like(x)
    acc = 0.0
    for i, v in enumerate(x):
        acc = (1 - a) * v + a * acc
        y[i] = acc
    return y


def adsr(n, attack, release, total):
    t = np.arange(n) / SR
    env = np.minimum(1.0, t / max(attack, 1e-4))
    rel_start = max(total - release, attack)
    tail = np.clip((t - rel_start) / max(release, 1e-4), 0, 1)
    return env * (1 - tail) ** 1.5


# ----------------------------------------------------------------- instruments
def piano(note, dur, vel):
    f = hz(note)
    tail = 1.2
    n = int((dur + tail) * SR)
    t = np.arange(n) / SR
    out = np.zeros(n)
    inharm = 0.00012 * (f / 261.6) ** 1.2
    base_t60 = np.clip(7.0 * (261.6 / f) ** 0.55, 1.2, 9.0)
    bright = 0.55 + 0.6 * vel
    for k in range(1, 13):
        fk = k * f * math.sqrt(1 + inharm * k * k)
        if fk > SR * 0.45:
            break
        amp = (1.0 / k ** 1.25) * bright ** (k - 1) * (0.9 if k == 1 else 1.0)
        t60 = base_t60 / (1 + 0.45 * (k - 1))
        decay = 0.55 * np.exp(-t * 6.9 / (t60 * 0.18)) + 0.45 * np.exp(-t * 6.9 / t60)
        for det in (-0.4, 0.4):  # two strings per note beat slowly
            phase = RNG.uniform(0, 2 * math.pi)
            out += 0.5 * amp * decay * np.sin(2 * math.pi * fk * (1 + det / 1731) * t + phase)
    hammer = RNG.standard_normal(int(0.012 * SR)) * np.linspace(1, 0, int(0.012 * SR)) ** 2
    out[:hammer.size] += lowpass(hammer, 1800 + 2500 * vel) * 0.08 * vel
    attack = np.minimum(1.0, t / 0.002)
    damper = np.clip(1 - (t - dur) / 0.25, 0, 1) ** 2  # key released: dampers fall
    return out * attack * np.where(t < dur, 1.0, damper) * vel


def bowed(note, dur, vel, voices=4, brightness=1.25, vib_depth=0.0028, attack=0.35, release=0.7, harmonics=14):
    f = hz(note)
    n = int((dur + release) * SR)
    t = np.arange(n) / SR
    out = np.zeros(n)
    vib_onset = np.clip((t - 0.25) / 0.6, 0, 1)
    for _ in range(voices):
        det = RNG.uniform(-7, 7) / 1731
        rate = RNG.uniform(4.8, 5.8)
        vib = 1 + vib_depth * vib_onset * np.sin(2 * math.pi * rate * t + RNG.uniform(0, 6.3))
        phase_inc = 2 * math.pi * f * (1 + det) * vib / SR
        phase = np.cumsum(phase_inc) + RNG.uniform(0, 6.3)
        voice = np.zeros(n)
        for k in range(1, harmonics + 1):
            if k * f > SR * 0.42:
                break
            # body resonance: gentle bump around 2.5-3.5 kHz, roll-off above
            body = 1.0 + 0.6 * math.exp(-((k * f - 3000) / 1200) ** 2)
            voice += body * np.sin(k * phase) / k ** brightness
        out += voice
    out /= voices
    bow = lowpass(RNG.standard_normal(n), 3500) * 0.015
    return (out + bow) * adsr(n, attack, release, dur + release) * vel


def strings(note, dur, vel):
    return bowed(note, dur, vel, voices=5, brightness=1.35, attack=0.45, release=0.9)


def cello(note, dur, vel):
    return bowed(note, dur, vel, voices=2, brightness=1.15, vib_depth=0.0035, attack=0.14, release=0.45, harmonics=18)


def violin(note, dur, vel):
    return bowed(note, dur, vel, voices=2, brightness=1.2, vib_depth=0.0042, attack=0.12, release=0.4, harmonics=12)


def wind(note, dur, vel, spectrum, breath=0.03, attack=0.06, release=0.18, vib_depth=0.0035):
    f = hz(note)
    n = int((dur + release) * SR)
    t = np.arange(n) / SR
    vib_onset = np.clip((t - 0.2) / 0.4, 0, 1)
    vib = 1 + vib_depth * vib_onset * np.sin(2 * math.pi * 5.2 * t)
    phase = np.cumsum(2 * math.pi * f * vib / SR)
    out = sum(a * np.sin(k * phase) for k, a in spectrum if k * f < SR * 0.42)
    noise = lowpass(RNG.standard_normal(n), min(6000, f * 4)) * breath
    return (out + noise) * adsr(n, attack, release, dur + release) * vel


def flute(note, dur, vel):
    return wind(note, dur, vel, [(1, 1.0), (2, 0.28), (3, 0.09), (4, 0.03)], breath=0.05)


def clarinet(note, dur, vel):
    return wind(note, dur, vel, [(1, 1.0), (3, 0.42), (5, 0.2), (7, 0.1), (2, 0.06)], breath=0.02, vib_depth=0.0012)


def horn(note, dur, vel):
    return wind(note, dur, vel, [(1, 1.0), (2, 0.5), (3, 0.25), (4, 0.12), (5, 0.06)], breath=0.012,
                attack=0.18, release=0.45, vib_depth=0.0015)


def pizz(note, dur, vel):
    f = hz(note)
    n = int(1.2 * SR)
    t = np.arange(n) / SR
    out = np.zeros(n)
    for k in range(1, 9):
        if k * f > SR * 0.42:
            break
        out += np.exp(-t * (5 + 4 * k)) * np.sin(2 * math.pi * k * f * t) / k ** 1.4
    pluck = lowpass(RNG.standard_normal(int(0.006 * SR)), 2500) * 0.05
    out[:pluck.size] += pluck
    return out * np.minimum(1, t / 0.003) * vel


def brush(note, dur, vel):
    n = int(0.22 * SR)
    t = np.arange(n) / SR
    noise = RNG.standard_normal(n)
    hiss = noise - lowpass(noise, 1500)
    return hiss * np.exp(-t * 18) * 0.25 * vel


INSTRUMENTS = dict(piano=piano, strings=strings, cello=cello, violin=violin, flute=flute,
                   clarinet=clarinet, horn=horn, pizz=pizz, brush=brush)


# ----------------------------------------------------------------- mixing
class Song:
    def __init__(self, bpm, bars, beats_per_bar=4):
        self.beat = 60.0 / bpm
        self.bar = self.beat * beats_per_bar
        self.length = int(round(bars * self.bar * SR))
        self.tracks = {}

    def add(self, inst, at_beats, note, dur_beats, vel, gain=1.0):
        sound = INSTRUMENTS[inst](note, dur_beats * self.beat, vel) * gain
        start = int(round(at_beats * self.beat * SR)) % self.length
        buf = self.tracks.setdefault(inst, np.zeros(self.length))
        idx = (start + np.arange(sound.size)) % self.length  # wrap past the loop end
        np.add.at(buf, idx, sound)

    def chord(self, inst, at, chord_notes, dur, vel, gain=1.0, strum=0.0):
        for i, m in enumerate(chord_notes):
            self.add(inst, at + i * strum, m, dur, vel, gain)

    def render(self, levels, reverb_mix=0.28, rms_dbfs=-20.5):
        mix = np.zeros(self.length)
        for inst, buf in self.tracks.items():
            mix += buf * levels.get(inst, 1.0)
        wet = hall(mix)
        out = mix * (1 - reverb_mix * 0.5) + wet * reverb_mix
        out -= out.mean()
        out *= 10 ** (rms_dbfs / 20) / max(np.sqrt(np.mean(out ** 2)), 1e-9)
        peak = np.max(np.abs(out))
        if peak > 0.7:  # keep headroom: about -3 dBFS
            out *= 0.7 / peak
        return out


def hall(dry, seconds=2.6):
    """Circular convolution with a synthetic hall: seamless on a loop."""
    n = int(seconds * SR)
    t = np.arange(n) / SR
    tail = RNG.standard_normal(n) * np.exp(-t * 6.9 / seconds)
    # darker over time: blend toward a low-passed copy as the tail decays
    dark = lowpass(tail, 2200)
    w = np.clip(t / seconds * 1.6, 0, 1)
    ir = tail * (1 - w) * 0.5 + dark * (0.5 + 0.5 * w)
    for delay, amp in ((0.013, 0.6), (0.021, 0.45), (0.034, 0.35), (0.047, 0.25)):
        ir[int(delay * SR)] += amp * 4
    ir /= np.sqrt(np.sum(ir ** 2))
    size = dry.size
    spectrum = np.fft.rfft(dry) * np.fft.rfft(np.resize(np.pad(ir, (0, max(0, size - n))), size))
    return np.fft.irfft(spectrum, size)


# ----------------------------------------------------------------- harmony helpers
def triad(root, kind='maj', octave_base=0):
    third = 3 if kind == 'min' else 4
    return [root + octave_base, root + third + octave_base, root + 7 + octave_base]


CH = {
    'C': (name_to_midi('C3'), 'maj'), 'Dm': (name_to_midi('D3'), 'min'), 'Em': (name_to_midi('E3'), 'min'),
    'E': (name_to_midi('E3'), 'maj'), 'F': (name_to_midi('F3'), 'maj'), 'G': (name_to_midi('G3'), 'maj'),
    'Am': (name_to_midi('A2'), 'min'), 'A': (name_to_midi('A2'), 'maj'), 'Bb': (name_to_midi('Bb2'), 'maj'),
    'Gm': (name_to_midi('G2'), 'min'), 'Cm': (name_to_midi('C3'), 'min'), 'Eb': (name_to_midi('Eb3'), 'maj'),
    'Ab': (name_to_midi('Ab2'), 'maj'), 'Fm': (name_to_midi('F2'), 'min'),
}


def chord_of(name):
    root, kind = CH[name]
    return root, triad(root, kind)


def melody(song, inst, start_beat, phrase, vel, gain=1.0):
    """phrase: list of (note name or '-', beats). '-' is a rest."""
    t = start_beat
    for name, beats in phrase:
        if name != '-':
            song.add(inst, t, name_to_midi(name), beats * 0.95, vel, gain)
        t += beats


# ----------------------------------------------------------------- pieces
def piece_title():
    s = Song(bpm=62, bars=16)
    prog = ['Dm', 'Bb', 'Gm', 'A', 'Dm', 'F', 'Gm', 'A']
    for bar, name in enumerate(prog * 2):
        b = bar * 4
        root, tri = chord_of(name)
        s.add('piano', b, root - 12, 4, 0.42)
        arp = [tri[0] + 12, tri[2] + 12, tri[1] + 24, tri[2] + 12, tri[0] + 24, tri[2] + 12, tri[1] + 24, tri[2] + 24]
        for i, m in enumerate(arp):
            s.add('piano', b + i * 0.5, m, 1.2, 0.26 + 0.05 * (i % 4 == 0))
        if bar >= 4:
            s.chord('strings', b, [tri[0] + 12, tri[1] + 12, tri[2] + 12], 4.1, 0.55 if bar >= 8 else 0.35)
    mel = [('A4', 2), ('G4', 1), ('F4', 1), ('F4', 3), ('D4', 1), ('G4', 2), ('F4', 1), ('E4', 1), ('E4', 4),
           ('F4', 2), ('E4', 1), ('D4', 1), ('C5', 3), ('A4', 1), ('Bb4', 2), ('A4', 1), ('G4', 1), ('A4', 4)]
    melody(s, 'piano', 32, mel, 0.5)
    return s.render({'piano': 1.0, 'strings': 0.32}, reverb_mix=0.34, rms_dbfs=-21.5)


def piece_school():
    s = Song(bpm=96, bars=16)
    prog = ['F', 'Dm', 'Bb', 'C', 'F', 'Am', 'Bb', 'C']
    for bar, name in enumerate(prog * 2):
        b = bar * 4
        root, tri = chord_of(name)
        s.add('pizz', b, root, 1, 0.8)
        s.add('pizz', b + 2, root + 7, 1, 0.65)
        for beat in (1, 3):
            s.chord('piano', b + beat, [tri[0] + 12, tri[1] + 12, tri[2] + 12], 0.45, 0.3)
        if bar >= 8:
            s.chord('strings', b, [tri[1] + 12, tri[2] + 12], 4.05, 0.4)
    mel = [('C5', 1), ('A4', 1), ('C5', 1), ('F5', 1), ('E5', 1), ('D5', 1), ('A4', 2),
           ('D5', 1), ('C5', 1), ('Bb4', 1), ('D5', 1), ('C5', 3), ('G4', 1),
           ('A4', 1), ('C5', 1), ('F5', 1), ('A5', 1), ('G5', 1), ('E5', 1), ('C5', 2),
           ('D5', 1), ('F5', 1), ('E5', 1), ('D5', 1), ('C5', 4)]
    melody(s, 'flute', 0, mel, 0.6)
    answer = [('F4', 1), ('A4', 1), ('C5', 2), ('D5', 1), ('C5', 1), ('A4', 2),
              ('Bb4', 1), ('D5', 1), ('F5', 1), ('D5', 1), ('C5', 3), ('-', 1),
              ('C5', 1), ('E5', 1), ('G5', 2), ('F5', 1), ('E5', 1), ('C5', 2),
              ('D5', 1), ('Bb4', 1), ('G4', 1), ('E4', 1), ('F4', 4)]
    melody(s, 'clarinet', 32, answer, 0.55)
    return s.render({'pizz': 0.9, 'piano': 0.8, 'flute': 0.55, 'clarinet': 0.5, 'strings': 0.28}, reverb_mix=0.26)


def piece_military():
    s = Song(bpm=66, bars=16)
    prog = ['Dm', 'C', 'Bb', 'A', 'Dm', 'Gm', 'Bb', 'A']
    line = [('D3', 2), ('F3', 1), ('E3', 1), ('C3', 2), ('E3', 1), ('D3', 1), ('Bb2', 2), ('D3', 1), ('C3', 1),
            ('A2', 4), ('D3', 2), ('A3', 2), ('G3', 2), ('Bb3', 1), ('A3', 1), ('F3', 2), ('D3', 2), ('E3', 2), ('C#3', 2)]
    melody(s, 'cello', 0, line, 0.65)
    melody(s, 'cello', 32, line, 0.7)
    for bar, name in enumerate(prog * 2):
        b = bar * 4
        root, tri = chord_of(name)
        if bar >= 4:
            s.chord('horn', b, [tri[0] + 12, tri[1] + 12, tri[2] + 12], 4.0, 0.5 if bar >= 8 else 0.35)
        s.chord('strings', b, [tri[0] + 24, tri[2] + 12], 4.05, 0.32)
        if bar >= 8:
            for beat in (1, 3):
                s.add('brush', b + beat, 0, 0.2, 0.5)
    high = [('-', 4), ('A4', 3), ('G4', 1), ('F4', 4), ('E4', 4), ('-', 4), ('D5', 3), ('C5', 1), ('Bb4', 2), ('A4', 2), ('A4', 4)]
    melody(s, 'flute', 32, high, 0.4)
    return s.render({'cello': 0.9, 'horn': 0.42, 'strings': 0.28, 'brush': 0.35, 'flute': 0.32}, reverb_mix=0.32)


def piece_office():
    s = Song(bpm=104, bars=16)
    prog = ['Am', 'F', 'C', 'G', 'Am', 'F', 'C', 'E']
    for bar, name in enumerate(prog * 2):
        b = bar * 4
        root, tri = chord_of(name)
        cell = [tri[0] + 12, tri[2] + 12, tri[1] + 24, tri[2] + 12]
        for i in range(8):
            s.add('piano', b + i * 0.5, cell[i % 4], 0.55, 0.3 + 0.06 * (i % 4 == 0))
        s.add('cello', b, root, 4.0, 0.5)
        s.chord('strings', b, [tri[1] + 12, tri[2] + 12], 4.05, 0.28 if bar < 8 else 0.42)
    tune = [('E5', 4), ('F5', 2), ('E5', 2), ('G5', 4), ('D5', 4), ('C5', 3), ('B4', 1), ('A4', 2), ('C5', 2),
            ('E5', 4), ('G#4', 4)]
    melody(s, 'violin', 32, tune, 0.55)
    return s.render({'piano': 0.95, 'cello': 0.45, 'strings': 0.3, 'violin': 0.42}, reverb_mix=0.27)


def piece_home():
    s = Song(bpm=58, bars=12)
    prog = ['Eb', 'Cm', 'Ab', 'Bb', 'Eb', 'Cm', 'Ab', 'Bb', 'Cm', 'Ab', 'Fm', 'Bb']
    for bar, name in enumerate(prog):
        b = bar * 4
        root, tri = chord_of(name)
        lh = [root - 12, root - 5, root + (3 if CH[name][1] == 'min' else 4), root - 5]
        for i in range(8):
            s.add('piano', b + i * 0.5, lh[i % 4], 0.9, 0.28 + 0.06 * (i % 4 == 0))
    mel = [('G4', 2), ('Bb4', 1), ('Ab4', 1), ('G4', 2), ('F4', 2), ('Eb4', 2), ('F4', 1), ('G4', 1), ('F4', 4),
           ('G4', 2), ('Bb4', 1), ('C5', 1), ('Bb4', 2), ('G4', 2), ('Ab4', 2), ('G4', 1), ('F4', 1), ('F4', 4),
           ('Eb4', 2), ('G4', 2), ('C5', 3), ('Bb4', 1), ('Ab4', 2), ('C5', 2), ('F4', 2), ('Ab4', 2)]
    melody(s, 'piano', 0, mel, 0.46)
    counter = [('Eb3', 4), ('G3', 4), ('Ab3', 2), ('C4', 2), ('Bb3', 4), ('C4', 4), ('Ab3', 4), ('F3', 4), ('D3', 4)]
    melody(s, 'cello', 16, counter, 0.5)
    return s.render({'piano': 1.0, 'cello': 0.4}, reverb_mix=0.33, rms_dbfs=-21.5)


def piece_finale():
    s = Song(bpm=70, bars=12)
    prog = ['F', 'Dm', 'Bb', 'C', 'F', 'Am', 'Bb', 'C', 'Dm', 'Bb', 'C', 'F']
    for bar, name in enumerate(prog):
        b = bar * 4
        root, tri = chord_of(name)
        s.add('piano', b, root - 12, 4, 0.36)
        s.chord('piano', b + 2, [tri[0] + 12, tri[1] + 12, tri[2] + 12], 2, 0.24, strum=0.04)
        if bar >= 4:
            s.chord('strings', b, [tri[0] + 12, tri[1] + 12, tri[2] + 12, tri[0] + 24], 4.1, 0.4 + 0.04 * (bar - 4))
    school_tune = [('C5', 2), ('A4', 1), ('C5', 1), ('F5', 2), ('E5', 1), ('D5', 1), ('D5', 2), ('C5', 1), ('Bb4', 1),
                   ('C5', 4), ('A4', 2), ('C5', 1), ('F5', 1), ('A5', 2), ('G5', 1), ('E5', 1), ('D5', 2), ('F5', 1),
                   ('E5', 1), ('C5', 4), ('D5', 2), ('F5', 2), ('Bb4', 2), ('D5', 2), ('C5', 2), ('E5', 2), ('F5', 4)]
    melody(s, 'piano', 0, school_tune, 0.5)
    melody(s, 'violin', 16, school_tune[10:], 0.45)  # doubles the tune from bar 5
    return s.render({'piano': 1.0, 'strings': 0.36, 'violin': 0.32}, reverb_mix=0.34)


PIECES = dict(title=piece_title, school=piece_school, military=piece_military,
              office=piece_office, home=piece_home, finale=piece_finale)


def write_wav(path, samples):
    pcm = np.clip(np.round(samples * 32767), -32767, 32767).astype('<i2')
    with wave.open(str(path), 'wb') as f:
        f.setparams((1, 2, SR, pcm.size, 'NONE', 'not compressed'))
        f.writeframes(pcm.tobytes())
    rms = 20 * math.log10(max(np.sqrt(np.mean(samples ** 2)), 1e-9))
    peak = 20 * math.log10(max(np.max(np.abs(samples)), 1e-9))
    seam = abs(int(pcm[0]) - int(pcm[-1]))
    typical = int(np.median(np.abs(np.diff(pcm.astype(np.int32)))))
    print(f"{path.name}: {pcm.size / SR:.1f}s RMS {rms:.1f} dBFS peak {peak:.1f} dBFS seam {seam} (typical step {typical})")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--output', required=True, type=Path)
    parser.add_argument('--only', default='')
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    wanted = [x for x in args.only.split(',') if x] or list(PIECES)
    for name in wanted:
        write_wav(args.output / f'{name}.wav', PIECES[name]())


if __name__ == '__main__':
    main()

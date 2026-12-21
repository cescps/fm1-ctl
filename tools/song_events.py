"""MIDI -> text events 'ms status d1 d2' on stdout (for tests/host/song_render.c)."""
import sys, mido
t = 0
for m in mido.MidiFile(sys.argv[1]):
    t += m.time
    if m.is_meta or m.type == 'sysex': continue
    b = m.bytes() + [0]
    print(round(t * 1000), b[0], b[1], b[2])

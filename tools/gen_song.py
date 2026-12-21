"""A MIDI file -> app/song_data.h, the song the FM-1 plays by itself: gen_song.py SONG.mid TITLE > app/song_data.h"""
import sys, mido
t = 0; last = 0; ev = []
for m in mido.MidiFile(sys.argv[1]):
    t += m.time
    if m.is_meta or m.type in ('sysex', 'clock', 'active_sensing'): continue
    b = (m.bytes() + [0])[:3]; ms = round(t * 1000)
    while ms - last > 65535: ev.append((65535, 0xB0, 3, 0)); last += 65535     # (CC 3: undefined, does nothing)
    ev.append((ms - last, *b)); last = ms
print("/* made by tools/gen_song.py */")
print(f'#define SONG_TITLE "{sys.argv[2]}"\n#define SONG_MS {last}u\n#define SONG_N {len(ev)}u')
print("static const song_ev_t SONG[SONG_N] = {")
for i in range(0, len(ev), 6): print("    " + " ".join("{%d,%d,%d,%d}," % e for e in ev[i:i+6]))
print("};")

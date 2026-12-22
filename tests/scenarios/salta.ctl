# the page's PLAY from a place (link.c): the song goes on from there, with its notes to come, and back
songs 6
wait 2000
sysex F0 7D 46 4D 01 F7
wait 50
sysex F0 7D 46 4D 03 02 00 03 54 60 F7
wait 1500
expect song 1
expect song_n 2
expect song_s 61
expect song_ok 1
expect roll >0
expect voices >0
sysex F0 7D 46 4D 03 02 00 00 27 08 F7
wait 500
expect song_s 5
expect song_ok 1
# past the end: from the start
sysex F0 7D 46 4D 03 02 7F 7F 7F 7F F7
wait 500
expect song 1
expect song_s 0
sysex F0 7D 46 4D 03 02 F7
wait 500
expect song_s 0
expect song 1

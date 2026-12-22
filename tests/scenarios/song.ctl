# the built-in songs: on the Sound page SELECT (and KNOB 4) chooses one and PLAY starts it, on its own 16 channels (the
# keys keep their sound); PLAY again, or REC (panic), stops it. PLAY elsewhere still starts the sequencer.
songs 6
tap EDIT
expect view 4
expect song 0
expect song_n 0
shot llista.png
tap PLAY
expect song 1
expect playing 0
wait 3000
expect voices >0
expect song_s >1
expect song_ok 1
shot song.png
# the keys on top of it, with their own sound: the song's programs don't change channel 1's
expect synth_program 0
tapkey 0
expect_out USB 90 35 64
wait 200
expect synth_program 0
# another one while it plays: it starts when the choice settles
turn SELECT 1
turn SELECT 1
expect song_n 2
wait 600
expect song 1
expect song_n 2
expect song_s 0
tap PLAY
expect song 0
wait 1500
expect voices 0
turn SELECT -1
expect song_n 1
spin K4 -5
expect song_n 0
tap PLAY
expect song 1
wait 500
tap REC
expect song 0
tap HOME
tap PLAY
expect playing 1
expect song 0
tap PLAY
expect playing 0
# the choice is kept
tap EDIT
turn SELECT 1
turn SELECT 1
turn SELECT 1
wait 50
expect song_n 3
tap SAVE
reboot
expect song_n 3

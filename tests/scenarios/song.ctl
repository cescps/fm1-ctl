# the built-in song: PLAY on the Sound page starts it, on its own 16 channels (the keys keep their sound); PLAY
# again, or REC (panic), stops it. PLAY elsewhere still starts the sequencer.
tap EDIT
expect view 4
expect song 0
tap PLAY
expect song 1
expect playing 0
wait 3000
expect voices >0
expect song_s >1
shot song.png
# the keys on top of it, with their own sound: the song's programs don't change channel 1's
expect synth_program 0
tapkey 0
expect_out USB 90 35 64
wait 200
expect synth_program 0
tap PLAY
expect song 0
wait 1500
expect voices 0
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

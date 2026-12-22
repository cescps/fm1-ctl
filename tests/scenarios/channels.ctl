# the channels come ready: each with its sound, level and octave, and each keeps what is changed on it, also over a restart
wait 300
expect program 0
expect octave 0
expect val3 100
spin ALGO 1
wait 50
shot canal2.png
expect chan 1
expect program 33
expect synth_program 33
expect octave -1
expect val3 91
spin PRESET 1
tap OCT+
spin K4 -5
wait 50
expect program 34
expect octave 0
spin ALGO -1
wait 50
expect program 0
expect synth_program 0
expect octave 0
expect val3 100
spin ALGO 9
wait 50
expect chan 9
expect octave -2
tapkey 7
expect_out USB 99 24 64
spin ALGO 6
wait 50
expect chan 15
expect program 38
tap SAVE
reboot
wait 300
expect chan 15
expect synth_program 38
spin ALGO -14
wait 50
expect chan 1
expect program 34
expect octave 0
wait 1500
shot toca2.png
# settings saved before 0.10: the tempo and the channel stay, the channels get their sounds
spin PRESET 3
tap GLO
spin K1 5
tap HOME
expect program 37
legacy_project
reboot
wait 300
expect tempo 125
expect chan 1
expect program 33
expect synth_program 33
expect octave -1
expect val3 91

# the page edits the kept songs: another order (ORDER), another name (NAME), one gone (DROP); an edit sent twice is done once
songs 4
wait 2000
tap EDIT
expect kept 4
turn SELECT 1
expect song_n 1
sysex F0 7D 46 4D 01 F7
wait 50
# the last one first: the song chosen stays chosen
sysex F0 7D 46 4D 0C 05 03 00 01 02 F7
wait 100
expect_sysex F0 7D 46 4D 0C 00 00 05 F7
expect song_n 2
sysex F0 7D 46 4D 0C 05 03 00 01 02 F7
wait 100
expect song_n 2
sysex F0 7D 46 4D 0B 02 06 4E 6F 75 00 4A 6F F7
wait 1700
expect_sysex F0 7D 46 4D 0B 00 00 02 F7
shot nom.png
sysex F0 7D 46 4D 09 00 07 F7
wait 60
sysex F0 7D 46 4D 09 00 07 F7
wait 60
expect kept 3
expect song_n 1
reboot
expect kept 3
wait 200
tap EDIT
tap EDIT
wait 100
shot espai.png
sysex F0 7D 46 4D 09 00 08 F7
wait 60
sysex F0 7D 46 4D 09 00 09 F7
wait 60
sysex F0 7D 46 4D 09 00 0A F7
wait 60
expect kept 0
tap PLAY
expect song 0
wait 2500
tap EDIT
wait 100
shot cap.png

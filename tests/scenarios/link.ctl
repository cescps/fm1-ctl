# the web page's link (app/link.c)
songs 6
wait 2000
sysex F0 7D 46 4D 01 F7
wait 50
sysex_out
sysex F0 7D 46 4D 04 F7
master 4092
wait 400
expect_sysex F0 7D 46 4D 05 64 00 00 00 00 00 00 00 F7
sysex F0 7D 46 4D 03 02 F7
wait 100
expect song 1
expect song_n 2
expect_sysex F0 7D 46 4D 05 64 00 02 01 00 00 01 05 F7
sysex F0 7D 46 4D 04 F7
wait 50
expect song 0
sysex F0 7D 46 4D 03 7F F7
wait 50
expect song 0

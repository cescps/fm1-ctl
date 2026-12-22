# Storage (EDIT again on Sound): the kept songs, how much room is left; SELECT one, PLAY it, SAVE held deletes it
wait 2000
tap EDIT
expect store_pg 0
tap EDIT
expect store_pg 1
expect kept 0
shot buit.png
turn SELECT 1
expect song_n 0
tap PLAY
expect song 0
sysex f0 7d 46 4d 06 00 04 27 00 05 51 58 50 72 6f 76 61 20 01 43 01 29 00 41 72 74 69 73 74 61 f7
wait 60
sysex f0 7d 46 4d 07 00 00 1b 3d 13 31 0f 53 40 10 31 05 57 14 20 51 52 42 00 4d 71 42 3a 41 22 5f 52 14 4b 67 2b 0a 2e 0a 40 0e 28 48 48 24 28 66 3d 0e 29 2c 78 2e 00 26 41 01 06 19 2a 3a 17 79 6a 21 79 09 7c 33 18 4f 15 1b 38 71 25 07 7c 20 3c 51 64 32 72 4c 3c 7d 7d 73 66 1f 7b 79 48 2d 78 1e 7c 75 2b 07 67 0e 75 63 67 67 56 31 7d 5e 7e 1d 5b 67 0f 76 5f 32 69 54 0b 57 44 72 61 0a 2c 1e 21 14 19 2b 0e 65 47 1e 4f 0a 44 4f 5d 51 0f 57 53 57 16 1e 59 5a 4a 2d 04 3a 4a 1f 5b 51 25 5c 7a 54 42 40 0f 2f 4d 6f 68 74 2a 08 74 1c 02 3f 31 14 70 29 70 0a 05 1c 7a 38 08 38 2b 6a 5a 00 17 6d 60 48 27 00 60 0c 53 0b 5d 4e 01 4c 15 3f 75 0a 04 10 21 20 08 5d 5f 04 48 19 20 11 29 37 07 25 27 18 10 48 40 3c 27 6b 1d 00 52 0e 46 08 48 09 67 32 28 19 78 08 20 3d 7a 63 77 74 12 73 02 78 66 7d 06 12 35 2e 2f 19 31 03 05 36 17 41 26 03 09 7d 7d 42 7a 1b 38 4e 09 54 07 44 43 00 50 06 29 2c 25 68 08 49 04 47 03 4b 64 4c 4c 4f 49 2c 54 5e 37 5a 51 37 64 2b 56 0a 58 5a 0c 58 2c 29 44 6a 46 51 3a 2a 0a 60 06 52 04 22 25 18 2d 3d 41 71 3b 4f 53 39 5b 3e 03 75 4b 2d 55 6d 33 58 2e 35 54 71 78 25 21 02 6e 39 4c 38 0a 18 0a 43 60 7a 50 3c 7f 53 31 2b 5e 5d 1c 09 21 7c 30 48 79 61 65 6d 5c 2a 5b 6a 57 3b 70 45 7a 79 3a 20 3f 00 58 62 55 3b 1a 7b 4b 1a 2e 29 37 3f 02 72 55 7e 49 3e 3b 46 0c 14 3f 31 4a 09 41 43 4c 78 0d 13 2e 1a 4d 64 4f 0d 5d 07 1e 38 75 05 23 39 46 3f 6b 7c 17 0b 29 1a 38 1b 2d 79 50 5b 74 65 0a 63 29 69 0e 29 34 27 79 33 03 5e 0b 22 5f 12 20 25 22 2e 76 7f 5c 5b 73 0a 5c 6a 05 14 46 4a 1e 30 5e 76 24 78 51 0d 7c 7c 53 78 41 0a 67 0e 1b 4f 2a 63 f7
wait 60
sysex f0 7d 46 4d 07 00 01 59 15 77 7a 63 2d 39 6d 76 19 2f 63 5f 75 1e 71 09 34 32 5e 49 24 02 24 6b 14 0a 49 7d 55 2f 19 68 1c 36 5e 3a 6b 3c 2c 43 76 2a 7d 4f 25 56 6d 48 55 67 77 53 7e 23 56 26 0e 45 74 3f 50 14 7f 79 22 58 37 5e 49 1f 0c 13 17 6e 1a 2f 2b 19 6f 34 04 59 5f 53 72 5c 33 7c 5e 76 0b 71 34 09 71 51 24 6e 3c 4e 01 6c 0d 18 47 38 52 0c 27 7f 67 07 3c 7b 3f 7e 03 f7
wait 60
sysex f0 7d 46 4d 08 06 48 7b 31 24 f7
wait 60
sysex f0 7d 46 4d 06 00 04 27 00 05 51 58 53 65 67 6f 6e 61 00 41 72 74 69 73 74 61 f7
wait 60
sysex f0 7d 46 4d 07 00 00 1b 3d 13 31 0f 53 40 10 31 05 57 14 20 51 52 42 00 4d 71 42 3a 41 22 5f 52 14 4b 67 2b 0a 2e 0a 40 0e 28 48 48 24 28 66 3d 0e 29 2c 78 2e 00 26 41 01 06 19 2a 3a 17 79 6a 21 79 09 7c 33 18 4f 15 1b 38 71 25 07 7c 20 3c 51 64 32 72 4c 3c 7d 7d 73 66 1f 7b 79 48 2d 78 1e 7c 75 2b 07 67 0e 75 63 67 67 56 31 7d 5e 7e 1d 5b 67 0f 76 5f 32 69 54 0b 57 44 72 61 0a 2c 1e 21 14 19 2b 0e 65 47 1e 4f 0a 44 4f 5d 51 0f 57 53 57 16 1e 59 5a 4a 2d 04 3a 4a 1f 5b 51 25 5c 7a 54 42 40 0f 2f 4d 6f 68 74 2a 08 74 1c 02 3f 31 14 70 29 70 0a 05 1c 7a 38 08 38 2b 6a 5a 00 17 6d 60 48 27 00 60 0c 53 0b 5d 4e 01 4c 15 3f 75 0a 04 10 21 20 08 5d 5f 04 48 19 20 11 29 37 07 25 27 18 10 48 40 3c 27 6b 1d 00 52 0e 46 08 48 09 67 32 28 19 78 08 20 3d 7a 63 77 74 12 73 02 78 66 7d 06 12 35 2e 2f 19 31 03 05 36 17 41 26 03 09 7d 7d 42 7a 1b 38 4e 09 54 07 44 43 00 50 06 29 2c 25 68 08 49 04 47 03 4b 64 4c 4c 4f 49 2c 54 5e 37 5a 51 37 64 2b 56 0a 58 5a 0c 58 2c 29 44 6a 46 51 3a 2a 0a 60 06 52 04 22 25 18 2d 3d 41 71 3b 4f 53 39 5b 3e 03 75 4b 2d 55 6d 33 58 2e 35 54 71 78 25 21 02 6e 39 4c 38 0a 18 0a 43 60 7a 50 3c 7f 53 31 2b 5e 5d 1c 09 21 7c 30 48 79 61 65 6d 5c 2a 5b 6a 57 3b 70 45 7a 79 3a 20 3f 00 58 62 55 3b 1a 7b 4b 1a 2e 29 37 3f 02 72 55 7e 49 3e 3b 46 0c 14 3f 31 4a 09 41 43 4c 78 0d 13 2e 1a 4d 64 4f 0d 5d 07 1e 38 75 05 23 39 46 3f 6b 7c 17 0b 29 1a 38 1b 2d 79 50 5b 74 65 0a 63 29 69 0e 29 34 27 79 33 03 5e 0b 22 5f 12 20 25 22 2e 76 7f 5c 5b 73 0a 5c 6a 05 14 46 4a 1e 30 5e 76 24 78 51 0d 7c 7c 53 78 41 0a 67 0e 1b 4f 2a 63 f7
wait 60
sysex f0 7d 46 4d 07 00 01 59 15 77 7a 63 2d 39 6d 76 19 2f 63 5f 75 1e 71 09 34 32 5e 49 24 02 24 6b 14 0a 49 7d 55 2f 19 68 1c 36 5e 3a 6b 3c 2c 43 76 2a 7d 4f 25 56 6d 48 55 67 77 53 7e 23 56 26 0e 45 74 3f 50 14 7f 79 22 58 37 5e 49 1f 0c 13 17 6e 1a 2f 2b 19 6f 34 04 59 5f 53 72 5c 33 7c 5e 76 0b 71 34 09 71 51 24 6e 3c 4e 01 6c 0d 18 47 38 52 0c 27 7f 67 07 3c 7b 3f 7e 03 f7
wait 60
sysex f0 7d 46 4d 08 06 48 7b 31 24 f7
wait 60
expect kept 2
wait 2500
shot espai.png
turn SELECT -1
expect song_n 22
turn SELECT -1
expect song_n 22
tap PLAY
wait 2500
expect song 1
shot sona.png
# a tap of SAVE deletes nothing; held it does, and what plays stops
tap SAVE
wait 1500
expect kept 2
press SAVE
wait 700
shot esborrant.png
expect kept 2
wait 600
expect kept 1
expect song 0
wait 1500
expect kept 1
release SAVE
expect song_n 22
wait 2000
tap EDIT
expect store_pg 0
shot so.png
reboot
expect kept 1
# on Sound's first page SAVE held is only a save
tap EDIT
press SAVE
wait 1500
release SAVE
expect kept 1
tap EDIT
press SAVE
wait 1200
release SAVE
expect kept 0
expect song_n 21

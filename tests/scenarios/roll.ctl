# a song's notes fall onto the keyboard while it plays (Play and Sound): all of them, or a part (KNOB 2) on the keys' lights
songs 8
wait 1500
tap EDIT
turn SELECT 7
wait 50
tap PLAY
wait 3000
expect roll >0
expect parts >0
expect lit >0
shot tot.png
turn K2 1
wait 100
expect part 1
shot veu.png
tap HOME
wait 100
expect roll >0
tap PLAY
wait 200
expect song 0
expect lit 0
expect roll 0

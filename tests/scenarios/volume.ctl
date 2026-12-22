# MASTER as a number: 0..100 on the top bar, large as it turns
wait 2000
expect vol 51
shot toca.png
master 2580
wait 300
expect vol 64
shot gira.png
wait 1500
master 4092
wait 300
expect vol 100
master 0
wait 300
expect vol 0
shot zero.png
# a turn too small for the noise: nothing
master 2000
wait 1800
expect vol 50
master 2012
wait 300
expect vol 50
tap EDIT
wait 1500
shot so.png
# a screen reader hears it
listen
wait 300
master 3000
wait 800
said Volume 75

# The web page over Bluetooth (app/blesx.c): its HELLO is answered there and not over USB, then the screen's text and
# link.c's state go there too; a page over USB is answered over USB; 5 s without a HELLO and nothing more is sent
wait 2500
expect ble 2
ble connect
wait 50
out
ble_sysex F07D53520101F7
wait 60
# F0 7D 53, 52 01 01: the HELLO; then the page: 52 10 (SAY)
expect_out BLE F0 7D 53
expect_out BLE 52 01 01
expect_out BLE 52 10 01
expect_no_out USB F0 7D 53
unsaid Play page
out
spin SELECT 1
wait 300
expect_out BLE 52 10 01
unsaid Play page
spin SELECT -1
wait 300
# notes still go by
out
midi BLE 90 40 60
wait 20
expect_out USB 90 40 60
# link.c: HELLO (1), then STATE (5)
out
ble_sysex F07D464D01F7
wait 60
expect_out BLE 4D 01 04
expect_out BLE F0 7D 46
# over USB: answered there only
wait 6000
out
sysex F0 7D 46 4D 01 F7
wait 60
expect_no_out BLE F0 7D 46
listen
wait 100
said Play page
expect_no_out BLE F0 7D 53
# the screens
tap GLO
wait 200
shot ajustos.png
spin SELECT 1
spin SELECT 1
wait 300
shot bt.png
tap HOME
wait 200
shot toca.png

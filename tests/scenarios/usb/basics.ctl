# the build without Bluetooth (--no-ble, FM1B_BLE 0): Bluetooth never starts, its knob and port are hidden; USB and TRS work
wait 1500
expect ble 0
tapkey 7
# PETAL 0.4 (Top Lock): key 7 is C4's white key, alone: one note, at its printed pitch: C3
expect_out USB 90 3C 64
midi TRS 90 3E 50
expect_out USB 90 3E 50
tap GLO
expect view 5
spin K4 1
expect ble 0
wait 50
shot setup.png
tap HOME
wait 50
shot play.png
reboot
wait 1500
expect ble 0

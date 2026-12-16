# PETAL 0.6: the themes (GLO, page 3, KNOB 2): Graphite the default, then Slate, Paper, Midnight, Petal; each
# repaints the screen; the choice survives a restart (saved by itself)
expect theme 0
tap GLO
spin SELECT 1
spin SELECT 1
wait 300
shot theme-setting.png
tap HOME
wait 300
shot theme-graphite.png
tap GLO
spin K2 1
expect theme 1
tap HOME
wait 300
shot theme-slate.png
tap GLO
spin K2 1
expect theme 2
tap HOME
wait 300
shot theme-paper.png
tap GLO
spin K2 1
expect theme 3
tap HOME
wait 300
shot theme-midnight.png
tap GLO
spin K2 1
expect theme 4
tap HOME
wait 300
shot theme-petal.png
tap GLO
spin K2 1
expect theme 4
spin K2 -2
expect theme 2
wait 4500
expect dirty 0
reboot
expect theme 2

#!../src/bltwish

package require Tk
package require BLT

#set cmd "xterm"
set cmd "xclock"
set cmd "xterm"
blt::container .c -width 800 -height 400 
eval blt::bgexec myVar $cmd &
pack .c -fill both -expand yes
.c configure -relief raised -bd 2 
blt::tk::button .b -text "Quit" -command exit
pack .b
update
#.c configure -relief raised -bd 2 -name "Mozilla Firefox"
#.c configure -relief raised -bd 2 -command $cmd



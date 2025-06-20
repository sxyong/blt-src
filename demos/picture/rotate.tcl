#!../src/bltwish

package require Tk
package require BLT

proc GetPaths {} {
    global _app

    set file [file normalize [info script]]
    set _app(program) [info nameofexecutable]
    set dir [file dirname $file]
    set _app(home) $dir
    set _app(root) [file dirname $dir]
    foreach name { images scripts data bitmaps } {
        set _app($name) [file join $_app(root) $name]
    }
}
GetPaths

set file $_app(images)/qv100.t.gif
set src [image create picture -file $file]  
option add *BltTkLabel.background white
. configure -bg white
set count 0
blt::tk::label .footer0 -text orig
blt::tk::label .l0 -image $src
blt::table . \
  0,${count} .l${count} \
  1,${count} .footer${count}
incr count
foreach r { 0 5 10 20 30 45 50 60 65 70 90 110 135 150 180 225 270 315 360 -45 -315 } {
    set dest [image create picture -rotate $r -image $src]
    set text [format "%d%c" $r 0xB0]
    blt::tk::label .footer${count} -text $text
    blt::tk::label .l${count} -image $dest
    blt::table . \
	0,${count} .l${count} \
	1,${count} .footer${count}
    incr count
}



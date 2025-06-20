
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

set img [image create picture -file $_app(images)/blt98.gif]

blt::tk::label .l -image $img
blt::table . \
    0,0 .l -fill both


#$img greyscale $img
$img export ps -file blt98.ps -maxpect -height 4i -width 3i -landscape
$img export pdf -file blt98.pdf -maxpect -height 4i -width 3i -landscape

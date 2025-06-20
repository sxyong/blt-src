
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

set img [image create picture]
label .orig -image [image create picture -file $_app(images)/blt98.gif]

label .copy -image $img
blt::table . \
    0,0 .orig -fill both \
    0,1 .copy -fill both
update idletasks
update
after 2000 {
$img snap .orig -from {0 0 600 600} 
}

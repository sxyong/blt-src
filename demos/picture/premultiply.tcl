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

set i1 [image create picture -file $_app(images)/spinner03.png]
set w [image width $i1]
set h [image height $i1]
set i2 [image create picture -width $w -height $h]
$i2 blank white
$i2 composite $i2 $i1
label .l1 -image $i2
pack .l1

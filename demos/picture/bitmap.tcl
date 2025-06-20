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
$img import xbm  -file $_app(bitmaps)/hobbes.xbm 
#-maskfile $_app(bitmaps)/hobbes_mask.xbm -background yellow

blt::tk::label .l -image $img -bg white
blt::table . \
    0,0 .l -fill both


$img export ps -file bitmap.ps 
$img export pdf -file bitmap.pdf 

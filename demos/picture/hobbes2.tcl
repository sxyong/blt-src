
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

set bm [image create bitmap -file $_app(bitmaps)/hobbes.xbm -maskfile $_app(bitmaps)/hobbes_mask.xbm]
#set bm [image create bitmap -file $_app(bitmaps)/hobbes.xbm]
set im [image create picture -image $bm]

blt::tk::label .l1 -image $bm
blt::tk::label .l2 -image $im
blt::table . \
    0,0 .l1 -fill both \
    1,0 .l2 -fill both
$im export ps -file hobbes2.ps -maxpect -width 3i -height 2i  -foreground black -background #FFE800
$im export pdf -file hobbes2.pdf -maxpect -width 3i -height 2i -foreground black -background #FFE800
$im export png -file hobbes2.png 
puts [$im export png]

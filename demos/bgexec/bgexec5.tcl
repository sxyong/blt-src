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

foreach demo [glob $_app(root)/barchart/*.tcl] {
    blt::bgexec var $_app(program) $demo &
}

button .quit -text "Quit" -command { exit }
blt::table . .quit -fill both 



#!../src/bltwish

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

set myVar "empty"
blt::bgexec var -output myVar -environ "MYVAR myvalue" $_app(program) $_app(scripts)/printenv.tcl 
array set newEnv $myVar
parray newEnv


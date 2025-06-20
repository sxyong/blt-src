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

set fid [open "$_app(root)/README.txt" "r"]
set data [read $fid]
close $fid

regsub -all "\r|\n|\t" $data " " data 
set data [split $data " "]

set count 0
set maxWords 500

foreach word $data {
    if { $word == "" }  {
	continue
    }
    if { $count & 0x1 } {
	puts -nonewline stderr "($word)"
	flush stderr
    } else {
	puts -nonewline stdout "($word)"
	flush stdout
    }
    incr count
    if { ($count % 10) == 0 } {
	puts stdout ""
	puts stderr ""
	flush stdout
	flush stderr
    }
    if { $count > $maxWords } {
	break
    }
    after 1000
}
exit 0


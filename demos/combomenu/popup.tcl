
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

blt::tk::button .quit   -command exit -text "Quit"

blt::combomenu .m  \
    -textvariable myText1  \
    -iconvariable myIcon1 \
    -relief raised \
    -height 1.2i \
    -xscrollbar .m.xs \
    -yscrollbar .m.ys 

blt::tk::scrollbar .m.xs
blt::tk::scrollbar .m.ys

trace variable myText1 "w" ShowResult

foreach file [glob $_app(images)/*.gif] {
    set tail [file tail $file]
    set name [file root $tail]
    set icon [image create picture -width 32 -height 32]
    set src [image create picture -file $file]
    $icon resample $src
    .m add -icon $icon -text $name 
}

proc ShowResult { args } {
    global styledText myText1 myIcon1
    
    $styledText clear
    $styledText append "Press any button to post popup menu\n\n\n" title
    $styledText append  "Popup text is " body
    $styledText append "$myText1\n\n" value
    $styledText append "Popup icon is "  body
    $styledText image append $myIcon1
}

proc Post { x y } {
    blt::popup .m $x $y
}

set styledText [blt::styledtext create]
blt::tk::label .label -styledtext $styledText -bg white -relief sunken -height 10
$styledText style create title -font "Arial 10 bold" -preserve newlines
$styledText style create body -font "Arial 9" -preserve newlines -justify left
$styledText style create value -font "Arial 9 italic" -color red3 -preserve newlines
$styledText append "Press any button to post popup menu" title

bind .label <ButtonPress> { Post %X %Y }

blt::table . \
    0,0 .label -fill both -padx 2 -pady 2 -cspan 2 \
    1,1 .quit -pady 10 



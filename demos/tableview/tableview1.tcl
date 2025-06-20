#!../src/bltwish

package require Tk
package require BLT

proc GetPaths {} {
    global _app

    set file [file normalize [info script]]
    set _app(program) [info nameofexecutable]
    set dir [file dirname $file]
    set dir [file normalize $dir]
    set _app(home) $dir
    set _app(root) [file dirname $dir]
    foreach name { images scripts data bitmaps } {
        set _app($name) [file join $_app(root) $name]
    }
}
GetPaths

set table [blt::datatable create]

$table restore -file $_app(data)/graph4a.tab

#option add *Row.titleJustify center
proc MakeView { top table } {
    set w $top
    if { $top == "." } {
        set top ""
    	set w .
    }
    set view $top.ss.tv
    blt::scrollset $top.ss \
	-window $view \
	-xscrollbar $top.ss.x \
	-yscrollbar $top.ss.y 
    blt::tk::scrollbar $top.ss.x 
    blt::tk::scrollbar $top.ss.y
    
    blt::tableview $view \
	-titles both \
	-selectmode singlecell \
	-increasingicon "" \
	-decreasingicon "" \
	-exportselection 1 \
	-width 4i -height 3i \
	-columnfilters yes 
    
    blt::table $w \
	0,0 $top.ss -fill both
    
    $view style create textbox textbox \
	-editor $view.editor -edit yes
    blt::comboeditor $view.editor  \
	-height { 0 2i }  \
	-yscrollbar $view.editor.ybar \
	-xscrollbar $view.editor.xbar
    blt::tk::scrollbar $view.editor.xbar 
    blt::tk::scrollbar $view.editor.ybar
    
    $view column configure x -style textbox 
    $view configure -table $table 
}
    

MakeView "." $table
set trans [$table dup -transpose]
set top [toplevel .transpose]
MakeView .transpose $trans

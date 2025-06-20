#!../src/bltwish

package require Tk
package require BLT

#
# label1.tcl
#
#	Example of label canvas item. 
#
#	Matches text size of canvas text item on screen.
#	Different in generated PostScript.
#
#	Use scales to rotate the label and scale the canvas.
#	Builds a dialog box for generating PostScript.
#

wm protocol . WM_DELETE_WINDOW {
    destroy .
}

blt::tk::label .title -text "label item for Tk canvas"

canvas .c -bg white -width 800 -height 600

#.c create rectangle 100 100 300 200 -fill lightblue3 -tags "r" -width 0
.c create rectangle "300 175 500 225" \
    -fill "" \
    -outline blue

.c create text 400 200 \
	-anchor c \
        -text "Hello, World" \
	-fill red  \
	-font "Helvetica 11"

.c create line "100 225 700 225" \
    -fill red

.c create line "400 0 400 600" \
    -fill black  
.c create line "100 300 700 300" \
    -fill black

set bg2 [blt::paintbrush create color -color blue -opacity 30]
set id [.c create label 400 300 \
	    -text "Hello, World" \
	    -text "A\n\ABC\nABCDEF" \
	    -text "Hello, World \u279b" \
	    -outline black \
	    -scaletofit 1 \
	    -fill $bg2 \
	    -anchor c \
	    -linewidth 1 \
	    -maxfontsize 0 \
	    -width 150 \
	    -height 100 \
	    -textanchor c \
	    -font "Helvetica 14" \
	    -rotate 0]

.c bind $id <Enter> {
    .c configure -cursor crosshair
}
.c bind $id <Leave> {
    .c configure -cursor ""
}

proc StartMove { x y } {
    global id
    global _move
    set _move(x) $x
    set _move(y) $y
}

proc ContinueMove { x y } {
    global id
    global _move
    set dx [expr $x - $_move(x)]
    set dy [expr $y - $_move(y)]
    .c move $id $dx $dy
    set _move(x) $x
    set _move(y) $y
}

proc FinishMove { x y } {
    ContinueMove $x $y
}

.c bind $id <ButtonPress-1> {
    StartMove %x %y
}
.c bind $id <B1-Motion> {
    ContinueMove %x %y
}
.c bind $id <B1-Motion> {
    FinishMove %x %y
}


proc AdjustRotation { degrees } {
    global id
    
    .c itemconfigure $id -rotate $degrees
}

set currentScale 1.0
proc AdjustScale { pct } {
    global currentScale

    set cx [expr [winfo width .c] / 2]
    set cy [expr [winfo height .c] / 2]

    set scale [expr $pct / 100.0]
    set adjust [expr $scale / $currentScale]
    set currentScale $scale
    .c scale all $cx $cy $adjust $adjust
}

blt::scale .scale \
    -title "Scale %" \
    -orient horizontal \
    -edit 1 \
    -editor .scale.editor \
    -min 0.1 -max 500.0 \
    -command [list AdjustScale]
blt::comboeditor .scale.editor -exportselection yes

.scale set 100.0

blt::scale .rotation \
    -title "Rotation" \
    -orient horizontal \
    -edit 1 \
    -editor .rotatation.editor \
    -min 0 -max 360 \
    -command [list AdjustRotation]

blt::comboeditor .rotation.editor -exportselection yes
.rotation configure -editor .rotation.editor

blt::tk::button .print \
    -text "Print" \
    -command {
	BuildPrintDialog .c
    }	
blt::tk::button .quit \
    -text "Quit" \
    -command {
	exit 0
    }	
blt::table . \
    0,0 .title -cspan 2 \
    1,0 .c -fill both -cspan 2 \
    2,0 .scale -fill x -cspan 2 \
    3,0 .rotation -fill x -cspan 2 \
    4,0 .print \
    4,1 .quit 
blt::table configure . r4 -pady 2m

set x2 [expr [winfo reqwidth .c] - 10]
set y2 [expr [winfo reqheight .c] - 10]
.c configure -scrollregion [list 0 0  $x2 $y2]

bind .c  <KeyPress-Up>  {
    set cx [expr [winfo width .c] / 2]
    set cy [expr [winfo height .c] / 2]
    .c scale all $cx $cy 1.1 1.1
}
bind .c  <KeyPress-Down>  {
    set cx [expr [winfo width .c] / 2]
    set cy [expr [winfo height .c] / 2]
    .c scale all $cx $cy 0.9 0.9
}

focus .c

bind .c <Control-KeyPress-p> {
    BuildPrintDialog %W
}


proc BuildPrintDialog { c } {
    set top $c.top
    toplevel $top
    global psValues
    
    # Default Postscript values
    array set psValues [subst {
	$c,pagewidth		8.5i
	$c,pageheight		11i
	$c,rotate		0
	$c,width		[winfo width $c]
	$c,height		[winfo height $c]
	$c,colormode		color
	$c,file			out.ps
    }]
    
    set row 1
    set col 0
    option add *$top.font "Courier 10"
    blt::tk::label $top.title \
	-text "Postscript Options" \
	-font "Sans 11"
    blt::table $top $top.title \
	-cspan 7 \
	-pady { 0 4 }
    foreach bool { rotate } {
	set w $top.$bool-label
	blt::tk::label $w \
	    -text "-$bool"
	blt::table $top $row,$col $w -anchor e -pady { 2 0 } -padx { 0 4 }
	set w $top.$bool-yes
	blt::tk::radiobutton $w \
	    -text "yes" \
	    -variable psValues($c,$bool) \
	    -value 1
	blt::table $top $row,$col+1 $w -anchor w
	set w $top.$bool-no
	blt::tk::radiobutton $w \
	    -text "no" \
	    -variable psValues($c,$bool) \
	    -value 0 
	blt::table $top $row,$col+2 $w -anchor w
	incr row
    }
    blt::tk::label $top.modes \
	-text "-colormode"
    blt::table $top $row,0 $top.modes -anchor e  -pady { 2 0 } -padx { 0 4 }
    set col 1
    foreach m { color greyscale } {
	set w $top.$m
	blt::tk::radiobutton $w \
	    -text $m \
	    -variable psValues($c,colormode) \
	    -value $m
	blt::table $top $row,$col $w -anchor w
	incr col
    }
    set row 1
    blt::tk::frame $top.sep \
	-width 2 \
	-bd 1 \
	-relief sunken
    blt::table $top $row,3 $top.sep -fill y -rspan 6
    set col 4
    foreach value { pagewidth pageheight width height } {
	set w $top.$value-label
	blt::tk::label $w \
	    -text "-$value"
	blt::table $top $row,$col $w -anchor e  -pady { 2 0 } -padx { 0 4 }
	set w $top.$value-entry
	blt::comboentry $w \
	    -textvariable psValues($c,$value) \
	    -width 1.0i \
	    -hidearrow 1
	blt::table $top $row,$col+1 $w -cspan 2 -anchor w -padx 8
	incr row
    }
    set w $top.file-l
    blt::tk::label \
	$w -text "File"
    blt::table $top $row,0 $w -anchor e  -pady { 2 0 } -padx { 0 4 }
    set w $top.file-e
    blt::comboentry $w \
	-textvariable psValues($c,file) \
	-width 1.0i \
	-hidearrow 1
    blt::table $top $row,1 $w -cspan 2 -anchor w -padx 8 -fill x
    incr row
    
    blt::tk::button $top.cancel \
	-text "Cancel" \
	-command "destroy $top"
    blt::table $top $row,0 $top.cancel -pady 0.125 -cspan 3
    blt::tk::button $top.print \
	-text "Print" \
	-command [subst {
	    blt::Print $c
	    focus $c
	    destroy $top
	}]
    blt::table $top $row,4 $top.print -pady 0.125i -cspan 2 
    bind $top.print <KeyPress-Return>  [list $top.print invoke]
    blt::grab push $top
    focus $top.print
}


proc blt::Print { c } {
    global id
    
    set f [open "out.svg" "w"]
    puts stderr bbox=[.c bbox all]
    puts stderr x1=[.c canvasx 0]
    puts stderr y1=[.c canvasy 0]
    puts stderr x2=[.c canvasx [winfo width .c]]
    puts stderr y2=[.c canvasy [winfo height .c]]
    puts stderr bbox=[.c bbox $id]
    set w [winfo width .c]
    set h [winfo height .c]
    puts $f {<?xml version="1.0" encoding="UTF-8"?>}
    puts $f {<!DOCTYPE svg PUBLIC "-//W3C//DTD SVG 1.1//EN"
	"http://www.w3.org/Graphics/SVG/1.1/DTD/svg11.dtd">}
    puts $f {<svg }
    puts $f {  xmlns="http://www.w3.org/2000/svg"}
    puts $f {  version="1.1"}
    puts $f "  width=\"$w\" height=\"$h\">"
    foreach id [.c find all] {
	puts "id=$id, type=[.c type $id]"
	if { [.c type $id] == "label" } {
	    puts $f [$c coords $id -svg]
	}
    }
    puts $f "</svg>"
    close $f
    lappend cmd $c postscript
    global psValues
    foreach var [lsort -dictionary [array names psValues $c,f*]] {
	set names [split $var ,]
	set name [lindex $names 1]
	lappend cmd -$name $psValues($var)
    }
    eval $cmd
    flush stdout
}


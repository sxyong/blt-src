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

source $_app(scripts)/stipples.tcl
set visual [winfo screenvisual .]

if { [file isdirectory ../library] } {
    set blt_library ../library
}

if { 0 && [catch { package require Itk} ] == 0 }  {
    source $blt_library/bltPrintGraph.tcl
    proc PrintDialog { graph } {
	if { [winfo exists .p1] } {
	    return
	}
	toplevel .p1
	wm withdraw .p1
	blt::PrintGraph .p1.print $graph
	pack .p1.print -fill both -expand yes 
	update idletasks
	update
	set sw [winfo screenwidth .]
	set sh [winfo screenheight .]
	set w [winfo reqwidth .p1]
	set h [winfo reqheight .p1]
	set x [expr ($sw - $w)/2]
	set y [expr ($sh - $h)/2]
	wm geometry .p1 +$x+$y
	wm deiconify .p1
	after 10 {
	    if 1 {
	      .p1.print print $graph
	    }
	    destroy .p1
	}
    }
}

if { $visual != "staticgray" && $visual != "grayscale" } {
    option add *Graph3.Button.Background	red
    option add *TextMarker.Foreground	black
    option add *TextMarker.Background	yellow
    option add *LineMarker.Foreground	black
    option add *LineMarker.Background	yellow
    option add *PolyMarker.Fill		yellow2
    option add *PolyMarker.Outline	""
    option add *PolyMarker.Stipple	fdiagonal1
}

option add *PostScript.decorations 1
option add *Text.font			{ "Serif" 12 }
option add *header.font			{ "Serif" 12 }
option add *footer.font			{ "Serif" 12 }
option add *HighlightThickness		0
option add *plotBorderWidth 		0
option add *plotPadX 			0
option add *plotPadY 			0
set graph [blt::graph .g]

proc FormatAxisLabel {graph x} {
     return "[expr int($x)]\260"
}

set configOptions [subst {
    Axis.Hide			no
    Axis.Limits			"%g"
    BorderWidth			1
    Element.Pixels		1m
    Element.ScaleSymbols	yes
    Legend.ActiveBorderWidth	2
    Legend.ActiveRelief		raised
    Legend.Anchor		ne
    Legend.BorderWidth		0
    Legend.Position		plotarea
    Relief			sunken
    Title			"Sine and Cosine Functions" 
    x.Command			[namespace current]::FormatAxisLabel
    x.StepSize			90 
    x.Subdivisions		0 
    x.Title			"X" 
    y.Color			purple2
    y.Loose			no
    y.Title			"Y" 
    y.rotate			90 
    y2.color			magenta3
}]

set resName [string trimleft $graph .]
foreach { option value } $configOptions {
    option add *$resName.$option $value
}

$graph configure -leftvar changed

set tcl_precision 15
set pi1_2 [expr 3.14159265358979323846/180.0]

foreach name { x sinX cosX } {
    blt::vector create $name -variable ""
}
x seq -360 360 10
sinX expr { sin(x*$pi1_2) }
cosX expr { cos(x*$pi1_2) }

$graph element create \
    -label "sin(x)" \
    -fill lightshadow \
    -outline darkshadow \
    -x x \
    -y sinX \
    -symbol circle

$graph element create \
    -label "cos(x)" \
    -fill lightshadow \
    -outline darkshadow \
    -x x \
    -y cosX \
    -symbol circle

Blt_ZoomStack $graph
Blt_Crosshairs $graph
Blt_ActiveLegend $graph
Blt_ClosestPoint $graph
Blt_PrintKey $graph

set img [image create picture]
$img import xbm -file $_app(bitmaps)/greenback.xbm 

$graph marker create image \
    -name bg \
    -anchor c \
    -coords " 0 0 " \
    -coords "-260 -1 260 1" \
    -image $img \
    -under no \
    -rotate 45 

set text {
This is an example of an image marker using a bitmap.  Try
zooming in on a region by clicking the left button, moving
the pointer, and clicking again.  Notice that the bitmap
scales too. To restore the last view, click on the right
button.  
}
blt::htext .header -text $text

blt::htext .footer -text {Hit the %%
    set im [image create picture -file $_app(images)/stopsign.gif]
    blt::tk::button $htext(widget).quit -image $im -command { exit }
    $htext(widget) append $htext(widget).quit 
%% button when you've seen enough. %%
    blt::tk::label $htext(widget).logo -bitmap BLT
    $htext(widget) append $htext(widget).logo 
%%}

blt::table . \
    .header 0,0 -fill x -padx 4 -pady 4\
    $graph 1,0 -fill both  \
    .footer 2,0 -fill x -padx 4 -pady 4

blt::table configure . r0 r2 -resize none

source $_app(scripts)/ps.tcl

$graph marker create text \
    -name texttest \
    -coords "0 0" \
    -font "Arial 12 Bold" \
    -text "This\nis\na\npgqy Test" \
    -rotate -45 \
    -fg black

bind $graph <Shift-ButtonPress-1> { 
    MakePsLayout $graph
}

if 0 {
bind $graph <Control-KeyPress-p> {
  PrintDialog %W
}
}

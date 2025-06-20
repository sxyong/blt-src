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

#
# graph4.tcl
#
#	Example of line plot with many traces.  In this case its the
#	voltages of the analog signals from a device "s27".
#
#	Imports a CSV file into a datatable. The graph uses the datatable
#	as its data source.
#
#	Zooming added. Symbols scale with zoom magnification.
#
#	Elements use "auto" color to automatically pick colors. The color
#	"darkshadow" is used for the outline color.
#
#	Active legend. When passing over an entry, disables all the other
#	elements. Uses tag "all" to configure all elements.
#
#	Creates snapshots of the graph in 3 different ways:
#         1. The -window option with picture image.
#	  2. The snap operation of the picture image.
#	  3. The snap operation of the graph.
#

set tcl_precision 15 

set graph .graph

option add *default			normal

option add *Text.font			"{Times New Roman} 12"
option add *Text.borderWidth		0

option add *BltGraph.relief		raised
option add *BltGraph.borderWidth	0
option add *BltGraph.highlightThickness	0
option add *BltGraph.height		4i
option add *BltGraph.width		6i
option add *BltGraph.plotBackground	black
option add *BltGraph.halo		0

option add *BltGraph.title		"s27.out"
option add *BltGraph.font		"{Sans} 10"

option add *Axis.titleFont		"{Sans} 8"
option add *x.title			"Time"
option add *y.title			"Voltage"

option add *Crosshairs.Color		white

option add *activeLine.Fill		navyblue
option add *activeLine.LineWidth	2
option add *Element.ScaleSymbols	yes
option add *Element.Smooth		natural
option add *Element.DisabledColor       gray40

option add *Symbol			circle
option add *Element.LineWidth		1
option add *Pen.LineWidth		1
option add *Pixels			1

option add *Grid.color			grey50
option add *Grid.dashes			"2 4"
option add *Grid.hide			no

option add *Legend.ActiveRelief		sunken
option add *Legend.Position		right
option add *Legend.Relief		flat
option add *Legend.Pad			0
option add *Legend.hide			no

option add *LineMarker.Dashes		5
option add *LineMarker.Foreground	white
option add *bltZoomOutline.outline	yellow

option add *TextMarker.Background	{}
option add *TextMarker.Foreground	white

blt::htext .header -text {\
To zoom in on a region of the graph, simply click once on the left 
mouse button to pick one corner of the area to be zoomed.  Move the 
mouse to the other corner and click again. 
You can click on the camera to see a snapshot of the graph. %%
    set im [image create picture -file $_app(images)/qv100.t.gif]
    blt::tk::button .header.snap -image $im -command { MakeSnapshots } \
			      -relief flat -overrelief raised
    $htext(widget) append $htext(widget).snap 
%%}

blt::graph $graph 

blt::htext .footer -text {Hit the %%
    set im [image create picture -file $_app(images)/stopsign.gif]
    blt::tk::button $htext(widget).quit -image $im -command { exit } \
			      -relief flat -overrelief raised
    $htext(widget) append $htext(widget).quit 
%% button when you've seen enough. %%
    blt::tk::label $htext(widget).logo -bitmap BLT
    $htext(widget) append $htext(widget).logo 
%%}

set table [blt::datatable create]
$table import csv -file $_app(data)/graph4a.csv
if { [$table row isheader 0] } {
    set labels [$table row values 0]
    $table column labels $labels
    $table row delete 0
}
for {set col 1} { $col < [$table numcolumns] } { incr col } {
    set label [$table column label $col]
    .graph element create $label -x [list $table x] -y [list $table $label] \
	-outline darkshadow
}

set unique 0

proc Sharpen { photo } {
    set kernel { -1 -1 -1 -1  16 -1 -1 -1 -1 } 
    #set kernel { 0 -1 0 -1  4.9 -1 0 -1 0 }
    blt::winop convolve $photo $photo $kernel
}

proc MakeSnapshots {} {
    update idletasks
    global unique
    set top ".snapshot[incr unique]"
    set width 400 ;#[winfo width .graph]
    set height 200 ;#[winfo height .graph]
    set filter box
    set gamma 1.0

    set thumb1 [image create picture "$top-thumb1"]
    .graph snap $thumb1 -width $width -height $height -filter $filter -gamma $gamma
    set thumb2 [image create picture "$top-thumb2" -window .graph \
	-width $width -height $height -filter $filter -gamma $gamma]
    set thumb3 [image create picture "$top-thumb3"]
    $thumb3 snap .graph -width $width -height $height -filter $filter -gamma $gamma
    toplevel $top
    wm title $top "Snapshot \#$unique of \"[.graph cget -title]\""
    label $top.l1 -image $thumb1
    label $top.l2 -image $thumb2 
    label $top.l3 -image $thumb3

    button $top.but -text "Dismiss" -command "DestroySnapshot $top"
    blt::table $top \
	0,0 $top.l2 \
	0,1 $top.l1 \
	0,2 $top.l3 \
        1,1 $top.but -pady 4 
    focus $top.but
}

proc DestroySnapshot { win } {
    destroy $win
    foreach imgName [image names] {
	if { [string match $win-* $imgName] } {
	    image delete $imgName
	}
    }
}

blt::table . \
    .header 0,0 -fill x \
    .graph 1,0  -fill both \
    .footer 2,0 -fill x

blt::table configure . r0 r2 -resize none

Blt_ZoomStack $graph
Blt_Crosshairs $graph
Blt_ActiveLegend $graph
Blt_ClosestPoint $graph
Blt_PrintKey $graph

$graph element bind all <Enter> {
    %W legend activate [%W element get current]
}

$graph element bind all <Leave> {
    %W legend deactivate [%W element get current]
}


proc ShowTrace { g args } {
    set elem [$g legend get current]
    $g legend select clearall
    $g legend selection set $elem 
    $g legend selection anchor $elem
}

proc ShowNormal { g args } {
    $g legend select clearall
    $g element configure all -state normal
}
set count 0

proc SelectTrace { g args } {
    global count
    incr count
    set elem [$g legend curselection]
    if { $elem != "" } {
	$g element configure all -state disabled
	$g element configure $elem -state normal
    } else {
	$g element configure all -state normal
    }
}

$graph legend bind all <Enter> [list ShowTrace $graph]
$graph legend bind all <Leave> [list ShowNormal $graph]
$graph legend configure -selectcommand [list SelectTrace $graph]

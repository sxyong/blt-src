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

option add *Axis.loose			true
option add *x.title			X
option add *y.title			Y
option add *Axis*titleFont		{ Arial 9 } widgetDefault
option add *Element.pixels		0.08i
#option add *Element.pixels		0.3i
option add *Element.dashes		1
option add *Element.disabledColor	grey92
option add *Element.smooth		cubic
option add *Legend.padY			0
option add *Button*Font			{ Arial 10 } widgetDefault
option add *Legend*Font			{ Arial 10 } widgetDefault
option add *Legend*Relief		flat
option add *BltGraph.Font		{ Arial 12 } widgetDefault
option add *BltGraph.title		"Symbol Types"
option add *BltGraph.width		6i
option add *BltGraph.height		4i
#option add *BltGraph.plotPadY		.25i
#option add *BltGraph.plotPadX		.25i

set graph .graph

blt::graph $graph -bg white -bd 0 

set img [image create picture hobbes]
$img import xbm  -file $_app(bitmaps)/hobbes.xbm -maskfile $_app(bitmaps)/hobbes_mask.xbm 
	
#   name       symbol type      fill    color
set attributes {
    "arrow"	arrow		
    "circle"	circle	
    "cross"	cross
    "diamond"	diamond	
    "hexagon"   hexagon
    "plus"	plus	
    "scross"	scross	
    "splus"	splus	
    "square"	square	
    "star"	star
    "triangle"	triangle	
    "none"	none	
    "@image"	"@hobbes"
}

set x [blt::vector create]
$x linspace 0 1 20
set count 0
foreach {label symbol } $attributes {
    set y [blt::vector create]
    $y expr sin($x*($count))
    $graph element create line${count} \
	-label $label \
	-symbol $symbol \
	-x $x -y $y  \
	-fill lightshadow  \
	-outline darkshadow 
    $graph element lower line${count}
    incr count
}
set hobbes [expr $count-1]
$graph element configure line${hobbes} \
	-color #FFDD00	\
	-outline black \
	-pixels .1i
$graph pen configure activeLine -symbol none -linewidth 2
blt::tk::button .quit -text Quit -command exit
blt::table . \
  $graph 0,0 -fill both \
  .quit  1,0 
blt::table configure . r1 -resize none -pady 4

Blt_ZoomStack $graph
Blt_Crosshairs $graph
Blt_ActiveLegend $graph
Blt_ClosestPoint $graph
Blt_PrintKey $graph

proc ShowTrace { g args } {
    set entry [$g legend get current]
    $g legend select clearall
    $g legend selection set $entry 
    $g legend selection anchor $entry
}

proc ShowNormal { g args } {
    $g legend select clearall
    $g element configure all -state normal
}
set count 0

proc SelectTrace { g args } {
    global count
    incr count
    set entry [$g legend curselection]
    if { $entry != "" } {
	set elem [$g legend element $entry]
	$g element configure all -state disabled
	$g element configure $elem -state normal
    } else {
	$g element configure all -state normal
    }
}

$graph legend bind all <Enter> [list ShowTrace $graph]
$graph legend bind all <Leave> [list ShowNormal $graph]
$graph legend configure -selectcommand [list SelectTrace $graph]

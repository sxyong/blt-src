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

wm protocol . WM_DELETE_WINDOW {
    destroy .
}

option add *Axis.loose			true
option add *x.title			X
option add *y.title			Y
option add *Axis*titleFont		{ Arial 9 } widgetDefault
option add *Element.pixels		0.05i
#option add *Element.pixels		0.3i
option add *Element.dashes		1
option add *Element.smooth		cubic
option add *Legend.hide			1
option add *LineMarker.under		1
option add *RectangleMarker.under	1
option add *TextMarker.under		1
option add *ImageMarker.under		1
option add *BitmapMarker.under		1
option add *PolygonMarker.under		1
option add *Button*Font			{ Arial 10 } widgetDefault
option add *Legend*Font			{ Arial 10 } widgetDefault
option add *Legend*Relief		flat
option add *BltGraph.Font		{ Arial 12 } widgetDefault
option add *BltGraph.title		"Marker Types"
option add *BltGraph.width		6i
option add *BltGraph.halo		4
option add *BltGraph.height		4i
#option add *BltGraph.plotPadY		.25i
#option add *BltGraph.plotPadX		.25i

set graph .graph

blt::graph $graph -bg white -bd 0 

blt::bitmap define cross3 { 
#define cross3_width 8
#define cross3_height 8
static unsigned char cross3_bits[] = {
   0xff, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01};
}

set img [image create picture hobbes]
$img import xbm  -file $_app(bitmaps)/hobbes.xbm -maskfile $_app(bitmaps)/hobbes_mask.xbm 

image create picture blt98 -file $_app(images)/blt98.gif
image create picture shark -file $_app(bitmaps)/sharky.xbm
	
$graph marker create line \
    -coords { 1 -8 1 8 2.5 0} \
    -name marker1 \
    -arrows both \
    -linewidth 3
$graph marker create line \
    -coords { 1.5 -8 1.5 8 } \
    -name marker2 \
    -arrows first \
    -outline brown \
    -dashes dot 
$graph marker create line \
    -coords { 2 -8 2 8 } \
    -name marker3 \
    -arrows last \
    -outline brown \
    -fill yellow2 \
    -dashes { 4 4 }
$graph marker create text \
    -coords { 1.5 -9 } \
    -text "line markers" \
    -name title1  \
    -font "Arial 8"  
$graph marker create rectangle \
    -coords { 2.5 2 3.0 -2 } \
    -linewidth 1 \
    -fill "lightblue" \
    -outline green2 \
    -name marker5 
$graph marker create rectangle \
    -coords { 2.5 -4 3.0 -8 } \
    -linewidth 1 \
    -fill "" \
    -stipplecolor "red2" \
    -stipple @$_app(bitmaps)/hobbes.xbm \
    -name marker6 
$graph marker create rectangle \
    -coords { 2.5 4 3.0 8 } \
    -linewidth 2 \
    -dashes {4 4}  \
    -fill "" \
    -name marker7 
$graph marker create text \
    -coords { 3 -9 } \
    -text "rectangle\nmarkers" \
    -name title2  \
    -font "Arial 8"  
$graph marker create text \
    -coords { 3.5 8 } \
    -anchor w \
    -text "Hello, World" \
    -name marker8 \
    -font "Serif 14"  \
    -fg brown
$graph marker create text \
    -coords { 3.5 7 } \
    -anchor w \
    -rotate 180 \
    -text "Hello, World" \
    -name marker9 \
    -font "Serif 14"  \
    -fg brown
$graph marker create text \
    -coords { 3.5 0 } \
    -text "Rotated Text" \
    -name marker10  \
    -rotate 90 \
    -font "Arial 12 bold"  \
    -fg brown2
$graph marker create text \
    -coords { 4 9.25 } \
    -text "text markers" \
    -name title3  \
    -font "Arial 8"  
$graph marker create image \
    -coords { 5 1 } \
    -name marker11 \
    -image shark
$graph marker create image \
    -coords { 3.5 -5 4.0 -8 } \
    -name marker12 \
    -image blt98
$graph marker create image \
    -coords { 4.25 -5.5 5.25 -7.5 } \
    -rotate 90 \
    -name marker13 \
    -image blt98
$graph marker create image \
    -coords { 5.5 -5 6.5 -8 } \
    -rotate 45 \
    -name marker14 \
    -image blt98
$graph marker create text \
    -coords { 4.75 -9 } \
    -text "image markers" \
    -name title4  \
    -font "Arial 8"  
$graph marker create oval \
    -coords { 7.5 -5 8.5 -8 } \
    -fill "lightblue" \
    -outline green2 \
    -linewidth 2 \
    -name marker16 
$graph marker create oval \
    -coords { 7.5 0 8.5 -4 } \
    -fill "" \
    -outline red4 \
    -linewidth 1 \
    -stipplecolor red2 \
    -stipple BLT \
    -name marker17 
$graph marker create oval \
    -coords { 8.5 -1 10 1 } \
    -fill "" \
    -outline green4 \
    -linewidth 2 \
    -name marker18 
$graph marker create text \
    -coords { 8 -9 } \
    -text "oval markers" \
    -name title5  \
    -font "Arial 8"  
set coords {
    7.929050814956855 6.246418338108882 8.676893576222435 6.246418338108882
    8.964525407478428 8.309455587392552 9.194630872483222 6.246418338108882
    9.9424736337488 6.246418338108882 9.367209971236816 4.699140401146131
    9.539789069990412 2.6361031518624642 8.964525407478428 3.839541547277939
    8.331735378715244 2.6361031518624642 8.504314477468839 4.699140401146131
    7.929050814956855 6.246418338108882
}
$graph marker create polygon \
    -coords $coords \
    -fill "lightblue" \
    -outline green2 \
    -linewidth 2 \
    -name marker19 

set coords {
    7.105 4.814 7.114 4.842 7.124 4.871 7.143 4.928 7.191 5.100 7.239 5.301
    7.277 5.444 7.344 5.702 7.373 5.845 7.421 6.046 7.459 6.189 7.498 6.418
    7.536 6.619 7.565 6.762 7.593 6.963 7.603 7.049 7.613 7.106 7.613 7.163
    7.613 7.192 7.613 7.221 7.613 7.278 7.613 7.393 7.622 7.507 7.632 7.679
    7.632 7.765 7.641 7.880 7.641 7.937 7.641 8.052 7.641 8.138 7.641 8.252
    7.641 8.367 7.632 8.481 7.613 8.625 7.603 8.711 7.593 8.825 7.584 8.911
    7.565 9.026 7.555 9.112 7.536 9.255 7.526 9.312 7.507 9.427 7.488 9.542
    7.469 9.599 7.440 9.713 7.421 9.742 7.392 9.799 7.383 9.799 7.344 9.828
    7.315 9.828 7.277 9.828 7.220 9.828 7.191 9.828 7.143 9.799 7.105 9.742
    7.057 9.628 7.018 9.542 6.980 9.427 6.970 9.370 6.951 9.312 6.913 9.198
    6.894 9.140 6.874 9.054 6.855 8.997 6.826 8.854 6.817 8.797 6.798 8.711
    6.788 8.653 6.759 8.539 6.740 8.453 6.721 8.395 6.683 8.281 6.673 8.195
    6.654 8.138 6.644 8.080 6.616 7.937 6.606 7.880 6.587 7.822 6.587 7.765
    6.568 7.708 6.558 7.650 6.558 7.622 6.539 7.536 6.529 7.507 6.529 7.479
    6.520 7.450 6.500 7.364 6.500 7.335 6.491 7.307 6.481 7.278 6.472 7.221
    6.472 7.192 6.472 7.163 6.462 7.135 6.462 7.106 6.462 7.077 6.453 7.049
    6.453 7.020 6.453 6.991 6.453 6.963 6.453 6.934 6.453 6.905 6.453 6.877
    6.453 6.848 6.443 6.819 6.443 6.791 6.443 6.762 6.433 6.705 6.433 6.676
    6.424 6.648 6.424 6.590 6.414 6.562 6.414 6.533 6.405 6.504 6.405 6.476
    6.405 6.447 6.405 6.418 6.395 6.390 6.395 6.361 6.395 6.332 6.395 6.304
    6.385 6.304 6.385 6.275 6.385 6.246 6.385 6.218 6.385 6.189 6.385 6.160
    6.385 6.132 6.385 6.103 6.385 6.074 6.385 6.046 6.385 6.017 6.376 6.017
    6.376 5.989 6.376 5.960 6.376 5.931 6.376 5.903 6.385 5.874 6.385 5.845
    6.385 5.817 6.395 5.817 6.395 5.788 6.395 5.759 6.395 5.731 6.405 5.702
    6.405 5.673 6.405 5.645 6.414 5.645 6.414 5.616 6.414 5.587 6.414 5.559
    6.424 5.559 6.424 5.530 6.424 5.501 6.424 5.473 6.433 5.473 6.433 5.444
    6.433 5.415 6.433 5.387 6.443 5.387 6.443 5.358 6.443 5.330 6.453 5.301
    6.453 5.272 6.462 5.272 6.462 5.244 6.472 5.215 6.472 5.186 6.481 5.186
    6.481 5.158 6.491 5.158 6.491 5.129 6.500 5.100 6.510 5.100 6.510 5.072
    6.520 5.072 6.520 5.043 6.529 5.014 6.529 4.986 6.539 4.986 6.539 4.957
    6.548 4.928 6.558 4.928 6.568 4.900 6.577 4.900 6.587 4.900 6.596 4.900
    6.606 4.900 6.616 4.900 6.625 4.871 6.644 4.871 6.654 4.871 6.673 4.871
    6.692 4.871 6.702 4.871 6.711 4.871 6.721 4.871 6.740 4.871 6.750 4.871
    6.759 4.871 6.779 4.871 6.788 4.842 6.798 4.842 6.807 4.842 6.826 4.842
    6.836 4.842 6.846 4.842 6.855 4.842 6.865 4.842 6.874 4.842 6.884 4.842
    6.894 4.814 6.903 4.814 6.922 4.814 6.932 4.814 6.942 4.814 6.951 4.814
    6.961 4.814 6.970 4.814 6.980 4.814 6.989 4.814 6.999 4.814 7.009 4.814
    7.018 4.814 7.028 4.814 7.037 4.814 7.037 4.842 7.047 4.842 7.057 4.842
    7.066 4.842 7.076 4.842 7.076 4.871 7.085 4.871
}
$graph marker create polygon \
    -coords $coords \
    -fill "" \
    -outline red3 \
    -linewidth 2 \
    -name marker20 

$graph marker create text \
    -coords { 8.5 9 } \
    -text "polygon markers" \
    -name title6  \
    -font "Arial 8"  

button $graph.b -text "Button"
$graph marker create window \
    -coords { 7.25 3.5 } \
    -name marker21 \
    -window $graph.b

$graph marker create text \
    -coords { 7.25 2 } \
    -text "window marker" \
    -name title7  \
    -font "Arial 8"  

set x [blt::vector create]
$x linspace 0 10 20
set count 0
set y [blt::vector create]
$y expr {sin($x) * 10}
$graph element create line \
    -symbol circle \
    -x $x -y $y \
    -fill lightshadow -outline darkshadow

button .quit -text Quit -command exit
blt::table . \
  $graph 0,0 -fill both \
  .quit  1,0 
blt::table configure . r1 -resize none -pady 4

Blt_ZoomStack $graph
Blt_Crosshairs $graph
Blt_ActiveLegend $graph
Blt_ClosestPoint $graph
Blt_PrintKey $graph


proc BeginMarkerMove { w x y } {
    global move
    set marker [$w marker get current]
    if { $marker != "" } {
	foreach { move(x) move(y) } [$w invtransform $x $y] break
	set move(marker) $marker
    }
}

proc ContinueMarkerMove { w x y } {
    global move

    foreach { x y } [$w invtransform $x $y] break
    set dx [expr $x - $move(x)]
    set dy [expr $y - $move(y)]
    set move(x) $x
    set move(y) $y

    set coords {}
    foreach { x y } [$w marker cget $move(marker) -coords] {
	lappend coords [expr $x + $dx]
	lappend coords [expr $y + $dy]
    }
    $w marker configure $move(marker) -coords $coords
}

bind $graph <Shift-ButtonPress-1> {
    set marker [%W marker get current]
    if { $marker != "" } {
	BeginMarkerMove %W %x %y
	%W crosshairs off
    }
    break
}
bind $graph <Shift-B1-Motion> {
    set marker [%W marker get current]
    if { $marker != "" } {
	ContinueMarkerMove %W %x %y
    }
    break
}
bind $graph <Shift-ButtonRelease-1> {
    set marker [%W marker get current]
    if { $marker != "" } {
	ContinueMarkerMove %W %x %y
    }
    %W crosshairs on
    break
}


$graph marker bind all <Enter> {
    set marker [%W marker get current]
    if { [string match "marker*" $marker] } {
	set fillColor($marker) [%W marker cget $marker -fill]
	%W marker configure $marker -fill lightgreen
    }
}

$graph marker bind all <Leave> {
    set marker [%W marker get current]
    if { [string match "marker*" $marker] } {
	if { [info exists fillColor($marker)] } {
	    set color $fillColor($marker)
	} else {
	    set color red
	}
	%W marker configure $marker -fill $color
    }
}


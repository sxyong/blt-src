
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
source $_app(scripts)/patterns.tcl

option add *b.xTitle "X Axis Label"
option add *b.borderWidth 0
option add *b.yTitle "Y Axis Label"
option add *b.title "A Simple Barchart"
option add *b.xFont *Times-Medium-R*12*
option add *b.element.background white
option add *b.elemRelief raised
option add *header.background white
option add *footer.background white
option add *b.highlightthickness x

set visual [winfo screenvisual .] 
if { $visual != "staticgray" && $visual != "grayscale" } {
    option add *print.background yellow2
    option add *quit.background red3
    option add *quit.foreground white
}

blt::htext .header -text {
 This is an example of the barchart widget.  To create a postscript 
 file "out.ps", press the %% 
blt::tk::button $htext(widget).print -text {Print} -command {
  $graph postscript output out.ps
  $graph pdf output out.pdf
  $graph svg output out.svg
} 
$htext(widget) append $htext(widget).print
%% button.}

set graph [blt::barchart .b -bg white -width 4i -height 4i]
$graph configure \
    -invert false \
    -baseline 1.2 \
    -plotborderwidth 0
$graph xaxis configure \
    -command FormatLabel \
    -tickfont "Sans 8" \
    -linewidth 0 \
    -grid no \
    -subdivisions 1  \
    -descending no
$graph yaxis configure \
    -subdivisions 1 

$graph legend configure \
    -hide no

blt::htext .footer -text { Hit the %%
    blt::tk::button $htext(widget).quit -text quit -command exit
    $htext(widget) append $htext(widget).quit 
%% button when you've seen enough.%%
    blt::tk::label $htext(widget).logo -bitmap BLT
    $htext(widget) append $htext(widget).logo -padx 20
%%}

#   Name    x  y  fg       bg        stipple    relief
set data { 
    One     1  1  lightgreen   green3    bdiagonal1	raised
    Two     2  2  lightblue1   blue3     bdiagonal2	raised
    Three   3  3  lightblue1   purple    checker2	raised
    Four    4  4  yellow1      orange2    checker3	raised
    Five    5  5  orange   brown     cross1	raised
    Six     6  6  lightblue1	   cyan      cross2	raised
    Seven   7  7  cyan1    cyan4      cross3	raised
    Eight   8  8  navy	   red       crossdiag	raised
    Nine    9 -1  pink     red3   ""		raised
    Ten	   10 -2  seagreen palegreen hobbes	raised
    Eleven 11 -3  blue     blue4     ""		raised
}

foreach { name x y fg bg bitmap relief }  $data {
    $graph element create $name \
	-data { $x $y } -stipplecolor $fg -bg $bg -stipple $bitmap  \
	-relief $relief -bd 2 
    set labels($x) $name
}

set img [image create picture]
$img import xbm -file $_app(bitmaps)/hobbes.xbm -maskfile $_app(bitmaps)/hobbes_mask.xbm
$graph marker create image \
    -coords { 4 0.3 } -anchor center \
    -image $img \
    -name bitmap \
    -fill ""

$graph marker create text \
    -coords { 10 5 } -anchor center \
    -text "Rotated Text (90)" \
    -name text  -rotate 90 -font "Arial 14"  -fg blue

$graph marker create rectangle \
    -coords { 7 0 8 -2 } \
    -name rect \
    -linewidth 1 \
    -stipplecolor "red2" \
    -fill "" \
    -under yes \
    -stipple @$_app(bitmaps)/hobbes.xbm

button $graph.b -text "Hello World"
$graph marker create window \
    -coords { 8 -2 } \
    -name window \
    -window $graph.b

set img [image create picture -file $_app(images)/blt98.gif]
$graph marker create image \
    -coords { 5 0 7 4 } \
    -rotate 50 \
    -anchor c \
    -name blt98 \
    -under no \
    -image $img

blt::table . \
    .header 0,0 -fill x \
    $graph 1,0 -fill both \
    .footer 2,0 -fill x

blt::table configure . r0 r2 -resize none

wm min . 0 0

proc FormatLabel { w value } {
    global labels

    set value [expr int(round($value))]
    # Determine the element name from the value
    if { [info exists labels($value)] } {
	return "$labels($value)"
    } 
    return "$value"
}

Blt_ZoomStack $graph
Blt_Crosshairs $graph
Blt_ActiveLegend $graph
Blt_ClosestPoint $graph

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

if { ![string match "*gray*" [winfo screenvisual .]] } {
    option add *Button.Background	red
    option add *TextMarker.Foreground	black
    option add *TextMarker.Background	yellow
    option add *LineMarker.Foreground	black
    option add *LineMarker.Background	yellow
    option add *PolyMarker.Fill		yellow2
    option add *PolyMarker.Outline	""
    option add *PolyMarker.Stipple	bdiagonal1
    option add *activeLine.Color	red4
    option add *activeLine.Fill		red2
    option add *Element.Color		purple
}

set data {
    R0lGODlhEAANAMIAAAAAAH9/f///////AL+/vwAA/wAAAAAAACH5BAEAAAUALAAAAAAQAA0A
    AAM8WBrM+rAEQWmIb5KxiWjNInCkV32AJHRlGQBgDA7vdN4vUa8tC78qlrCWmvRKsJTquHkp
    ZTKAsiCtWq0JADs=
}
set data {
    R0lGODlhEAANAMIAAAAAAH9/f///////AL+/vwAA/wAAAAAAACH5BAEAAAUALAAAAAAQAA0A
    AAM1WBrM+rAEMigJ8c3Kb3OSII6kGABhp1JnaK1VGwjwKwtvHqNzzd263M3H4n2OH1QBwGw6
    nQkAOw==
}
set image [image create picture -data $data]

set graph [blt::graph .g]
if 0 {
blt::table . \
    0,0 $graph -fill both 
} else {
    pack $graph -fill both -expand yes
}

option add *HighlightThicknes	0
option add *Tile			bgTexture
option add *Button.Tile			""

set configOptions [subst {
    InvertXY			no
    Axis.TickFont		{ {Sans Serif} 14 bold }
    Axis.TitleFont		{ {Sans Serif} 12 bold }
    BorderWidth			2
    Element.Pixels		0.051i
    Element.ScaleSymbols	true
    Element.Smooth		parametriccubic
    Element.Smooth		catrom
    Element.lineWidth		1
    Font			{ {Serif} 10 }
    Foreground			white
    Legend.ActiveBorderWidth	0
    Legend.ActiveRelief		flat
    Legend.Anchor		ne
    Legend.BorderWidth		0
    Legend.Font			{ Serif 14 }
    Legend.Foreground		orange
    #Legend.Position		plotarea
    Legend.Hide			yes
    Legend.Relief		flat
    Postscript.Preview		yes
    Relief			raised
    Shadow			{ navyblue 2 }
    Title			"Bitmap Symbols" 
    degrees.Command		[namespace current]::FormatAxisLabel
    degrees.LimitsFormat	"Deg=%g"
    degrees.Subdivisions	0 
    degrees.Title		"Degrees" 
    degrees.stepSize		90 
    temp.LimitsFormat		"Temp=%g"
    temp.Title			"Temperature"
    y.LimitsFormat		"Y=%g"
    y.Rotate			90 
    y.Title			"Y" 
    y.loose			yes
    y2.Hide			no
    xy2.Rotate			270
    y2.Rotate			0
    y2.Title			"Y2" 
    y2.LimitsFormat		"Y2=%g"
    x2.LimitsFormat		"x2=%g"
}]

set resource [string trimleft $graph .]
foreach { option value } $configOptions {
    option add *$resource.$option $value
}

proc FormatAxisLabel {graph x} {
     format "%d%c" [expr int($x)] 0xB0
}

set max -1.0
set step 0.2

set letters { A B C D E F G H I J K L }
set count 0

set font "Arial 14 bold" 
array set fm  [font metrics $font]
set height [expr $fm(-ascent) + $fm(-descent)]
set width [font measure $font "A"]
set y [expr $height / 2]
set x [expr $width / 2]
for { set level 30 } { $level <= 100 } { incr level 10 } {
    set color [format "#FF0d%0.2x" [expr round($level*2.55)]]
    set letter [lindex $letters $count]
    set pen "pen$letter"

    set img [image create picture $letter -width $width -height $height]
    $img blank 0x00FFFFFF
    $img draw text [lindex $letters $count] $x $y -color $color \
    	-font $font -anchor c 
    $graph pen create $pen -symbol @$img 
    set min $max
    set max [expr $max + $step]
    lappend styles "$pen $min $max"
    incr count
}

$graph axis create temp \
    -color lightgreen \
    -title Temp  
$graph axis create degrees 
$graph xaxis use degrees

set tcl_precision 15
set pi1_2 [expr 3.14159265358979323846/180.0]

blt::vector w x sinX cosX radians
x seq -360.0 360.0 10.0
#x seq -360.0 -180.0 30.0
radians expr { x * $pi1_2 }
sinX expr sin(radians)
cosX expr cos(radians)
cosX dup w
blt::vector destroy radians

blt::vector xh xl yh yl
set pct [expr (($cosX(max) - $cosX(min)) * 0.025)]
yh expr {cosX + $pct}
yl expr {cosX - $pct}
set pct [expr ($x(max) - $x(min)) * 0.025]
xh expr {x + $pct}
xl expr {x - $pct}


$graph element create line3 \
    -styles $styles \
    -color auto \
    -outline darkshadow \
    -fill lightshadow \
    -label "cos(x)" \
    -mapx degrees \
    -weights w \
    -x x \
    -y cosX  \

#    -ylow yl -yhigh yh 

$graph element create line1 \
    -color auto \
    -outline darkshadow \
    -fill lightshadow \
    -label "sin(x)" \
    -mapx degrees \
    -x x \
    -y sinX 

Blt_ZoomStack $graph
Blt_Crosshairs $graph
#Blt_ActiveLegend $graph
Blt_ClosestPoint $graph
Blt_PrintKey $graph

$graph configure \
    -width 6i \
    -height 4i \
    -title "Graph" \
    -background white \
    -plotpady 0 \
    -plotpadx 0 \
    -plotborderwidth 0 \
    -plotpady 0

$graph axis configure y \
    -titlefont "arial 10" \
    -title "Ratio" \
    -colorbarthickness 0.1i \
    -loose yes

$graph legend configure \
    -relief flat \
    -borderwidth 0

if 1 {
    blt::palette create red -colorformat name -cdata {
	"red2" "yellow" 
    } -fade 40 
    blt::palette create green -colorformat name -cdata {
	"green1" "green4" 
    } -fade 50 
    blt::palette create bluegreen -colorformat name -cdata {
	"navyblue"  "lightblue" 
    } 
    blt::palette create cm -colorfile $blt_library/palettes/rainbow.rgb \
    	-fade 60
    $graph axis configure y -palette cm
    $graph element configure line1 -mapx degrees -colormap y 
    $graph element configure line3 -colormap degrees 
    $graph element raise line1
}

bind $graph <Control-ButtonPress-3> { MakeSnapshot }
bind $graph <Shift-ButtonPress-3> { 
    %W postscript output demo2.ps 
    update
    global tcl_platform
    if { $tcl_platform(platform) == "windows" } {
	%W snap CLIPBOARD -format emf
    }
}

$graph configure -title "Sine and Cosine"
set unique 0
proc MakeSnapshot {} {
    update idletasks
    global unique graph
    set top ".snapshot[incr unique]"
    set im [image create picture]
    $graph snap $im 210 150

    toplevel $top
    wm title $top "Snapshot \#$unique of \"[$graph cget -title]\""
    label $top.lab -image $im 
    button $top.but -text "Dismiss" -command "DestroySnapshot $top"
    blt::table $top $top.lab
    blt::table $top $top.but -pady 4 
    focus $top.but
}

proc DestroySnapshot { win } {
    set im [$win.lab cget -image]
    image delete $im
    destroy $win
    exit
}

if { $tcl_platform(platform) == "windows" } {
    if 0 {
        set name [lindex [blt::printer names] 0]
        set printer {Lexmark Optra E310}
	blt::printer open $printer
	blt::printer getattrs $printer attrs
	puts $attrs(Orientation)
	set attrs(Orientation) Landscape
	set attrs(DocumentName) "This is my print job"
	blt::printer setattrs $printer attrs
	blt::printer getattrs $printer attrs
	puts $attrs(Orientation)
	after 5000 {
	    $graph print2 $printer
	    blt::printer close $printer
	}
    } else {
	after 5000 {
	 #   $graph print2 
	}
    }	
    if 1 {
	after 2000 {$graph snap CLIPBOARD -format emf}
    }
}

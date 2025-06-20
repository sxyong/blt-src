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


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

set count 0
set img [image create picture -file $_app(images)/buckskin.gif]

proc BuildControls { bg label } {
    global count
    
    blt::tk::frame .f$count -bg $bg -width 200 -height 200
    blt::tk::button .f$count.l -text "$label" -bg $bg \
	-highlightbackground $bg -highlightthickness 10
    blt::table .f$count \
	$count,0 .f$count.l -padx 20  -pady 20 -fill both
    blt::table . \
	$count,0 .f$count -fill both
    incr count
}

proc LinearGradientBackground { args } {
    global count
    
    set bg [eval blt::background create linear $args -relativeto .f$count]
    BuildControls $bg "Linear Gradient Background"
}

proc RadialGradientBackground { args } {
    global count
    
    set bg [eval blt::background create radial $args -relativeto .f$count]
    BuildControls $bg "Radial Gradient Background"
}

proc TileBackground { args } {
    global count
    
    set bg [eval blt::background create tile $args -relativeto .f$count]
    BuildControls $bg "Tile Background"
}

proc ConicalGradientBackground { args } {
    global count
    
    set bg [eval blt::background create conical $args -relativeto .f$count]
    BuildControls $bg "Conical Gradient Background"
}

proc CheckerBackground { args } {
    global count
    
    set bg [eval blt::background create checker $args -relativeto .f$count]
    BuildControls $bg "Checker Background"
}

proc StripeBackground { args } {
    global count
    
    set bg [eval blt::background create stripe $args -relativeto .f$count]
    BuildControls $bg "Stripe Background"
}

proc ColorBackground {} {
    global count
    
    set bg lightgreen
    BuildControls $bg "Color Background"
}


LinearGradientBackground \
    -jitter 3 \
    -from n \
    -to s \
    -colorscale linear \
    -lowcolor "grey97"\
    -highcolor "grey80"\
    -palette spectral.rgb \
    -repeat reversing 

RadialGradientBackground \
    -colorscale log \
    -center { 0.2 0.8} \
    -width 3.0 \
    -height 3.0 \
    -lowcolor "grey97"\
    -highcolor "grey80"\
    -palette spectral.rgb \
    -repeat reversing \

ConicalGradientBackground \
    -lowcolor "grey97"\
    -highcolor "grey80"


TileBackground \
    -image $img \
    -jitter 2 \
    -xoffset 0 \
    -border brown 

StripeBackground \
    -jitter 3 

CheckerBackground \
    -jitter 3 

ColorBackground 


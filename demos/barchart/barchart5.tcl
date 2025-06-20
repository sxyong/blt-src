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

option add *graph.x.Title "X Axis Label"
option add *graph.y.Title "Y Axis Label"
option add *graph.title "A Simple Barchart"
option add *graph.Element.Relief raised

blt::htext .htext -text \
{   This is an example of the barchart widget.  The barchart has 
    many components; x and y axis, legend, crosshairs, elements, etc.  
    To create a postscript file "out.ps", press the %%
    set w $htext(widget)
    blt::tk::button $w.print -text {Print} -command {
	$graph postscript output out.ps
	$graph pdf output out.pdf
	$graph svg output out.svg
    } 
    $w append $w.print

%% button.  
%%

    set graph [blt::barchart .htext.graph]
    $graph xaxis configure -stepsize 0 
    $w append $graph -fill both -padx 4

%%
    Hit the %%

    blt::tk::button $w.quit -text quit -command exit
    $w append $w.quit 

%% button when you've seen enough.%%

    blt::tk::label $w.logo -bitmap BLT
    $w append $w.logo -padx 20

%% }

set tcl_precision 15
blt::vector create x
blt::vector create y
x linspace -5.0 5.0 50
y expr sin(x)
set barWidth 0.19

$graph element create sin -relief raised -bd 1 -x x -y y  -barwidth $barWidth
blt::table . .htext -fill both
	
wm min . 0 0

Blt_ZoomStack $graph
Blt_Crosshairs $graph
Blt_ActiveLegend $graph
Blt_ClosestPoint $graph
Blt_PrintKey $graph

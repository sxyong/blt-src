#!../src/bltwish

package require Tk
package require BLT

set t [blt::datatable create]
$t import csv -data {
    xxx,none,1x,2x,3x,4x
    28-May-22,15.2,49.0,41.9,68.8,0 
    04-Jun-22,17.5,59.5,40.2,67.5,131.4
    11-Jun-22,12.0,50.2,43.4,64.8,137.0 
    18-Jun-22,8.3,50.7,45.0,72.4,138.0
    25-Jun-22,11.1,30.7,46.4,79.0,189.6
    02-Jul-22,18.4,51.6,64.3,90.2,204.2
    09-Jul-22,13.1,78.0,71.5,94.8,234.5
}

$t column labels [$t row values 0]
$t row delete 0
$t row labels [$t column values 0]
$t column delete 0

proc axislabel { w value } {
    global t 
    set row [expr int($value) - 1]
    if { $row < 0 || $row > 6 } {
	return
    }
   return [$t row label $row]
}

set x { 1 2 3 4 5 6 7}

blt::barchart .b -barmode aligned -bg white -plotborderwidth 0 
.b axis configure x -grid no -subdivisions 0 -command axislabel \
    -tickfont "Sans 7" -linewidth 0
.b axis configure y -linewidth 0
#.b legend configure -hide yes
for {set c 0} {$c < [$t numcolumns]} {incr c} {
    .b element create -label [$t column label $c] -x $x -y [$t column values $c] 
}

blt::table . \
    0,0 .b -fill both

Blt_PrintKey .b

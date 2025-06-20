
package require Tk
package require BLT


set img [image create picture -width 100 -height 100]
$img blank white

$img draw rectangle -coords { 10 10 30 30 } -color green
$img draw rectangle 10 40  -width 20 -height 20 -color red
$img draw rectangle 10 70 30 90 -color blue

label .l -image $img
pack .l

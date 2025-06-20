#!../src/bltwish

package require Tk
package require BLT

set mesg { Badly formatted time data found in file "/home/gah/hubs/datacenterhub/indeed/src/test/test.csv"

Month "31" is out of range for timestamp "31"
Day of year "366" is out of range for "1970" for timestamp "367"}

set img [image create picture -data {
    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
    Jggg==
}]
set text [blt::styledtext create]
$text style create preserve -preserve newlines
$text image append $img
$text append " " "" $mesg preserve
blt::tk::label .l \
    -styledtext $text \
    -padx 10 -pady 10 -wraplength 4i  -bg white 

pack .l

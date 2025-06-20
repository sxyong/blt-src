#!../src/bltwish

package require Tk
package require BLT

set text [blt::styledtext create]
$text style create tabs ;# -tabs { 10 0.5i 1i 2i }
$text append "This is a tab test\n"
$text append "\tline 1\n" tabs
$text append "\t\tline 2\n" tabs
$text append "\t\t\tline 3\n" tabs
$text append "\t\t\t\tline 4\n" tabs
#$text append "a b c d e"
blt::tk::label .l \
    -styledtext $text \
    -padx 10 -pady 10 -wraplength 0  -bg white -justify left 

pack .l

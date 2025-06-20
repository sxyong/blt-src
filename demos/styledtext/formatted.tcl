#!../src/bltwish

package require Tk
package require BLT

set img [image create picture -file images/blend.png]
set text [blt::styledtext create]
$text style create bold -font "Arial 20 bold"
$text style create hilite -bg #FAF900
$text style create underline -underline 1 -linecolor orange2
$text style create red -color red4 -font "Arial 10 italic"
$text style create preserve -preserve none
$text image append $img -padx 0.05i
$text append "abc" bold "def" preserve "ghi" red "\u0394" "" ;# "\n"
if 1 {
foreach char [$text char names] {
    $text char append $char ""
    $text append " "
}
}

$text append "\nthis is" underline "      " "" "highlighted" hilite " text" "" "\n"
set desc {
    Lorem ipsum dolor sit amet, consectetur 
    adipiscing elit, sed do eiusmod tempor 
    incididunt ut labore et dolore magna 
    aliqua. Ut enim ad minim veniam, quis 
    nostrud exercitation ullamco laboris 
    nisi ut aliquip ex ea commodo consequat. 
    Duis aute irure dolor in reprehenderit in voluptate velit esse cillum dolore 
    eu fugiat nulla pariatur. Excepteur sint 
    slkjdlskjlkdjslkdjlkdjlkdjldjlkdjsldjslkdjldjs
    occaecat cupidatat non proident, sunt in 
    culpa qui officia deserunt mollit anim 
    id est laborum.
}

$text append $desc preserve

blt::tk::label .l \
    -styledtext $text \
    -justify center \
    -wraplength 2i \
    -bg white
blt::table . \
    0,0 .l -fill both


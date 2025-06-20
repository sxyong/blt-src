#!../src/bltwish

package require Tk
package require BLT

if { [blt::winop xdpi] > 150 } {
  image create picture img1 -file $blt_library/icons/32x32/filter.tga
} else {
  image create picture img1 -file $blt_library/icons/16x16/filter.tga
}
#image create picture img2 -file ./images/mini-book2.gif
image create picture img3 -width 10 -height 30
img3 blank white

set side top
blt::tabset .t \
    -outerrelief raised \
    -side $side \
    -slide yes \
    -slant none \
    -scrolltabs yes \
    -justify center \
    -tabwidth same \
    -outerborderwidth 0 \
    -highlightthickness 0 \
    -scrollcommand { .s set } \
    -rotate auto \
    -xbutton selected 

foreach page { First Second Third Fourth Fifth Sixth } {
    .t add $page -anchor center 
}

set tabcount 0
proc NewTab { args } {
    global tabcount
    set i [.t insert end "New Tab $tabcount"]
    .t select $i
    update
    .t focus $i
    .t see last
    incr tabcount
}

.t style create plus \
    -selectbackground yellow 
.t add "+" \
    -anchor center \
    -style plus \
    -selectcommand NewTab


if { $side == "bottom" || $side == "top" } {
  set orient "horizontal"
  set loc 1,0
  set fill x
} else {
  set orient "vertical"
  set loc 0,1
  set fill y

}

blt::tk::scrollbar .s -command { .t view } -orient $orient
blt::table . \
    .t 0,0 -fill both \
    .s $loc -fill $fill

blt::table configure . r1 -resize none
focus .t


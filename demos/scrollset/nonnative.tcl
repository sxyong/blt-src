#!../src/bltwish

package require Tk
package require BLT

set win10Scrollbar no

if { $win10Scrollbar } {
    option add *BltTkScrollbar.background #ececec
    option add *BltTkScrollbar.troughColor #c3c3c3
    option add *BltTkScrollbar.selectBackground #d9d9d9
    option add *BltTkScrollbar.activeBackground grey50
    option add *BltTkScrollbar.activeForeground white
    option add *BltTkScrollbar.arrowColor grey30
    option add *BltTkScrollbar.elementBorderWidth 0
    option add *BltTkScrollbar.borderWidth 0
    option add *BltTkScrollbar.style vista
}

blt::scrollset .ss \
    -xscrollbar .ss.xs \
    -yscrollbar .ss.ys \
    -fill none \
    -window .ss.g 

blt::tk::scrollbar .ss.ys
blt::tk::scrollbar .ss.xs
blt::graph .ss.g -width 4i -height 3i

blt::table . \
	0,0 .ss -fill both 


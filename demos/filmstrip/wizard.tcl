package require Tk
package require BLT

blt::scrollset .ss \
    -xviewcommand { .ss.fs view } \
    -xscrollbar .ss.xs \
    -fill both \
    -window .ss.fs 

blt::filmstrip .ss.fs \
    -scrollcommand { .ss xset } \
    -width 550 \
    -animate yes \
    -scrolldelay 30 \
    -height 400 \
    -relwidth 1.0

blt::tk::scrollbar .ss.xs -command { .ss xview }

blt::tk::frame .ss.fs.page1
blt::tk::frame .ss.fs.page2 
blt::tk::frame .ss.fs.page3 

.ss.fs add page1 -window .ss.fs.page1 -fill both 
.ss.fs add page2 -window .ss.fs.page2 -fill both
.ss.fs add page3 -window .ss.fs.page3 -fill both

# Page 1

blt::tk::label .ss.fs.page1.label \
    -text "Step 1" 
blt::scale .ss.fs.page1.scale
blt::comboentry .ss.fs.page1.entry

blt::tk::button .ss.fs.page1.right \
    -text "\u23F5" \
    -bg red \
    -command [list .ss.fs see page2]

blt::table .ss.fs.page1 \
    0,0 .ss.fs.page1.label -fill both \
    1,0 .ss.fs.page1.scale -fill both \
    2,0 .ss.fs.page1.entry -fill both \
    3,0 .ss.fs.page1.right -anchor e
blt::table configure .ss.fs.page1 r0 r2 r3 -resize none

# Page 2 

blt::tk::label .ss.fs.page2.label \
    -text "Step 2" 
text .ss.fs.page2.text
blt::tk::button .ss.fs.page2.left \
    -text "\u23F4" \
    -command [list .ss.fs see page1]
blt::tk::button .ss.fs.page2.right \
    -text "\u23F5" \
    -command [list .ss.fs see page3]

blt::table .ss.fs.page2 \
    0,0 .ss.fs.page2.label -cspan 2 \
    1,0 .ss.fs.page2.text -fill both -cspan 2 \
    2,0 .ss.fs.page2.left -anchor w \
    2,1 .ss.fs.page2.right -anchor e
blt::table configure .ss.fs.page2 r0 r2 -resize none
# Page 3

blt::tk::label .ss.fs.page3.label \
    -text "Step 3" 
blt::graph .ss.fs.page3.graph \
    -width 500 \
    -height 500
blt::tk::button .ss.fs.page3.left \
    -text "\u23F4" \
    -command [list .ss.fs see page2]
blt::tk::button .ss.fs.page3.restart \
    -text "\u23EA"  \
    -command [list .ss.fs see page1]

blt::table .ss.fs.page3 \
    0,0 .ss.fs.page3.label -fill both -cspan 2 \
    1,0 .ss.fs.page3.graph -fill both -cspan 2 \
    2,0 .ss.fs.page3.left -anchor w  \
    2,1 .ss.fs.page3.restart -anchor e 
blt::table configure .ss.fs.page3 r0 r2 -resize none

blt::table . \
    0,0 .ss -fill both 

    



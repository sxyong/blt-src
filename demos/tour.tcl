#!../src/bltwish

package require Tk
package require BLT

source scripts/demo.tcl
option add *Scrollbar.relief	flat
set oldLabel "dummy"

set _private(bigIcon) [image create picture -data {
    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
    yFSADM2mEAAAAASUVORK5CYII=
}]
set _private(smallIcon) [image create picture -data {
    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
}]

proc ExecuteScript { args } {
    global _private
    set id [$_private(listview) curselection]
    if { $id == "" } {
	return
    }
    set type [$_private(listview) item cget $id -type]
    set file [$_private(listview) item cget $id -text]
    set node [$_private(treeview) curselection]
    set tree [$_private(treeview) cget -tree]
    set dir [$tree label $node]
    set argv0 [info nameofexecutable]
    set _private(program) 0
    blt::bgexec _private(program) $argv0 $dir/$file &
}

proc ShowDirectory { args } {
    global _private
    set node [$_private(treeview) curselection]
    if { $node == "" } {
	return
    }
    set tree [$_private(treeview) cget -tree]
    set label [$tree label $node]
    $_private(listview) delete all
    $_private(title) configure -text $label
    set styledText [$_private(mesg) cget -styledtext]
    $styledText clear
    if { [file readable $label/README.txt] } {
	set f [open $label/README.txt "r"]
	set contents [read $f]
	close $f
	$styledText append $contents default
    }
    foreach file [glob -nocomplain -types { f r } $label/*.tcl] {
	set ext  [file extension $file] 
	set ext  [string trimleft $ext .]
	set ext  [string tolower $ext]
	set data {}
	lappend data type $ext
	lappend data size  [file size $file]
	lappend data mtime [file mtime $file]
	lappend data atime [file atime $file]
	set small $_private(smallIcon)
	set big   $_private(bigIcon)
	set file [file tail $file]
	$_private(listview) add -text $file -type $ext -data $file \
	    -icon $small -bigicon $big
    }
}

blt::paneset .ps \
    -width 6i \
    -height 4i

set left .ps.ss
blt::scrollset $left \
    -xscrollbar $left.xs \
    -yscrollbar $left.ys \
    -window $left.tv

.ps add left -window $left

blt::tk::scrollbar $left.xs
blt::tk::scrollbar $left.ys

set tree [blt::tree create]
$tree dir 0 . -type d
foreach name {  data scripts images bitmaps } {
    set node [$tree findchild root $name]
    $tree delete $node
}
set _private(treeview) $left.tv
$tree sort 0 -recurse -reorder 
blt::treeview $left.tv \
    -separator "/" \
    -tree $tree \
    -width 2i \
    -selectcommand [list ShowDirectory]
	
set right [blt::tk::frame .ps.right]
set _private(title) $right.title
blt::tk::label $right.title -text "" -highlightthickness 0
set _private(mesg) $right.mesg
set styledText [blt::styledtext create]
$styledText style create default -preserve paragraphs -font "Arial 9" \
    -justify left
blt::tk::label $right.mesg \
    -relief groove \
    -borderwidth 2 \
    -styledtext $styledText \
    -background grey96 \
    -justify left \
    -wraplength -0.25i 

blt::scrollset $right.ss \
    -xscrollbar $right.ss.xs \
    -yscrollbar $right.ss.ys \
    -window $right.ss.lv

blt::tk::scrollbar $right.ss.xs
blt::tk::scrollbar $right.ss.ys

set _private(listview) $right.ss.lv
blt::listview $right.ss.lv \
    -textvariable _private(fileName) \
    -iconvariable _private(fileIcon) \
    -selectcommand ExecuteScript \
    -selectmode single \
    -highlightthickness 0 \
    -background white  \
    -layout icons \
    -font "Arial 9" \

$_private(listview) sort configure -auto yes -by type 
#bind $right.lv <Double-ButtonPress-1> OpenFolder

blt::table $right \
    0,0 $right.title -fill x  \
    1,0 $right.mesg -fill both \
    2,0 $right.ss -fill both

blt::table configure $right r0 r1 -resize none
.ps add right -window $right

blt::table . \
    .ps -fill both

.ps pane configure right -width {1i 6i 4i}
set node [$tree firstchild root]
$_private(treeview) select set $node
$_private(treeview) column configure treeView \
    -title "Index" \
    -titlejustify center

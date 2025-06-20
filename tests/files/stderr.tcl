set code 0
if { [llength $argv] == 1 } {
    set code [lindex $argv 0]
    if { ![string is integer $code] } {
	puts stderr "bad exist code \"$code\""
	exit 2
    }
}
puts stderr "This is stderr"
exit $code

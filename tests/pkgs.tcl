
#package require Tk
#package require BLT 3.99

# Test switches
#
# -before, -after, -node for "insert" operation
#

set tclVersion [info patchlevel]

if {[info procs test] != "test"} {
    source defs
}

if [file exists ../library] {
    set blt_library ../library
}

#set VERBOSE 1
set version 3.99

test pkgs.1 {package require blt_tcl} {
    list [catch {package require blt_tcl} msg] $msg
} [list 0 $version]

test pkgs.2 {package require blt_datatable_csv} {
    list [catch {package require blt_datatable_csv} msg] $msg
} [list 0 $version]

test pkgs.3 {package require blt_datatable_sqlite} {
    list [catch {package require blt_datatable_sqlite} msg] $msg
} [list 0 $version]

test pkgs.4 {package require blt_datatable_mysql} {
    list [catch {package require blt_datatable_mysql} msg] $msg
} [list 0 $version]

test pkgs.5 {package require blt_datatable_tree} {
    list [catch {package require blt_datatable_tree} msg] $msg
} [list 0 $version]

test pkgs.6 {package require blt_datatable_vector} {
    list [catch {package require blt_datatable_vector} msg] $msg
} [list 0 $version]

test pkgs.7 {package require blt_datatable_xml} {
    list [catch {package require blt_datatable_xml} msg] $msg
} [list 0 $version]

test pkgs.8 {package require blt_datatable_psql} {
    list [catch {package require blt_datatable_psql} msg] $msg
} [list 0 $version]

test pkgs.9 {package require blt_datatable_txt} {
    list [catch {package require blt_datatable_txt} msg] $msg
} [list 0 $version]

test pkgs.10 {package require blt_tree_json} {
    list [catch {package require blt_tree_json} msg] $msg
} [list 0 $version]

test pkgs.11 {package require blt_tree_xml} {
    list [catch {package require blt_tree_xml} msg] $msg
} [list 0 $version]

test pkgs.12 {package require blt_sftp $version} {
    list [catch {package require blt_sftp $version} msg] $msg
} [list 0 $version]

test pkgs.13 {package require Tk} {
    list [catch {package require Tk} msg] $msg
} [list 0 $tclVersion]

test pkgs.14 {package require blt_tk} {
    list [catch {package require blt_tk} msg] $msg
} [list 0 $version]

test pkgs.15 {package require blt_picture_bmp} {
    list [catch {package require blt_picture_bmp} msg] $msg
} [list 0 $version]

test pkgs.16 {package require blt_picture_gif} {
    list [catch {package require blt_picture_gif} msg] $msg
} [list 0 $version]

test pkgs.17 {package require blt_picture_ico} {
    list [catch {package require blt_picture_ico} msg] $msg
} [list 0 $version]

test pkgs.18 {package require blt_picture_jpg} {
    list [catch {package require blt_picture_jpg} msg] $msg
} [list 0 $version]

test pkgs.19 {package require blt_picture_pbm} {
    list [catch {package require blt_picture_pbm} msg] $msg
} [list 0 $version]

test pkgs.20 {package require blt_picture_pdf} {
    list [catch {package require blt_picture_pdf} msg] $msg
} [list 0 $version]

test pkgs.21 {package require blt_picture_photo} {
    list [catch {package require blt_picture_photo} msg] $msg
} [list 0 $version]

test pkgs.22 {package require blt_picture_png} {
    list [catch {package require blt_picture_png} msg] $msg
} [list 0 $version]

test pkgs.23 {package require blt_picture_ps} {
    list [catch {package require blt_picture_ps} msg] $msg
} [list 0 $version]

test pkgs.24 {package require blt_picture_text} {
    list [catch {package require blt_picture_text} msg] $msg
} [list 0 $version]

test pkgs.25 {package require blt_picture_tga} {
    list [catch {package require blt_picture_tga} msg] $msg
} [list 0 $version]

test pkgs.26 {package require blt_picture_tif} {
    list [catch {package require blt_picture_tif} msg] $msg
} [list 0 $version]

test pkgs.27 {package require blt_picture_xbm} {
    list [catch {package require blt_picture_xbm} msg] $msg
} [list 0 $version]

test pkgs.28 {package require blt_picture_xpm} {
    list [catch {package require blt_picture_xpm} msg] $msg
} [list 0 $version]

exit 0



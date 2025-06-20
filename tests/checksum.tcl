
package require BLT

if {[info procs test] != "test"} {
    source defs
}

if [file exists ../library] {
    set blt_library ../library
}

set VERBOSE 0

set data \
    {#define hobbes_width 25
#define hobbes_height 25
#define hobbes_x_hot 16
#define hobbes_y_hot 15
static char hobbes_bits[] = {
   0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xc0, 0x03, 0x00,
   0x78, 0xe0, 0x07, 0x00, 0xfc, 0xf8, 0x07, 0x00, 0xcc, 0x07, 0x04, 0x00,
   0x0c, 0xf0, 0x0b, 0x00, 0x7c, 0x1c, 0x06, 0x00, 0x38, 0x00, 0x00, 0x00,
   0xe0, 0x03, 0x10, 0x00, 0xe0, 0x41, 0x11, 0x00, 0x20, 0x40, 0x11, 0x00,
   0xe0, 0x07, 0x10, 0x00, 0xe0, 0xc1, 0x17, 0x00, 0x10, 0xe0, 0x2f, 0x00,
   0x20, 0xe0, 0x6f, 0x00, 0x18, 0xe0, 0x2f, 0x00, 0x20, 0xc6, 0x67, 0x00,
   0x18, 0x84, 0x2b, 0x00, 0x20, 0x08, 0x64, 0x00, 0x70, 0xf0, 0x13, 0x00,
   0x80, 0x01, 0x08, 0x00, 0x00, 0xfe, 0x07, 0x00, 0x00, 0x00, 0x00, 0x00,
   0x00, 0x00, 0x00, 0x00};


}

test checksum.1 {no arg} {
    list [catch {blt::checksum} msg] $msg
} {1 {wrong # args: should be one of...
  blt::checksum cksum ?switches?
  blt::checksum crc32 ?switches?
  blt::checksum md5 ?switches?}}

test checksum.2 {badType} {
    list [catch {blt::checksum badType} msg] $msg
}  {1 {bad operation "badType": should be one of...
  blt::checksum cksum ?switches?
  blt::checksum crc32 ?switches?
  blt::checksum md5 ?switches?}}

test checksum.3 { cksum } {
    list [catch {blt::checksum cksum} msg] $msg
} {1 {must specify either -file or -data switch}}

test checksum.4 { md5 } {
    list [catch {blt::checksum md5} msg] $msg
} {1 {must specify either -file or -data switch}}

test checksum.5 { crc32 } {
    list [catch {blt::checksum crc32} msg] $msg
} {1 {must specify either -file or -data switch}}

test checksum.6 { cksum -badswitch } {
    list [catch {blt::checksum cksum -badswitch} msg] $msg
} {1 {unknown switch "-badswitch"
The following switches are available:
   -data string
   -file fileName}}

test checksum.7 { cksum -file } {
    list [catch { blt::checksum cksum -file } msg] $msg
} {1 {value for "-file" missing}}

test checksum.8 { cksum -file files/blt98.gif } {
    list [catch {blt::checksum cksum -file files/blt98.gif} msg] $msg
} {0 2190827014}

test checksum.9 { cksum -file badFile } {
    list [catch {blt::checksum cksum -file badFile} msg] $msg
} {1 {couldn't open "badFile": no such file or directory}}

test checksum.10 { cksum -file files/null.tcl } {
    list [catch {blt::checksum cksum -file files/null.tcl} msg] $msg
} {0 3267550385}

test checksum.11 { cksum -file files/hobbes.xbm } {
    list [catch {blt::checksum cksum -file files/hobbes.xbm} msg] $msg
} {0 2415484744}

test checksum.12 { cksum -data } {
    list [catch { blt::checksum cksum -data } msg] $msg
} {1 {value for "-data" missing}}

test checksum.13 { cksum -data $data } {
    list [catch {blt::checksum cksum -data $data} msg] $msg
} {0 2415484744}

test checksum.14 { crc32 -badswitch } {
    list [catch {blt::checksum crc32 -badswitch} msg] $msg
} {1 {unknown switch "-badswitch"
The following switches are available:
   -data string
   -file fileName}}

test checksum.15 { crc32 -file } {
    list [catch { blt::checksum crc32 -file } msg] $msg
} {1 {value for "-file" missing}}

test checksum.16 { crc32 -file files/blt98.gif } {
    list [catch {blt::checksum crc32 -file files/blt98.gif} msg] $msg
} {0 75a38768}

test checksum.17 { crc32 -file badFile } {
    list [catch {blt::checksum crc32 -file badFile} msg] $msg
} {1 {couldn't open "badFile": no such file or directory}}

test checksum.18 { crc32 -file files/null.tcl } {
    list [catch {blt::checksum crc32 -file files/null.tcl} msg] $msg
} {0 d432886a}

test checksum.19 { crc32 -file files/hobbes.xbm } {
    list [catch {blt::checksum crc32 -file files/hobbes.xbm} msg] $msg
} {0 ff57fe40}

test checksum.20 { crc32 -data } {
    list [catch { blt::checksum crc32 -data } msg] $msg
} {1 {value for "-data" missing}}

test checksum.21 { crc32 -data $data } {
    list [catch {blt::checksum crc32 -data $data} msg] $msg
} {0 ff57fe40}


test checksum.22 { md5 -badswitch } {
    list [catch {blt::checksum md5 -badswitch} msg] $msg
} {1 {unknown switch "-badswitch"
The following switches are available:
   -data string
   -file fileName}}

test checksum.23 { md5 -file } {
    list [catch { blt::checksum md5 -file } msg] $msg
} {1 {value for "-file" missing}}

test checksum.24 { md5 -file files/blt98.gif } {
    list [catch {blt::checksum md5 -file files/blt98.gif} msg] $msg
} {0 c2189f7c1b9351c397914bb3cb9e3f35}

test checksum.25 { md5 -file badFile } {
    list [catch {blt::checksum md5 -file badFile} msg] $msg
} {1 {couldn't open "badFile": no such file or directory}}

test checksum.26 { md5 -file files/null.tcl } {
    list [catch {blt::checksum md5 -file files/null.tcl} msg] $msg
} {0 58eea01c3617046502779c6961f1a497}

test checksum.27 { md5 -file files/hobbes.xbm } {
    list [catch {blt::checksum md5 -file files/hobbes.xbm} msg] $msg
} {0 fcc740f89e035ad1736503f8b7aede14}

test checksum.28 { md5 -data } {
    list [catch { blt::checksum md5 -data } msg] $msg
} {1 {value for "-data" missing}}

test checksum.29 { md5 -data $data } {
    list [catch {blt::checksum md5 -data $data} msg] $msg
} {0 fcc740f89e035ad1736503f8b7aede14}

exit 0

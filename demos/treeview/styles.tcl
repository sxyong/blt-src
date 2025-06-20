#!../src/bltwish

package require Tk
package require BLT

proc GetPaths {} {
    global _app

    set file [file normalize [info script]]
    set _app(program) [info nameofexecutable]
    set dir [file dirname $file]
    set _app(home) $dir
    set _app(root) [file dirname $dir]
    foreach name { images scripts data bitmaps } {
        set _app($name) [file join $_app(root) $name]
    }
}
GetPaths

option add *ActiveColors 1

set tree [blt::tree create]    
set labels { 
    Aarhus Aaron Ababa aback abaft abandon abandoned abandoning
    abandonment abandons abase abased abasement abasements abases
    abash abashed abashes abashing abasing abate abated abatement
    abatements abater abates abating Abba abbe abbey abbeys abbot
    abbots Abbott abbreviate abbreviated abbreviates abbreviating
    abbreviation abbreviations Abby abdomen abdomens abdominal
    abduct abducted abduction abductions abductor abductors abducts
    Abe abed Abel Abelian Abelson Aberdeen Abernathy aberrant
    aberration aberrations abet abets abetted abetter abetting
    abeyance abhor abhorred abhorrent abhorrer abhorring abhors
    abide abided abides abiding Abidjan Abigail Abilene abilities
    ability abject abjection abjections abjectly abjectness abjure
    abjured abjures abjuring ablate ablated ablates ablating
    ablation ablative ablaze able abler ablest ably Abner abnormal
    abnormalities abnormality abnormally Abo aboard abode abodes
    abolish abolished abolisher abolishers abolishes abolishing
    abolishment abolishments abolition abolitionist abolitionists
    abominable abominate aboriginal aborigine aborigines abort
    aborted aborting abortion abortions abortive abortively aborts
    Abos abound abounded abounding abounds about above aboveboard
    aboveground abovementioned abrade abraded abrades abrading
    Abraham Abram Abrams Abramson abrasion abrasions abrasive
    abreaction abreactions abreast abridge abridged abridges
    abridging abridgment abroad abrogate abrogated abrogates
    abrogating abrupt abruptly abruptness abscess abscessed
    abscesses abscissa abscissas abscond absconded absconding
    absconds absence absences absent absented absentee
    absenteeism absentees absentia absenting absently absentminded
    absents absinthe absolute absolutely absoluteness absolutes
    absolution absolve absolved absolves absolving absorb
    absorbed absorbency absorbent absorber absorbing absorbs
    absorption absorptions absorptive abstain abstained abstainer
    abstaining abstains abstention abstentions abstinence
    abstract abstracted abstracting abstraction abstractionism
    abstractionist abstractions abstractly abstractness
    abstractor abstractors abstracts abstruse abstruseness
    absurd absurdities absurdity absurdly Abu abundance abundant
    abundantly abuse abused abuses abusing abusive abut abutment
    abuts abutted abutter abutters abutting abysmal abysmally
    abyss abysses Abyssinia Abyssinian Abyssinians acacia
    academia academic academically academics academies academy
    Acadia Acapulco accede acceded accedes accelerate accelerated
    accelerates accelerating acceleration accelerations
    accelerator accelerators accelerometer accelerometers accent
    accented accenting accents accentual accentuate accentuated
    accentuates accentuating accentuation accept acceptability
    acceptable acceptably acceptance acceptances accepted
    accepter accepters accepting acceptor acceptors accepts
    access accessed accesses accessibility accessible accessibly
    accessing accession accessions accessories accessors
    accessory accident accidental accidentally accidently
    accidents acclaim acclaimed acclaiming acclaims acclamation
    acclimate acclimated acclimates acclimating acclimatization
    acclimatized accolade accolades accommodate accommodated
    accommodates accommodating accommodation accommodations
    accompanied accompanies accompaniment accompaniments
    accompanist accompanists accompany accompanying accomplice
    accomplices accomplish accomplished accomplisher accomplishers
    accomplishes accomplishing accomplishment accomplishments
    accord accordance accorded accorder accorders according
    accordingly accordion accordions accords accost accosted
    accosting accosts account accountability accountable accountably
    accountancy accountant accountants accounted accounting
    accounts Accra accredit accreditation accreditations
    accredited accretion accretions accrue accrued accrues
    accruing acculturate acculturated acculturates acculturating
    acculturation accumulate accumulated accumulates accumulating
    accumulation accumulations accumulator accumulators
    accuracies accuracy accurate accurately accurateness accursed
    accusal accusation accusations accusative accuse accused
    accuser accuses accusing accusingly accustom accustomed
    accustoming accustoms ace aces acetate acetone acetylene
    Achaean Achaeans ache ached aches achievable achieve achieved
    achievement achievements achiever achievers achieves achieving
    Achilles aching acid acidic acidities acidity acidly acids
    acidulous Ackerman Ackley acknowledge acknowledgeable
    acknowledged acknowledgement acknowledgements acknowledger
    acknowledgers acknowledges acknowledging acknowledgment
    acknowledgments acme acne acolyte acolytes acorn acorns
    acoustic acoustical acoustically acoustician acoustics
    acquaint acquaintance acquaintances acquainted acquainting
    acquaints acquiesce acquiesced acquiescence acquiescent
    acquiesces acquiescing acquirable acquire acquired acquires
    acquiring acquisition acquisitions
}

set imageList {}
foreach file [glob -nocomplain $_app(images)/icons/*.png] {
    lappend imageList [list [image create picture -file $file] \
			   [file root [file tail $file]]]
}
set numImages [llength $imageList]
set imgCount 0
foreach label $labels {
    set value [expr { int($numImages * rand()) }]
    set data(textbox) $value
    set data(checkbox) [expr $value & 0x1]
    set data(pushbutton) [expr $value & 0x1]
    set data(combobox) $value
    set data(radiobutton) $value
    set imgNum [expr $imgCount % $numImages]
    set img [lindex $imageList $imgNum]
    set data(imagebox) $img 
    $tree insert 0 -label $label -data [array get data]
    incr imgCount
}
set view .ss.t 

proc FormatMenuEntry { id value } {
    if { $value == 1 } {
	return "directory"
    }
    return "file"
}

blt::scrollset .ss \
    -window $view \
    -xscrollbar .ss.x \
    -yscrollbar .ss.y 
blt::tk::scrollbar .ss.x
blt::tk::scrollbar .ss.y

set icon [image create picture -file $_app(images)/folder.gif]
set onImg [image create picture -file $_app(images)/icons/pdf.png]
set offImg [image create picture -file $_app(images)/icons/cancel.png]

blt::treeview $view \
    -width 0 \
    -height 4i \
    -selectmode multiple \
    -separator / \
    -tree $tree  -font "Arial 9"

# Pushbutton
$view style pushbutton pb \
    -icon $icon \
    -onvalue "1" -offvalue "0" \
    -offimage $offImg  \
    -onimage $onImg  \
    -showvalue yes

# Combobox
$view style combobox combo \
    -icon $icon \
    -menu $view.menu \

#    -showvalue 1 

blt::combomenu $view.menu  \
    -restrictwidth min \
    -textvariable textVar \
    -iconvariable iconVar \
    -yscrollbar $view.menu.ybar \
    -xscrollbar $view.menu.xbar 
blt::tk::scrollbar $view.menu.xbar 
blt::tk::scrollbar $view.menu.ybar

set count -1
foreach item $imageList {
    foreach { image name } $item break
    $view.menu add -text $name -icon $image -value [incr count]
    set iconMap($count) $image
    set textMap($count) $name
}


# Radiobutton
$view style radiobutton rb \
    -showvalue yes \
    -variable radiobutton \
    -icon $icon \
    -iconmap iconMap \
    -textmap textMap

# Checkbox
$view style checkbox cb \
    -icon $icon \
    -showvalue yes

# Textbox
$view style textbox tb \
    -icon $icon \
    -editor $view.editor \
    -iconmap iconMap \
    -textmap textMap \
    -edit yes \
    -fg red3
blt::comboeditor $view.editor  \
    -height { 0 2i }  \
    -yscrollbar $view.editor.ybar \
    -xscrollbar $view.editor.xbar
blt::tk::scrollbar $view.editor.xbar 
blt::tk::scrollbar $view.editor.ybar

$view column configure treeView -title "treeView" -edit yes \
    -sorttype dictionary 

# Imagebox
$view style imagebox ib \
    -icon $icon \
    -showvalue yes 

$view column insert end textbox -sorttype integer -style tb
$view column insert end checkbox -sorttype integer -style cb
$view column insert end pushbutton -sorttype integer -style pb
$view column insert end radiobutton -sorttype integer -style rb
$view column insert end combobox -sorttype integer -style combo \

#	-formatcommand FormatMenuEntry
$view column insert end imagebox -sorttype dictionary -style ib
$view sort configure -columns treeView 
focus $view

$view column configure all \
    -titleborderwidth 1 -borderwidth 1 -relief sunken -titlefont "Arial 10"

blt::table . \
    0,0 .ss  -fill both 

wm protocol . WM_DELETE_WINDOW { destroy . }

bind $view <Enter> { focus %W }
$view open root -recurse -depth 0

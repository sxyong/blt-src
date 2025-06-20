# -*- mode: tcl; indent-tabs-mode: nil -*- 
#
# bltFilmstrip.tcl
#
# Bindings for the BLT filmstrip widget.
#
# Copyright 2015 George A. Howlett. All rights reserved.  
#
#   Redistribution and use in source and binary forms, with or without
#   modification, are permitted provided that the following conditions are
#   met:
#
#   1) Redistributions of source code must retain the above copyright
#      notice, this list of conditions and the following disclaimer.
#   2) Redistributions in binary form must reproduce the above copyright
#      notice, this list of conditions and the following disclaimer in the
#      documentation and/or other materials provided with the
#      distribution.
#   3) Neither the name of the authors nor the names of its contributors
#      may be used to endorse or promote products derived from this
#      software without specific prior written permission.
#   4) Products derived from this software may not be called "BLT" nor may
#      "BLT" appear in their names without specific prior written
#      permission from the author.
#
#   THIS SOFTWARE IS PROVIDED ''AS IS'' AND ANY EXPRESS OR IMPLIED
#   WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF
#   MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
#   DISCLAIMED. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE
#   LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
#   CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
#   SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR
#   BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
#   WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE
#   OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN
#   IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
#

namespace eval blt::Filmstrip {
    variable _private
}

bind BltFilmstrip <Leave> { 
    %W spacing deactivate
    %W deactivate
}

bind BltFilmstrip <ButtonRelease-1> { 
    %W configure -griprelief raised
}

bind BltFilmstrip <KeyPress-Left> { 
    %W grip move -10 0 
}
bind BltFilmstrip <KeyPress-Right> { 
    %W grip move 10  0 
}
bind BltFilmstrip <KeyPress-Up> { 
    %W grip move 0 -10 
}
bind BltFilmstrip <KeyPress-Down> { 
    %W grip move 0 10 
}
bind BltFilmstrip <Shift-KeyPress-Left> { 
    %W grip move -100 0 
}
bind BltFilmstrip <Shift-KeyPress-Right> { 
    %W grip move 100  0 
}
bind BltFilmstrip <Shift-KeyPress-Up> { 
    %W grip move 0 -100 
}
bind BltFilmstrip <Shift-KeyPress-Down> { 
    %W grip move 0 100
}


# ----------------------------------------------------------------------
#
# Init
#
#	Invoked from C whenever a new filmstrip widget is created.
#	Sets up the default bindings for the all frame entries.  
#	These bindings are local to the widget, so they can't be 
#	set through the usual widget class bind tags mechanism.
#
# Arguments:	
#	widget		filmstrip widget
#
# ----------------------------------------------------------------------

proc blt::Filmstrip::Init { w } {
    # Activate background as you enter a frame.
    $w bind all <Enter> {
        %W activate [%W index current]
    }
    # Deactivate background when you leave a frame.
    $w bind all <Leave> {
        %W deactivate
    }
    # Set scroll anchor on left mouse click.
    $w bind all <ButtonPress-1> {
        set _private(x) %X
        set _private(y) %Y
        %W grip anchor %X %Y
    }
    # Scroll the frame 
    $w bind all <B1-Motion> {
        %W grip mark %X %Y
    }
    # If the mouse wasn't moved moved more than a small amount invoke the
    # command associated with the frame.
    $w bind all <ButtonRelease-1> {
        if { (abs(%X - $_private(x)) < 4) &&
             (abs(%Y - $_private(y)) < 4) } {
            %W invoke [%W index current]
        }
        %W configure -griprelief raised
    }
    # Display grip when entering spacing between frames.
    $w spacing bind all <Enter> {
        %W spacing activate [%W index current]
    }
    # Restore the color of the spacing to the normal widget background
    # color when leaving the spacing.
    $w spacing bind all <Leave> {
        %W spacing deactivate
    }
    # Clicking anywhere on the spacing (you don't have to be over the grip)
    # is like clicking on a button.  Change the relief of the grip appear
    # like a pressed button and set the anchor for scrolling.
    $w spacing bind all <ButtonPress-1> {
        %W configure -griprelief sunken
        %W grip anchor %X %Y
    }
    # Moving the pointer with the mouse button clicked, scrolls the filmstrip.
    # Set the mark of the grip, effectively scrolling the filmstrip.
    $w spacing bind all <B1-Motion> {
        %W grip mark %X %Y
    }
    # Release the mouse button and restore the appearance of the grip.
    # Set the mark on last time.
    $w spacing bind all <ButtonRelease-1> {
        %W configure -griprelief raised
        %W grip mark %X %Y
    }
}


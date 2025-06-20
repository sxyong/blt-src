
===============
blt::styledtext
===============

-----------------------------------------------------
Create and manage styledtext objects for BLT widgets.
-----------------------------------------------------

.. include:: man.rst
.. include:: toc.rst

SYNOPSIS
--------

**blt::styledtext create** ?\ *styledTextName*\ ? ?\ *option* *value* ... ?

**blt::styledtext destroy**  ?\ *styledTextName* ... ?

**blt::styledtext exists** *styledTextName*

**blt::styledtext names** ?\ *pattern* ... ?

DESCRIPTION
-----------

The **blt::styledtext** command creates styled text objects that represent
text as separate text items.  Each item can its own style such as font and
color. Images and special unicode characters can also be included.
Styledtext objects are used with the **-styledtext** options of the BLT
widgets to describe how to draw the non-editable text.

INTRODUCTION
------------

Styledtext objects offer a middle ground between the simple text of the Tk
label and the full-featured Tk text widgets.  For example, you can use
styledtext objects to display styled text in a tooltip window using the
BLT's version of Tk label widget.

Text is represented by items (image, special character, or text) that can
have their own style settings (font, color, etc).  These style settings
override the settings of the widget they are used in.

Styledtext objects communicate with the widgets that are using them,
notifying of changes in the text or when they are destroyed.  Like fonts
and colors, styledtext objects are automatically released when they are no
longer used by widgets.  You don't have to delete them.

SYNTAX
------

The following operations are available for the **blt::styledtext** command:

  **blt::styledtext create** ?\ *styledTextName*\ ? ?\ *option* *value* ... ?
    Creates a *styledtext* object. If no *styledTextName* argument is
    present, then the name of the *styledtext* is automatically generated in
    the form "styledtext0", "styledtext1", etc.

    When a styledtext object is created a TCL command by the same name is
    also created.  This command is used to access the styledtext object.
    Deleting this command also deletes the styledtext object.

    Another *styledtext* object can not already exist as *styledTextName*.

    *Option* and *value* are listed in the **configure** operation below.

  **blt::styledtext destroy** ?\ *styledTextName* ... ?
    Deletes one of more styledtext objects.  The TCL command associated with
    *styledTextName* is also removed.  Widgets using the styled text object
    are notified that the object has been removed, effectively clearing
    the text in the widget.

  **blt::styledtext exists** *styledTextName*
    Indicates if the styledtext object *styledTextName*
    exists. *StyledTextName* is the name of a styledtext object created by
    the **create** operation. Returns "1" if the named styledtext exists, "0"
    otherwise.

  **blt::styledtext names** ?\ *pattern* ... ?
    Returns the names of all the styledtext objects.  If one or more *pattern*
    arguments are provided, then the name of any styledtext matching
    *pattern* will be returned. *Pattern* is a **glob**\-style pattern.
    Matching is done in a fashion similar to that used by the TCL **glob**
    command.

OPERATIONS
----------

Once you create a styledtext object, you can use its TCL command to query
or modify it.  The general form of the command is
 
  *styledTextName* *operation* ?\ *arg* ... ?

Both *operation* and its arguments determine the exact behavior of the
command.  The operations available for *styledtext* objects are listed
below.

  *styledTextName* **append** ?\ *text styleName* ... ?
    Appends one of more text items to the styledtext object.  The order of
    the text items will be the order that they appear in the widget.
    *Text* is a text string of arbitrary characters.  By default newlines
    ("\\n") in the text create line breaks.  Each text item has a style
    associated with it, designated by *styleName*.  The style indicates how
    to display the text item: color, font, etc.  A style *styleName* must
    have been previously created. If *styleName* is the empty string ""
    then the widget's style attributes will be applied to the text.

  *styledTextName* **cget** *option* 
    Gets the value associated with the styledtext configuration option
    *option*.  *Option* may have any of the values accepted by the
    **configure** operation described below.

  *styledTextName* **char append**  ?\ *charName styleName* ... ?
    Appends one of more special characters to the styledtext object.
    *CharName* is the name of the special character.  Each character has a
    style associated with it, designated by *styleName*.  The style
    indicates how to display the text item: color, font, etc.  A style
    *styleName* must have been previously created. If *styleName* is the
    empty string "" then the widget's style attributes will be applied to
    the characters.

  *styledTextName* **char names**  ?\ *pattern* ... ?
    Returns the names of all the special characters available.  If one or
    more *pattern* arguments are provided, then the name of any special
    character matching *pattern* will be returned. *Pattern* is a
    **glob**\-style pattern.  Matching is done in a fashion similar to that
    used by the TCL **glob** command.

  *styledTextName* **clear** 
    Clears the styledtext object of all items, effectively erasing the
    text.  Widgets using the object will be notified of the change.  Please
    note that Tk images used by image items are not automatically deleted.

  *styledTextName* **configure** ?\ *option*\ ? ?\ *value*\ ? ?\ *option* *value* ... ?
    Queries or modifies the configuration options of the object.  If no
    *option* is specified, returns a list describing all of the available
    options for *styledTextName* (see **Tk_ConfigureInfo** for information
    on the format of this list).  If *option* is specified with no *value*,
    then the command returns a list describing the one named option (this
    list will be identical to the corresponding sublist of the value
    returned if no *option* is specified).  If one or more *option*-*value*
    pairs are specified, then the command modifies the given styledtext
    object option(s) to have the given value(s); in this case the command
    returns an empty string.  *Option* and *value* are as follows.

      **-deletecommand** *cmdString*
	Specifies a TCL command to be called just before the styledtext object
	is destroyed.  This can be used to automatically delete objects used
	by the styledtext object such as Tk images.

      **-styledtext** *string*
        Not implemented. Specifes a styledtext string to be read into the
        object.  Replaces the current text in the object.

      **-text** *string*
        Not implemented. Specifes a text string to be read into the
        object. Replaces the current text in the object.

  *styledTextName* **extents**  ?\ *option*\ ? ?\ *value*\ ? ?\ *option* *value* ... ?
    Returns a list of the width and height required by the styled text.
    This command is used mostly for debugging.

  *styledTextName* **get** 
    Returns the text string representing all the text items in the object.
    Image items will not be represented.

  *styledTextName* **image append**  *imageName*  ?\ *option*\ ? ?\ *value*\ ? ?\ *option* *value* ... ?
    Appends an image item the styledtext object.  *ImageName* is the name of
    a Tk image.  If one or more *option*-*value* pairs are specified, then
    the command modifies the given image option(s) to have the given
    value(s); in this case the command returns an empty string.  *Option* and
    *value* are as follows.

      **-height** *numPixels*
	Specifies the requested height of image.   *NumPixels* is a non-negative
	value indicating the height of *imageName* in pixels.  It may have any
	of the forms accept able to **Tk_GetPixels**, such as "200" or "2.4i".
	If *numPixels* is 0, then the height of the image is used.
	The default is "0".

      **-padx**  *numPixels*
	Sets the padding to the left and right of the image.  *NumPixels* can
	be a list of one or two screen distances.  If *numPixels* has two
	elements, the left side of the image is padded by the first distance
	and the right side by the second.  If *numPixels* has just one
	distance, both the left and right sides are padded evenly.  The default
	is "0".

      **-pady**  *numPixels*
	Sets the padding above and below the image.
	*NumPixels* can be a list of one or two screen distances.  If
	*numPixels* has two elements, the area above the image is padded by the
	first distance and the area below by the second.  If *numPixels* is
	just one distance, both the top and bottom areas are padded evenly.
	The default is "4".

      **-offset** *numPixels*
	Specifies the amount to offset the image.  If *NumPixels* is
	negative it specifies the screen distance to raise the image.  If
	*NumPixels* is positive it specifies the screen distance to lower
	the image.  *NumPixels* may have any of the forms accept able to
	**Tk_GetPixels**, such as "200" or "2.4i".  If *numPixels* is 0,
	then no offset it applied.  The default is "0".

      **-width** *numPixels*
	Specifies the requested width of image.   *NumPixels* is a non-negative
	value indicating the width of *imageName* in pixels.  It may have any
	of the forms accept able to **Tk_GetPixels**, such as "200" or "2.4i".
	If *numPixels* is 0, then the width of the image is used.
	The default is "0".

  *styledTextName* **image names**  ?\ *pattern* ... ?
    Returns the names of all the images used by the styledtext object.  If
    one or more *pattern* arguments are provided, then the name of any image
    name matching *pattern* will be returned. *Pattern* is a **glob**\-style
    pattern.  Matching is done in a fashion similar to that used by the TCL
    **glob** command.

    This operation can be used with the **-deletecommand** option to
    automatically delete images after the styledtext has been destroyed.

  *styledTextName* **style create** ?\ *styleName*\ ?  ?\ *option*\ ? ?\ *value*\ ? ?\ *option* *value* ... ?
    Creates a new text style. Styles are attributes applied to to text items,
    such as font or color.  If no *styleName* argument is present, then the
    name of the style is automatically generated in the form "style0",
    "style1", etc. Another style can not already exist as *styleName*.  This
    command returns the name of style.  *Option* and *value* are listed
    below.

      **-activecolor** *colorName*
	Specifies the color of the text when the widget's state is active.
	If *colorName* is "", the widget's text color is used.  The default
	is "".

      **-background** *bgName*
	Specifies the background color of the text. *BgName* may be a color
	name or the name of a background object created by the
	**blt::background** command. If *bgName* is "", no background color is
	drawn.  The default is "".

      **-color** *colorName*
	Specifies the color of the text when the widget's state is normal.
	If *colorName* is "", the widget's text color is used.  The default
	is "".

      **-disabledcolor** *colorName*
	Specifies the color of the text when the widget's state is disabled.
	If *colorName* is "", the widget's text color is used.  The default
	is "".

      **-font**  *fontName*
	Specifies the font for the text. If *fontName* is "", the widget's font
	is used.  The default is "".

      **-foreground** *colorName*
	Same as **-color**.

      **-justify**  *justifyName*
	Specifies how the text should be justified.  This matters only when the
	text contains more than one line of text. *JustifyName* must be
	"left", "right", "center", or "".  If *justifyName* is "", then the
	widget's justification setting is used.

      **-linecolor** *colorName*
	Specifies the color of the underline or strike-through line.
	If *colorName* is "", the widget's text color is used.  The default
	is "".

      **-linethickness** *numPixels*
	Specifies the width of the underline or strike-through line.
	The default is 3.

      **-preserve** *type*
	Specifies the types of whitespace characters to preserve when processing
	text items.  *Type* can be one of the following.

	**newline**
	  Specifies to process all spaces and tabs, preserving newlines.
	  Newlines will designate line breaks.

	**none**
	  Specifies to process all types of whitespace.  Whitespace
	  characters are reduced to a single space.  Leading space starting a
	  line is removed.

	**tabs**
	  Specifies to process all newlines and and spaces, preserving tabs.
	  Tabs will designate tab stops.

	**whitespace**
	  Specifies to preserve all types of whitespace. Newlines will
	  designate line breaks.  Tabs will designated tab stops.  Multiple
	  whitespace characters will be retained verbatim.

	The default is "whitespace".

      **-strikethrough** *boolean*
	If *boolean* is true, this indicates to draw a strike-through line
	through the middle of the text.  The default is 0.

      **-tabs** *tabList*
	Specifies a set of tab stops. *TabList* is a TCL list of positive
	screen distances representing the positions of the tab stops, each of
	which is a distance relative to the left text. If the list of tab stops
	does not have enough elements to cover all of the tabs in a text line,
	then the width of a space is used for further tab stops.
	Tab stops must be monotonically increasing.  It is an error is a tab
	stop is less than the previous.

	If *tabList* is the empty string "", then the **-tabwidth** option
	is used. The default is "".

      **-tabwidth** *numPixels*
	Specifies a width a tab. *NumPixels* is a screen distance representing
	the tab width.  If *numPixels* is less than or equal to 0, then 
	the widget's tabwidth is used. If neither the style or widget's
	tabwidth is set, then the width of a tab is the width of a space.
	The default is 0.

      **-underline** *boolean*
	If *boolean* is true, this indicates to draw a line under
	the baseline of the text.  The default is 0.

      **-wraplength** *numPixels*
	Specifies the distance to wrap text.  Text is first wrapped on
	word boundaries.  If the text is bigger than a single line, it is
	then wrapped on the nearest character.  If *numPixels* is 0, then
	the widget's -wraplength value is used.

  *styledTextName* **style delete** ?\ *styleName* ... ?
    Deletes one of more styles.  *StyleName* is the name of a style created
    by the **style create** operation. Text items currently using *styleName*
    will revert to the widget's style attributes.

  *styledTextName* **style exists** *styleName* 
    Indicates if there is a style named *styleName* in  *styledTextName*.
    *StyledTextName* is the name of a styledtext object created by
    the **create** operation. Returns "1" if the named style exists, "0"
    otherwise.

  *styledTextName* **style names**  ?\ *pattern* ... ?
    Returns the names of all the styles used by the styledtext object.  If
    one or more *pattern* arguments are provided, then the name of any style
    name matching *pattern* will be returned. *Pattern* is a **glob**\-style
    pattern.  Matching is done in a fashion similar to that used by the TCL
    **glob** command.

EXAMPLE
-------

Create a *styledtext* object with the **blt::styledtext** command.

 ::

    package require BLT

    set text [blt::styledtext create]
    $text style create bold -font {arial 12 bold}
    $text style create underline -underline yes -linecolor red3
    $text append \
	"This " bold \
	"is a " "" \
	"line" underline \
	" of text\n"
    $text append "Another line of text\n"
    set image [image create picture ~/myImage.png]
    $text image append $image 

    blt::tk::label .l -styledtext $text 
    blt::table . 0,0 .l -fill both
    
You can remove the styledtext object with the class **destroy** operation.

 ::

    blt::styledtext destroy $text
     
But you don't have to manually remove it.  The styledtext object is
automatically removed when the widget is done using the object either
by reconfiguring the widget or destroying the widget.

 ::

    .l configure -styledtext ""
    destroy .l
     

Please note the following:

1. The styledtext objects created by the **blt::styledtext** command are only
   recognized by BLT widgets.

4. Styledtext objects are reference counted.  When no widget is no longer using
   the styledtext object, it is automatically freed.
   
KEYWORDS
--------
styledtext, window


COPYRIGHT
---------

2015 George A. Howlett. All rights reserved.

Redistribution and use in source and binary forms, with or without
modification, are permitted provided that the following conditions are
met:

 1) Redistributions of source code must retain the above copyright
    notice, this list of conditions and the following disclaimer.
 2) Redistributions in binary form must reproduce the above copyright
    notice, this list of conditions and the following disclaimer in
    the documentation and/or other materials provided with the distribution.
 3) Neither the name of the authors nor the names of its contributors may
    be used to endorse or promote products derived from this software
    without specific prior written permission.
 4) Products derived from this software may not be called "BLT" nor may
    "BLT" appear in their names without specific prior written permission
    from the author.

THIS SOFTWARE IS PROVIDED ''AS IS'' AND ANY EXPRESS OR IMPLIED WARRANTIES,
INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY
AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY DIRECT, INDIRECT,
INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT
NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
(INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF
THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.

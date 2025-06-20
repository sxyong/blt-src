========
blt::afm
========

-----------------------------------
Query Adobe Font Metrics AFM files.
-----------------------------------

.. include:: man.rst
.. include:: toc.rst

SYNOPSIS
--------

**blt::afm** *operation* ?\ *args*\ ...?

DESCRIPTION
-----------

The **blt::afm** command provide a utility for viewing Adobe Font Metrics
files.

SYNTAX
------

**blt::afm info** *fileName* *arrayName*
  Populates a TCL array named *arrayName* with the values of the AFM file.
  The name/value pairs of the array represent the data in the AFM file.
  The following fields are returned:

  **familyName** *string*
    The name of the typeface family to which the font belongs.
    
  **fontName** *string*
    Name of the font program as presented to the PostScript language
    **findfont** operator.

  **fullName** *string*
    The full text name of the font.
    
  **version** *string*
    Font program version identifier. Matches the string found in the
    **FontInfo** dictionary of the font program itself.

  **weight** *string*
    Weight of the font. 
    
  **encodingScheme** *string*
    String indicating the default encoding vector for this font program.

  **mappingScheme** *integer*
    Integer code describing the mapping scheme.
    
  **escChar** *integer*
    The byte value of the escape character used for this escape-mapped font
    program.
    
  **comment** *string*
    The text string is arbitrary and should be ignored.
    
  **characterSet** *string*
    String describing the character set (glphy complement) of this font
    program.

  **underlinePosition** *number*
    Distance from the baseline for centering underlining strokes. This
    can be interpreted as a y-displacement for the writing direction 0,
    and an x-displacement for writing direction 1.
    
  **underlineThickness** *number*
    This is the stroke width for underlining, and is generally proportional
    to the stroke widths of the characters in the font program.
    
  **italicAngle** *number*
    Angle (in degrees counter-clockwise from the vertical) of the dominant
    vertical strokes of the the font.  For non-italic fonts, this angle
    will be zero.
    
  **capHeight** *number*
    Usually the y-value of the top of the capital H. If this font program
    contains no capital H, this keyword might be missing of number might
    be 0.
    
  **xHeight** *number*
    Typically the y-vaue of the top of the lowercase x.  If this font
    program contains no lowercase x, this keyword might be missing of
    number might be 0.

  **ascender** *number*
    For roman font programs: usually the y-value of the top of the
    lowercase d.  If this font program contains no lowercase d, this
    keyword might be missing of number might be 0.

  **descender** *number*
    For roman font programs: usually the y-value of the bottom of the
    lowercase p.  If this font program contains no lowercase p, this
    keyword might be missing of number might be 0.

  **isFixedPitch** *boolean*
    If the *boolean* is true, this indicates the vVector is the same for
    every character in this font. 
    
  **isBaseFont** *boolean*
    *Boolean* is true if this font program is a base font and false otherwise.

  **isCIDFont** *boolean*
    If the *boolean* is true, the font is a CID-keyed font, and the metrics
    are in CID number order. If CID number is omitted, there is no character
    for the code point.

  **isFixedV** *boolean*
    If *boolean* is true, this indicates the **vVector* is the same for
    every character in this font.
    
  **numCharMetrics** *integer*
    The number of char metrics.
    
  **numComposites** *integer*
     The number of composites.
  **numDirection** *integer*
     The number of directions.

  **numKernPairs** *integer*
     The number of kern paris.
     
  **numTrackKern** *integer*
    The number of track kerns.
    
  **vvector x** *number*

  **vVector y** *number*
   
  **stdHW** *string*

  **stdVW** *string*

**blt::decode base64** *encodedString*  ?\ *switches*\ ...?
  Decodes *encodedString* returning the decoded string. *EncodeString* is a
  base64 encoded string. It may contain whitespace, but the number of
  encoded characters must be a mulitple of 4.  Invalid characters normally
  return an error unless the **-ignorebadchars** switch is present. The
  following switches are available:

  **-data** *varName*
    Specifies a TCL variable to contain the decoded string.
    If *varName* is "", then no variable is written.  The default is "".

  **-file** *fileName*
    Specifies the name of a file or channel to contain the decoded string.
    If *fileName* is "", then no file is written. The default is "".
  
  **-ignorebadchars** 
    Indicates to ignore invalid characters in *encodedString*.
    The default is to return an error when an invalid character is found.

**blt::afm fontmap** ?\ *arrayName*\ ?
  Returns a TCL list of the map of System font family names to PostScript
  family font names.  If an *arrayName* argument is present, it is the name
  of a TCL array variable that will be populated with the font map.

**blt::afm info** *fileName* arrayName
  Populates *arrayName* with the variable name/values read from the AFM file.
  *ArrayName* is the name of TCL array variable. The variable does not already
  have to exist.

  The encoded string is returned. The following switches are available:

  **-brackets**
     Indicates to add beginning and ending brackets "<-" and "->"  to
     the resulting encoded string
     
  **-data** *varName*
    Specifies a TCL variable to contain the encoded string.
    If *varName* is "", then no variable is written. The default is "".

  **-file** *fileName*
    Specifies the name of a file or channel to contain the encoded string.
    If *fileName* is "", then no file is written. The default is "".

  **-pad** *padString*
    Specifies a string to prefix to each line of encoded characters.
    The default is "".
    
  **-wrapchars** *wrapString*
    Specifies a string to append to each line of encoded characters.
    The default is "\n".
  
  **-wraplength** *numChars*
    Specifies the number of encoded characters on each line.  This does not
    include the padding or wrap chararacters (see the **-pad** and
    **-wrapchars** switches). If *numChars* is 0, then no line wrapping
    is performed. The default is 65.

**blt::afm measure** *fontName* *string*

**blt::afm metrics** *fontName*  ?\ *option*\ ?
  Encodes *binaryString* with base64 encoding.  The encoded string is
  returned. The following switches are available:

  **-data** *varName*
    Specifies a TCL variable to contain the encoded string.
    If *varName* is "", then no variable is written. The default is "".

  **-file** *fileName*
    Specifies the name of a file or channel to contain the encoded string.
    If *fileName* is "", then no file is written. The default is "".
  
  **-pad** *padString*
    Specifies a string to prefix to each line of encoded characters.
    The default is "".
    
  **-wrapchars** *wrapString*
    Specifies a string to append to each line of encoded characters.
    The default is "\n".
  
  **-wraplength** *numChars*
    Specifies the number of encoded characters on each line.  This does not
    include the padding or wrap chararacters (see the **-pad** and
    **-wrapchars** switches). If *numChars* is 0, then no line wrapping
    is performed. The default is 76.

**blt::afm names** ?\ *pattern*\ ...?
  Encodes *binaryString* with base64 encoding.  The encoded string is
  returned. The following switches are available:

  **-data** *varName*
    Specifies a TCL variable to contain the encoded string.
    If *varName* is "", then no variable is written. The default is "".

  **-file** *fileName*
    Specifies the name of a file or channel to contain the encoded string.
    If *fileName* is "", then no file is written. The default is "".
  
  **-lowercase**
    Indicates to encode characters A through F as a through f respectively.
    The default is use upper case characters.
    
  **-pad** *padString*
    Specifies a string to prefix to each line of encoded characters.
    The default is "".
    
  **-wrapchars** *wrapString*
    Specifies a string to append to each line of encoded characters.
    The default is "\n".
  
  **-wraplength** *numChars*
    Specifies the number of encoded characters on each line.  This does not
    include the padding or wrap chararacters (see the **-pad** and
    **-wrapchars** switches). If *numChars* is 0, then no line wrapping
    is performed. The default is 60.

**blt::afm psfamily** *familyName*
  Decodes the contents of *fileName* returning the decoded ascii85 string.
  *FileName* is a file whose contents are ascii85 encoded.  The file may
  contain whitespace.  Invalid characters normally return an error unless
  the **-ignorebadchars** switch is present.  The special 'z' and 'y'
  encode characters are expanded automatically.  The following switches are
  available:

  **-data** *varName*
    Specifies a TCL variable to contain the decoded string.
    If *varName* is "", then no variable is written.

  **-file** *fileName*
    Specifies the name of a file or channel to contain the decoded string.
    If *fileName* is "", then no file is written. The default is "".
  
  **-ignorebadchars** 
    Indicates to ignore invalid characters in *encodedString*.
    The default is to return an error when an invalid character is found.

**blt::fdecode base64** *fileName*  ?\ *switches*\ ...?
  Decodes the contents of *fileName* returning the decoded base64 string.
  *FileName* is a file whose contents are base64 encoded.  The file may
  contain whitespace, but the number of encoded characters must be a
  mulitple of 4.  Invalid characters normally return an error unless the
  **-ignorebadchars** switch is present. The following switches are
  available:

  **-data** *varName*
    Specifies a TCL variable to contain the decoded string.
    If *varName* is "", then no variable is written.  The default is "".

  **-file** *fileName*
    Specifies the name of a file or channel to contain the decoded string.
    If *fileName* is "", then no file is written. The default is "".
  
  **-ignorebadchars** 
    Indicates to ignore invalid characters in *encodedString*.
    The default is to return an error when an invalid character is found.

**blt::fdecode hexadecimal** *fileName*  ?\ *switches*\ ...?
  Decodes the contents of *fileName* returning the decoded hexadecimal string.
  *FileName* is a file whose contents are hexadecimal encoded.  The file
  may contain whitespace, but the number of encoded characters must be a
  mulitple of 2.  Invalid characters normally return an error unless the
  **-ignorebadchars** switch is present.  The following switches are
  available:

  **-data** *varName*
    Specifies a TCL variable to contain the decoded string.
    If *varName* is "", then no variable is written. The default is "".

  **-file** *fileName*
    Specifies the name of a file or channel to contain the decoded string.
    If *fileName* is "", then no file is written. The default is "".
  
  **-ignorebadchars** 
    Indicates to ignore invalid characters in *encodedString*.
    The default is to return an error when an invalid character is found.
    
**blt::fencode ascii85** *fileName*  ?\ *switches*\ ...?
  Encodes the contents of *fileName* with ascii85 encoding returning the
  encoded string.  *FileName* is a file whose contents are treated as
  binary.  The encoded string is returned. The following switches are
  available:

  **-brackets**
     Indicates to add beginning and ending brackets "<-" and "->"  to
     the resulting encoded string
     
  **-data** *varName*
    Specifies a TCL variable to contain the encoded string.
    If *varName* is "", then no variable is written. The default is "".

  **-file** *fileName*
    Specifies the name of a file or channel to contain the encoded string.
    If *fileName* is "", then no file is written. The default is "".

  **-foldzeros**
    Indicates to encode a 4-byte block of zeros as a single 'z' character.
    By default, no compression is performed.

  **-foldspaces**
    Indicates to encode a 4-byte block of spaces as a single 'y' character.
    By default, no compression is performed.

  **-pad** *padString*
    Specifies a string to prefix to each line of encoded characters.
    The default is "".
    
  **-wrapchars** *wrapString*
    Specifies a string to append to each line of encoded characters.
    The default is "\n".
  
  **-wraplength** *numChars*
    Specifies the number of encoded characters on each line.  This does not
    include the padding or wrap chararacters (see the **-pad** and
    **-wrapchars** switches). If *numChars* is 0, then no line wrapping
    is performed. The default is 60.

**blt::fencode base64** *fileName*  ?\ *switches*\ ...?
  Encodes the contents of *fileName* with base64 encoding returning the
  encoded string.  *FileName* is a file whose contents are treated as
  binary.  The encoded string is returned. The following switches are
  available:

  **-data** *varName*
    Specifies a TCL variable to contain the encoded string.
    If *varName* is "", then no variable is written. The default is "".

  **-file** *fileName*
    Specifies the name of a file or channel to contain the encoded string.
    If *fileName* is "", then no file is written. The default is "".
  
  **-pad** *padString*
    Specifies a string to prefix to each line of encoded characters.
    The default is "".
    
  **-wrapchars** *wrapString*
    Specifies a string to append to each line of encoded characters.
    The default is "\n".
  
  **-wraplength** *numChars*
    Specifies the number of encoded characters on each line.  This does not
    include the padding or wrap chararacters (see the **-pad** and
    **-wrapchars** switches). If *numChars* is 0, then no line wrapping
    is performed. The default is 76.

**blt::fencode hexadecimal** *fileName*  ?\ *switches*\ ...?
  Encodes the contents of *fileName* with hexadecimal encoding returning
  the encoded string.  *FileName* is a file whose contents are treated as
  binary.  The encoded string is returned. The following switches are
  available:

  **-data** *varName*
    Specifies a TCL variable to contain the encoded string.
    If *varName* is "", then no variable is written. The default is "".

  **-file** *fileName*
    Specifies the name of a file or channel to contain the encoded string.
    If *fileName* is "", then no file is written. The default is "".
  
  **-lowercase**
    Indicates to encode characters A through F as a through f respectively.
    The default is use upper case characters.
    
  **-pad** *padString*
    Specifies a string to prefix to each line of encoded characters.
    The default is "".
    
  **-wrapchars** *wrapString*
    Specifies a string to append to each line of encoded characters.
    The default is "\n".
  
  **-wraplength** *numChars*
    Specifies the number of encoded characters on each line.  This does not
    include the padding or wrap chararacters (see the **-pad** and
    **-wrapchars** switches). If *numChars* is 0, then no line wrapping
    is performed. The default is 60.


EXAMPLE
-------

You supply the BASE64 formatted data **blt::base64** command with either the
**-data** or **-file** switches.  One of these switches must be used.

  ::

     package require BLT

     set base64data {
       a,b,c,d,e,f
       1,2,3,4,5
       A,B,C,D
       1,2,3
     }
     # Read BASE64 data from variable base64data.
     blt::encode parse -data $base64data 

The **guess** operation can be used to probe the data for the most
common separator character.

  ::

     set sep [blt::base64 guess -data $base64data -possiblesepartors "|\t"]


KEYWORDS
--------

base64, ascii85, hexadecimal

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

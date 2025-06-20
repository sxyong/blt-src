
This is version 4.0 of the BLT library.  It's an extension to the
Tcl/Tk toolkit.  You simply compile and link with the Tcl/Tk
libraries. It does not require the Tcl or Tk source files.

BLT is available from 

    www.sourceforge.net/projects/blt/files

This release has been built and tested with the following Tcl/Tk
versions:

        Tcl/Tk 8.0 thru 8.6

Tcl 7.6/Tk 4.2 isn't supported any more.  If you need Tcl 7.x, use the
2.4z release.

What is BLT? 

  The BLT toolkit extends Tcl and Tcl to and new widgets and commands.  It
  has plotting widgets (X-Y graph, barchart, stripchart), a powerful
  geometry manager, a new canvas item, tree and table data objects.

WIDGETS
=======

  BLT has X-Y graph, barchart, and stripchart widgets that are both easy to
  use and customize.  All the widgets work with BLT vector data objects,
  which makes it easy to manage data.

  blt::graph

    Displays 2-dimension data as line graph.  Output in  various formats
    SVG, PS, PDF, PNG, etc.
    
  blt::barchart

  blt::stripchart

    .. image:: ../../blt/doc/images/snap.png
       :width: 500

  blt::contour
    Displays 2-dimension data as line graph.  Output in  various formats
    SVG, PS, PDF, PNG, etc.

    .. image:: ../../blt/doc/images/dental.png
       :width: 500

  blt::tabset
    Displays a series of tabbed folders where only one folder at a time is
    displayed. A folder can contain a Tk widget that is displayed when the
    folder is displayed.  Can be used either as a tab notebook or simple
    tabset.  Supports multi-tiered sets of tabs and scrolling.  Notebook
    pages can be torn-off into separate windows and later put back.
  
  blt::treeview
    The *treeview* widget displays hierarchical data as a tree.  Data is
    represented as nodes in a general-ordered tree.  Each node can have
    sub-nodes and these nodes can in turn can have their own children.  The
    tree and it data is displayed as a table: each row of the table
    represents a node in the tree.  The tree (hierarchical view) is
    displayed in its own column.  Other columns can be display tree
    variables on either side.

  blt::tableview
    Displays a general ordered tree which may be built 
	on-the-fly or all at once.

  blt::listview

  blt::comboentry

  blt::combomenu

  blt::comboframe

  blt::combobutton

  blt::combotree

  blt::comboeditor

  blt::scale

  blt::scrollbar

IMAGE TYPES
===========

  picture

GEOMETRY MANAGERS
=================

  Geometry managers manage the geometry of the widgets. They manage the
  placement and size of the windows (widgets).  BLT has several geometry
  managers.

  blt::scrollset
    Manages a widget and optionally two scrollbars.  The scrollbars are
    automatically displayed when need, and hidden when they are not.
    Can scroll both widgets with and without native scrolling capabilities.    

  blt::table
    A table-based geometry manager. Lets you specify widget layouts by
    row and column positions in the table. Unlike the packer or grid, you
    can finely control and constrain window sizes.

  blt::drawerset

  blt::paneset

  blt::filmstrip

  blt::htext
    A simple hypertext widget. Allows text and Tk widgets to
    be combined in a scroll-able text window.  Any Tk widget 
    can be embedded and used to form hyper-links.  Other 
    options allow for selections and text searches.

CANVAS ITEMS
============

  BLT has two additional canvas items.  They can be used with all the
  Tk canvas items and have Postscript output.

  label
    A **label** canvas item displays a string of characters on the screen.
    The text must use a single font. It can occupy multiple lines on the
    screen (if it contains newlines). The label may also optionally display
    a rectangular filled background or outline. The item can be both
    rotated and scaled. If you can use canvas' **scale** operation the
    label text will scale.

  eps
    An new item is added to the Tk canvas for handling encapsulated
    PostScript.  It lets you embed an EPS file into the canvas displaying
    either an EPS preview image found in the file, or a Tk image that you
    provide.  When you print the canvas the EPS item will automatically
    include the EPS file, translating and scaling the PostScript.  For
    example, you could use "eps" items to tile several PostScript pages
    into single page.

    The "eps" item can also be used as a replacement for "image" canvas
    items.  Unlike "image" canvas items, the image of an eps item can be
    printed and scaled arbitrarily.

DATA OBJECTS
============

   Data objects are TCL commands that represent complex or large data
   structures that can be managed though its TCL command or a C API. 
   The BLT data objects work seamlessly with the plotting widgets and
   have specific Tk viewers.

   blt::tree
     Creates tree data objects.  A *tree object* is general ordered tree of
     nodes.  Each node has both a label and optionally one or more
     variables.  Nodes can value different values; node data is not
     homogenous. The tree is associated with a TCL command that you can use
     to access and modify the its structure and data. Tree objects can also
     be managed via a C API.  Lets you manage hierarchical data in a
     high-level fashion.

   blt::datatable
     Lets you manage tabular data in a high-level
     fashion.  Vectors inter-operate seamlessly with the plotting
     widgets. The graphs will automatically redraw themselves when the
     vector data changes. Vector's components can be managed through a Tcl
     array variable, a Tcl command, or the using its own C API.
    
   blt::vector
     Lets you manage a vector of floating point values in a high-level
     fashion.  Vectors inter-operate seamlessly with the plotting
     widgets. The graphs will automatically redraw themselves when the
     vector data changes. Vector's components can be managed through a Tcl
     array variable, a Tcl command, or the using its own C API.

   
COMMANDS FOR TK
===============

  blt::busy
    For preventing user-interactions when the application is busy.
    Manages an invisible or optionally transparent "busy" window which
    prevents further user interactions (keyboard, mouse, button, etc.).
    Also you can provide a busy cursor that temporarily overrides those
    of the Tk widgets.

  blt::palette
    Lets you define a color palette object that you can use with different
    widgets.  The palette object translates a numeric value to a color.
    For example, the **blt::contour** widget uses color palettes to
    determine the color to draw based on a numeric field value for each
    location in the plot.

  blt::background
    Creates a background object to be used with BLT widgets' **-background**
    option.  Backgrounds can be gradient, tiled, patterned, or solid.

  blt::styledtext
    Creates a styledtext object to be used with BLT widgets'
    **-styledtext** option.  Styledtext objects offer a middle ground
    between the simple text of the Tk label and the full-featured Tk text
    widgets.  For example, you can use styledtext objects to display
    styled text in a tooltip window using the BLT's version of Tk label
    widget.

  blt::paintbrush
    Creates a paintbrush object to be used with BLT widgets' **-brush**
    option.  Brushes can be gradient, tiled, patterned, translucent or solid.

  blt::grab
    Implements simple pointer and keyboard grabs using the same mechanism
    as Tk's **grab** command.  The only difference is that the
    **blt::grab** command creates a stack of grabbed window so that the
    grab can be restored to the previous window on the stack when the grab
    from top window is released. This can be useful, for example, when a
    modal dialog box pops up and menu or another modal dialog.

  blt::bitmap
    Lets you read and write bitmaps from Tcl.  You can define bitmaps
    from ordinary text strings.  Bitmaps can also be scaled and rotated.
    For example, you can create a button with rotated text by defining a
    bitmap from a text string and rotating it.  You can then use the
    bitmap in the button widget.

  blt::beep

  blt::cutbuffer

  blt::mesh

  blt::winop
    Basic window operations. You can raise, lower, map, or, 
    unmap windows.  Other operations let you move the pointer
    or take photo image snapshots of Tk widgets.

  blt::drag&drop
    Adds drag-n-drop capabilities to Tk.  It uses "send"-style
    communication between drag-drop sources and targets.  The result is a
    much more powerful drag-and-drop mechanism than is available with
    OpenLook or Motif.

COMMANDS FOR TCL
================

    blt::bgexec
      Like Tcl's "exec ... &", but collects the output, error, and status
      of the detached UNIX subprocesses.  Sets a Tcl variable upon
      completion.

    blt::afm

    blt::arcball

    blt::csv

    blt::parseargs

    blt::sftp

    blt::encode blt::decode

    blt::compare

    blt::debug
      Lets you trace the execution of Tcl commands and procedures.
      Prints out each Tcl command before it's executed.  

    blt::watch
      Lets you specify Tcl procedures to be run before and/or
      after every Tcl command.  May be used for logging, tracing, 
      profiling, or debugging or Tcl code.

    blt::spline
      Computes a spline fitting a set of data points (x and y 
      vectors) and produces a vector of the interpolated images 
      (y-coordinates) at a given set of x-coordinates.

   
FAQ
===

1. How to compile and test BLT?

  See the file "INSTALL" for instructions.


2. Does BLT work under Windows?

   Yes.  Windows 95/98/ME/NT/2000/XP.  I've compiled it with both
   MS VC++ 5.0/6.0p4 and EGCS 1.1.1.  Self-installing pre-compiled versions 
   are available.

3. What are the differences between the Windows and Unix releases?

  All commands work: graphs, bgexec, busy, drag&drop etc. except
  the "container", and "cutbuffer" widgets. 

  The "drag&drop" command still needs to use "send" to transfer
  information between Tk applications.  You can use 

	./demos/scripts/send.tcl 

  to imitate "send" using DDE.  Just source the script and execute
	
   	SendInit	
	SendVerify

  to set up the new send command.

4. When will...?

  In general, I can't answer the "When will" questions, mostly out of 
  embarrassment.  My estimates of when new features and releases will
  occur usually turn out to be way way off.  

5. What does BLT stand for?

  Whatever you want it to.

Where to send bugs reports, suggestions, etc. ?

	gahowlett@gmail.com

  Make sure you include BLT and the version number in the subject line.

--gah

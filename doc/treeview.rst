
blt::treeview
=============

----------------------------------------
Create and manipulate treeview widgets.
----------------------------------------

.. include:: ./man.rst
.. include:: ./toc.rst

SYNOPSIS
--------

**blt::treeview** *pathName* ?\ *option* *value* ... ?

DESCRIPTION
-----------

The *treeview* widget displays a tree of data.  

INTRODUCTION
------------

The *treeview* widget displays hierarchical data as a tree.  Data is
represented as nodes in a general-ordered tree.  Each node can have
sub-nodes and these nodes can in turn can have their own children.  The
tree and it data is displayed as a table: each row of the table represents
a node in the tree.  The tree (hierarchical view) is displayed in its own
column.  Other columns can be display tree variables on either side.

Each entry in the tree column has a label and icon.  If a node has
children, its entry is includes with a small button to the left of the
label.  Clicking the mouse over this button opens or closes the node.  When
a node is *open*, its children are exposed.  When it is *closed*, the
children and their descendants are hidden.  The button is normally a "+" or
"-" symbol (like Windows Explorer), but can be replaced with a pair of Tk
images (open and closed images).


SYNTAX
------

  **blt::treeview** *pathName* ?\ *option* *value* ... ?

The **blt::treeview** command creates a new window *pathName* and makes it
into a *treeview* widget.  At the time this command is invoked, there must
not exist a window named *pathName*, but *pathName*'s parent must exist.
Additional options may be specified on the command line or in the option
database to configure aspects of the widget such as its colors and font.
See the widget **configure** operation below for the exact details about
what *option* and *value* pairs are valid.

If successful, **treeview** returns the path name of the widget.  It also
creates a new TCL command by the same name.  You can use this command to
invoke various operations that query or modify the widget.  The general
form is:

  *pathName* *operation* ?\ *arg* ... ?

Both *operation* and its arguments determine the exact behavior of
the command.  The operations available are described in the
`TREEVIEW OPERATIONS`_ section.

TREE DATAOBJECT
---------------

Data for the treeview widget is not stored inside the widget, but in a tree
data object.  A tree dataobject is a hierarchical structure of nodes.  Each
node can have one more variables associated with. See the **blt::tree**
command for a further explanation.

Tree data objects are shared among different clients, such as a *treeview*
widget or the **blt::tree** command.  This means that you can manage the
data from the tree dataobject's TCL command, at the same time view the results
in the the *treeview* widget.  Whenever the tree dataobject is updated, the
*treeview* widget is automatically redrawn.

It you don't supply a tree object to the *treeview* widget using the
**-tree** configuration option, it creates own of its own to use.  The
usual method is to create the tree dataobject with the **blt::tree** command
and pass it to the treeview widget.  Many treeview widgets can use the tree
dataobject, all possibly displaying a different view of the tree.

A tree object has both a TCL and C API.  You can insert or delete nodes
using *treeview* widget or **tree** command operations, but also from C
code.  For example, you can load the tree from your C code while still
managing and displaying the tree from TCL. The widget is automatically
notified whenever the tree is modified via C or TCL.


ENTRIES
-------

The main tree view column contains the hierarchical view of the tree.  Each
entry represents a node in the tree and has a label and icon.  If a node
has children, its entry is includes with a small button to the left of the
label.  Clicking the mouse over this button opens or closes the node.  When
a node is *open*, its children are exposed.  When it is *closed*, the
children and their descendants are hidden.  The button is normally a "+" or
"-" symbol (like Windows Explorer), but can be replaced with a pair of Tk
images (open and closed images).


REFERENCING ENTRIES
~~~~~~~~~~~~~~~~~~~

Tree nodes can be referenced in the same ways the **blt::tree** command:
by id or by tag (see the **blt::tree** manual for details). The
*treeview* widget has special identifiers specific to the widget.

  **active**
    Entry where the mouse pointer is currently located.  When a entry is
    active, it is drawn using its active colors (see the
    **-activebackground** option).  The **active** id changes when you move
    the mouse pointer over another entry or by using the **entry activate**
    operation. Note that there can be only one active entry at a time.

  **anchor**
    Entry representing the fixed end of the current selection.  The anchor
    is set by the **selection anchor** operation.  In the is no selection,
    this returns an error.

  **current**
    Entry where the mouse pointer is currently located.  Unlike **active**,
    this id changes while the selection is dragged.  It is used to
    determine the current node during button drags.

  **down**
    Next entry down from the current entry.  

  **end**
    Last open entry (in depth-first order) in the tree.  

  **first**
    First open entry (in depth-first order) in the tree.  

  **focus**
    The node that currently has focus.  When a node has focus, it receives
    key events.  To indicate focus, the node is drawn with a dotted line
    around its label.  You can change the focus using the **focus**
    operation.

  **next**
    Next open entry (in depth-first order) from the current focus.  But
    unlike **down**, when the focus is on last open node, **next** wraps
    around to the root node.

  **previous**
    Previous open entry (in depth-first order) from the current focus.  But
    unlike **up**, when the focus is at root, **last** wraps around to the
    last open node in the tree.

  **up**
    Next entry up from the current entry.  

  **view.bottom**
    Last entry that's currently visible in the widget.

  **view.top**
    First entry that's currently visible in the widget.

  **@**\ *x*\ **,**\ *y*
    Indicates the entry that contains *x*\ ,\ *y* the coordinate relative
    the treeview window.  If no part of the entry covers that point, then
    the closest entry is used.


COLUMNS
-------

The main tree view column contains the hierarchical view of the tree.  This
displays the entries which are nodes in the tree.  The text displayed is
either the label of the node or the text specificed for the entry (see the
entry's **-text** option).

Nodes in the tree can have zero or more variables associated with them.
These variables represent the data of the node.  Nodes can contain
different variables (they aren't required to contain the same variables).
You can optionally display these variables in the *treeview* widget in
other columns running on either side of the hierarchical view column.  A
node's value for the variable is drawn in the column along side its node in
the hierarchy.  Any node that doesn't have a specific variable is left
blank.  Columns can be interactively resized, hidden, or, moved.

By default the values are styled as text boxes. You can control the color,
font, etc. of each entry.  Any entry label or variable can be edited
in-place.

REFERENCING COLUMNS
~~~~~~~~~~~~~~~~~~~

Columns be referred to by either their index, label, or tag.

  **label**
     The label of the column.  Each column has a label.  Labels should not
     be numbers (to distinguish them from indices).  There can be duplicate
     column labels. The column displaying the tree hierarchy is always
     labeled "treeView".

  **tag**
     A tag is a string associated with a column.  They are a useful for
     referring to groups of columns. Columns can have any number of tags
     associated with them.  Every column has the tag "all".  The last
     column in the table has the tag "end".  A tag may refer to multiple
     columns.
     
  **index**
    There are special indices for columns.  They are listed below

    **treeView**
      The column containing the hierarchy.

    **active**
      The column where the mouse pointer is currently located.
      When a column is active, it is drawn using its active colors The
      **active** column is changes when you move the mouse pointer over
      another node or by using the **column activate** operation. Note that
      there can be only one active node at a time.

    **current**
      The column where the mouse pointer is currently located.  

    **next**
      The next column from the **active** column.  

    **previous**
      The previous column from the **active** column.  

    **slide.active**
      The column that currently sliding (moving).

    *integer*
      The column indexed by *integer*.

CELLS
-----

Cells within the *treeview* widget can be specified as a list of entry
and column indices or by one of the special identifiers below.

  **active**
    Cell that is current active. When a cell is active, it is drawn using
    its active colors.  The **active** id is changes when you move the
    mouse pointer over another cell or by using the **cell activate**
    operation. Note that there can be only one active cell at a time.

  **current**
    Cell that the pointer is over.

  **focus**
    Cell that currently has focus.  When a cell has focus, it receives
    key events.  You can change the focus using the **cell focus**
    operation.

  **@**\ *x*\ **,**\ *y*
    Cell that contains *x*\ ,\ *y* the coordinate relative to
    treeview window. If no part of a cell covers that point, then "-1"
    returned as the index.

OPERATIONS
----------

TREEVIEW OPERATIONS
~~~~~~~~~~~~~~~~~~~

The **treeview** operations are the invoked by specifying
the widget's pathname, the operation, and any arguments that pertain 
to that operation.  The general form is:

  *pathName* *operation* ?\ *arg* *arg* ...  ?

*Operation* and *arg* determine the exact behavior of the command.  The
following operation are available for *treeview* widgets:

  *pathName* **activate**  *cellName* 
    Selects the cell as being active.  The cell is redrawn with its active
    style.

  *pathName* **bbox**  *entryName*  ?\ *switches ...*\ ?
    Returns of list of four numbers describing the bounding box of the
    *entryName*.  The numbers represent the x and y coordinates of two
    opposite corners of the box.  *Switches* can be any of the following:

      **-root**
	Return the bounding box coordinates in relative to the root window
	instead of relative to the *treeview* window.a

  *pathName* **bind** *tagName* ?\ *eventSequence*\? ?\ *cmdString*\ ?
    Associates *cmdString* with *tagName* such that whenever the event
    sequence given by *eventSequence* occurs for a node with this tag,
    *cmdString* will be invoked.  The syntax is similar to the Tk **bind**
    command except that it operates on **treeview** entries, rather than
    widgets. See the **bind** manual entry for complete details on
    *eventSequence* and the substitutions performed on *cmdString* before
    invoking it.

    If all arguments are specified then a new binding is created, replacing
    any existing binding for the same *eventSequence* and *tagName*.  If
    the first character of *cmdString* is "+" then *cmdString* augments an
    existing binding rather than replacing it.  If no *cmdString* argument
    is provided then the command currently associated with *tagName* and
    *eventSequence* (it's an error occurs if there's no such binding) is
    returned.  If both *cmdString* and *eventSequence* are missing then a
    list of all the event sequences for which bindings have been defined
    for *tagName*.

  *pathName* **button** *operation*  *args*\ ...
     See the `BUTTON OPERATIONS`_ section below.

  *pathName* **cell** *operation*  *args*\ ...
     See the `CELL OPERATIONS`_ section below.

  *pathName* **cget** *option*
    Returns the current value of a widget configuration option.  *Option* may
    have any of the options accepted by the **configure** operation described
    below.

  *pathName* **chroot** ?\ *entryName*\ ?
    Queries or modifies the root of the tree.  If an *entryName* argument is
    present, the root of the tree is set to *entryName*.  *EntryName* is a
    tag or id, but may not refer to more than one entry.  The ID of the
    root entry is returned.

  *pathName* **close** *entryName* ?\ *switches*\ ?
    Closes the entry specified by *entryName*.  *EntryName* is a tag or id,
    and may refer to multiple entries.  If a TCL script was specified with
    the **-closecommand** option, it will be invoked.  If the entry was
    already closed, this command has no effect.
    *Switches* can be any of the following:

      **-maxdepth** *number*
	Specifies the relative maximum depth to recursively descend the 
	branch. Only has effect if **-recurse** is used.

      **-recurse**
	Recursively close each descendant. 

  *pathName* **column** *operation*  *args*\ ...
    See the `COLUMN OPERATIONS`_ section below.

  *pathName* **configure** ?\ *option*\ ? ?\ *value*\ ? ?\ *option value* ...\ ? 
    Query or modify the configuration options of the widget.  If no *option*
    is specified, returns a list describing all of the available options for
    *pathName* (see **Tk_ConfigureInfo** for information on the format of
    this list).  If *option* is specified with no *value*, then the command
    returns a list describing the one named option (this list will be
    identical to the corresponding sub-list of the value returned if no
    *option* is specified).  If one or more *option*-*value* pairs are
    specified, then the command modifies the given widget option(s) to have
    the given value(s); in this case the command returns an empty string.

    Many widget configuration options have counterparts in entries.  For
    example, there are **-closecommand** configuration options for both
    treeview widget and entries.  Options set at the widget level are global
    for all entries.  If the entry configuration option is set, then it
    overrides the widget option.  

    *Option* and *value* are as follows.

      **-activebackground** *bgName*
	Sets the background color for active entries.  A node is active when
	the mouse passes over its entry or using the **activate** operation.
	*BgName* may be a color name or the name of a background object
	created by the **blt::background** command. 

      **-alternatebackground** *bgName* 
	Specifies the background color  of the entries located on an
	alternate row.  *BgName* may be a color name or the name
	of a background object created by the **blt::background** command. 
	The default is "grey97".

      **-background** *bgName*
	Sets the background color of the widget.  
	*BgName* may be a color name or the name of a background object
	created by the **blt::background** command. The default is "white".

      **-borderwidth** *numPixels*
	Sets the width of the 3-D border around the outside edge of the widget.
	*NumPixels* may be specified in any of the forms acceptable to
	**Tk_GetPixels**, such as “2.0c” or “1i”.  The **-relief** option
	determines if the border is to be drawn.  The default is "2".

      **-button** *how*
	Specifies whether to display the plus/minus button in the entry.
	*How* can be either a boolean or "auto".  If *how* is "auto", this
	means to display a button when the node has children.  The
	default is "auto"

      **-closecommand** *cmdString*
	Specifies a TCL script to be invoked when an entry is closed.
	Percent substitutions are performed on *cmdString* before it is
	executed.  The following substitutions are performed.

	  **%W**
	    The pathname of the widget.

	  **%p**
	    The name of the node.

	  **%P**
	    The full pathname of the node.

	  **%#**
	    The id of the node.

	  **%%**
	    Translates to a single percent.

	If *cmdString* is "", then no command is invoked.  The default is "".

      **-columncommand** *cmdString*
	Specifies a TCL script to be invoked when the **command title
	invoke** operation is called. This is typically done when the column
	title is clicked on.  The name of the widget and the column are
	appended to *cmdString* before it is executed. If *cmdString* is "",
	then no command is invoked.  The default is "".

      **-cursor** *cursor*
	Specifies the widget's cursor.  The default cursor is "".

      **-dashes** *number*
	Sets the dash style of the horizontal and vertical lines drawn
	connecting entries. *Number* is the length in pixels of the dashes and
	gaps in the line. If *number* is "0", solid lines will be drawn. The
	default is "1" (dotted).

      **-disabledbackground** *bgName*
	Sets the background color for disabled entries.  A node is disabled
	when its state is "disabled". *BgName* may be a color name or the
	name of a background object created by the **blt::background**
	command.  The default is "grey97"

      **-exportselection** *boolean* 
	Indicates if the selection is exported.  If the widget is exporting its
	selection then it will observe the standard X11 protocols for handling
	the selection.  Selections are available as type **STRING**; the value
	of the selection will be the label of the selected nodes, separated by
	newlines.  The default is "no".

      **-flat** *boolean*
	Indicates whether to display the tree as a flattened list.  If
	*boolean* is true, then the hierarchy will be a list of full paths for
	the nodes.  This option also has effect on sorting.  See the **sort**
	operation** section for more information.  The default is "no".

      **-focusdashes** *dashList* 
	Sets the dash style of the outline rectangle drawn around the entry
	label of the node that current has focus. *Number* is the length in
	pixels of the dashes and gaps in the line.  If *number* is "0", a solid
	line will be drawn. The default is "1".

      **-focusforeground** *colorName* 
	Sets the color of the focus rectangle.  The default is "black".

      **-font** *fontName* 
	Specifies the font for entries.  You can override this for
	individual entries with the entry's **-font** configuration option.
	The default is "{Sans Serif} 9"

      **-foreground** *colorName* 
	Sets the text color of entry labels.  You can override this for
	individual entries with the entry's **-foreground** configuration
	option.  The default is "black".

      **-height** *numPixels*
	Specifies the requested height of widget.   *NumPixels* may be
	specified in any of the forms acceptable to **Tk_GetPixels**, such as
	“2.0c” or “1i”.  The default is "400".

      **-hideleaves** *boolean*
	If *boolean* is true, it indicates that not display entries that is
	leaves. The default is "0".

      **-hideroot** *boolean*
	If *boolean* is true, it indicates that no entry for the root node
	should be displayed.  The default is "0".

      **-highlightbackground**  *bgName*
	Specifies the normal color of the traversal highlight region when the
	widget does not have the input focus.
	*BgName* may be a color name or the name of a background object
	created by the **blt::background** command. 

      **-highlightcolor** *colorName*
	Specifies the color of the traversal highlight rectangle when the
	widget has the input focus.  The default is "black".

      **-highlightthickness** *numPixels*
	Specifies the width of the highlight rectangle indicating when the
	widget has input focus.  *NumPixels* may be specified in any of the
	forms acceptable to **Tk_GetPixels**, such as “2.0c” or “1i”.  If
	*numPixels* is zero, no focus highlight will be displayed.  The default
	is "2".

      **-iconvariable** *varName*
	Specifies a variable *varName* to be set with the name of the image
	of the the entry's icon when the entry is selected.  *VarName* the
	name of a TCL variable. If *varName* is "", no variable is set. The
	default is "".

      **-icons** *imageList*
	Specifies images for the entry's icon.  *ImageList* is a list of up to
	two Tk images: the first image is displayed when the node is open, the
	second when it is closed.  If only one image is listed, it is used
	when the entry is both open or closed.  If *imageList* is "",
	then no icon is displayed.

      **-linecolor** *colorName*
	Sets the color of the connecting lines drawn between entries.  The
	default is "black".

      **-linespacing** *numPixels*
	Sets the number of pixels spacing between entries.  *NumPixels* may be
	specified in any of the forms acceptable to **Tk_GetPixels**, such as
	“2.0c” or “1i”.  The default is "0".

      **-linewidth** *numPixels*
	Set the width of the lines drawn connecting entries.  *NumPixels* may
	be specified in any of the forms acceptable to **Tk_GetPixels**, such as
	“2.0c” or “1i”.  If *numPixels* is "0", no vertical or horizontal lines
	are drawn.  The default is "1".

      **-newtags** *boolean* 
	If *boolean* is true, when sharing a tree object (see the **-tree**
	option), don't share its tags too.  The default is "0".

      **-opencommand** *string*
	Specifies a TCL script to be invoked when a node is open.  You can
	override this for individual entries with the entry's **-opencommand**
	configuration option.  The default is "".  Percent substitutions are
	performed on *string* before it is executed.  The following
	substitutions are valid:

	  **%W**
	    The pathname of the widget.

	  **%p**
	    The name of the node.

	  **%P**
	    The full pathname of the node.

	  **%#**
	    The id of the node.

	  **%%**
	    Translates to a single percent.

      **-relief** *reliefName*
	Specifies the 3-D effect for the widget.  *ReliefName* specifies how
	the *treeview* widget should appear relative to widget it is packed
	into. Acceptable values are **raised**, **sunken**, **flat**,
	**ridge**, **solid**, and **groove**. For example, "raised" means the
	*treeview* widget should appear to protrude.  The default is "sunken".

      **-resizecursor** *cursorName*
	 Sets the cursor to *cursorName* when the pointer is over the resize
	 area of the column title.

      **-scrollmode** *scrollMode* 
	Specifies the style of scrolling to be used.  *ScrollMode* can be any
	of the following styles.

	  **listbox**
	    Like the **listbox** widget, the last entry can always be scrolled to
	    the top of the widget window.  This allows the scrollbar thumb to
	    shrink as the last entry is scrolled upward.

	  **hierbox**
	    The last entry can only be viewed at the bottom of the widget window.
	    The scrollbar stays a constant size.

	  **canvas**
	    Like the **canvas** widget, the entries are bound within the
	    scrolling area.

	This is the default is "hierbox".

      **-selectbackground** *bgName*
	Sets the background color selected node entries.  
	*BgName* may be a color name or the name of a background object
	created by the **blt::background** command.  The default is
	"#ffffea".

      **-selectborderwidth** *numPixels*
	Sets the width of the raised 3-D border drawn around the labels of
	selected entries.  *NumPixels* may be specified in any of the forms
	acceptable to **Tk_GetPixels**, such as “2.0c” or “1i”. The default
	is "0".

      **-selectcommand** *cmdString*
	Specifies a TCL script to invoked when the set of selected nodes
	changes.  The default is "".

      **-selectforeground** *colorName*
	Sets the color of the labels of selected node entries.  The default is
	"black".

      **-selectmode** *selectMode*
	Specifies the selection mode. If *selectMode* is "single", only one
	node can be selected at a time.  If "multiple" more than one node can
	be selected.  The default is "single".

      **-separator** *charString*
	Specifies the character sequence to use when splitting the path
	components.  The separator may be more than 1 character (such as "::").
	Consecutive separators in a pathname are treated as a single separator.
	If *charString* is the empty string, the pathnames will be TCL lists,
	where each element is a path component.  The default is "".

      **-showtitles** *boolean*
	Indicates if column titles are displayed.  If *boolean* is true, then
	column titles are displayed.  The default is "1".

      **-slidetitles** *boolean*
	Indicates if columns can be moved.  If *boolean* is true, then
	column titles are movable.  The default is "1".

      **-sortselection** *boolean*
	Determines how nodes are ordered in the selection. If *boolean* is 
	true, the nodes are ordered as they are currently displayed (depth-
	first or sorted). If false, the order in which they were selected
	is used. The default is "0".

      **-takefocus** *boolean* 
	Indicates whether the widget should take focus when moving the focus
	from window to window via keyboard traversal (e.g., Tab and Shift-Tab).
	If *boolean* is false, this means that this window should be skipped
	during keyboard traversal.  If true, this means that the this window
	should receive the input focus.  An empty value means that the
	traversal scripts make the decision whether to focus on the window.
	The default is "1".

      **-textvariable** *varName* 
	Specifies a variable *varName* to be set with the name of the entry
	when the entry is selected.  *VarName* the name of a TCL variable. If
	*varName* is "", no variable is set. The default is "".

      **-tree** *treeName* 
	Specifies a tree dataobject to be displayed. *TreeName* is the name
	of a tree dataobject created by the **blt::tree** command.
	The default is "".

      **-trim** *string*
	Specifies a string leading characters to trim from entry pathnames
	before parsing.  This only makes sense if the **-separator** is also
	set.  The default is "".

      **-width** *numPixels*
	Sets the requested width of the widget.  *NumPixels* may be specified
	in any of the forms acceptable to **Tk_GetPixels**, such as “2.0c” or
	“1i”. If *numPixels* is 0, then the width is computed from the
	contents of the *treeview* widget.  The default is "200".

      **-xscrollcommand** *cmdPrefix*
	Specifies the prefix for a command used to communicate with horizontal
	scrollbars.  Whenever the horizontal view in the widget's window
	changes, the widget will generate a TCL command by concatenating the
	scroll command and two numbers.  If this option is not specified, then
	no command will be executed.

      **-xscrollincrement** *numPixels*
	Sets the horizontal scrolling distance.  *NumPixels* may be specified in
	any of the forms acceptable to **Tk_GetPixels**, such as “2.0c” or
	“1i”. The default is 20 pixels.

      **-yscrollcommand** *cmdPrefix*
	Specifies the prefix for a command used to communicate with vertical
	scrollbars.  Whenever the vertical view in the widget's window changes,
	the widget will generate a TCL command by concatenating the scroll
	command and two numbers.  If this option is not specified, then no
	command will be executed.

      **-yscrollincrement** *numPixels*
	Sets the vertical scrolling distance.  *NumPixels* may be specified in
	any of the forms acceptable to **Tk_GetPixels**, such as “2.0c” or
	“1i”. The default is 20 pixels.

    Widget configuration options may also be set by the Tk **option**
    command.  The class resource name is "BltTreeView".

     ::

       option add *BltTreeView.Foreground white
       option add *BltTreeView.Background blue

  *pathName* **create** *path* ?\ *switches ...*\ ?
    Creates a new entry from the given *path*.  *Path* is either a list of
    the path components (nodes in the tree) or is a string of the path
    separated by the separator specified (a special character sequence (using
    the widget's **-separator** option).  The label of the new node is last
    component in *path*.  The command return the node ID of the new node.

    *Option* and *value* may have any of the values accepted by the **entry
    *configure** operation.  

      **-after** *entryName*
	Insert the new entry after *entryName*. *EntryName* is a tag or
	id and may not refer to more than one entry.  

      **-before** *entryName*
	Insert the new entry before *entryName*. *EntryName* is a tag or
	id and may not refer to more than one entry.  

      **-nodups** 
	Do no create entries with duplicate labels.

      **-parents** 
	Indicates to create parent nodes as needed.

      **-root** *entryName*
	Specifies the root of the path.  *EntryName* is a tag or
	id and may not refer to more than one entry.  If *entryName*
	is "", the root of the tree is used.  The default is "".

  *pathName* **curselection**
    Returns a list containing the ids of all of the entries that are
    currently selected.  If there are no entries are selected, then the empty
    string is returned.

  *pathName* **delete** ?\ *entryName* ... ?
    Deletes one or more entries given by *entryName* and its descendants.

  *pathName* **entry** *operation*  *args*\ ...
     See the `ENTRY OPERATIONS`_ section below.

  *pathName* **find** ?\ *switches* ... ? *first* *last*
    Finds for all entries matching the criteria given by *flags*.  A list of
    node ids for all matching entries is returned. *First* and *last* are entries
    designating the range of the search in depth-first order. If *last* is
    before *first*, then nodes are searched in reverse order.  *Switches*
    can be any of the following.

      **-addtag** *tag*
	Add the tag *tag* to all the selected nodes.

      **-count** *numMatches*
	Stop after selecting *numMatches* nodes.

      **-exact**
	Patterns must match exactly.  The is the default.

      **-exec** *string*
	Specifies a TCL script to be invoked for each selected node.
	Percent substitutions are performed on *string* before 
	it is executed.  The following substitutions are valid:

	**%W**
	  The pathname of the widget.

	**%p**
	  The name of the node.

	**%P**
	  The full pathname of the node.

	**%#**
	  The id of the node.

	**%%**
	  Translates to a single percent.

	**-count** *number*
	 Stop searching after *number* matches.

	**--**
	 Indicates the end of flags.

      **-full**  *pattern*
	Match *pattern* against the full node pathnames.

      **-glob**
	Use global pattern matching.  Matching is done in a fashion similar to
	that used by the TCL **glob** command.

      **-name** *pattern*
	Match pattern node names.

      **-nonmatching**
	Select entries that don't match.  

      **-regexp**
	Use regular expression pattern matching (i.e. the same as implemented
	by the **regexp** command).  

      **-tag** *tag*
	Match nodes with the tag *tag*.

  *pathName* **focus** ?\ *entryName*\ ?
    Queries or sets the entry that has focus. If an *entryName* argument is
    present, the focus is set to *entryName*.  When an entry has focus, it
    can receive keyboard events.  *EntryName* is a tag or id, but may not
    refer to more than one entry.  If *entryName* is "", then no entry will
    have focus.  The entry with focus is returned.

  *pathName* **get** ?\ *switches* ...\ ?  *entryName* ... 
    Translates one or more ids to their node entry names.  It returns a list of 
    names for all the entries specified. *Switches* can be any of the following.

      **-full**
	 Full pathnames are returned..  

    Note: If the widget's **-separator** option is the empty string (the
    default), the result is always a list of lists, even if there is only one
    node specified.

  *pathName* **hide** ?\ *switches* ... ? *entryName* ...
    Hides all nodes matching the criteria given by *flags*.  The search is
    performed recursively for each node given by *entryName*.  *Switches* can
    be any of the following.

      **-name**  *pattern*
	Specifies pattern to match against node names.

      **-full**  *pattern*
	Specifies pattern to match against node pathnames.

      **-**\ *option* *pattern*
	Specifies pattern to match against the node entry's configuration option.

      **-exact**
       Match patterns exactly.  The is the default.

      **-glob**
	Use global pattern matching.  Matching is done in a fashion similar to
	that used by the TCL **glob** command.

      **-regexp**
	Use regular expression pattern matching (i.e. the same as implemented
	by the **regexp** command).  

      **-nonmatching**
	Hide nodes that don't match.  

      **--**
	Indicates the end of flags.

  *pathName* **identify** *x*  *y*
    Identifies the type of item at the given coordinate. Both *x* and *y*
    are coordinates relative to the root window.  The possible types are
    are follows:

      **resize**
	Coordinate is over the resizing controls in a column title.

      **title**
	Coordinate is over a column title.

      **entry**
	Coordinate is over the an entry.

      **button**
	Coordinate is over a button in an entry.

      **cell**
	Coordinate is over a cell.

  *pathName* **index** *entryName*  ?\ *switches ...*\ ?
    Returns the id of the node specified by *entryName*.  *EntryName* is a
    tag or id, but may not refer to more than one entry.

      **-at** *focusEntry*
	Some special ids are normally relative to the node that has
	focus.  The **-at** flag lets you select another node.

  *pathName* **insert**  *parentEntry*  ?\ *switches ...*\ ?
    Inserts a new node as a child of *parentEntry*. *ParentEntry* is a tag or
    id, but may not refer to more than one entry.  
    The following switches are available. 

      **-after** *entryName*
	Insert the new entry after *entryName*. *EntryName* is a tag or
	id and may not refer to more than one entry.  

      **-before** *entryName*
	Insert the new entry before *entryName*. *EntryName* is a tag or
	id and may not refer to more than one entry.  

      **-label** *string*
	Labels the new node *string*. *String* may not be a number.

  *pathName* **invoke**  *entryName* 
    Invokes the TCL command associated with *entryName*.  *EntryName* is a
    tag or id and may not refer to more than one entry.  The command is
    specified by either the widget's **-command** option or the entry's
    **-command** option.

  *pathName* **move** *entryName* *how* *destName*
    Moves the node given by *entryName* to the destination *destName*.  The
    node can not be an ancestor of the destination.  *DestName* is the id of
    the destination node and can not be the root of the tree.  In conjunction
    with *how*, it describes how the move is performed.

      **before**
	Moves the node before the destination node.

      **after**
	Moves the node after the destination node.

      **into**
	Moves the node to the end of the destination's list of children.

  *pathName* **nearest** *x* *y* ?\ *switches*\ ?
    Returns the ID of the node entry closest to the given X-Y coordinate.
    *X* and *y* are screen coordinates relative to the treeview window unless
    the **-root** switch is given.  *Switches* can be any of the following.

      **-exact**
	If the coordinate is not directly over any node, then the
	empty string is returned.

      **-root** 
	Indicates that *x* and *y* are root coordinates (they 
	are relative to the root window).  By default the coordinates
	are relative to the treeview window.

      **-where** *varName*
	Specifies the name of a TCL variable that is set to either "button",
	"label", "label", or "" depending what part of the entry the coordinate
	lies.

  *pathName* **open** *entryName* ?\ *switches ...*\ ?
    Opens the one or more nodes specified by *entryName*.  *EntryName* is a
    tag or id, and may refer to multiple entries.  If a node is not
    already open, the TCL script specified by the **-opencommand** option is
    invoked.  *Switches* can be one of the following:

      **-maxdepth** *number*
	Specifies the relative maximum depth to recursively descend the 
	branch. Only has effect if **-recurse** is used.

      **-recurse**
	Recursively open each descendant. 

  *pathName* **range** ?\ **-open**\ ? *first* *last*
    Returns the ids in depth-first order of the entries between the *first* and
    *last* ids.  If the **-open** flag is present, it indicates to consider
    only open nodes.  If *last* is before *first*, then the ids are returned
    in reverse order.

  *pathName* **scan mark** *x* *y*
    Records *x* and *y* and the current view in the treeview window; used in
    conjunction with later **scan dragto** commands.  Typically this command
    is associated with a mouse button press in the widget.  It returns an
    empty string.

  *pathName* **scan dragto** *x* *y*.
    Computes the difference between its *x* and *y* arguments and the *x* and
    *y* arguments to the last **scan mark** command for the widget.  It then
    adjusts the view by 10 times the difference in coordinates.  This command
    is typically associated with mouse motion events in the widget, to
    produce the effect of dragging the list at high speed through the window.
    The return value is an empty string.

  *pathName* **see** ?\ **-anchor** *anchorName*\ ? *entryName*
    Adjusts the view of entries so that the node given by *entryName* is
    visible in the widget window.  It is an error if *entryName* is a
    tag that refers to more than one node.  By default the node's entry
    is displayed in the middle of the window.  This can changed using the
    **-anchor** flag.  Its value is a Tk anchor position.

  *pathName* **selection** *operation*  *args*\ ...
    See the `SELECTION OPERATIONS`_ section below.

  *pathName* **show** ?\ *switches* ... ? *entryName* ...
    Exposes all nodes matching the criteria given by *flags*.  This
    is the inverse of the **hide** operation.  The search is performed
    recursively for each node given by *entryName*.  The valid flags are
    described below:

      **-name**  *pattern*
	Specifies pattern to match against node names.

      **-full**  *pattern*
	Specifies pattern to match against node pathnames.

      **-**\ *optionName* *pattern*
	Specifies pattern to match against the entry's configuration option.

      **-exact**
	Match patterns exactly.  The is the default.

      **-glob**
	Use global pattern matching.  Matching is done in a fashion similar to
	that used by the TCL **glob** command.

      **-regexp**
	Use regular expression pattern matching (i.e. the same as implemented
	by the **regexp** command).  

      **-nonmatching**
	Expose nodes that don't match.  

      **--**
	Indicates the end of flags.

  *pathName* **sort** *operation*  *args*\ ...
    See the `SORT OPERATIONS`_ section below.

  *pathName* **style** *operation*  *args*\ ...
    See the `STYLE OPERATIONS`_ section below.

  *pathName* **toggle** *entryName*
    Opens or closes the node given by *entryName*.  If the corresponding
    **-opencommand** or **-closecommand** option is set, then that command is
    also invoked.  *EntryName* is a tag or id and may refer to more than one
    entry.

  *pathName* **type** *cellName*
    Returns the type of cell.  This is the cell style.  This is the same as
    the **style type** operation.

  *pathName* **updates** ?\ *boolean*\ ?
    Turns on/off redrawing of the widget.

  *pathName* **writable** *cellName*
    Returns 1 if the cell *cellName* is editable and 0 otherwise.

  *pathName* **xview**
    Returns a list containing two elements.  Each element is a real fraction
    between 0 and 1; together they describe the horizontal span that is
    visible in the window.  For example, if the first element is .2 and the
    second element is .6, 20% of the *treeview* widget's text is off-screen
    to the left, the middle 40% is visible in the window, and 40% of the text
    is off-screen to the right.  These are the same values passed to
    scrollbars via the **-xscrollcommand** option.

  *pathName* **xview moveto** *fraction**
    Adjusts the view in the window so that *fraction* of the
    total width of the *treeview* widget's text is off-screen to the left.
    *fraction* must be a fraction between 0 and 1.

  *pathName* **xview scroll** *number* *what*
    This command shifts the view in the window left or right according to
    *number* and *what*.  *Number* must be an integer.  *What* must be either
    **units** or **pages** or an abbreviation of one of these.  If *what* is
    **units**, the view adjusts left or right by *number* character units
    (the width of the **0** character) on the display; if it is **pages**
    then the view adjusts by *number* screen full.  If *number* is negative
    then characters farther to the left become visible; if it is positive
    then characters farther to the right become visible.

  *pathName* **yview**
    Returns a list containing two elements, both of which are real fractions
    between 0 and 1.  The first element gives the position of the node at the
    top of the window, relative to the widget as a whole (0.5 means it is
    halfway through the treeview window, for example).  The second element
    gives the position of the node just after the last one in the window,
    relative to the widget as a whole.  These are the same values passed to
    scrollbars via the **-yscrollcommand** option.

  *pathName* **yview moveto** *fraction*
    Adjusts the view in the window so that the node given by *fraction*
    appears at the top of the window.  *Fraction* is a fraction between 0 and
    1; 0 indicates the first node, 0.33 indicates the node one-third the way
    through the *treeview* widget, and so on.

  *pathName* **yview scroll** *number* what*
    This command adjusts the view in the window up or down according to
    *number* and *what*.  *Number* must be an integer.  *What* must be either
    **units** or **pages**.  If *what* is **units**, the view adjusts up or
    down by *number* lines; if it is **pages** then the view adjusts by
    *number* screen full.  If *number* is negative then earlier nodes become
    visible; if it is positive then later nodes become visible.


ENTRY OPERATIONS
~~~~~~~~~~~~~~~~

  *pathName* **entry activate** *entryName*
    Sets the active entry to *entryName*.  When an entry is active it is
    drawn using its active colors (see the **-activebackground** option).
    Note that there can be only one active node at a time.  The special id of
    the currently active node is **active**.  *EntryName* is a tag or id, but
    may not refer to more than one entry. If *entryName* is hidden or
    disabled, this command is ignored.

  *pathName* **entry bind** *tagName* ?\ *eventSequence*\? ?\ *cmdString*\ ?
    Associates *cmdString* with *tagName* such that whenever the event
    sequence given by *eventSequence* occurs for an entry with this tag,
    *cmdString* will be invoked.  The syntax is similar to Tk's **bind**
    command except that it operates on **treeview** entries, rather than
    widgets. See the **bind** manual entry for complete details on
    *eventSequence* and the substitutions performed on *cmdString* before
    invoking it.

    If all arguments are specified then a new binding is created, replacing
    any existing binding for the same *eventSequence* and *tagName*.  If the
    first character of *cmdString* is "+" then *cmdString* augments an
    existing binding rather than replacing it.  If no *cmdString* argument is
    provided then the command currently associated with *tagName* and
    *eventSequence* (it's an error occurs if there's no such binding) is
    returned.  If both *cmdString* and *eventSequence* are missing then a
    list of all the event sequences for which bindings have been defined for
    *tagName*.

  *pathName* **entry cget** *option*
    Returns the current value of the configuration option given by *option*.
    *Option* may have any of the values accepted by the **configure**
    operation described below.

  *pathName* **entry children** *entryName*  ?\ *switches*\... ? 
    Returns a list of ids for the given range of children of *entryName*.
    *EntryName* is a tag or id, but may not refer to more than one entry.
    The following *switches* are available.

      **-open** 
	Return ids of only those children that are open.
      **-showing** 
	Return ids of only those children that are exposed.
      **-nocomplain** 
	Do not generate an error if *entryName* does not exist.

  *pathName* **entry configure** *entryName* ?\ *option*\ ? ?\ *value*\? ?\ *option* *value* ... ?
    Query or modify the configuration options of the *treeview* entry.  If no
    *option* is specified, returns a list describing all of the available
    options for *entryName* (see **Tk_ConfigureInfo** for information on the
    format of this list).  If *option* is specified with no *value*, then the
    command returns a list describing the one named option (this list will be
    identical to the corresponding sub-list of the value returned if no
    *option* is specified). *EntryName* is a tag or id, but may not refer to
    more than one entry.

    If one or more *option*-*value* pairs are specified, then the command
    modifies the given entry option(s) to have the given value(s); in this
    case the command returns an empty string.  In this case, *entryName* may
    refer to more than one entry.  *Option* and *value* are described below:

      **-bindtags** *tagList*
	Specifies the binding tags for *entryName*.  *TagList* is a list of
	binding tag names.  The tags and their order will determine how events
	are handled for entries.  Each tag in the list matching the current
	event sequence will have its TCL command executed.  The default value
	is "all".

      **-button** *how*
	Indicates whether a button should be displayed on the left side of the
	node entry.  *How* can be "yes", "no", or "auto".  If "auto", then a
	button is automatically displayed if the node has children.  This is
	the default.

      **-closecommand** *cmdString*
	Specifies a TCL script to be invoked when the node is closed.  This
	overrides the global **-closecommand** option for this entry.  The
	default is "".  Percent substitutions are performed on *cmdString*
	before it is executed.  The following substitutions are valid:

	  **%W**
	    The pathname of the widget.

	  **%p**
	    The name of the node.

	  **%P**
	    The full pathname of the node.

	  **%#**
	    The id of the node.

	  **%%**
	    Translates to a single percent.

      **-command** *cmdString*
	Specifies a TCL script to be invoked when the entry is invoked.  This
	overrides the widget's **-command** option for this entry.  The
	default is "".  Percent substitutions are performed on *cmdString*
	before it is executed.  The following substitutions are valid:

	  **%W**
	    The pathname of the widget.

	  **%p**
	    The name of the node.

	  **%P**
	    The full pathname of the node.

	  **%#**
	    The id of the node.

	  **%%**
	    Translates to a single percent.

      **-data** *dataList*
	Sets variables for the node.  *DataList* is a list of name-value pairs
	of variables to be set. The default is "".

      **-font** *fontName* 
	Sets the font for entry labels.  This overrides the widget's **-font**
	option for this node.  The default is "{Sans Serif} 9".

      **-foreground** *colorName* 
	Sets the text color of the entry label.  This overrides the widget's
	**-foreground** configuration option.  The default is "".

      **-icons** *imageList*
	Specifies images to be displayed for the entry's icon.  This overrides
	the global **-icons** configuration option.  *ImageList* is a list of
	two Tk images: the first image is displayed when the node is open, the
	second when it is closed.

      **-label** *labelString*
	Sets the text for the entry's label.  If not set, this defaults to the
	name of the node. The default is "".

      **-opencommand** *cmdString*
	Specifies a TCL script to be invoked when the entry is opened.  This
	overrides the widget's **-opencommand** option for this node.  The
	default is "".  Percent substitutions are performed on *cmdString*
	before it is executed.  The following substitutions are valid:

	  **%W**
	    The pathname of the widget.

	  **%p**
	    The name of the node.

	  **%P**
	    The full pathname of the node.

	  **%#**
	    The id of the node.

	  **%%**
	    Translates to a single percent.

	**-rulecolor** *colorName*
	  Specifies the color of the horizontal rule used when resizing entries.
	  The default is "black".

	**-ruleheight** *numPixels*
	  Specifies the thickness of the hortizontal rule displayed when resizing
	  entries. *NumPixels* may be specified in any of the forms acceptable to
	  **Tk_GetPixels**, such as “2.0c” or “1i”.  If *numPixels* is "0",
	  no horizontal rule is displayed.

	**-styles** *styleList*
	  Specifies styles for selected columns for the entry. *StyleList* is
	  a list of column name / style name pairs.

  *pathName* **entry degree** *entryName*
    Returns the number of children for
    *entryName*.  *EntryName* is a tag or id, but may not refer to more than
    one entry.

  *pathName* **entry delete** *entryName* ?\ *firstPos* *lastPos*\ ?
    Deletes the one or more children of the parent *entryName*.  *EntryName*
    is a tag or id, but may not refer to more than one entry.  If *firstPos*
    and *lastPos* arguments are present, they are positions designating a
    range of children entries to be deleted.

  *pathName* **entry highlight** *entryName* 
    This is the same as **entry activate**. 

  *pathName* **entry index** *entryName* ?\ *switches* ...\ ?
    Returns the node id of *entryName*.   *EntryName*
    is a tag or id, but may not refer to more than one entry.
    *Switches* can be any of the following.

      **-path**
	Indicates that *entryName* is a path, either a list of path
	components or a string separated by widget's **-separator**
	characters.

      **-from** *fromEntry*
	Specifies the root of the path if the **-path** switch is used.

  *pathName* **entry invoke** *entryName*
    Invokes the command associated with *entryName* (see the widget and entry
    **-command** option).  *EntryName* is a tag or id and may not refer to
    more than one entry.  

  *pathName* **entry isbefore** *entryName1* *entryName2*
    Returns 1 if *entryName1* is before *entryName2* and 0 otherwise.
    Both *entryName1* and *entryName2* may be a tag or id and may not refer to
    more than one entry.  

  *pathName* **entry isexposed** *entryName*
    Returns 1 if the node is currently exposed and 0 otherwise.  A node is
    also hidden if any of its ancestor nodes are closed or hidden.
    *EntryName* is a tag or id, but may not refer to more than one entry.

  *pathName* **entry ishidden** *entryName*
    Returns 1 if the node is currently hidden and 0 otherwise.  A node is
    also hidden if any of its ancestor nodes are closed or hidden.
    *EntryName* is a tag or id, but may not refer to more than one entry.

  *pathName* **entry isopen** *entryName*
    Returns 1 if the node is currently open displaying it children and 0
    otherwise.
    *EntryName* is a tag or id, but may not refer to more than one entry.

  *pathName* **entry size** *entryName*   ?\ *switches ...*\ ?
    The number of all the descendants of *entryName* is returned.
    *EntryName* is a tag or id, but may not refer to more than one entry.
    The entry itself is not counted.  *Switches* can be any of the following:

      **-depth** *number*
	Specifies the relative maximum depth to recursively descend the 
	branch. Only has effect if **-recurse** is used.

      **-recurse**
	Recursively close each descendant. 

  *pathName* **entry tag add** *tagName* *entryName*\ ...
    Adds the tag *tagName* to one of more entries. *TagName* is an arbitrary
    string that may not be a number of the reserved tag "root" or any of the
    special ids for the treeview widget.  *EntryName* is a tag or id and
    may refer to more than one entry.

  *pathName* **entry tag delete** *tagName* ?\ *entryName*\ ...?
    Deletes the tag *tagName* from zero or more entries.  *EntryName* is a
    tag or id and may refer to more than one entry.

  *pathName* **entry tag forget** *tagName*
    Removes the tag *tagName* from all entries.  It's not an error if no
    entries are tagged as *tagName*.

  *pathName* **entry tag names** ?\ *entryName*\ ...?
    Returns a list of tags used.  If an *entryName* argument
    is present, only those tags used by the node designated by *entryName* 
    are returned.

  *pathName* **entry tag nodes** *tagName* ?tagName...?
    Returns a list of ids of entries that have the tag *tagName*.  If no
    entry is tagged as *tagName*, then an empty string is returned.


BUTTON OPERATIONS
~~~~~~~~~~~~~~~~~

  *pathName* **button activate** *entryName*
    Designates the button on the entry given by *entryName* as active.  When
    a button is active it drawn using its active colors (see the button's
    **-activebackground** option).  Note that there can be only one active
    entry at a time.  The special id **active** indicates the currently
    active node.

  *pathName* **button bind** *tagName* ?\ *eventSequence*\ ? ?\ *cmdString*\ ?
    Associates *cmdString* with *tagName* such that whenever the event sequence
    given by *eventSequence* occurs for an button of an entry with this tag,
    *cmdString* will be invoked.  The syntax is similar to the **bind** command
    except that it operates on **treeview** buttons, rather than widgets. See
    the **bind** manual entry for complete details on *eventSequence* and the
    substitutions performed on *cmdString* before invoking it.

    If all arguments are specified then a new binding is created, replacing
    any existing binding for the same *eventSequence* and *tagName*.  If the first
    character of *cmdString* is "+" then *cmdString* augments an existing binding
    rather than replacing it.  If no *cmdString* argument is provided then the
    command currently associated with *tagName* and *eventSequence* (it's an error
    occurs if there's no such binding) is returned.  If both *cmdString* and
    *eventSequence* are missing then a list of all the event sequences for which
    bindings have been defined for *tagName*.

  *pathName* **button cget** *option*
    Returns the current value of the configuration option given by *option*.
    *Option* may have any of the values accepted by the **configure**
    operation described below.

  *pathName* **button configure** ?\ *option*\ ? ?\ *value*\ ? ?\ *option* *value* ... ?
    Query or modify the configuration options of the widget.  If no *option*
    is specified, returns a list describing all of the available options for
    *pathName* (see **Tk_ConfigureInfo** for information on the format of
    this list).  If *option* is specified with no *value*, then the command
    returns a list describing the one named option (this list will be
    identical to the corresponding sub-list of the value returned if no
    *option* is specified).  If one or more *option*-*value* pairs are
    specified, then the command modifies the given widget option(s) to have
    the given value(s); in this case the command returns an empty string.
    *Option* and *value* are described below.

      **-activebackground** *bgName*
	Sets the background color of an active button.  A button is made
	active when the mouse passes over it or by the **button activate**
	operation.  *BgName* may be a color name or the name of a background
	object created by the **blt::background** command.

      **-activeforeground** *colorName*
	Sets the foreground color of an active button.  A button is made active
	when the mouse passes over it or by the **button activate** operation.

      **-background** *bgName*
	Sets the background of the button.  *BgName* may be a color name or
	the name of a background object created by the **blt::background**
	command.  The default is "white".

      **-borderwidth** *numPixels*
	Sets the width of the 3-D border around the button.  *NumPixels* may be
	specified in any of the forms acceptable to **Tk_GetPixels**, such as
	“2.0c” or “1i”.  The **-relief** option determines if a border is to be
	drawn.  The default is "1".

      **-closerelief** *reliefName*
	Specifies the 3-D effect for the button when closed.  *ReliefName*
	indicates how the button should appear relative to the
	widget. Acceptable values are **raised**, **sunken**, **flat**,
	**ridge**, **solid**, and **groove**. For example, "raised" means the
	button should appear to protrude.  The default is "solid".

      **-foreground** *colorName* 
	Sets the foreground color of buttons.  The default is "black".

      **-images** *imageList*
	Specifies images to be displayed for the button.  *ImageList* is a list of
	two Tk images: the first image is displayed when the button is open,
	the second when it is closed.  If the *imageList* is the empty string,
	then a plus/minus gadget is drawn.  The default is "".

      **-openrelief** *reliefName*
	Specifies the 3-D effect of the button when open.  *ReliefName*
	indicates how the button should appear relative to the
	widget. Acceptable values are **raised**, **sunken**, **flat**,
	**ridge**, **solid**, and **groove**. For example, "raised" means the
	button should appear to protrude.  The default is "flat".

      **-size** *numPixels*
	Sets the requested size of the button.  *NumPixels* may be specified
	in any of the forms acceptable to **Tk_GetPixels**, such as “2.0c” or
	“1i”. If *numPixels* is "0", then size of the button is proportional
	to the font used for the entry. The default is "0".

    Button configuration options may also be set by the **option** command.
    The resource subclass is "Button".  The resource name is always "button".

    ::

      option add *BltTreeView.Button.Foreground white
      option add *BltTreeView.button.Background blue


  *pathName* **button contains** *x* *y*
    Returns the index of the entry whose button is under the give x-y
    coordinates.  If no entry button is at the point, then -1 is
    returned. *X* and *y* are screen coordinates relative to the origin of
    the treeview window.

  *pathName* **button highlight** *entryName* Same as **button activate**
     operation.

COLUMN OPERATIONS
~~~~~~~~~~~~~~~~~

  *pathName* **column bind** *tagName* ?\ *eventSequence*\ ? ?\ *cmdString*\ ?
    Associates *cmdString* with *tagName* such that whenever the event sequence
    given by *eventSequence* occurs in a column with this tag,
    *cmdString* will be invoked.  The syntax is similar to the **bind** command
    except that it operates on **treeview** columns, rather than widgets. See
    the Tk **bind** manual entry for complete details on *eventSequence* and the
    substitutions performed on *cmdString* before invoking it.

    If all arguments are specified then a new binding is created, replacing
    any existing binding for the same *eventSequence* and *tagName*.  If the
    first character of *cmdString* is "+" then *cmdString* augments an
    existing binding rather than replacing it.  If no *cmdString* argument is
    provided then the command currently associated with *tagName* and
    *eventSequence* (it's an error occurs if there's no such binding) is
    returned.  If both *cmdString* and *eventSequence* are missing then a
    list of all the event sequences for which bindings have been defined for
    *tagName*.

  *pathName* **column cget** *columnName* *option*
    Returns the value of a column configuration option for *columnName*.
    *ColumnName* is the name of column in the widget that corresponds to a
    variable in the tree.  *Option* may have any of the values accepted by
    the **column configure** operation described below.

  *pathName* **column configure** *columnName* ?\ *option*\ ? ?\ *value*\ ? ?\ *option* *value* ... ?
    Query or modify the configuration options of the column designated by
    *columnName*. *ColumnName* is the name of the column in the widget that
    corresponds to a variable in the tree.  If no *option* is specified,
    returns a list describing all of the available options for *pathName*
    (see **Tk_ConfigureInfo** for information on the format of this list).
    If *option* is specified with no *value*, then the command returns a list
    describing the one named option (this list will be identical to the
    corresponding sub-list of the value returned if no *option* is specified).
    If one or more *option*-*value* pairs are specified, then the command
    modifies the given widget option(s) to have the given value(s); in this
    case the command returns an empty string.  *Option* and *value* are
    described below.

      **-activetitlebackground** *bgName*
	Specifies the background color of the column title when the column title
	is active.  A column title is made active when the mouse passes over
	it or by the **column title activate** operation.
	*BgName* may be a color name or the name of a background object
	created by the **blt::background** command. 

      **-activetitleforeground** *colorName*
	Specifies the text color of the column title when the column title
	is active.  A column title is made active when the mouse passes over
	it or by the **column title activate** operation.

      **-bindtags** *tagList*
	Specifies the binding tags *columnName*.  *TagList* is a list of binding
	tag names.  The tags and their order will determine how events are
	handled for columns.  Each tag in the list matching the current event
	sequence will have its TCL command executed.  The default value is
	"all".

      **-borderwidth** *numPixels*
	Sets the width of the 3-D border of the column.  *NumPixels* may be
	specified in any of the forms acceptable to **Tk_GetPixels**, such as
	“2.0c” or “1i”. The column's **-relief** option (see below) determines
	if a border is to be drawn.  The default is "0".

      **-command** *cmdPrefix*
	Specifies a TCL procedure to be called when column's **invoke**
	operation is executed.  This typically happens when the column title is
	clicked.  *CmdPrefix* is called with 2 extra arguments (the pathname of
	the widget and the name of the column) that are appended to the end.

      **-decreasingicon** *imageName*
	Specifies an image to displayed when the column is sorted in decreasing
	order. *ImageName* is the name of Tk image.  The default is image
	is a red arrow.

      **-formatcommand** *cmdPrefix*
	Specifies a TCL procedure to be called to format the contents of cells
	in *columnName*. This lets you display the variable values in a
	readable form while retaining their original format.  *CmdPrefix* is
	called with 2 extra arguments (the node id of the entry and the cell's
	value) that are appended to the end.

      **-hide** *boolean*
	If *boolean* is true, the column is not displayed.  The default is "0".

      **-icon** *imageName*
	Specifies an image to displayed to the left of the column title.
	*ImageName* is the name of Tk image.  If *imageName* is "", then
	no icon is display. The default is "".

      **-increasingicon** *imageName*
	Specifies an image to displayed when the column is sorted in increasing
	order. *ImageName* is the name of Tk image.  The default is image
	is a blue arrow.

      **-justify** *justify*
	Specifies how the column value should be justified within the column.
	This matters only when the column is wider than the variable value to be
	display.  *Justify* must be "left", "right", or "center".  The default
	is "left".

      **-max** *numPixels*
	Specifies the maximum width the column may be resized to.  *NumPixels*
	may be specified in any of the forms acceptable to **Tk_GetPixels**, such
	as “2.0c” or “1i”.

      **-min** *numPixels*
	Specifies the minimum width the column may be resized to.  *NumPixels*
	may be specified in any of the forms acceptable to **Tk_GetPixels**, such
	as “2.0c” or “1i”.

      **-pad** *numPixels*
	Specifies how much padding for the left and right sides of the column.
	*NumPixels* is a list of one or two screen distances.  If *numPixels*
	has two elements, the left side of the column is padded by the first
	distance and the right side by the second.  If *numPixels* has just one
	distance, both the left and right sides are padded evenly.  The default
	is "2".

      **-relief** *reliefName*
	Specifies the 3-D effect of the column.  *ReliefName* specifies how the
	column should appear relative to the widget.  Acceptable values are
	**raised**, **sunken**, **flat**, **ridge**, **solid**, and
	**groove**. For example, "raised" means the column should appear to
	protrude.  The default is "flat".

      **-rulecolor** *colorName*
	Specifies the color of the rule line drawn when moving.

      **-ruledashes** *dashlist*
	Sets the dash style of the vertical rule line.  *Dashlist* is a 
	list of representing the length in pixels of the dashes and gaps in the
	line. If *dashLst* is "0", solid lines will be drawn. The default is "1"
	(dotted).  

      **-rulewidth** *numPixels*
	Sets the line width of the vertical rule line.  *NumPixels* may be
	specified in any of the forms acceptable to **Tk_GetPixels**, such as
	“2.0c” or “1i”.

      **-show** *boolean*
	 If true, indicates to display the column. This option is also linked
	 to the **-hide** option.

      **-sortcommand** *cmdPrefix*
	Specifies the start of a TCL command that will be executed whenever the
	column is to be sorted. Data is appended to the command as an extra
	argument before it is executed.

      **-sorttype** *sortType*
	Specifies the how to interpreter the data in the column when sorting.
	*SortType* can be any of the following:

	**ascii**
	  Use string comparison with Unicode code-point collation order (the name
	  is for backward-compatibility reasons.)  The string representation of
	  the values are compared.   

	**dictionary**
	  Use dictionary-style comparison. This is the same as *ascii*
	  except (a) case is ignored except as a tie-breaker and (b) if two
	  strings contain embedded numbers, the numbers compare as integers,
	  not characters.  For example, in -dictionary mode, "bigBoy" sorts
	  between "bigbang" and "bigboy", and "x10y" sorts between "x9y" and
	  "x11y".  

	**integer**
	  Compare the items as integers.  

	**real**
	  Compare the items as floating point numbers.  

	*command* 
	  Use the command specified by **-command** option to compare items.

      **-state** *state*
	Sets the state of *columnName*. If *state* is "disable" then the column
	title can not be activated nor invoked.  The default is "normal".

      **-title** *string*
	Sets the title for *columnName*.  The default is "".

      **-titlebackground** *bgName*
	Sets the background color of the column title.  *BgName* may be a color
	name or the name of a background object created by the
	**blt::background** command.  The default is "#ffffea".

      **-titleborderwidth** *numPixels*
	Sets the width of the 3-D border around the column title.  *NumPixels*
	may be specified in any of the forms acceptable to **Tk_GetPixels**, such
	as “2.0c” or “1i”.  The **-titlerelief** option determines if a border
	is to be drawn.  The default is "0".

      **-titlefont** *fontName* 
	Sets the font for a column's title. The default is "{Sans Serif} 9".

      **-titleforeground** *colorName* 
	Sets the foreground color of the column title.  The default is "black".

      **-titlejustify** *justify*
	Specifies how the column title should be justified within the column.
	This matters only when the column is wider than the title.  *Justify*
	must be "left", "right", or "center".  The default is "left".

      **-titlerelief** *reliefName*
	Specifies the 3-D effect of the column title.  *ReliefName* specifies
	how the title should appear relative to the widget. Acceptable values
	are **raised**, **sunken**, **flat**, **ridge**, **solid**, and
	**groove**. For example, "raised" means the column title should appear
	to protrude.  The default is "flat".

      **-weight** *number*
	Sets the relative portion given to the column when resizing. *Number*
	is a real number representing the relative portion to given the the
	column when resizing.  This overrides the computed width. If *number*
	is "0:, the width is computed as from the contents of the column. The
	default is "0".

      **-width** *numPixels*
	Sets the requested width of the column.  This overrides the computed
	with of the column.  *NumPixels* may be specified in any of the forms
	acceptable to **Tk_GetPixels**, such as “2.0c” or “1i”. If *numPixels* is
	0, the width is computed as from the contents of the column. The
	default is "0".

    Column configuration options may also be set by the **option** command.
    The resource subclass is "Column".   The resource name is the 
    name of the column.

    ::

      option add *BltTreeView.Column.Foreground white
      option add *BltTreeView.treeView.Background blue

  *pathName* **column current** 
    Returns the column user the pointer.

  *pathName* **column delete** ?\ *columnName* ... ?
    Deletes one of more columns designated by *columnName*.  *ColumnName* is
    the name of a column returned by the **column create** operation. Note
    that you can't delete the "treeView" column.  This operation only deletes
    the column from the treeview widget. It does not delete the corresponding
    variables in the attached tree data object.

  *pathName* **column exists**  ?\ *columnName*\ ?
    Returns 1 is the column *columnName* exists, 0 otherwise. *ColumnName* is
    the name of a column name, tag or index, but may refer to only one
    column.

  *pathName* **column expose** ?\ *columnName*\ ?
    Exposes the column *columnName*. *ColumnName* is the name of a column
    name, tag or index and may refer to multiple columns.

  *pathName* **column hide**  ?\ *columnName*\ ?
    Hides the column *columnName*. *ColumnName* is the name of a column
    name, tag or index and may refer to multiple columns.

  *pathName* **column identify** *columnName* *x* *y* ?\ *switches* ... ?
    Identifies the part of *columnName* under the given screen coordinates.
    Returns "title", "resize", or "". *ColumnName* may be an index, tag,
    name, or label but may not reference more than one column.  *Switches*
    may be any of the following.

      **-root**
	Indicates that *x* and *y* are root coordinates.  By default *x* and
	*y* are relative to the upper-left corner of *pathName*.

  *pathName* **column index** *columnName*
    Returns the index of the column *columnName*.  *ColumnName* is the name
    of a column name, tag or index, but may refer to only one column.

  *pathName* **column insert** *insertPos* *varName* ?\ *option* *value* ... ?
    Creates a new column named *varName*.  A column displays values with
    the same variable name.  *VarName* is the name of the new column and a
    variable.  The variable doesn't have to exist (all the cells will be
    empty).  But a column named *varName* must not already exist in the
    widget.  *InsertPos* specifies where to position the column in the list
    of columns. *InsertPos* can be an index or "end". For example, if
    *insertPos* is "0", the new column will be the left most column.

  *pathName* **column move** *srcName* *destName* 
    Moves the column *srcName* to the destination position.  *SrcName* is the
    name of a column.  *DestName* can be either the name of another column or
    a screen position in the form **@**\ *x*\ **,**\ *y*.

  *pathName* **column names** ? *pattern* ... ?
    Returns the names of all the columns in the widget. If one or more
    *pattern* arguments are provided, then the name of any column matching
    *pattern* will be returned. *Pattern* is a **glob**\-style pattern.
    Matching is done in a fashion similar to that used by the TCL **glob**
    command.

  *pathName* **column nearest**  *x* *y* ?\ *switches* ... ?
    Returns the name of the column closest to the given screen coordinate.
    *X* and *y* are screen coordinates relative to the treeview window unless
    the **-root** switch is given.  *Switches* can be any of the following.

      **-root** 
	Indicates that *x* and *y* are root coordinates (they 
	are relative to the root window).  By default the coordinates
	are relative to the treeview window.

      **-title**
	Return the name of the column only if the pointer is over the column's
	title.

  *pathName* **column resize activate** *columnName* 
    Turns on the resize cursor.  *ColumnName* is the name of a column name,
    tag or index and but may only refer to one column.

  *pathName* **column resize anchor** *columnName* ?\ *x*\ ? 
    Indicates the column is to be possibly resized.  *ColumnName* is the name
    of a column name, tag or index and but may only refer to one column.  The
    window coordinate *x* is the anchor point for the resize.

  *pathName* **column resize bind** *tagName* ?\ *eventSequence*\ ? ?\
    *cmdString*\ ?  
    Associates *cmdString* with *tagName* such that whenever the event
    sequence given by *eventSequence* occurs for a column resize region with this
    tag, *cmdString* will be invoked.  The syntax is similar to the **bind**
    command except that it operates on **treeview** column resize regions,
    rather than widgets. See the Tk **bind** manual entry for complete
    details on *eventSequence* and the substitutions performed on *cmdString*
    before invoking it.

    If all arguments are specified then a new binding is created, replacing
    any existing binding for the same *eventSequence* and *tagName*.  If the first
    character of *cmdString* is "+" then *cmdString* augments an existing binding
    rather than replacing it.  If no *cmdString* argument is provided then the
    command currently associated with *tagName* and *eventSequence* (it's an error
    occurs if there's no such binding) is returned.  If both *cmdString* and
    *eventSequence* are missing then a list of all the event sequences for which
    bindings have been defined for *tagName*.

  *pathName* **column resize deactivate** 
    Turns off the resize cursor.

  *pathName* **column resize mark** ?\ *x*\ ? 
    Marks the amount to resize the column.  The column must be moved a minimum
    number of pixels (10) before resizing begins.  *ColumnName* is the name
    of a column returned by the **column create** operation.  The window 
    coordinate *x* and the anchor point indicate the number of pixels to
    resize the column.

  *pathName* **column see**  *columnName*
    Horizontally scrolls the treeview widget so that the column *columnName*
    is in view.  *ColumnName* is the name of a column name, tag or index and
    but may only refer to one column.

  *pathName* **column show**  ?\ *columnName*\ ?
    Exposes the column *columnName*. *ColumnName* is the name of a column
    name, tag or index and may refer to multiple columns.  Same as the
    **column expose** operation.

  *pathName* **column slide continue** *x*
    Marks the distance to move the column title.  *X* is a screen coordinate
    relative to the widget's origin of the current pointer position.  This
    coordinates and the one saved with a previous **column slide start**
    operation indicate how far to move the previously selected column.  If it
    is moved more than 2/3 into the preceding or succeeding column, it
    exchanges position with that column.

  *pathName* **column slide isactive**
    Indicates that current column is actively sliding between columns. The
    occurs when the mouse pointer has been moved a small distance from the
    initial slide anchor position.  This is used to distinguish a sliding
    column from mouse clicking on a column.

  *pathName* **column slide isauto** *x*
    Indicates that current column is outside of the currently viewed columns.
    *X* is a screen coordinate relative to the widget's origin of the current
    pointer position.  This is used to indicate that the columns should be
    auto-scrolled.

  *pathName* **column slide start** *columnName x*
    Indicates that *columnName* has possibly been selected for sliding.
    *ColumnName* may be a column name, index, or tag, but may not represent
    more than one column.  *X* is a screen coordinate relative to the
    widget's origin of the current pointer position.  It represents the
    anchor of the slide.  If *columnName* is moved more than 2/3 into the
    preceding or succeeding column, it exchanges position with that column.
    The x-coordinate is used with subsequent **column slide continue**
    operations to indicate how far *columnName* has moved.

  *pathName* **column slide stop** 
    Stops moving the current column.  The column is redrawn at its current 
    location.

  *pathName* **column tag add** *tagName*  ?\ *columnName*\ ...\ ?
    Adds the tag *tagName* to one of more columns. *TagName* an arbitrary
    string representing a tag for a column, but can't be a number.
    *ColumnName* can be the name of column in or "all" (add the tag to all
    columns).  If no *columnName* argument is present, then the tag *tagName*
    is created if it doesn't already exist.

  *pathName* **column tag delete** *tagName* *entryName*\ ...
    Deletes the tag *tagName* from the named entries.  *TagName* an arbitrary
    string representing a tag for a column, but can't be a number.  *EntryName*
    is a serial Id or tag representing an entry.

  *pathName* **column tag exists** *columnName* ?\ *tagName*\ ...\ ?
    Returns 1 if any of the tags given are found in *columnName* and 0
    otherwise.  *ColumnName* can be a column name or tag and may refer to
    more than one column. *TagName* is the string representing a tag for a
    column.

  *pathName* **column tag forget** *tagName*
    Removes the tag *tagName* from all columns.  It's not an error if no
    entries are tagged as *tagName*.

  *pathName* **column tag get** *columnName* ?\ *pattern*\ ...\ ?
    Returns a list of the tags associated with
    *columnName*. *ColumnName* can be a column name or tag and may refer to
    more than one column.  If one or more *pattern* arguments are provided,
    only the tags matching those patterns are returned.  *Pattern* is a
    **glob**\-style pattern.  Matching is done in a fashion similar to that
    used by the TCL **glob** command.

  *pathName* **column tag names** ?\ *pattern*\ ...\ ?
    Returns a list of the all column tags. If one or more *pattern* arguments
    are provided, only the tags matching those patterns are returned.
    *Pattern* is a **glob**\-style pattern.  Matching is done in a fashion
    similar to that used by the TCL **glob** command.  Returns a list of tags
    used.

  *pathName* **column tag set** *columnName* ?\ *tagName*\ ...\ ?
    Sets zero or more tags on *columnName*.  *ColumnName* can be a column
    name or tag and may refer to more than one column.  *TagName* an
    arbitrary string representing a tag for a column, but can't be a number.

  *pathName* **column tag unset** *columnName* ?\ *tagName*\ ...\ ?  Remove
    zero or more tags from *columnName*.  *ColumnName* can be a column name
    or tag and may refer to more than one column.  *TagName* string
    representing a column tag.

  *pathName* **column title activate** ?\ *columnName*\ ?
    Sets or gets the active title column.  If no *columnName* argument is
    given, this command returns the name of the currently active column.
    Otherwise *columnName* is the name of a column in the *treeview* widget
    to be made active. When a column is active, it's drawn using its
    **-activetitlebackground** and **-activetitleforeground** colors. If
    *columnName* is the "", then no column will be active.

  *pathName* **column title bind** *tagName* ?\ *eventSequence*\ ? ?\ *cmdString*\ ?
    Associates *cmdString* with *tagName* such that whenever the event
    sequence given by *eventSequence* occurs for a column title with this
    tag, *cmdString* will be invoked.  The syntax is similar to the **bind**
    command except that it operates on **treeview** column titles, rather
    than widgets. See the Tk **bind** manual entry for complete details on
    *eventSequence* and the substitutions performed on *cmdString* before
    invoking it.

    If all arguments are specified then a new binding is created, replacing
    any existing binding for the same *eventSequence* and *tagName*.  If the
    first character of *cmdString* is "+" then *cmdString* augments an
    existing binding rather than replacing it.  If no *cmdString* argument is
    provided then the command currently associated with *tagName* and
    *eventSequence* (it's an error occurs if there's no such binding) is
    returned.  If both *cmdString* and *eventSequence* are missing then a
    list of all the event sequences for which bindings have been defined for
    *tagName*.

  *pathName* **column title cget** *columnName* *option*
    Returns the current value of a column title configuration option for title of
    *columnName*.  *ColumnName* is the name of column in the widget that
    corresponds to a variable in the tree.  *Option* may have any of the
    values accepted by the **column title configure** operation described
    below.

  *pathName* **column title configure** *columnName* ?\ *option*\ ? ?\ *value*\ ? ?\ *option* *value* ... ?
    Query or modify the title configuration options of the column designated
    by *columnName*. *ColumnName* is the name of the column in the widget
    that corresponds to a variable in the tree.  If no *option* is specified,
    returns a list describing all of the available options for *pathName*
    (see **Tk_ConfigureInfo** for information on the format of this list).
    If *option* is specified with no *value*, then the command returns a list
    describing the one named option (this list will be identical to the
    corresponding sub-list of the value returned if no *option* is specified).
    If one or more *option*-*value* pairs are specified, then the command
    modifies the given widget option(s) to have the given value(s); in this
    case the command returns an empty string.  *Option* and *value* are
    described below.

      **-activebackground** *bgName*
	Sets the background color for active column titles.  A column title
	is active when the mouse passes over the title or by invoking the
	**column title activate** operation.  *BgName* may be a color name or
	the name of a background object created by the **blt::background**
	command.

      **-activeforeground** *colorName*
	Sets the color of the text in an active column title.  A column title
	is made active when the mouse passes over the title or by invoking
	the **column title activate** operation.

      **-bindtags** *tagList*
	Specifies the binding tags *columnName*.  *TagList* is a list of
	binding tag names.  The tags and their order will determine how
	events are handled for columns.  Each tag in the list matching the
	current event sequence will have its TCL command executed.  The
	default value is "all".

      **-background** *bgName* 
	Sets the background color of the column title.  *BgName* may be a color
	name or the name of a background object created by the
	**blt::background** command.  The default is "#ffffea".

      **-borderwidth** *numPixels*
	Sets the width of the 3-D border around the column title.
	*NumPixels* may be specified in any of the forms acceptable to
	**Tk_GetPixels**, such as “2.0c” or “1i”. The **-titlerelief** option
	determines if a border is to be drawn.  The default is "0".

      **-borderwidth** *numPixels*
	Sets the width of the 3-D border of the column.  *NumPixels* may be
	specified in any of the forms acceptable to **Tk_GetPixels**, such as
	“2.0c” or “1i”. The column's **-relief** option (see below)
	determines if a border is to be drawn.  The default is "0".

      **-command** *cmdPrefix*
	Specifies a TCL procedure to be called when column's **invoke**
	operation is executed.  This typically happens when the column title
	is clicked.  *CmdPrefix* is called with 2 extra arguments (the
	pathname of the widget and the name of the column) that are appended
	to the end.

      **-font** *fontName* 
	Sets the font for a column's title. The default is "{Sans Serif} 9".

      **-foreground** *colorName* 
	Sets the foreground color of the column title.  The default is "black".

      **-justify** *justify*
	Specifies how the column title should be justified within the column.
	This matters only when the column is wider than the title.  *Justify*
	must be "left", "right", or "center".  The default is "left".

      **-relief** *reliefName*
	Specifies the 3-D effect of the column title.  *ReliefName* specifies
	how the title should appear relative to the widget. Acceptable values
	are **raised**, **sunken**, **flat**, **ridge**, **solid**, and
	**groove**. For example, "raised" means the column title should appear
	to protrude.  The default is "flat".

      **-text** *titleString*
	Sets the title for *columnName*.  The default is "".

  *pathName* **column title deactivate** 
    Displays all column titles using their normal colors.  This typically
    is used by widget bindings to un-highlight columns as the pointer is
    moved over the widget.

  *pathName* **column title invoke** *columnName*
    Invokes the TCL command associated with the title of *columnName*, if
    there is one (see the column's **-command** option).  Normally this
    command is invoked by clicking on the column title.  This command is
    ignored if the column's **-state** option set to "disabled".

CELL OPERATIONS
~~~~~~~~~~~~~~~

  *pathName* **cell activate** ?\ *cellName*\ ?
    Designates the cell given by *cellName* as active.  When a cell is active
    its entry is drawn using its active icon (see the **-activeicon**
    option).  Note that there can be only one active entry at a time.  The
    special id **active** indicates the currently active node.

  *pathName* **cell bbox** *cellName*  ?\ *switches* ... ?
    Returns of list of four numbers describing the bounding box of the
    *cellName*.  The numbers represent the x and y coordinates of two
    opposite corners of the box.  *Switches* can be one of the following:

    **-root**
      Return the bounding box coordinates in root screen coordinates instead
      of relative to the *treeview* window.

  *pathName* **cell bind** *tagName* *eventSequence command*
    Associates *cmdString* with *tagName* such that whenever the event
    sequence given by *eventSequence* occurs for cell node with this tag,
    *cmdString* will be invoked.  The syntax is similar to the Tk **bind**
    command except that it operates on cells, rather than widgets. See the
    **bind** manual entry for complete details on *eventSequence* and the
    substitutions performed on *cmdString* before invoking it.

    If all arguments are specified then a new binding is created, replacing
    any existing binding for the same *eventSequence* and *tagName*.  If the first
    character of *cmdString* is "+" then *cmdString* augments an existing binding
    rather than replacing it.  If no *cmdString* argument is provided then the
    command currently associated with *tagName* and *eventSequence* (it's an error
    occurs if there's no such binding) is returned.  If both *cmdString* and
    *eventSequence* are missing then a list of all the event sequences for which
    bindings have been defined for *tagName*.

  *pathName* **cell cget** *cellName* *option*
    Returns the current value of the cell configuration option given by
    *option*.  *CellName* is the name of the cell and may not refer to more
    than one cell. *Option* may have any of the values accepted by the **cell
    configure** operation described below.

  *pathName* **cell configure** *cellName* ?\ *option*\ ? ?\ *value*\ ? ?\ *option* *value* ... ?
    Query or modify the configuration options of the cell.  If no *option*
    is specified, returns a list describing all of the available options for
    *cellName* (see **Tk_ConfigureInfo** for information on the format of
    this list).  If *option* is specified with no *value*, then the command
    returns a list describing the one named option (this list will be
    identical to the corresponding sub-list of the value returned if no
    *option* is specified).  If one or more *option*-*value* pairs are
    specified, then the command modifies the given widget option(s) to have
    the given value(s); in this case the command returns an empty string.
    *Option* and *value* are described below.

      **-state** *stateName*
	Specifies one of three states for *cellName*: 

	**normal**
	  In normal state *cellName* is displayed using the **-foreground**
	  **-background**, and **-relief**  options.

	**disabled**
	  Disabled state means that *cellName* should be insensitive: the default
	  bindings will not activate or invoke the item.  In this state
	  *cellName* is displayed according to the **-disabledforeground** and
	  the **-disabledbackground** options of its style.

	**posted**
	  The menu associated with *cellName* is posted.
	  *CellName* is displayed according to the **-postedforeground**,
	  the **-postedbackground**, and **-postrelief**  options.

	The default is "normal".

      **-style** *styleName*
	Specifies the style of *cellName*. *StyleName* is the name of a
	previously created style (see the **style create** operation).

  *pathName* **cell deactivate** 
    Displays all cells using their normal colors.  This typically is used
    by widget bindings to un-highlight cells as the pointer is moved over the
    widget.

  *pathName* **cell focus** ?\ *cellName*\ ?
    Sets or gets focus for the cell.  If no *cellName* argument is present,
    the name of the cell that currently has focus is returned.  If no
    cell has focus, then "" is returned.  Otherwise *cellName* is the
    name of the cell to has focus set.

  *pathName* **cell identify** *cellName* *rootX* *rootY*
    Returns the name of the portion of the cell that the pointer is over.
    *RootX* and *rootY* are root coordinates of the pointer.  This is for
    cell styles that are **checkbox** or **combobox**.  It identifies if the
    pointer is over the cell's button or its text.

  *pathName* **cell index** *cellName*
    Returns the index of *cellName*. *CellName* is the name of a cell.
    If the cell does not exist, "-1" is returned.

  *pathName* **cell invoke** *cellName*
    Selects *cellName* and invokes the TCL command associate with the cell
    via its style (see the **-style** cell option). *CellName* is the name
    of a cell.

  *pathName* **cell see** *cellName*
    Adjusts the view of entries so that the cell given by *cellName* is
    visible in the widget window.  

  *pathName* **cell style** *cellName*
    Returns the name of the style used by *cellName*.

  *pathName* **cell writable** *cellName*
    Indicates if *cellName* can be edited according to its current style.
    Returns "1" is the cell is writable, "0" otherwise.

SELECTION OPERATIONS
~~~~~~~~~~~~~~~~~~~~

  *pathName* **selection anchor** *entryName*
    Sets the selection anchor to the node given by *entryName*.  If *entryName*
    refers to a non-existent node, then the closest node is used.  The
    selection anchor is the end of the selection that is fixed while dragging
    out a selection with the mouse.  The special id **anchor** may be used to
    refer to the anchor node.

  *pathName* **selection clear** *first* ?\ *last*\ ?
    Removes the entries between *first* and *last* (inclusive) from the
    selection.  Both *first* and *last* are ids representing a range of
    entries.  If *last* isn't given, then only *first* is deselected.
    Entries outside the selection are not affected.

  *pathName* **selection clearall**
    Clears the entire selection.  

  *pathName* **selection includes** *entryName*
    Returns 1 if the node given by *entryName* is currently selected, 0 if it
    isn't.

  *pathName* **selection mark** *entryName*
    Sets the selection mark to the entry given by *entryName*.  This causes
    the range of entries between the anchor and the mark to be temporarily
    added to the selection.  The selection mark is the end of the selection
    that is fixed while dragging out a selection with the mouse.  The special
    id **mark** may be used to refer to the current mark node.  If
    *entryName* refers to a non-existent node, then the mark is ignored.
    Resetting the mark will unselect the previous range.  Setting the anchor
    finalizes the range.

  *pathName* **selection present**
    Returns 1 if any entries are currently selected and 0 otherwise.

  *pathName* **selection set** *first* ?\ *last*\ ?
    Selects all of the entries in the range between *first* and *last*,
    inclusive, without affecting the selection state of entries outside that
    range.

  *pathName* **selection toggle** *first* ?\ *last*\ ?
    Selects/deselects entries in the range between *first* and *last*,
    inclusive, from the selection.  If an entry is currently selected, it
    becomes deselected, and visa versa.

SORT OPERATIONS
~~~~~~~~~~~~~~~

  *pathName* **sort auto** ?\ *boolean*\ ?
    Turns on/off automatic sorting of entries.  If *boolean* is true, entries
    will be automatically sorted as they are opened, closed, inserted, or
    deleted.  If no *boolean* argument is provided, the current state is
    returned.

  *pathName* **sort cget** *option*
    Returns the current value of the configuration option given by *option*.
    *Option* may have any of the values accepted by the **sort configure**
    operation described below.

  *pathName* **sort children** *entryName* ...
    Sorts and reorders the children of names entries.  *EntryName* is a tag
    or id and may refer to multiple entries.

  *pathName* **sort configure** ?\ *option*\ ? ?\ *value*\ ? ?\ *option* *value* ... ?
    Query or modify the sorting configuration options of the widget.  If no
    *option* is specified, returns a list describing all of the available
    options for *pathName* (see **Tk_ConfigureInfo** for information on the
    format of this list).  If *option* is specified with no *value*, then the
    command returns a list describing the one named option (this list will be
    identical to the corresponding sub-list of the value returned if no
    *option* is specified).  If one or more *option*-*value* pairs are
    specified, then the command modifies the given sorting option(s) to have
    the given value(s); in this case the command returns an empty string.
    *Option* and *value* are described below:

      **-columns** *columnList*
	Specifies the order of the columns to compare when sorting entries.
	*ColumnList* is list of column names.  If *columnList* is "" then no
	sort is performed.

      **-command** *string*
	Specifies a TCL procedure to be called when sorting nodes.  The
	procedure is called with three arguments: the pathname of the widget
	and the tree variable values of two entries.  The procedure returns 1
	if the first node is greater than the second, -1 is the second is
	greater, and 0 if equal.

      **-decreasing** *boolean*
	Indicates to sort in decreasing or increasing order.  If *boolean* is
	true, then the entries as in descending order. The default is "no".

      **-mark** *columnName*
	When sorting compares mulitple columns, this specifies that
	column to get the sort direction arrow.

  *pathName* **sort list** *entryName*
    Returns the list of node ids for the sorted children of *entryName*.
    This command does not change the order of the children.

  *pathName* **sort once** ?\ *flags*\ ? *entryName* ...
    Sorts the children for each entries specified by *entryName*.  By default,
    entries are sorted by name, but you can specify a TCL proc to do your own
    comparisons.

      **-recurse**
	Recursively sort the entire branch, not just the children.

STYLE OPERATIONS
~~~~~~~~~~~~~~~~

Styles specify how a cell data is interpreted and displayed.  Styles are
set on columns and apply to every cell in the column.  The following
cell styles are available.

   **textbox**
     Displays a text string (may be multi-lined separated by
     newlines) representing the tree variable value.

   **checkbox**
     Displays a checkbox and optionally a text string representing the
     variable value.  Clicking on the checkbox will toggle the cell's tree
     variable between the style's off and on values.

   **combobox**
     Displays a dropdown **blt::combomenu** menu which changes the value
     of the tree variable by selecting a menu item.  

   **imagebox**
     Displays an image based upon the cell's tree variable.

   **pushbutton**
     Displays an image as a button and optionally a text string representing
     the variable value.  Clicking on the button will toggle the cell's
     tree variable between the style's off and on values.

   **radiobutton**
     Displays a circular radiobutton and optionally a text string
     representing the variable value.  The TCL variable associated with
     the style is set when a radiobutton is selected.
     
The following operations are available to create and manage styles.

  *pathName* **style activate** *entryName* *columnName*
    Designates the cell given by *entryName* and *columnName* as active.
    When a cell is active the cell is drawn using its active colors.  Note
    that there can be only one active cell at a time.  The special id
    **active** indicates the currently active node.

  *pathName* **style cells** *styleName* 
    Returns a list of the cells that that using *styleName*.  It is an
    error if a style *styleName* doesn't exist.

  *pathName* **style cget** *styleName* *option*
    Returns the current value of the style configuration option given by
    *option* for *styleName*.  *StyleName* is the name of a style created by
    the **style create** operation.  *Option* may be any option described
    below for the **style configure** operation.

  *pathName* **style configure** *styleName* ?\ *option* *value* ... ?
    Queries or modifies the configuration options for the style *styleName*.
    *StyleName* is the name of a style created by the **style create**
    operation.  If no *option* argument is specified, this command returns a
    list describing all the available options for *pathName* (see
    **Tk_ConfigureInfo** for information on the format of this list).  If
    *option* is specified with no *value*, then the command returns a list
    describing the one named option (this list will be identical to the
    corresponding sub-list of the value returned if no *option* is specified).
    If one or more *option-value* pairs are specified, then this command
    modifies the given widget option(s) to have the given value(s); in this
    case the command returns an empty string.  *Option* and *value* are
    specific to the style created.

  *pathName* **style checkbox** *styleName* ?\ *option* *value* ... ?
    Creates a new checkbox style named *styleName*.  *StyleName* can be an
    arbitrary name, but a style of that name can not already exist. If one or
    more *option*-*value* pairs are specified, they specify options valid for
    the checkbox style. *Option* and *value* are listed below.

      **-activebackground** *bgName* 
	Specifies how to draw the background of the checkbox when the cell is
	active.  *BgName* may be a color name or the name of a background
	object created by the **blt::background** command. The default is
	"grey90".

      **-activeforeground** *colorName* 
	Specifies how to draw the text of the checkbox when the cell is
	active.  The default is "black".

      **-activerelief** *reliefName* 
	Specifies how to draw the relief of checkbox when the cell is active.
	This determines the 3-D effect for the cell.  *ReliefName* indicates
	how the cell should appear relative to the treeview window.
	Acceptable values are **raised**, **sunken**, **flat**, **ridge**,
	**solid**, and **groove**. For example, "raised" means the cell
	should appear to protrude.  The default is "flat".

      **-alternatebackground** *bgName* 
	Specifies how to draw the background of the checkbox when the cell is
	located on an alternate row.  *BgName* may be a color name or the
	name of a background object created by the **blt::background**
	command. If *bgName* is "", the treeview widget's alternate
	background color is used.  The default is "".

      **-background** *bgName* 
	Specifies the background of the checkbox cell.  *BgName* may be a
	color name or the name of a background object created by the
	**blt::background** command.  If *bgName* is "", the treeview
	widget's background color is used.  The default is "".

      **-borderwidth** *numPixels* 
	Specifies the borderwidth of the checkbox.  *NumPixels* is a
	non-negative value indicating the width of the 3-D border drawn
	around the cell. *NumPixels* may have any of the forms accept able to
	**Tk_GetPixels**.  The default is "1".

      **-command** *cmdPrefix*
	Specifies the prefix for a TCL command used to when the **cell
	invoke** operation is called. When the checkbox for a cell is
	clicked, the widget will generate a TCL command by concatenating the
	*cmdPrefix* and the cell's index.

      **-cursor** *cursorName*
	Specifies the cursor when the checkbox is entered.  If *cursorName*
	is "", the widget's cursor is used. The default cursor is "".

      **-disabledbackground** *bgName* 
	Specifies how to draw the background of the checkbox when the cell is
	disabled.  *BgName* may be a color name or the name of a background
	object created by the **blt::background** command. The default is
	"grey97".

      **-disabledforeground** *colorName* 
	Specifies how to draw the text of the checkbox when the cell is
	disabled.  The default is "grey85".

      **-edit** *boolean*
	Indicates if the value of the cell can be changed.

      **-fillcolor** *colorName*
	Specifies the color to fill the box containing the check.  The
	default is "white".

      **-font** *fontName*
	Specifies the font of the text of the checkbox.  If *fontName* is "",
	the treeview widget's font is used. The default is "".

      **-foreground** *colorName* 
	Specifies the color of the text of the checkbox.  The default is
	"black".

      **-gap** *numPixels*
	Specifies the distance between the check and text in the checkbox.
	*NumPixels* may be specified in any of the forms acceptable to
	**Tk_GetPixels**, such as “2.0c” or “1i”.  The default is "2".

      **-highlightbackground**  *bgName*
	Specifies the background of the checkbox when the state of the
	checkbox is "highlight".  *BgName* may be a color name or the name of
	a background object created by the **blt::background** command.

      **-highlightforeground** *colorName*
	Specifies the foreground of the checkbox when the state of the
	checkbox is "highlight".  

      **-icon** *imageName*
	Specifies an image to displayed to the left of the text.
	*ImageName* is the name of Tk image.  If *imageName* is "", then
	no icon is display. The default is "".

      **-justify** *justifyName*
	Specifies how should be justified within the cell.  This matters only
	when the text is wider than the cell.  *Justify* must be "left",
	"right", or "center".  The default is "left".

      **-linewidth** *numPixels*
	Specifies the width of the box's outline drawn around the check.
	*NumPixels* may be specified in any of the forms acceptable to
	**Tk_GetPixels**, such as “2.0c” or “1i”.  If *numPixels* is "0",
	then no box is drawn.  The default is "2".

      **-offvalue** *string*
	Specifies value to store in the checkbutton's cell whenever
	this checkbutton is deselected.  Defaults to “0”.

      **-onvalue** *string*
	Specifies value to store in the checkbutton's cell whenever
	this checkbutton is selected.  Defaults to “1”.

      **-relief** *reliefName*
	Specifies the 3-D effect for the checkbox.  *ReliefName* specifies
	how the checkbox cell should appear relative to treeview
	widget. Acceptable values are **raised**, **sunken**, **flat**,
	**ridge**, **solid**, and **groove**. For example, "raised" means the
	checkbox should appear to protrude.  The default is "flat".

      **-selectbackground** *bgName* 
	Specifies how to draw the background of the cell when the cell is
	selected.  *BgName* may be a color name or the name of a background
	object created by the **blt::background** command. The default is
	"grey97".

      **-selectforeground** *colorName* 
	Specifies how to draw the text of the cell when the cell is
	selected.  The default is "grey85".

      **-showvalue** *boolean*
	Indicates to display the cell's text in addition to the the check.

      **-underlineactive** *boolean*
	Indicates to draw a line under the cell when the cell is active.
	The default is "1".

  *pathName* **style combobox** *styleName* ?\ *option* *value* ... ?
    Creates a new combobox style named *styleName*.  *StyleName* can be an
    arbitrary name, but a style of that name can not already exist. If one or
    more *option*-*value* pairs are specified, they specify options valid for
    the checkbox style. *Option* and *value* are listed below.

      **-activearrowbackground** *bgName* 
	Specifies how to draw the background of the arrow when the cell is
	active.  *BgName* may be a color name or the name of a background
	object created by the **blt::background** command. The default is
	"grey90".

      **-activebackground** *bgName* 
	Specifies how to draw the background of the cell when the cell is
	active.  *BgName* may be a color name or the name of a background
	object created by the **blt::background** command. The default is
	"grey90".

      **-activeforeground** *colorName* 
	Specifies how to draw the text of the cell when the cell is
	active.  The default is "black".

      **-activerelief** *reliefName* 
	Specifies how to draw the relief of cell when the cell is active.  This
	determines the 3-D effect for the cell.  *ReliefName* indicates how the
	cell should appear relative to the treeview window.  Acceptable values
	are **raised**, **sunken**, **flat**, **ridge**, **solid**, and
	**groove**. For example, "raised" means the cell should appear to
	protrude.  The default is "flat".

      **-alternatebackground** *bgName* 
	Specifies how to draw the background of the cell when the cell is
	located on an alternate row.  *BgName* may be a color name or the name
	of a background object created by the **blt::background** command. If
	*bgName* is "", the treeview widget's alternate background color is used.
	The default is "".

      **-arrowbackground** *bgName* 
	Specifies how to draw the background of the cell when the cell is
	active.  *BgName* may be a color name or the name of a background
	object created by the **blt::background** command. The default is
	"grey90".

      **-arrowborderwidth** *numPixels* 
	Specifies the borderwidth of the cell.  *NumPixels* is a
	non-negative value indicating the width of the 3-D border drawn around
	the cell. *NumPixels* may have any of the forms accept able to
	**Tk_GetPixels**.  The default is "1".

      **-arrowrelief** *reliefName* 
	Specifies how to draw the relief of cell when the cell is active.  This
	determines the 3-D effect for the cell.  *ReliefName* indicates how the
	cell should appear relative to the treeview window.  Acceptable values
	are **raised**, **sunken**, **flat**, **ridge**, **solid**, and
	**groove**. For example, "raised" means the cell should appear to
	protrude.  The default is "flat".

      **-background** *bgName* 
	Specifies the background of the menu item.  *BgName* may be a color
	name or the name of a background object created by the
	**blt::background** command.  If *bgName* is "", the treeview widget's
	background color is used.  The default is "".

      **-borderwidth** *numPixels* 
	Specifies the borderwidth of the cell.  *NumPixels* is a
	non-negative value indicating the width of the 3-D border drawn around
	the cell. *NumPixels* may have any of the forms accept able to
	**Tk_GetPixels**.  The default is "1".

      **-cursor** *cursorName*
	Specifies the cursor when the combobox is entered.  If *cursorName*
	is "", the widget's cursor is used. The default cursor is "".

      **-disabledbackground** *bgName* 
	Specifies how to draw the background of the cell when the cell is
	disabled.  *BgName* may be a color name or the name of a background
	object created by the **blt::background** command. The default is
	"grey97".

      **-disabledforeground** *colorName* 
	Specifies how to draw the text of the cell when the cell is
	disabled.  The default is "grey85".

      **-edit** *boolean*
	Indicates if the value of the cell can be changed.

      **-font** *fontName*
	Specifies the font of the text of the combobox.  If *fontName* is "",
	the treeview widget's font is used. The default is "".

      **-foreground** *colorName* 
	Specifies how to draw the text of the cell.  The default is "black".

      **-gap** *numPixels*
	Specifies the distance between the icon and text in the combobox.
	*NumPixels* may be specified in any of the forms acceptable to
	**Tk_GetPixels**, such as “2.0c” or “1i”.  The default is "2".

      **-highlightbackground**  *bgName*
	Specifies the background of the combobox when the style' state
	is "highlight".  *BgName* may be a color name or the name of
	a background object created by the **blt::background** command.

      **-highlightforeground** *colorName*
	Specifies the foreground of the combobox when the style's state
	is "highlight".  

      **-icon** *imageName*
	Specifies an image to displayed to the left of the text.
	*ImageName* is the name of Tk image.  If *imageName* is "", then
	no icon is display. The default is "".

      **-justify** *justifyName*
	Specifies how should be justified within the cell.  This matters only
	when the text is wider than the cell.  *Justify* must be "left",
	"right", or "center".  The default is "left".

      **-menu** *menuName*

      **-postcommand** *cmdPrefix*

      **-postedrelief** *reliefName*

      **-relief** *reliefName*
	Specifies the 3-D effect for the combobox.  *ReliefName* specifies
	how the checkbox cell should appear relative to treeview
	widget. Acceptable values are **raised**, **sunken**, **flat**,
	**ridge**, **solid**, and **groove**. For example, "raised" means the
	combobox should appear to protrude.  The default is "flat".

      **-selectbackground** *bgName* 
	Specifies how to draw the background of the cell when the cell is
	selected.  *BgName* may be a color name or the name of a background
	object created by the **blt::background** command. The default is
	"grey97".

      **-selectforeground** *colorName* 
	Specifies how to draw the text of the cell when the cell is
	selected.  The default is "grey85".

      **-state** *stateName*
	Sets the state of the combobox cell. If *stateName* is "disabled" then
	the cell can not be activated or invoked.  The default is "normal".

      **-text** *string*

      **-textvariable** *varName*

      **-underlineactive** *boolean*
	Indicates to draw a line under the cell when the cell is active.
	The default is "1".


  *pathName* **style create** *styleType* *styleName* ?\ *option* *value* ... ?
    Creates a new style of type *styleType* named *styleName*. *StyleType*
    is the name of a cell style.

      **textbox**
	Displays a text string (may be multi-lined separated by
	newlines) representing the tree variable value.

      **checkbox**
	Displays a checkbox and optionally a text string representing the
	variable value.  Click on the checkbox can toggle the tree variable
	between one of two values.

      **radiobutton**
	Displays a circular radiobutton and optionally a text string
	representing the variable value.  Clicking on the radiobutton can toggle
	the tree variable between one of two values.

      **combobox**
	Displays a text string and button that will display a **blt::combomenu**
	when clicked.

      **imagebox**
	Displays an image.

    *StyleName* can be an arbitrary name, but a style of that name can not
    already exist. If one or more
    *option*-*value* pairs are specified, they specify options valid for the
    **style** *styleType* operation.  The name of the style is returned.

  *pathName* **style deactivate** 
    Display all the cells using their normal colors.

  *pathName* **style delete** ?\ *styleName* ... ?
    Deletes the given styles.  *StyleName* is the name of a style created
    by the **style create** operation.  Styles are reference counted.  The
    resources used by *styleName* are not freed until no cell is using it.

  *pathName* **style exists** *styleName*
    Indicates if the style *styleName* exists in the widget. Returns "1" if
    it exists, "0" otherwise.

  *pathName* **style get** *cellName* 
    Returns the name of the style used by *cellName*.

  *pathName* **style highlight** *styleName*  *boolean*
    Specifies if the cells using the style *styleName* should be highlighted.
    When a cell is highlighted the cell is drawn using its highlight colors.
    Note that there can be many highlighted cells at a time.  *StyleName* is
    the name of a style created by the **style create** operation.

  *pathName* **style imagebox** *styleName* ?\ *option* *value* ... ?
    Creates a new imagebox style named *styleName*.  *StyleName* can be an
    arbitrary name, but a style of that name can not already exist. If one or
    more *option*-*value* pairs are specified, they specify options valid for
    the checkbox style. *Option* and *value* are listed below.

      **-activebackground** *bgName* 
	Specifies how to draw the background of the cell when the cell is
	active.  *BgName* may be a color name or the name of a background
	object created by the **blt::background** command. The default is
	"grey90".

      **-activeforeground** *colorName* 
	Specifies how to draw the text of the cell when the cell is
	active.  The default is "black".

      **-activerelief** *reliefName* 
	Specifies how to draw the relief of cell when the cell is active.  This
	determines the 3-D effect for the cell.  *ReliefName* indicates how the
	cell should appear relative to the treeview window.  Acceptable values
	are **raised**, **sunken**, **flat**, **ridge**, **solid**, and
	**groove**. For example, "raised" means the cell should appear to
	protrude.  The default is "flat".

      **-alternatebackground** *bgName* 
	Specifies how to draw the background of the cell when the cell is
	located on an alternate row.  *BgName* may be a color name or the name
	of a background object created by the **blt::background** command. If
	*bgName* is "", the treeview widget's alternate background color is used.
	The default is "".

      **-background** *bgName* 
	Specifies the background of the menu item.  *BgName* may be a color
	name or the name of a background object created by the
	**blt::background** command.  If *bgName* is "", the treeview widget's
	background color is used.  The default is "".

      **-borderwidth** *numPixels* 
	Specifies the borderwidth of the cell.  *NumPixels* is a
	non-negative value indicating the width of the 3-D border drawn around
	the cell. *NumPixels* may have any of the forms accept able to
	**Tk_GetPixels**.  The default is "1".

      **-command** *cmdPrefix*
	Specifies the prefix for a TCL command used to when the **cell
	invoke** operation is called. The widget will generate a TCL command
	by concatenating the *cmdPrefix* and the cell's index.

      **-cursor** *cursorName*
	Specifies the cursor when the imagebox is entered.  If *cursorName*
	is "", the widget's cursor is used. The default cursor is "".

      **-disabledbackground** *bgName* 
	Specifies how to draw the background of the cell when the cell is
	disabled.  *BgName* may be a color name or the name of a background
	object created by the **blt::background** command. The default is
	"grey97".

      **-disabledforeground** *colorName* 
	Specifies how to draw the text of the cell when the cell is
	disabled.  The default is "grey85".

      **-edit** *boolean*
	Indicates if the value of the cell can be changed.

      **-font** *fontName*
	Specifies the font of the text of the imagebox.  If *fontName* is "",
	the treeview widget's font is used. The default is "".

      **-foreground** *colorName* 
	Specifies how to draw the text of the cell.  The default is "black".

      **-gap** *numPixels*
	Specifies the distance between the icon and text in the imagebox.
	*NumPixels* may be specified in any of the forms acceptable to
	**Tk_GetPixels**, such as “2.0c” or “1i”.  The default is "2".

      **-highlightbackground**  *bgName*
	Specifies the background of the checkbox when the state of the
	checkbox is "highlight".  *BgName* may be a color name or the name of
	a background object created by the **blt::background** command.

      **-highlightforeground** *colorName*
	Specifies the foreground of the imagebox when the style's state
	is "highlight".  

      **-icon** *imageName*
	Specifies an image to displayed to the left of the text.
	*ImageName* is the name of Tk image.  If *imageName* is "", then
	no icon is display. The default is "".

      **-justify** *justifyName*
	Specifies how should be justified within the cell.  This matters only
	when the text is wider than the cell.  *Justify* must be "left",
	"right", or "center".  The default is "left".

      **-relief** *reliefName*
	Specifies the 3-D effect for the imagebox.  *ReliefName* specifies
	how the checkbox cell should appear relative to treeview
	widget. Acceptable values are **raised**, **sunken**, **flat**,
	**ridge**, **solid**, and **groove**. For example, "raised" means the
	imagebox should appear to protrude.  The default is "flat".

      **-selectbackground** *bgName* 
	Specifies how to draw the background of the cell when the cell is
	selected.  *BgName* may be a color name or the name of a background
	object created by the **blt::background** command. The default is
	"grey97".

      **-selectforeground** *colorName* 
	Specifies how to draw the text of the cell when the cell is
	selected.  The default is "grey85".

      **-showtext** *boolean*
	Indicates to display the cell's text in addition to the the
	image.

      **-side** *sideName*

      **-underlineactive** *boolean*
	Indicates to draw a line under the cell when the cell is active.
	The default is "1".

  *pathName* **style names** ?\ *pattern* ... ?
    Returns the names of all the styles in the widget.  If one or more
    *pattern* arguments are provided, then the names of any style matching
    *pattern* will be returned. *Pattern* is a **glob**\-style pattern.
    Matching is done in a fashion similar to that used by the TCL **glob**
    command.

  *pathName* **style radiobutton** *styleName* ?\ *option* *value* ... ?
    Creates a new radiobutton cell style named *styleName*.  *StyleName* can be an
    arbitrary name, but a style of that name can not already exist. If one or
    more *option*-*value* pairs are specified, they specify options valid for
    the checkbox style. *Option* and *value* are listed below.

      **-activebackground** *bgName* 
	Specifies how to draw the background of the cell when the cell is
	active.  *BgName* may be a color name or the name of a background
	object created by the **blt::background** command. The default is
	"grey90".

      **-activeforeground** *colorName* 
	Specifies how to draw the text of the cell when the cell is
	active.  The default is "black".

      **-activerelief** *reliefName* 
	Specifies how to draw the relief of cell when the cell is active.  This
	determines the 3-D effect for the cell.  *ReliefName* indicates how the
	cell should appear relative to the treeview window.  Acceptable values
	are **raised**, **sunken**, **flat**, **ridge**, **solid**, and
	**groove**. For example, "raised" means the cell should appear to
	protrude.  The default is "flat".

      **-alternatebackground** *bgName* 
	Specifies how to draw the background of the cell when the cell is
	located on an alternate row.  *BgName* may be a color name or the name
	of a background object created by the **blt::background** command. If
	*bgName* is "", the treeview widget's alternate background color is used.
	The default is "".

      **-background** *bgName* 
	Specifies the background of the menu item.  *BgName* may be a color
	name or the name of a background object created by the
	**blt::background** command.  If *bgName* is "", the treeview widget's
	background color is used.  The default is "".

      **-borderwidth** *numPixels* 
	Specifies the borderwidth of the cell.  *NumPixels* is a
	non-negative value indicating the width of the 3-D border drawn around
	the cell. *NumPixels* may have any of the forms accept able to
	**Tk_GetPixels**.  The default is "1".

      **-command** *cmdPrefix*
	Specifies the prefix for a TCL command used to when the **cell
	invoke** operation is called. The widget will generate a TCL command
	by concatenating the *cmdPrefix* and the cell's index.

      **-cursor** *cursorName*
	Specifies the cursor when the radionbutton is entered.  If *cursorName*
	is "", the widget's cursor is used. The default cursor is "".

      **-disabledbackground** *bgName* 
	Specifies how to draw the background of the cell when the cell is
	disabled.  *BgName* may be a color name or the name of a background
	object created by the **blt::background** command. The default is
	"grey97".

      **-disabledforeground** *colorName* 
	Specifies how to draw the text of the cell when the cell is
	disabled.  The default is "grey85".

      **-edit** *boolean*
	Indicates if the value of the cell can be changed.

      **-fillcolor** *colorName*
	Specifies the color to fill the outer circle of the radiobutton.  The
	default is "white".

      **-font** *fontName*
	Specifies the font of the text of the radiobutton.  If *fontName* is "",
	the treeview widget's font is used. The default is "".

      **-foreground** *colorName* 
	Specifies how to draw the text of the cell.  The default is "black".

      **-gap** *numPixels*
	Specifies the distance between the circle and text in the radionbutton.
	*NumPixels* may be specified in any of the forms acceptable to
	**Tk_GetPixels**, such as “2.0c” or “1i”.  The default is "2".

      **-highlightbackground**  *bgName*
	Specifies the background of the radionbutton when the style's state
	is "highlight".  *BgName* may be a color name or the name of a
	background object created by the **blt::background** command.

      **-highlightforeground** *colorName*
	Specifies the foreground of the radiobutton when the style's state is
	"highlight".

      **-icon** *imageName*
	Specifies an image to displayed to the left of the text.
	*ImageName* is the name of Tk image.  If *imageName* is "", then
	no icon is display. The default is "".

      **-justify** *justifyName*
	Specifies how should be justified within the cell.  This matters only
	when the text is wider than the cell.  *Justify* must be "left",
	"right", or "center".  The default is "left".

      **-linewidth** *numPixels*
	Specifies the width of the circle drawn around the radiobutton indicator.
	*NumPixels* may be specified in any of the forms acceptable to
	**Tk_GetPixels**, such as “2.0c” or “1i”.  If *numPixels* is "0",
	then no circle is drawn.  The default is "2".

      **-onvalue** *string*
	Specifies value to store in the radiobutton's cell whenever this
	radiobutton cell is selected.  Defaults to “1”.

      **-relief** *reliefName*
	Specifies the 3-D effect for the radiobutton.  *ReliefName* specifies
	how the checkbox cell should appear relative to treeview
	widget. Acceptable values are **raised**, **sunken**, **flat**,
	**ridge**, **solid**, and **groove**. For example, "raised" means the
	radiobutton should appear to protrude.  The default is "flat".

      **-selectbackground** *bgName* 
	Specifies how to draw the background of the cell when the cell is
	selected.  *BgName* may be a color name or the name of a background
	object created by the **blt::background** command. The default is
	"grey97".

      **-selectforeground** *colorName* 
	Specifies how to draw the text of the cell when the cell is
	selected.  The default is "grey85".

      **-showvalue** *boolean*
	Indicates to display the cell's text in addition to the the
	radiobutton indicator.

      **-underlineactive** *boolean*
	Indicates to draw a line under the cell when the cell is active.
	The default is "1".

  *pathName* **style set**  *styleName* *columnName* ?*entryName* ...?
    Sets the style for the cells in *columnName*. *ColumnName* is the name of
    a column.  By default the style of all the cells in *columnName* are
    changed.  If one or more *entryName* arguments are given, only the cells
    in those rows are changed.

  *pathName* **style textbox** *styleName* ?\ *option* *value* ... ?
    Creates a new text cell style named *styleName*.  *StyleName* can
    be an arbitrary name, but a style of that name can not already exist. If
    one or more *option*-*value* pairs are specified, they specify options
    valid for the checkbox style. *Option* and *value* are listed below.

      **-activebackground** *bgName* 
	Specifies how to draw the background of the cell when the cell is
	active.  *BgName* may be a color name or the name of a background
	object created by the **blt::background** command. The default is
	"grey90".

      **-activeforeground** *colorName* 
	Specifies how to draw the text of the cell when the cell is
	active.  The default is "black".

      **-activerelief** *reliefName* 
	Specifies how to draw the relief of cell when the cell is active.  This
	determines the 3-D effect for the cell.  *ReliefName* indicates how the
	cell should appear relative to the treeview window.  Acceptable values
	are **raised**, **sunken**, **flat**, **ridge**, **solid**, and
	**groove**. For example, "raised" means the cell should appear to
	protrude.  The default is "flat".

      **-alternatebackground** *bgName* 
	Specifies how to draw the background of the cell when the cell is
	located on an alternate row.  *BgName* may be a color name or the name
	of a background object created by the **blt::background** command. If
	*bgName* is "", the treeview widget's alternate background color is used.
	The default is "".

      **-background** *bgName* 
	Specifies the background of the menu item.  *BgName* may be a color
	name or the name of a background object created by the
	**blt::background** command.  If *bgName* is "", the treeview widget's
	background color is used.  The default is "".

      **-borderwidth** *numPixels* 
	Specifies the borderwidth of the cell.  *NumPixels* is a
	non-negative value indicating the width of the 3-D border drawn around
	the cell. *NumPixels* may have any of the forms accept able to
	**Tk_GetPixels**.  The default is "1".

      **-command** *cmdPrefix*
	Specifies the prefix for a TCL command used to when the **cell
	invoke** operation is called. The widget will generate a TCL command
	by concatenating the *cmdPrefix* and the cell's index.

      **-cursor** *cursorName*
	Specifies the cursor when the textbox is entered.  If *cursorName*
	is "", the widget's cursor is used. The default cursor is "".

      **-disabledbackground** *bgName* 
	Specifies how to draw the background of the cell when the cell is
	disabled.  *BgName* may be a color name or the name of a background
	object created by the **blt::background** command. The default is
	"grey97".

      **-disabledforeground** *colorName* 
	Specifies how to draw the text of the cell when the cell is
	disabled.  The default is "grey85".

      **-edit** *boolean*
	Indicates if the value of the cell can be changed.

      **-font** *fontName*
	Specifies the font of the text of the textbox.  If *fontName* is "",
	the treeview widget's font is used. The default is "".

      **-foreground** *colorName* 
	Specifies how to draw the text of the cell.  The default is "black".

      **-gap** *numPixels*
	Specifies the distance between the icon and text in the textbox.
	*NumPixels* may be specified in any of the forms acceptable to
	**Tk_GetPixels**, such as “2.0c” or “1i”.  The default is "2".

      **-highlightbackground**  *bgName*
	Specifies the background of the textbox when the style's state is
	"highlight".  *BgName* may be a color name or the name of a
	background object created by the **blt::background** command.

      **-highlightforeground** *colorName*
	Specifies the foreground of the textbox when the style's state is
	"highlight".

      **-icon** *imageName*
	Specifies an image to displayed to the left of the text.
	*ImageName* is the name of Tk image.  If *imageName* is "", then
	no icon is display. The default is "".

      **-justify** *justifyName*
	Specifies how should be justified within the cell.  This matters only
	when the text is wider than the cell.  *Justify* must be "left",
	"right", or "center".  The default is "left".

      **-relief** *reliefName*
	Specifies the 3-D effect for the textbox.  *ReliefName* specifies
	how the checkbox cell should appear relative to treeview
	widget. Acceptable values are **raised**, **sunken**, **flat**,
	**ridge**, **solid**, and **groove**. For example, "raised" means the
	textbox should appear to protrude.  The default is "flat".

      **-selectbackground** *bgName* 
	Specifies how to draw the background of the cell when the cell is
	selected.  *BgName* may be a color name or the name of a background
	object created by the **blt::background** command. The default is
	"grey97".

      **-selectforeground** *colorName* 
	Specifies how to draw the text of the cell when the cell is
	selected.  The default is "grey85".

      **-underlineactive** *boolean*
	Indicates to draw a line under the cell when the cell is active.
	The default is "1".

  *pathName* **style type** *styleName* 
    Returns name of the type of *styleName*.  *StyleName* is the name of a
    style created by the **style create** operation.

  *pathName* **style unset** *styleName*  *columnName* ?\ *entryName*\  ...?
    Unsets the style for the cells in *columnName*. *ColumnName* is the name of
    a column.  The style of the cell will revert to the default textbox.
    If no *entryName* arguments are given, the style of all the cells in
    *columnName* are unset.  Otherwise only the cells in the rows specified
    by *entryName* are unset.  

BINDINGS
--------

ENTRY BINDINGS
~~~~~~~~~~~~~~

You can bind TCL commands to be invoked when events occur on nodes
(much like Tk canvas items).  You can bind a node using its id or
its *bindtags*.  Bindtags are simply names that associate a
binding with one or more nodes.  There is a built-in tag "all"
that all node entries automatically have.  

Tk automatically creates class bindings for treeview widgets that give them
Motif-like behavior.  Much of the behavior of a *treeview* widget is
determined by its **-selectmode** option, which selects one of two ways of
dealing with the selection.

If the selection mode is **single**, only one node can be selected at a
time.  Clicking button 1 on an node selects it and deselects any other
selected item.

If the selection mode is **multiple**, any number of entries may be
selected at once, including discontinuous ranges.  Clicking
Control-Button-1 on a node entry toggles its selection state without
affecting any other entries.  Pressing Shift-Button-1 on a node entry
selects it, extends the selection.

 1. In **extended** mode, the selected range can be adjusted by pressing
    button 1 with the Shift key down: this modifies the selection to
    consist of the entries between the anchor and the entry under the
    mouse, inclusive.  The un-anchored end of this new selection can also
    be dragged with the button down.

 2. In **extended** mode, pressing button 1 with the Control key down
    starts a toggle operation: the anchor is set to the entry under the
    mouse, and its selection state is reversed.  The selection state of
    other entries isn't changed.  If the mouse is dragged with button 1
    down, then the selection state of all entries between the anchor and
    the entry under the mouse is set to match that of the anchor entry; the
    selection state of all other entries remains what it was before the
    toggle operation began.

 3. If the mouse leaves the treeview window with button 1 down, the window
    scrolls away from the mouse, making information visible that used to
    be off-screen on the side of the mouse.  The scrolling continues until
    the mouse re-enters the window, the button is released, or the end of
    the hierarchy is reached.

 4. Mouse button 2 may be used for scanning.  If it is pressed and dragged
    over the *treeview* widget, the contents of the hierarchy drag at high
    speed in the direction the mouse moves.

 5. If the Up or Down key is pressed, the location cursor (active entry)
    moves up or down one entry.  If the selection mode is **browse** or
    **extended** then the new active entry is also selected and all other
    entries are deselected.  In **extended** mode the new active entry
    becomes the selection anchor.

 6. In **extended** mode, Shift-Up and Shift-Down move the location
    cursor (active entry) up or down one entry and also extend
    the selection to that entry in a fashion similar to dragging
    with mouse button 1.

 7. The Left and Right keys scroll the *treeview* widget view left and
    right by the width of the character **0**.  Control-Left and
    Control-Right scroll the *treeview* widget view left and right by the
    width of the window.  Control-Prior and Control-Next also scroll left
    and right by the width of the window.

 8. The Prior and Next keys scroll the *treeview* widget view up and down
    by one page (the height of the window).

 9. The Home and End keys scroll the *treeview* widget horizontally to
    the left and right edges, respectively.

 10. Control-Home sets the location cursor to the the first entry, selects
     that entry, and deselects everything else in the widget.

 11. Control-End sets the location cursor to the the last entry, selects
     that entry, and deselects everything else in the widget.

 12. In **extended** mode, Control-Shift-Home extends the selection to the
     first entry and Control-Shift-End extends the selection to the last
     entry.

 13. In **multiple** mode, Control-Shift-Home moves the location cursor to
     the first entry and Control-Shift-End moves the location cursor to
     the last entry.

 14. The space and Select keys make a selection at the location cursor
     (active entry) just as if mouse button 1 had been pressed over this
     entry.

 15. In **extended** mode, Control-Shift-space and Shift-Select extend the
     selection to the active entry just as if button 1 had been pressed
     with the Shift key down.

 16. In **extended** mode, the Escape key cancels the most recent
     selection and restores all the entries in the selected range to their
     previous selection state.

 17. Control-slash selects everything in the widget, except in **single**
     and **browse** modes, in which case it selects the active entry and
     deselects everything else.

 18. Control-backslash deselects everything in the widget, except in
     **browse** mode where it has no effect.

 19. The F16 key (labeled Copy on many Sun workstations) or Meta-w copies
     the selection in the widget to the clipboard, if there is a
     selection.

The behavior of *treeview* widgets can be changed by defining new bindings 
for individual widgets or by redefining the class bindings.

WIDGET BINDINGS
~~~~~~~~~~~~~~~

In addition to the above behavior, the following additional behavior
is defined by the default widget class (BltTreeView) bindings.

  **<ButtonPress-2>** 
    Starts scanning. 
  **<B2-Motion>** 
    Adjusts the scan.
  **<ButtonRelease-2>**
    Stops scanning.
  **<B1-Leave>** 
    Starts auto-scrolling.
  **<B1-Enter>**
    Starts auto-scrolling 
  **<KeyPress-Up>** 
    Moves the focus to the previous entry.
  **<KeyPress-Down>** 
    Moves the focus to the next entry.
  **<Shift-KeyPress-Up>**
    Moves the focus to the previous sibling.
  **<Shift-KeyPress-Down>**
    Moves the focus to the next sibling.
  **<KeyPress-Prior>** 
    Moves the focus to first entry.  Closed or hidden entries are ignored.
  **<KeyPress-Next>** 
    Move the focus to the last entry. Closed or hidden entries are ignored.
  **<KeyPress-Left>** 
    Closes the entry.  It is not an error if the entry has no children.
  **<KeyPress-Right>** 
    Opens the entry, displaying its children.  It is not an error if the
    entry has no children.
  **<KeyPress-space>** 
    In "single" select mode this selects the entry.  In "multiple" mode,
    it toggles the entry (if it was previous selected, it is not
    deselected).
  **<KeyRelease-space>** 
    Turns off select mode.
  **<KeyPress-Return>** 
    Sets the focus to the current entry.
  **<KeyRelease-Return>** 
    Turns off select mode.
  **<KeyPress>** 
    Moves to the next entry whose label starts with the letter typed.
  **<KeyPress-Home>** 
    Moves the focus to first entry.  Closed or hidden entries
    are ignored.
  **<KeyPress-End>** 
    Move the focus to the last entry. Closed or hidden entries
    are ignored.
  **<KeyPress-F1>** 
    Opens all entries.
  **<KeyPress-F2>**
    Closes all entries (except root).


BUTTON BINDINGS
~~~~~~~~~~~~~~~

Buttons have bindings.  There are associated with the "all" bindtag (see
the entry's -bindtag option).  You can use the **bind** operation to change
them.

  **<Enter>** 
    Highlights the button of the current entry.
  **<Leave>** 
    Returns the button back to its normal state.
  **<ButtonRelease-1>**
    Adjust the view so that the current entry is visible.


ENTRY BINDINGS
~~~~~~~~~~~~~~

Entries have default bindings.  There are associated with the "all" bindtag
(see the entry's -bindtag option).  You can use the **bind** operation to
modify them.

  **<Enter>** 
    Highlights the current entry.
  **<Leave>** 
    Returns the entry back to its normal state.
  **<ButtonPress-1>** 
    Sets the selection anchor the current entry.
  **<Double-ButtonPress-1>**
    Toggles the selection of the current entry.
  **<B1-Motion>**
    For "multiple" mode only.  Saves the current location of the
    pointer for auto-scrolling.  Resets the selection mark.  
  **<ButtonRelease-1>**
    For "multiple" mode only.  Sets the selection anchor to the 
    current entry.
  **<Shift-ButtonPress-1>**
    For "multiple" mode only. Extends the selection.
  **<Shift-Double-ButtonPress-1>** 
    Place holder. Does nothing.
  **<Shift-B1-Motion>** 
    Place holder. Does nothing.
  **<Shift-ButtonRelease-1>** 
    Stop auto-scrolling.
  **<Control-ButtonPress-1>** 
    For "multiple" mode only.  Toggles and extends the selection.
  **<Control-Double-ButtonPress-1>**
    Place holder. Does nothing.
  **<Control-B1-Motion>** 
    Place holder. Does nothing.
  **<Control-ButtonRelease-1>** 
    Stops auto-scrolling.
  **<Control-Shift-ButtonPress-1>** 
    ???
  **<Control-Shift-Double-ButtonPress-1>**
    Place holder. Does nothing.
  **<Control-Shift-B1-Motion>** 
    Place holder. Does nothing.

COLUMN BINDINGS
~~~~~~~~~~~~~~~

Columns have bindings too.  They are associated with the column's "all"
bindtag (see the column -bindtag option).  You can use the **column bind**
operation to change them.

  **<Enter>** 
    Highlights the current column title.
  **<Leave>** 
    Returns the column back to its normal state.
  **<ButtonRelease-1>**
    Invokes the command (see the column's -command option) if one
    if specified.  

COLUMN RULE BINDINGS
~~~~~~~~~~~~~~~~~~~~

  **<Enter>** 
    Highlights the current and activates the ruler.
  **<Leave>** 
    Returns the column back to its normal state. Deactivates the ruler.
  **<ButtonPress-1>** 
    Sets the resize anchor for the column.
  **<B1-Motion>** 
    Sets the resize mark for the column.
  **<ButtonRelease-1>** 
    Adjust the size of the column, based upon the resize anchor and mark
    positions.

EXAMPLE
-------

The **treeview** command creates a new widget.  

  ::

    package require BLT

    blt::treeview .tv -bg white

A new TCL command ".tv" is also created.  This command can be used to query
and modify the *treeview* widget.  For example, to change the background
color of the table to "green", you use the new command and the widget's
**configure** operation.

  ::

    # Change the background color.
    .tv configure -background "green"

By default, the *treeview* widget will automatically create a new tree
object to contain the data.  The name of the new tree is the pathname of
the widget.  Above, the new tree object name is ".tv".  But you can use the
**-tree** option to specify the name of another tree.

  ::

    # View the tree "myTree".
    .tv configure -tree "myTree"

When a new tree is created, it contains only a root node.  The node is
automatically opened.  The id of the root node is always "0" (you can use
also use the special id "root"). The **insert** operation lets you insert
one or more new entries into the tree.  The last argument is the node's
*pathname*.

  ::

    # Create a new entry named "myEntry"
    set id [.tv insert end "myEntry"]

This appends a new node named "myEntry".  It will positioned as the
last child of the root of the tree (using the position "end").  You
can supply another position to order the node within its siblings.

  ::

    # Prepend "fred".
    set id [.tv insert 0 "fred"]

Entry names do not need to be unique.  By default, the node's label is its
name.  To supply a different text label, add the **-label** option.

  ::

    # Create a new node named "fred"
    set id [.tv insert end "fred" -label "Fred Flintstone"]

The **insert** operation returns the id of the new node.  You can also use
the **index** operation to get this information.

  ::

    # Get the id of "fred"
    .tv index "fred"

To insert a node somewhere other than root, use the **-at** switch.  It
takes the id of the node where the new child will be added.

  ::

    # Create a new node "barney" in "fred".
    .tv insert -at $id end "barney" 

A pathname describes the path to an entry in the hierarchy.  It's a list of
entry names that compose the path in the tree.  Therefore, you can also add
"barney" to "fred" as follows.

  ::

    # Create a new sub-entry of "fred"
    .tv insert end "fred barney" 

Every name in the list is ancestor of the next.  All ancestors must already
exist.  That means that an entry "fred" is an ancestor of "barney" and must
already exist.  But you can use the **-autocreate** configuration option to
force the creation of ancestor nodes.

  ::

    # Force the creation of ancestors.
    .tv configure -autocreate yes 
    .tv insert end "fred barney wilma betty" 

Sometimes the pathname is already separated by a character sequence rather
than formed as a list.  A file name is a good example of this.  You can use
the **-separator** option to specify a separator string to split the path
into its components.  Each pathname inserted is automatically split using
the separator string as a separator.  Multiple separators are treated as
one.

  ::

    .tv configure -separator /
    .tv insert end "/usr/local/tcl/bin" 

If the path is prefixed by extraneous characters, you can automatically
trim it off using the **-trim** option.  It removed the string from the
path before it is parsed.

  ::

    .tv configure -trim C:/windows -separator /
    .tv insert end "C:/window/system" 

You can insert more than one entry at a time with the **insert** operation.
This can be much faster than looping over a list of names.

  ::

    # The slow way
    foreach f [glob $dir/*] {
        .tv insert end $f
    }
    # The fast way
    eval .tv insert end [glob $dir/*]

In this case, the **insert** operation will return a list of ids of the new
entries.

You can delete entries with the **delete** operation.  It takes one or more
tags of ids as its argument. It deletes the entry and all its children.

  ::

    .tv delete $id

Entries have several configuration options.  They control the appearance of
the entry's icon and label.  We have already seen the **-label** option
that sets the entry's text label.  The **entry configure** operation lets
you set or modify an entry's configuration options.

  ::

    .tv entry configure $id -color red -font fixed

You can hide an entry and its children using the **-hide** option.

  ::

    .tv entry configure $id -hide yes

More that one entry can be configured at once.  All entries specified
are configured with the same options.

  ::

    .tv entry configure $i1 $i2 $i3 $i4 -color brown 

An icon is displayed for each entry.  It's a Tk image drawn to the left of
the label.  You can set the icon with the entry's **-icons** option.  It
takes a list of two image names: one to represent the open entry, another
when it is closed.

  ::

    set im1 [image create photo -file openfolder.gif]
    set im2 [image create photo -file closefolder.gif]
    .tv entry configure $id -icons "$im1 $im2"

If **-icons** is set to the empty string, no icons are display.

If an entry has children, a button is displayed to the left of the
icon. Clicking the mouse on this button opens or closes the sub-hierarchy.
The button is normally a "+" or "-" symbol, but can be configured in a
variety of ways using the **button configure** operation.  For example, the
"+" and "-" symbols can be replaced with Tk images.

  ::

    set im1 [image create photo -file closefolder.gif]
    set im2 [image create photo -file downarrow.gif]
    .tv button configure $id -images "$im1 $im2" \\
        -openrelief raised -closerelief raised

Entries can contain an arbitrary number of *tree variables*.  Tree
variables are name-value pairs.  Both the value and name are strings.  The
entry's **-data** option lets you set tree variables.

  ::

    .tv entry configure $id -data {mode 0666 group users}

The **-data** takes a list of name-value pairs.  

You can display variables as *columns* in the *treeview* widget.
You can create and configure columns with the **column** operation.  For
example, to add a new column to the widget, use the **column insert**
operation.  The last argument is the name of the variable that you want
to display.

  ::

    .tv column insert end "mode"

The column title is displayed at the top of the column.  By default,
it is the variable name.  You can override this using the column's
**-title** option.

  ::

    .tv column insert end "mode" -title "File Permissions"

Columns have several configuration options.  The **column configure**
operation lets you query or modify column options.

  ::

    .tv column configure "mode" -justify left

The **-justify** option says how values are justified within in the
column.  The **-hide** option indicates whether the column is displayed.

  ::

    .tv column configure "mode" -hide yes

Entries can be selected by clicking on the mouse.  Selected entries
are drawn using the colors specified by the **-selectforeground** 
and **-selectbackground** configuration options.
The selection itself is managed by the **selection** operation.

  ::

    # Clear all selections
    .tv selection clear 0 end
    # Select the root node
    .tv selection set 0 

The **curselection** operation returns a list of ids of all the selected
entries.

  ::

    set ids [.tv curselection]

You can use the **get** operation to convert the ids to their pathnames.

  ::

    set names [eval .tv get -full $ids]

If a treeview is exporting its selection (using the **-exportselection**
option), then it will observe the standard X11 protocols for handling the
selection.  Treeview selections are available as type **STRING**; the value
of the selection will be the pathnames of the selected entries, separated
by newlines.

The **treeview** supports two modes of selection: "single"
and "multiple".  In single select mode, only one entry can be
selected at a time, while multiple select mode allows several entries
to be selected.  The mode is set by the widget's **-selectmode**
option.

  ::

    .tv configure -selectmode "multiple"

You can be notified when the list of selected entries changes.  The
widget's **-selectcommand** specifies a TCL procedure that is called
whenever the selection changes.

  ::

    proc SelectNotify { widget } {
       set ids [\&$widget curselection]
    }
    .tv configure -selectcommand "SelectNotify .tv"

The widget supports the standard Tk scrolling and scanning operations.  The
**treeview** can be both horizontally and vertically. You can attach
scrollbars to the **treeview** the same way as the listbox or canvas
widgets.

  ::

    scrollbar .xbar -orient horizontal -command ".tv xview"
    scrollbar .ybar -orient vertical -command ".tv yview"
    .tv configure -xscrollcommand ".xbar set" \\
        -yscrollcommand ".ybar set"

There are three different modes of scrolling: "listbox", "canvas", and
"hierbox".  In "listbox" mode, the last entry can always be scrolled to the
top of the widget.  In "hierbox" mode, the last entry is always drawn at
the bottom of the widget.  The scroll mode is set by the widget's
**-selectmode** option.

  ::

    .tv configure -scrollmode "listbox"

Entries can be programmatically opened or closed using the **open**
and **close** operations respectively.  

  ::

    .tv open $id
    .tv close $id

When an entry is opened, a TCL procedure can be automatically invoked.
The **-opencommand** option specifies this procedure.  This
procedure can lazily insert entries as needed.

  ::

    proc AddEntries { dir } {
       eval .tv insert end [glob -nocomplain $dir/*] 
    }
    .tv configure -opencommand "AddEntries %P"

Now when an entry is opened, the procedure "AddEntries" is called and adds
children to the entry.  Before the command is invoked, special "%"
substitutions (like **bind**) are performed. Above, "%P" is translated to
the pathname of the entry.

The same feature exists when an entry is closed.  The **-closecommand**
option specifies the procedure.

  ::

    proc DeleteEntries { id } {
       .tv entry delete $id 0 end
    }
    .tv configure -closecommand "DeleteEntries %#"

When an entry is closed, the procedure "DeleteEntries" is called
and deletes the entry's children using the **entry delete** operation
("%#" is the id of entry).

KEYWORDS
--------

treeview, widget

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

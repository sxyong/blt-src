
==============
blt::tableview
==============

----------------------------------------
Create and manipulate tableview widgets.
----------------------------------------

.. include:: man.rst
.. include:: toc.rst

SYNOPSIS
--------

**blt::tableview** *pathName* ?\ *option* *value* ... ?

DESCRIPTION
-----------

The *tableview* widget displays tabular data in a scrollable,
spreadsheet-like window.  It presents data from a BLT datatable
object. Rows, columns, and cells can have different styles, colors, or
fonts.

INTRODUCTION
------------

The *tableview* widget displays tabular data.  Data is read from in a BLT
datatable object.  Both rows and columns can be searched or reordered.
Cells can be displayed as text, a menu of values, radio button, checkbutton
or image. The cell styles are as follows:

 **textbox**
   Display a text string (may be multi-lined separated by newlines)
   representing the cell value.
   
 **checkbox**
   Displays a checkbox and optionally a text string representing the
   cell value.  Click on the checkbox can toggle the cell variable
   between one of two values.
   
 **radiobutton**
   Displays a circular radiobutton and optionally a text string
   representing the cell variable.  Clicking on the radiobutton can toggle
   the cell variable between one of two values.

 **combobox**
   Displays a text string and button that will display a **blt::combomenu**
   when clicked.

 **imagebox**
   Displays an image.
   
By default the values are styled as text boxes. You can control the color,
font, etc. of each entry.  Any entry label or variable can be edited
in-place.

TABLE DATA OBJECT
-----------------

Tabular data is not stored inside the tableview widget but in a datatable
object (see the **blt::datatable** command for a further explanation).  You
can manage the object's data with the its TCL command, while displaying the
data with the **tableview* widget.  Whenever the datatable object is
updated, the *tableview* widget is automatically redrawn.

You display a datatable object created by the **blt::datatable** command
using the **-table** widget configuration option.  More than one
*tableview* widget can use the same datatable object, possibly displaying
different views of the same data.

SYNTAX
------

  **blt::tableview** *pathName* ?\ *option* *value* ... ?

The **blt::tableview** command creates a new window *pathName* and makes it
into a *tableview* widget.  At the time this command is invoked, there must
not exist a window named *pathName*, but *pathName*'s parent must exist.
Additional options may be specified on the command line or in the option
database to configure aspects of the widget such as its colors and font.
See the widget's **configure** operation below for the exact details about
what *option* and *value* pairs are valid.

If successful this command returns the path name of the widget.  It also
creates a new TCL command by the same name.  You can use this command to
invoke various operations that query or modify the widget.  The general
form is:

  *pathName* *operation* ?\ *arg* ... ?

Both *operation* and its arguments determine the exact behavior of
the command.  The operations available are described in the
`TABLEVIEW OPERATIONS`_ section.

REFERENCING ROWS AND COLUMNS
----------------------------

Many of the tableview operations reference rows and columns of the
datatable object. You can use the same syntax to reference the rows and
columns in the tableview widget.  

Row and columns in a *datatable* object may be referred to by either their
index, label, or tag.

  **index**
     The number of the row or column.  Row and column indices start from 0.
     The index of a row or column may change as rows or columns are added,
     deleted, moved, or sorted.

  **label**
     The label of the row or column.  Each row and column has a label.
     Labels should not be numbers (to distinguish them from indices). Row and
     column labels are distinct.  There can be duplicate row or column
     labels.

  @\ **tag**
     A tag is a string associated with a row or column.  They are a useful for
     referring to groups of rows or columns. Columns and rows can have any
     number of tags associated with them.  To use a tag you prefix it with a
     '@' character. This distinguishes tags from labels.  There are two
     built-in tags: "all" and "end".  Every row and column have the tag
     "all".  The last row and column in the table have the tag "end".  Row
     and column tags are distinct. Tags may be empty (associated with no rows
     or columns).  A tag may refer to multiple rows or columns.
     
If the row or column specifier is an integer then it is assumed to be a row
or column index.  Likewise, if the specifier starts with an "@", it assumed
to be a tag.  You can also distinguish indices, labels and tables by
prefixing them with "index:", "label:", or "tag:".

You can refer to multiple rows or columns in a tag (such as 'all') or
label.  Some datatable commands only operate on a single row or column at a
time; if a tag or label refer to multiple rows or columns, then an error
is generated.

The *tableview* widget has additional column indices specific to the
widget.

  **first** 
    The first column in the table.  Hidden or disabled columns are ignored.

  **end** 
    The last column in the table.  Hidden or disabled columns are ignored.

  **focus**
    The column that currently has focus.  When a column has focus, it
    receives key events.  You can change the focus using the **focus**
    operation.

  **active**
    This is the column where the mouse pointer is currently located.  When a
    node is active, it is drawn using its active color.
    The **active** id changes when you move the mouse pointer over
    another column or by using the **column activate** operation.
    Note that there can be only one active column at a time.

  **current**
    The column that mouse currently is over. 

  **previous**
    The previous column from the column the mouse currently is over.
    Hidden and disabled columns are ignored.

  **next**
    The next column from the column the mouse currently is over.
    Hidden and disabled columns are ignored.

  **view.left**
    This is the first column currently visible in the tableview.  

  **view.right**
    This is the last column currently visible in the tableview.  

  **slide.active**
    The column where the slider is currently active.

  **none**
    This is a no-op.

  **@**\ *x*
    Indicates the column that covers the x-coordinate in the tableview
    window specified by *x* (in pixel coordinates).  If no part of the
    column covers that point, then the closest column to that point is
    used.

The *tableview* widget has additional row indices specific to the
widget.

  **first** 
    The first row in the table.  Hidden or disabled rows are ignored.

  **end** 
    The last row in the table.  Hidden or disabled rows are ignored.

  **focus**
    The row that currently has focus.  When a row has focus, it
    receives key events.  You can change the focus using the **focus**
    operation.

  **active**
    This is the row where the mouse pointer is currently located.  When a
    node is active, it is drawn using its active color.
    The **active** id changes when you move the mouse pointer over
    another row or by using the **row activate** operation.
    Note that there can be only one active row at a time.

  **current**
    The row that mouse currently is over. 

  **previous**
    The previous row from the row the mouse currently is over.
    Hidden and disabled rows are ignored.

  **next**
    The next row from the row the mouse currently is over.
    Hidden and disabled rows are ignored.

  **view.top**
    This is the first row currently visible in the tableview.  

  **view.bottom**
    This is the last row currently visible in the tableview.  

  **none**
    This is a no-op.

  **@**\ *y*
    Indicates the row that covers the y-coordinate in the tableview
    window specified by *y* (in pixel coordinates).  If no part of the
    row covers that point, then the closest row to that point is
    used.

REFERENCING CELLS
-----------------

Cells within the *tableview* widget can be specified as a TCL list of row
and column indices or by one of the special identifiers below.

  **active** This is the cell where the mouse pointer is currently located.
    When a cell is active, it is drawn using its active colors.  The
    **active** id is changes when you move the mouse pointer over another
    cell or by using the **cell activate** operation. Note that there can
    be only one active cell at a time.

  **current**
    This is the cell that was last active.

  **focus**
    The cell that currently has focus.  When a cell has focus, it receives
    key events.  You can change the focus using the **cell focus**
    operation.

  **@**\ *x*\ **,**\ *y*
    Indicates the cell that covers the point in the tableview window
    specified by *x* and *y* (in pixel coordinates).  If no
    part of a cell covers that point, then "-1" returned as the index.


VARIABLES
---------

A node in the datatable can have *cell variables*.  A tree variable is a
name-value pair, used to represent arbitrary data in the node.  Nodes can
contain different variables (they aren't required to contain the same
variables).  You can optionally display these variables in the *tableview*
widget in columns running on either side of the displayed tree.  A node's
value for the variable is drawn in the column along side its node in the
hierarchy.  Any node that doesn't have a specific variable is left blank.
Columns can be interactively resized, hidden, or, moved.

ENTRY BINDINGS
--------------

You can bind TCL commands to be invoked when events occur on nodes
(much like Tk canvas items).  You can bind a node using its id or
its *bindtags*.  Bindtags are simply names that associate a
binding with one or more nodes.  There is a built-in tag "all"
that all node entries automatically have.  

TABLEVIEW OPERATIONS
-------------------

The **tableview** operations are the invoked by specifying
the widget's pathname, the operation, and any arguments that pertain 
to that operation.  The general form is:

  *pathName* *operation* ?\ *arg* *arg* ...  ?

*Operation* and the *arg*s determine the exact behavior of the
command.  The following operation are available for *tableview* widgets:

*pathName* **activate**  *cellName* 
  Selects the cell as being active.  The cell is redrawn with its active
  style.
  
*pathName* **bbox**  *cellName* ?\ *switches ...*\ ?
  Returns of list of four numbers describing the bounding box of the
  *cellName*.  *CellName* is row/column address of the table cell.
  The values returned represent the x and y coordinates of two
  opposite corners of the rectangle representing the extents of the
  cell.  *Switches* can be one of the following:

  **-root**
    Returns the bounding box coordinates in root screen coordinates.
    Normally the coordinates are relative to the origin of the *tableview*
    window.
  
*pathName* **bind** *cellName* ?\ *sequence*\? ?\ *cmdString*\ ?
  Associates *cmdString* with *cellName* such that whenever the event sequence
  given by *sequence* occurs for a node with this tag, *cmdString* will be
  invoked.  The syntax is similar to the Tk **bind** command except that it
  operates on **tableview** entries, rather than widgets. See the **bind**
  manual entry for complete details on *sequence* and the substitutions
  performed on *cmdString* before invoking it.

  If all arguments are specified then a new binding is created, replacing
  any existing binding for the same *sequence* and *tagName*.  If the first
  character of *cmdString* is "+" then *cmdString* augments an existing binding
  rather than replacing it.  If no *cmdString* argument is provided then the
  command currently associated with *tagName* and *sequence* (it's an error
  occurs if there's no such binding) is returned.  If both *cmdString* and
  *sequence* are missing then a list of all the event sequences for which
  bindings have been defined for *tagName*.

*pathName* **cell** *operation*  *args*\ ...
   See the `CELL OPERATIONS`_ section below.

*pathName* **cget** *option*
  Returns the current value of a widget configuration option.  *Option* may
  have any of the values accepted by the **configure** operation described
  below.

*pathName* **column** *operation*  *args*\ ...
   See the `COLUMN OPERATIONS`_ section below.

*pathName* **configure** ?\ *option*\ ? ?\ *value*\ ? ? *option value* ... ?
  Query or modify the configuration options of the widget.  If no *option*
  is specified, returns a list describing all of the available options for
  *pathName* (see **Tk_ConfigureInfo** for information on the format of
  this list).  If *option* is specified with no *value*, then the command
  returns a list describing the one named option (this list will be
  identical to the corresponding sublist of the value returned if no
  *option* is specified).  If one or more *option*-*value* pairs are
  specified, then the command modifies the given widget option(s) to have
  the given value(s); in this case the command returns an empty string.
  *Option* and *value* are described below.

  **-activebackground** *bgName*
    Sets the background color for active entries.  A node is active when
    the mouse passes over its entry or using the **activate** operation.
    FIXME
    
  **-activeforeground** *colorName*
    Sets the foreground color of the active node.  A node is active when
    the mouse passes over its entry or using the **activate** operation.

  **-activeicons** *images*
    Specifies images to be displayed for an entry's icon when it is
    active. *Images* is a list of two Tk images: the first image is
    displayed when the node is open, the second when it is closed.

  **-autocreate** *boolean*
    If *boolean* is true, automatically create missing ancestor nodes when
    inserting new nodes. Otherwise flag an error.  The default is "no".

  **-allowduplicates** *boolean*
    If *boolean* is true, allow nodes with duplicate pathnames when
    inserting new nodes.  Otherwise flag an error.  The default is "no".

  **-background** *bgName*
    Sets the background color of the widget.  The default is "white".
    FIXME
    
  **-borderwidth** *numPixels*
    Sets the width of the 3-D border around the outside edge of the widget.
    The **-relief** option determines if the border is to be drawn.  The
    default is "2".

  **-closecommand** *string*
    Specifies a TCL script to be invoked when a node is closed.  You can
    overrider this for individual entries using the entry's
    **-closecommand** option. The default is "".  Percent substitutions are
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

  **-cursor** *cursor*
    Specifies the widget's cursor.  The default cursor is "".

  **-dashes** *number*
    Sets the dash style of the horizontal and vertical lines drawn
    connecting entries. *Number* is the length in numPixels of the dashes and
    gaps in the line. If *number* is "0", solid lines will be drawn. The
    default is "1" (dotted).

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
    numPixels of the dashes and gaps in the line.  If *number* is "0", a solid
    line will be drawn. The default is "1".

  **-focusforeground** *colorName* 
    Sets the color of the focus rectangle.  The default is "black".

  **-font** *fontName* 
    Specifies the font for entry labels.  You can override this for
    individual entries with the entry's **-font** configuration option.
    The default is "{Sans Serif} 9"

  **-foreground** *colorName* 
    Sets the text color of entry labels.  You can override this for
    individual entries with the entry's **-foreground** configuration
    option.  The default is "black".

  **-height** *numPixels*
    Specifies the requested height of widget.  The default is "400".

  **-hideroot** *boolean*
    If *boolean* is true, it indicates that no entry for the root node
    should be displayed.  The default is "0".

  **-highlightbackground**  *bgName*
    Specifies the normal color of the traversal highlight region when the
    widget does not have the input focus.
    FIXME
    
  **-highlightcolor** *bgName*
    Specifies the color of the traversal highlight rectangle when the
    widget has the input focus.  The default is "black".
    FIXME
    
  **-highlightthickness** *numPixels*
    Specifies the width of the highlight rectangle indicating when the
    widget has input focus. The value may have any of the forms acceptable
    to **Tk_GetPixels**.  If the value is zero, no focus highlight will be
    displayed.  The default is "2".

  **-icons** *imageList*
    Specifies images for the entry's icon.  *ImageList* is a list of two Tk
    images: the first image is displayed when the node is open, the second
    when it is closed.

  **-linecolor** *colorName*
    Sets the color of the connecting lines drawn between entries.  The
    default is "black".

  **-linespacing** *numPixels*
    Sets the number of pixels spacing between entries.  The default is "0".

  **-linewidth** *numPixels*
    Set the width of the lines drawn connecting entries.  If *numPixels* is
    "0", no vertical or horizontal lines are drawn.  The default is "1".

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
    the *tableview* widget should appear relative to widget it is packed
    into. Acceptable values are **raised**, **sunken**, **flat**,
    **ridge**, **solid**, and **groove**. For example, "raised" means the
    *tableview* widget should appear to protrude.  The default is "sunken".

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
    Sets the background color selected node entries.  The default is
    "#ffffea".
    FIXME
    
  **-selectborderwidth** *numPixels*
    Sets the width of the raised 3-D border drawn around the labels of
    selected entries. The default is "0".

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

  **-separator** *string*
    Specifies the character sequence to use when spliting the path
    components.  The separator may be several characters wide (such as
    "::") Consecutive separators in a pathname are treated as one.  If
    *string* is the empty string, the pathnames are TCL lists.  Each
    element is a path component.  The default is "".

  **-showtitles** *boolean*
    Indicates if column titles are displayed.  The default is "1".

  **-sortselection** *boolean*
    Indicates if nodes in the selection are ordered as they are currently
    displayed (depth-first or sorted), not in the order they were
    selected. The default is "0".

  **-takefocus** *focus* 
    Provides information used when moving the focus from window to window
    via keyboard traversal (e.g., Tab and Shift-Tab).  If *focus* is "0",
    this means that this window should be skipped entirely during keyboard
    traversal.  "1" means that the this window should always receive the
    input focus.  An empty value means that the traversal scripts make the
    decision whether to focus on the window.  The default is "1".

  **-trim** *string*
    Specifies a string leading characters to trim from entry pathnames
    before parsing.  This only makes sense if the **-separator** is also
    set.  The default is "".

  **-width** *numPixels*
    Sets the requested width of the widget.  If *numPixels* is 0, then the
    with is computed from the contents of the *tableview* widget.  The
    default is "200".

  **-xscrollcommand** *cmdPrefix*
    Specifies the prefix for a command used to communicate with horizontal
    scrollbars.  Whenever the horizontal view in the widget's window
    changes, the widget will generate a TCL command by concatenating the
    scroll command and two numbers.  If this option is not specified, then
    no command will be executed.

  **-xscrollincrement** *numPixels*
    Sets the horizontal scrolling distance. The default is 20 pixels.

  **-yscrollcommand** *cmdPrefix*
    Specifies the prefix for a command used to communicate with vertical
    scrollbars.  Whenever the vertical view in the widget's window changes,
    the widget will generate a TCL command by concatenating the scroll
    command and two numbers.  If this option is not specified, then no
    command will be executed.

  **-yscrollincrement** *numPixels*
    Sets the vertical scrolling distance. The default is 20 pixels.

*pathName* **create** *path* ?\ *switches ...*\ ?
  Creates a new node from the given *path*.  *Path* is a list of separated
  string representing the location of the new node.  
  Pathnames can be formated either as a TCL list (each
  element is a path component) or as a string separated by a special
  character sequence (using the **-separator** option).  Pathnames are
  normally absolute, but the **-at** switch lets you select a relative
  starting point.  Its value is the id of the starting node.

  All ancestors of the new node must already exist, unless the
  **-autocreate** option is set.  It is also an error if a node already
  exists, unless the **-allowduplicates** option is set.

  *Option* and *value* may have any of the values accepted by the **entry
  *configure** operation.  This command returns a list of the ids of the
  new entries.

*pathName* **curselection**
  Returns a list containing the ids of all of the entries that are
  currently selected.  If there are no entries are selected, then the empty
  string is returned.

*pathName* **delete** ?\ *entryName* ... ?
  Deletes one or more entries given by *entryName* and its children.

*pathName* **entry activate** *entryName*
  Sets the active entry to *entryName*.  When an entry is active it is
  drawn using its active icon (see the **-activeicon** option).  Note that
  there can be only one active node at a time.  The special id of the
  currently active node is **active**.

*pathName* **entry cget** *option*
  Returns the current value of the configuration option given by *option*.
  *Option* may have any of the values accepted by the **configure**
  operation described below.

*pathName* **entry children** *entryName*  ?\ *firstPos*\ ? ?\ *lastPos*\ ?
  Returns a list of ids for the given range of children of *entryName*.
  *EntryName* is the id or tag of the node to be examined.  If only a
  *firstPos* argument is present, then the id of the that child at that
  numeric position is returned.  If both *firstPos* and *lastPos* arguments
  are given, then the ids of all the children in that range are returned.
  Otherwise the ids of all children are returned.

*pathName* **entry configure** *entryName* ?\ *option*\ ? ?\ *value*\? ?\ *option* *value* ... ?
  Query or modify the configuration options of the *tableview* entry.  If no
  *option* is specified, returns a list describing all of the available
  options for *entryName* (see **Tk_ConfigureInfo** for information on the
  format of this list).  If *option* is specified with no *value*, then the
  command returns a list describing the one named option (this list will be
  identical to the corresponding sublist of the value returned if no
  *option* is specified). *EntryName* is a tag of id, but may not refer to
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

  **-ruleheight** *numPixels*

  **-styles** *styleList*

*pathName* **entry delete** *entryName* ?\ *firstPos* *lastPos*\ ?
  Deletes the one or more children nodes of the parent *tagOrId*.  If
  *firstPos* and *lastPos* arguments are present, they are positions
  designating a range of children nodes to be deleted.

*pathName* **entry isbefore** *entryName1* *entryName2*
  Returns 1 if *entryName1* is before *entryName2* and 0 otherwise.

*pathName* **entry ishidden** *entryName*
  Returns 1 if the node is currently hidden and 0 otherwise.  A node is
  also hidden if any of its ancestor nodes are closed or hidden.

*pathName* **entry isopen** *entryName*
  Returns 1 if the node is currently open and 0 otherwise.

*pathName* **entry size** **-recurse** *entryName*
  Returns the number of children for parent node *entryName*.  If the
  **-recurse** flag is set, the number of all its descendants is returned.
  The node itself is not counted.

*pathName* **find** ?\ *switches* ... ? *first* *last*
  Finds for all entries matching the criteria given by *flags*.  A list of
  ids for all matching nodes is returned. *First* and *last* are ids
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

  **-full** *pattern*
    Match *pattern* against the full node pathnames.

  **-glob**
    Use global pattern matching.  Matching is done in a fashion similar to
    that used by the C-shell.  For the two strings to match, their contents
    must be identical except that the following special sequences may
    appear in pattern:

  **-name** *pattern*
    Match pattern node names.

  **-nonmatching**
    Select entries that don't match.  

  **-regexp**
    Use regular expression pattern matching (i.e. the same as implemented
    by the **regexp** command).  

  **-tag** *tag*
    Match nodes with the tag *tag*.

  **-**\ *option* *pattern*
    Specifies pattern to match against the node entry's configuration option.

    ** * **
      Matches  any  sequence  of  characters in
      string, including a null string.

    **?**
      Matches any single character in string.

    **[**\ *chars*\ **]**
      Matches any character in the set given by *chars*. If a sequence of
      the form *x*-*y* appears in *chars*, then any character between *x*
      and *y*, inclusive, will match.

    *x*
      Matches the single character *x*.  This provides a way of avoiding
      the special interpretation of the characters "\*?[]\\" the pattern.

*pathName* **focus** *tagOrId*
  Sets the focus to the node given by *tagOrId*.  When a node has focus, it
  can receive keyboard events.  The special id **focus** designates the
  node that currently has focus.

*pathName* **get** ?\ *switches* ... *tagOrId* ... 
  Translates one or more ids to their node entry names.  It returns a list of 
  names for all the ids specified. *Switches* can be any of the following.

  **-full**
     Full pathnames are returned..  

  Note: If the widget's **-separator** option is the empty string (the
  default), the result is always a list of lists, even if there is only one
  node specified.
 
*pathName* **hide** ?\ *switches* ... ? *tagOrId* ...
  Hides all nodes matching the criteria given by *flags*.  The
  search is performed recursively for each node given by *tagOrId*.
  *Switches* can be any of the following.

  **-name** *pattern*
    Specifies pattern to match against node names.

  **-full** *pattern*
    Specifies pattern to match against node pathnames.

  **-**\ *option* *pattern*
    Specifies pattern to match against the node entry's configuration option.

  **-exact**
   Match patterns exactly.  The is the default.

  **-glob**
    Use global pattern matching.  Matching is done in a fashion
    similar to that used by the C-shell.  For  the  two
    strings  to match, their contents must be identical
    except that the  following  special  sequences  may
    appear in pattern:

    ** * **
      Matches  any  sequence  of  characters in
      string, including a null string.

    **?**
      Matches any single character in string.

    **[**\ *chars*\ **]**
      Matches any character in the set given by *chars*. If a sequence of
      the form *x*-*y* appears in *chars*, then any character between *x*
      and *y*, inclusive, will match.

    *x*
      Matches the single character *x*.  This provides a way of avoiding
      the special interpretation of the characters "\*?[]\\" the pattern.

  **-regexp**
    Use regular expression pattern matching (i.e. the same as implemented
    by the **regexp** command).  

  **-nonmatching**
    Hide nodes that don't match.  

  **--**
    Indicates the end of flags.

*pathName* **index** ?\ **-at**\ ?\ **-path**\ ? *tagOrId*? *string* 
  Returns the id of the node specified by *string*.  *String* may be a tag
  or node id.  Some special ids are normally relative to the node that has
  focus.  The **-at** flag lets you select another node.

*pathName* **insert** ?\ **-at** *tagOrId*\ ? *position* *parent* ?\ *option* value* ...? ?\ *path*\ ? ?\ *options *value* ... ? 
  FIXME: This needs to be updated
  Inserts a new node at *position*.  *Position* is the location (number or
  "end") where the new nodes are added to the parent node.  *Parent* is tag
  or id of the parent for the new node.

  All ancestors of the new node must already exist, unless the
  **-autocreate** option is set.  It is also an error if a node already
  exists, unless the **-allowduplicates** option is set.

  *Option* and *value* may have any of the values accepted by the **entry
  *configure** operation.  This command returns a list of the ids of the
  new entries.

*pathName* **move** *tagOrId* *how* *destId*
  Moves the node given by *tagOrId* to the destination node.  The
  node can not be an ancestor of the destination.  *DestId* is
  the id of the destination node and can not be the root of the
  tree.  In conjunction with *how*, it describes how the move is
  performed.

  **before**
    Moves the node before the destination node.

  **after**
    Moves the node after the destination node.

  **into**
    Moves the node to the end of the destination's list of children.

*pathName* **nearest** *x* *y* ?\ *switches*\ ?
  Returns the ID of the node entry closest to the given X-Y coordinate.
  *X* and *y* are screen coordinates relative to the tableview window unless
  the **-root** switch is given.  *Switches* can be any of the following.

  **-exact**
    If the coordinate is not directly over any node, then the
    empty string is returned.

  **-root** 
    Indicates that *x* and *y* are root coordinates (they 
    are relative to the root window).  By default the coordinates
    are relative to the tableview window.

  **-where** *varName*
    Specifies the name of a TCL variable that is set to either "button",
    "label", "label", or "" depending what part of the entry the coordinate
    lies.

*pathName* **open** *entryName* ?\ *switches ...*\ ?
  Opens the one or more nodes specified by *entryName*.  *EntryName* is a
  tag of id, and may refer to multiple entries.  If a node is not
  already open, the TCL script specified by the **-opencommand** option is
  invoked. 

 *Switches* can be one of the following:

  **-maxdepth** *number*
    Specifies the relative maximum depth to recursively descend the 
    branch. Only has effect if **-recurse** is used.

  **-recurse**
    Recursively open each descendant. 
  
*pathName* **range** ?\ **-open**\ ? *first* *last*
  Returns the ids in depth-first order of the nodes between the *first* and
  *last* ids.  If the **-open** flag is present, it indicates to consider
  only open nodes.  If *last* is before *first*, then the ids are returned
  in reverse order.

*pathName* **scan mark** *x* *y*
  Records *x* and *y* and the current view in the tableview window; used in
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

*pathName* **see** ?\ **-anchor** *anchorName*\ ? *tagOrId*
  Adjusts the view of entries so that the node given by *tagOrId* is
  visible in the widget window.  It is an error if **tagOrId** is a
  tag that refers to more than one node.  By default the node's entry
  is displayed in the middle of the window.  This can changed using the
  **-anchor** flag.  Its value is a Tk anchor position.

*pathName* **selection anchor** *tagOrId*
  Sets the selection anchor to the node given by *tagOrId*.  If *tagOrId*
  refers to a non-existent node, then the closest node is used.  The
  selection anchor is the end of the selection that is fixed while dragging
  out a selection with the mouse.  The special id **anchor** may be used to
  refer to the anchor node.

*pathName* **selection cancel**
  Clears the temporary selection of entries back to the current anchor.
  Temporary selections are created by the **selection mark** operation.

*pathName* **selection clear** *first* ?\ *last*\ ?
  Removes the entries between *first* and *last* (inclusive) from the
  selection.  Both *first* and *last* are ids representing a range of
  entries.  If *last* isn't given, then only *first* is deselected.
  Entries outside the selection are not affected.

*pathName* **selection clearall**
  Clears the entire selection.  

*pathName* **selection mark** *tagOrId*
  Sets the selection mark to the node given by *tagOrId*.  This causes the
  range of entries between the anchor and the mark to be temporarily added
  to the selection.  The selection mark is the end of the selection that is
  fixed while dragging out a selection with the mouse.  The special id
  **mark** may be used to refer to the current mark node.  If *tagOrId*
  refers to a non-existent node, then the mark is ignored.  Resetting the
  mark will unselect the previous range.  Setting the anchor finalizes the
  range.

*pathName* **selection includes** *tagOrId*
  Returns 1 if the node given by *tagOrId* is currently
  selected, 0 if it isn't.

*pathName* **selection present**
  Returns 1 if any nodes are currently selected and 0 otherwise.

*pathName* **selection set** *first* ?\ *last*\ ?
  Selects all of the nodes in the range between *first* and *last*,
  inclusive, without affecting the selection state of nodes outside that
  range.

*pathName* **selection toggle** *first* ?\ *last*\ ?
  Selects/deselects nodes in the range between *first* and *last*,
  inclusive, from the selection.  If a node is currently selected, it
  becomes deselected, and visa versa.

 
*pathName* **show** ?\ *switches* ... ? *tagOrId* ...
  Exposes all nodes matching the criteria given by *flags*.  This
  is the inverse of the **hide** operation.  The search is performed
  recursively for each node given by *tagOrId*.  The valid flags are
  described below:

  **-name** *pattern**
   Specifies pattern to match against node names.

  **-full** *pattern**
   Specifies pattern to match against node pathnames.

  **-**\ *option* *pattern*
   Specifies pattern to match against the entry's configuration option.

  **-exact**
   Match patterns exactly.  The is the default.

  **-glob**
    Use global pattern matching.  Matching is done in a fashion similar to
    that used by the C-shell.  For the two strings to match, their contents
    must be identical except that the following special sequences may appear
    in pattern:

    ** * **
      Matches any sequence of characters in string, including a null string.

    **?**
      Matches any single character in string.

    **[**\ *chars*\ **]**
      Matches any character in the set given by *chars*. If a sequence of the
      form *x*-*y* appears in *chars*, then any character between 
      *x* and *y*, inclusive, will match.

    **\\**\ *x*
      Matches the single character *x*.  This provides a way of avoiding the
      special interpretation of the characters "\*?[]\\" in the pattern.

  **-regexp**
    Use regular expression pattern matching (i.e. the same as implemented
    by the **regexp** command).  

  **-nonmatching**
    Expose nodes that don't match.  

  **--**
    Indicates the end of flags.

*pathName* **sort auto** ?\ *boolean*\ ?
  Turns on/off automatic sorting of node entries.  If *boolean* is
  true, entries will be automatically sorted as they are opened,
  closed, inserted, or deleted.  If no *boolean* argument is
  provided, the current state is returned.

*pathName* **sort cget** *option*
  Returns the current value of the configuration option given by *option*.
  *Option* may have any of the values accepted by the **sort configure**
  operation described below.

*pathName* **sort configure** ?\ *option*\ ? ?\ *value*\ ? ?\ *option* *value* ... ?
  Query or modify the sorting configuration options of the widget.  If no
  *option* is specified, returns a list describing all of the available
  options for *pathName* (see **Tk_ConfigureInfo** for information on the
  format of this list).  If *option* is specified with no *value*, then the
  command returns a list describing the one named option (this list will be
  identical to the corresponding sublist of the value returned if no
  *option* is specified).  If one or more *option*-*value* pairs are
  specified, then the command modifies the given sorting option(s) to have
  the given value(s); in this case the command returns an empty string.
  *Option* and *value* are described below:

  **-column** *string*
  Specifies the column to sort. Entries in the widget are rearranged
  according to this column.  If *column* is "" then no sort is performed.

  **-command** *string*
  Specifies a TCL procedure to be called when sorting nodes.  The procedure
  is called with three arguments: the pathname of the widget and the
  tree variable values of two entries.  The procedure returns 1 if the first
  node is greater than the second, -1 is the second is greater, and 0 if
  equal.

  **-decreasing** *boolean*
  Indicates to sort in ascending/descending order.  If *boolean* 
  is true, then the entries as in descending order. The default is 
  "no".

  **-mode** *string*
  Specifies how to compare entries when sorting. *String*
  may be one of the following:

  **ascii**
    Use string comparison based upon the ASCII collation order.
  **dictionary**
    Use dictionary-style comparison.  This is the same as "ascii"
    except (a) case is ignored except as a tie-breaker and (b) if two
    strings contain embedded numbers, the numbers compare as integers, not
    characters.  For example, "bigBoy" sorts between "bigbang" and
    "bigboy", and "x10y" sorts between "x9y" and "x11y".

  **integer**
    Compares tree variable values as integers.
  **real**
    Compares tree variable values as floating point numbers.
  *command*
    Use the TCL proc specified by the **-command** option to compare
    entries when sorting.  If no command is specified, the sort reverts to
    "ascii" sorting.

*pathName* **sort once** ?\ *flags*\ ? *tagOrId* ...
  Sorts the children for each entries specified by *tagOrId*.  By default,
  entries are sorted by name, but you can specify a TCL proc to do your own
  comparisons.

  **-recurse**
    Recursively sort the entire branch, not just the children.

*pathName* **entry tag add** *string* *id*...
  Adds the tag *string* to one of more entries.

*pathName* **entry tag delete** *string* *id*...
  Deletes the tag *string* from one or more entries.  

*pathName* **entry tag forget** *string*
  Removes the tag *string* from all entries.  It's not an error if no
  entries are tagged as *string*.

*pathName* **entry tag names** ?\ *id*\ ?
  Returns a list of tags used.  If an *id* argument
  is present, only those tags used by the node designated by *id* 
  are returned.

*pathName* **entry tag nodes** *string*
  Returns a list of ids that have the tag *string*.  If no node
  is tagged as *string*, then an empty string is returned.

*pathName* **toggle** *tagOrId*
  Opens or closes the node given by *tagOrId*.  If the corresponding 
  **-opencommand** or **-closecommand** option is set, then that
  command is also invoked. 

*pathName* **xview**
  Returns a list containing two elements.  Each element is a real fraction
  between 0 and 1; together they describe the horizontal span that is
  visible in the window.  For example, if the first element is .2 and the
  second element is .6, 20% of the *tableview* widget's text is off-screen
  to the left, the middle 40% is visible in the window, and 40% of the text
  is off-screen to the right.  These are the same values passed to
  scrollbars via the **-xscrollcommand** option.

*pathName* **xview** *tagOrId*
  Adjusts the view in the window so that the character position given by
  *tagOrId* is displayed at the left edge of the window.
  Character positions are defined by the width of the character **0**.

*pathName* **xview moveto** *fraction**
  Adjusts the view in the window so that *fraction* of the
  total width of the *tableview* widget's text is off-screen to the left.
  *fraction* must be a fraction between 0 and 1.

*pathName* **xview scroll** *number* *what*
  This command shifts the view in the window left or right according to
  *number* and *what*.  *Number* must be an integer.  *What* must be either
  **units** or **pages** or an abbreviation of one of these.  If *what* is
  **units**, the view adjusts left or right by *number* character units
  (the width of the **0** character) on the display; if it is **pages**
  then the view adjusts by *number* screenfuls.  If *number* is negative
  then characters farther to the left become visible; if it is positive
  then characters farther to the right become visible.

*pathName* **yview**
  Returns a list containing two elements, both of which are real fractions
  between 0 and 1.  The first element gives the position of the node at the
  top of the window, relative to the widget as a whole (0.5 means it is
  halfway through the tableview window, for example).  The second element
  gives the position of the node just after the last one in the window,
  relative to the widget as a whole.  These are the same values passed to
  scrollbars via the **-yscrollcommand** option.

*pathName* **yview** *tagOrId*
  Adjusts the view in the window so that the node given by *tagOrId* is
  displayed at the top of the window.

*pathName* **yview moveto** *fraction*
  Adjusts the view in the window so that the node given by *fraction*
  appears at the top of the window.  *Fraction* is a fraction between 0 and
  1; 0 indicates the first node, 0.33 indicates the node one-third the way
  through the *tableview* widget, and so on.

*pathName* **yview scroll** *number* what*
  This command adjusts the view in the window up or down according to
  *number* and *what*.  *Number* must be an integer.  *What* must be either
  **units** or **pages**.  If *what* is **units**, the view adjusts up or
  down by *number* lines; if it is **pages** then the view adjusts by
  *number* screenfuls.  If *number* is negative then earlier nodes become
  visible; if it is positive then later nodes become visible.


TABLEVIEW OPTIONS
----------------

In addition to the **configure** operation, widget configuration
options may also be set by the Tk **option** command.  The class
resource name is "Tableview".

  ::

    option add *Tableview.Foreground white
    option add *Tableview.Background blue

The following widget options are available:

ENTRY OPTIONS
-------------

Many widget configuration options have counterparts in entries.  For
example, there is a **-closecommand** configuration option for both
widget itself and for individual entries.  Options set at the widget
level are global for all entries.  If the entry configuration option
is set, then it overrides the widget option.  This is done to avoid
wasting memory by replicated options.  Most entries will have
redundant options.

There is no resource class or name for entries.


BUTTON OPTIONS
--------------

Button configuration options may also be set by the **option** command.
The resource subclass is "Button".  The resource name is always "button".

  ::

    option add *Tableview.Button.Foreground white
    option add *Tableview.button.Background blue

The following are the configuration options available for buttons.


COLUMN OPTIONS
--------------

Column configuration options may also be set by the **option** command.
The resource subclass is "Column".   The resource name is the 
name of the column.

  ::

    option add *Tableview.Column.Foreground white
    option add *Tableview.tableview.Background blue

The following configuration options are available for columns.

BINDINGS
--------

Tk automatically creates class bindings for tableviews that give them
Motif-like behavior.  Much of the behavior of a *tableview* widget is
determined by its **-selectmode** option, which selects one of two ways of
dealing with the selection.

If the selection mode is **single**, only one node can be selected at a
time.  Clicking button 1 on an node selects it and deselects any other
selected item.

If the selection mode is **multiple**, any number of entries may be
selected at once, including discontiguous ranges.  Clicking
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

 3. If the mouse leaves the tableview window with button 1 down, the window
    scrolls away from the mouse, making information visible that used to
    be off-screen on the side of the mouse.  The scrolling continues until
    the mouse re-enters the window, the button is released, or the end of
    the hierarchy is reached.

 4. Mouse button 2 may be used for scanning.  If it is pressed and dragged
    over the *tableview* widget, the contents of the hierarchy drag at high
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

 7. The Left and Right keys scroll the *tableview* widget view left and
    right by the width of the character **0**.  Control-Left and
    Control-Right scroll the *tableview* widget view left and right by the
    width of the window.  Control-Prior and Control-Next also scroll left
    and right by the width of the window.

 8. The Prior and Next keys scroll the *tableview* widget view up and down
    by one page (the height of the window).

 9. The Home and End keys scroll the *tableview* widget horizontally to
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

 19. The F16 key (labelled Copy on many Sun workstations) or Meta-w copies
     the selection in the widget to the clipboard, if there is a
     selection.

The behavior of *tableview* widgets can be changed by defining new bindings 
for individual widgets or by redefining the class bindings.

WIDGET BINDINGS
~~~~~~~~~~~~~~~

In addition to the above behavior, the following additional behavior
is defined by the default widget class (BltTableview) bindings.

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

The **tableview** command creates a new widget.  

  ::

    package require BLT

    blt::tableview .tv -bg white

A new TCL command ".tv" is also created.  This command can be used to query
and modify the *tableview* widget.  For example, to change the background
color of the table to "green", you use the new command and the widget's
**configure** operation.

  ::

    # Change the background color.
    .tv configure -background "green"

By default, the *tableview* widget will automatically create a new tree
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

You can display variables as *columns* in the *tableview* widget.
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

If a tableview is exporting its selection (using the **-exportselection**
option), then it will observe the standard X11 protocols for handling the
selection.  Tableview selections are available as type **STRING**; the value
of the selection will be the pathnames of the selected entries, separated
by newlines.

The **tableview** supports two modes of selection: "single"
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
**tableview** can be both horizontally and vertically. You can attach
scrollbars to the **tableview** the same way as the listbox or canvas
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

tableview, widget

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

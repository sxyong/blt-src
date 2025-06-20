The blt::tabset widget displays a series of tabbed folders where only one
folder at a time is displayed. A folder can contain a Tk widget that is
displayed when the folder is displayed.

There's no limit to the number of folders.  Tabs can be tiered (more than
one row).  If there are more tabs than can be displayed, tabs can also be
scrolled.  Any page (folder) can also be torn off into its own toplevel
window and later restored to the tabset.  A tabset may used as just a set
of tabs, without a displaying any pages.  You can bind events to individual
tabs, so it's easy to add features like "tooltips".

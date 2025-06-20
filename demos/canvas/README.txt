A label canvas item displays a string of characters on the screen.  The
text must use a single font. It can occupy multiple lines on the screen (if
it contains newlines). The label may also optionally display a rectangular
filled background or outline. The item can be both rotated and scaled. If
you can use canvas' scale operation the label text will scale.





The eps canvas item lets you place encapulated PostScript (EPS) on a
canvas, controlling its size and placement.  The EPS item is displayed
either as a solid rectangle or a preview image.  The preview image is
designated in one of two ways: 1) the EPS file contains an ASCII
hexidecimal preview, or 2) a Tk photo or BLT picture image.  When the
canvas generates PostScript output, the EPS will be inserted with the
proper translation and scaling to match that of the EPS item. 

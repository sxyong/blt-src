#!/bin/sh
SRC=`basename $1`
DEST=$2
cp $1 $SRC
rm -f $DEST $SRC.dvi
rst2pdf -l en $SRC -o $DEST
rm -f $SRC

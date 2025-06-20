.. include:: toc.rst

HOW TO BUILD BLT ON UNIX
========================

I've tested BLT on 32-bit and 64-bit Unix systems with Tcl/Tk 8.4-8.6.
It builds with both **clang** and **gcc**.

The Makefiles require GNU make.  So for FreeBSD you would need to use
gmake.

The configure script determines if you are building for a 32-bit or 64-bit
system from the compiler used.

PREREQUISITES
=============

The only requirement for building BLT is for the Tcl/Tk headers and include
files to installed.  You can build Tcl/Tk yourself, or install them from a
distributed package. BLT does not require the **Tcl/Tk** C source files.

  **Tcl/Tk 8.4-8.6**		
    The public include files and libraries for both Tcl and Tk must be
    installed.
	
INSTALLATION LOCATIONS
======================

Where BLT will be installed is determined by the *prefix* and *exec-prefix*
values you pass to **configure**.  You specify *prefix* and *exec-prefix*
with the **--prefix** and **--exec-prefix** switches respectively.

 **--prefix=**\ *prefix*
   Install architecture-independent files in **prefix** (default is /usr/local).
 **--exec-prefix=**\ *prefix*
    Install architecture-dependent files in *prefix*.

Files are installed in the following locations:

   Include files
     *prefix*/include/blt
   Libraries
      *exec-prefix*/lib
   bltwish, bltsh
     *exec-prefix*/bin
   Scripts and modules
     *exec-prefix*/lib/blt\ *version*

By default *exec-prefix* and *prefix* directory are "/usr/local".  

The directories *prefix* and *exec-prefix* must already exist before
installing BLT.

The *prefix*/include and *exec-prefix*/lib directories will also used to
automatically search for include files and libraries for packages.

ADDITIONAL OPTIONS
==================

The following options are available.  You can turn off an option by using
the **--disable-** option.

 **--enable-shared**
   Created shared libraries.  This is enabled by default.
 **--enable-stubs**
   Build stubbed version of BLT libraries.  
 **--enable-symbols**
   Compile with debugging symbols.  
 **--enable-xshm**		    
   Use X Shared Memory extension for pixmaps.  This is enabled by default.

If you want to install BLT scripts somewhere other than *exec-prefix*, you can
use the **--with-blt** option.

 **--with-blt=**\ *dir*             
   Install BLT scripts in *dir*. The default is to install BLT scripts in
   *exec-prefix*/lib/blt3.0.

CHOOSING TCL/TK
===============

The first step is to determine where the Tcl and Tk header files and
libraries are installed.

Ideally, both "tclConfig.sh" and "tkConfig.sh" configuration shell scripts
have been installed with Tcl and Tk in standard locations.  If this is
true, **configure** will automatically find the Tcl ad Tk header files and
libraries.

If **configure** can find the shell scripts, it will get the location and
flags for the Tcl/Tk include files and libraries.

The steps **configure** takes to search for tclConfig.sh and tkConfig.sh
are as follows:

1. The locations (*exec-prefix*/lib, /usr/lib, /usr/local/lib) are searched.

2. If **tclsh** and **wish** programs are installed (**tclsh** and
   **wish** must be found in the **PATH** environment variable).
   the locations ../lib/ relative to the executables are searched.

3. You can specify where Tcl and Tk configuration files are installed with
   the **--with-tcl** and **--with-tk** switches.  The **--with-tcl**
   switch specifies the directory containing the "tclConfig.sh" file.  The
   **--with-tk** switch specifies the directory containing the
   "tkConfig.sh" file.  

   **--with-tcl=**\ *dir*             
     Find tclConfig.sh in *dir*.  Loads the configuration information from
     the tclConfig.sh file in *dir*.  This specifies the location of the
     TCL header files and libraries. If *dir* is "yes", the tclConfig.sh
     file is searched in *exec-prefix*/lib, /usr/lib and /usr/local/lib.
     The default is "yes".

   **--with-tk=**\ *dir*              
     Find tkConfig.sh in *dir*.  Loads the configuration information from
     the tkConfig.sh file in *dir*.  This specifies the location of the Tk
     header files and libraries. If *dir* is "yes", the tkConfig.sh file
     is searched in *exec-prefix*/lib, /usr/lib and /usr/local/lib.  The
     default is "yes".

If tclConfig.sh and tkConfig.sh don't exist or are invalid, you can also
specify the directories where the Tcl and Tk header files and libraries are
installed respectively with the **--with-tclincdir**, **--with-tcllibdir**,
**--with-tkincdir**, and **--with-tklibdir** switches.  These switches
override values found in the tclConfig.sh or tkConfig.sh files.

   **--with-tclincdir=**\ *dir*       
     Find Tcl includes in *dir*. Specifies the directory containing the TCL
     header files. This overrides the setting found with the **--with-tcl**
     switch.
   **--with-tcllibdir=**\ *dir*       
     Find Tcl libraries in *dir*. Specifies the directory containing the TCL
     libraries. This overrides the setting found with the **--with-tcl**
   **--with-tkincdir=**\ *dir*        
     Find Tk includes in *dir*.  Specifies the directory containing the
     Tk header files. This overrides the setting found with the **--with-tk**
     switch.  
   **--with-tklibdir=**\ *dir*        
     Find Tk libraries in *dir*. Specifies the directory containing the Tk
     libraries. This overrides the setting found with the **--with-tk**
     switch.

OPTIONAL FEATURES
=================

Optionally, there are several libraries that BLT can use. They enable
features in specific BLT sub-packages.

  **libjpeg**			
    Allows BLT picture to read and write JPEG files.		  
  **libpng**		
    Allows BLT picture to read and write PNG files. Also requires **zlib**.
  **libtiff**
    Allows BLT picture to read and write TIFF files.		  
  **libxpm**
    Allows BLT picture to read and write XPM files.		  
  **libfreetype**
    Allows for drawing of text on BLT picture images.
  **zlib**
    Used by BLT's PDF generator to compress images.  Also used by **libpng**.
  **libsqlite**
    Allows blt::datatable objects to import and export SQLITE database tables.
  **libpostgres**
    Allows blt::datatable objects to import and export POSTGRES database tables.
  **libmysqlclient**
    Allow blt::datatable objects to import and export MYSQL database table.
  **libexpat**
    Allows blt::datatable and blt::tree objects to import XML.
  **libssh2**
    Used in sftp package. Allows for SFTP connections. Also requires
    **libopenssl**.
  
CHOOSING OPTIONAL LIBRARIES
===========================

Ideally the libraries and header files have been installed in the standard
locations for these optional libraries. If this is true, **configure** will
automatically add them to the build.

If **configure** can't find a specific library or header file, or you wish
to use a different library, you can specify the locations of the
directories containing the library and header files.

They are listed below:

 **--with-jpegincdir=**\ *dir*      
   Find JPEG headers in *dir*.  Enables reading and writing of JPEG image
   files in the BLT **picture** image.  If *dir* is "yes", the
   include files are searched in *prefix*/include, /usr/include and
   /usr/local/include.  The default is "yes".
 **--with-jpeglibdir=**\ *dir*      
   Find JPEG libraries in *dir*. Enables reading and writing of JPEG image
   files in the BLT **picture** image. If *dir* is "yes", the JPEG libraries
   are searched in *exec-prefix*/lib, /usr/lib and /usr/local/lib.  The
   default is "yes".
 **--with-pngincdir=**\ *dir*       
   Find PNG headers in *dir*. Enables reading and writing of PNG image
   files with the BLT **picture** image. If *dir* is "yes", the include
   files are searched in *prefix*/include, /usr/include and
   /usr/local/include.  The default is "yes".
 **--with-pnglibdir=**\ *dir*       
   Find PNG libraries in *dir*. Enables reading and writing of PNG image
   files with the BLT **picture** image. If *dir* is "yes", the libraries
   are searched in *exec-prefix*/lib, /usr/lib and /usr/local/lib.  The
   default is "yes".
 **--with-tiffincdir=**\ *dir*      
   Find TIFF headers in *dir*. Enables reading and writing of TIFF image
   files with the BLT **picture** image. If *dir* is "yes", the include
   files are searched in *prefix*/include, /usr/include and
   /usr/local/include.  The default is "yes".
 **--with-tifflibdir=**\ *dir*      
   Find TIFF libraries in *dir*. Enables reading and writing of TIFF image
   files with the BLT **picture** image. If *dir* is "yes", the libraries
   are searched in *exec-prefix*/lib, /usr/lib and /usr/local/lib.  The
   default is "yes".
 **--with-xpmincdir=**\ *dir*       
   Find XPM headers in *dir*. Enables reading and writing of XPM image
   files with the BLT **picture** image. If *dir* is "yes", the include
   files are searched in *prefix*/include, /usr/include and
   /usr/local/include.  The default is "yes".
 **--with-xpmlibdir=**\ \ *dir*     
   Find XPM libraries in *dir*.  Enables reading and writing of XPM image
   files with the BLT **picture** image.  If *dir* is "yes", the libraries
   are searched in *exec-prefix*/lib, /usr/lib and /usr/local/lib.  The
   default is "yes".

 **--with-freetype2incdir=**\ *dir* 
   Find freetype2 headers in *dir*.  Freetype is used for rendering
   antialiased and rotated fonts and drawing text in **picture** images.
   If *dir* is "yes", the include files are searched in *prefix*/include,
   /usr/include and /usr/local/include.  The default is "yes".
 **--with-freetype2libdir=**\ *dir* 
   Find freetype2 libraries in *dir*.  Freetype is used for rendering
   antialiased and rotated fonts and drawing text in **picture** images.
   If *dir* is "yes", the freetype libraries are searched in
   *exec-prefix*/lib, /usr/lib, and /usr/local/lib.  The default is "yes".

 **--with-expatincdir=**\ *dir*     
   Find expat headers in *dir*.  Expat is used for XML parsing in the
   **blt::datatable** and **blt::tree** objects.  If *dir* is "yes", the
   expat headers are searched in *prefix*/include, /usr/include and
   /usr/local/include.  The default is "yes".
 **--with-expatlibdir=**\ *dir*     
   Find expat libraries in *dir*. Expat is used for XML parsing in the
   **blt::datatable** and **blt::tree** objects.  If *dir* is "yes", the
   expat libraries are searched in *exec-prefix*/lib, /usr/lib, and
   /usr/local/lib.  The default is "yes".

 **--with-mysqlincdir=**\ *dir*     
   Find mysql headers in *dir*.  Enables reading and writing of MySql
   tables in the **blt::datatable** object. If *dir* is "yes", the include
   files are searched in *prefix*/include, /usr/include and
   /usr/local/include.  The default is "yes".
 **--with-mysqllibdir=**\ *dir*     
   Find mysql libraries in *dir*. Enables reading and writing of MySql
   tables in the **blt::datatable** object. If *dir* is "yes", the libraries
   are searched in *exec-prefix*/lib, /usr/lib and /usr/local/lib.  The
   default is "yes".
 **--with-pqincdir=**\ *dir*        
   Find Postgres headers in *dir*. Enables reading and writing of Postgres
   tables in the **blt::datatable** object. If *dir* is "yes", the include files
   are searched in *prefix*/include, /usr/include and /usr/local/include.
   The default is "yes".
 **--with-pqlibdir=**\ *dir*        
   Find Postgres libraries in *dir*. Enables reading and writing of Postgres
   tables in the **blt::datatable** object. If *dir* is "yes", the libraries
   are searched in *exec-prefix*/lib, /usr/lib and /usr/local/lib.  The
   default is "yes".
 **--with-sqliteincdir=**\ *dir*    
   Find sqlite headers in *dir*. Enables reading and writing of MySql
   tables in the **blt::datatable** object. If *dir* is "yes", the include files
   are searched in *prefix*/include, /usr/include and /usr/local/include.
   The default is "yes".
 **--with-sqlitelibdir=**\ *dir*    
   Find sqlite libraries in *dir*. Enables reading and writing of MySql
   tables in the **blt::datatable** object. If *dir* is "yes", the libraries
   are searched in *exec-prefix*/lib, /usr/lib and /usr/local/lib.  The
   default is "yes".

 **--with-openssllibdir=**\ *dir*   
   Find openssl libraries in *dir*.  Openssl is required for the **sftp**
   object that let you transfer files and directories.  If *dir* is "yes",
   the libraries are searched in *exec-prefix*/lib, /usr/lib and
   /usr/local/lib.  The default is "yes".
 **--with-libssh2incdir=**\ *dir*   
   Find libssh2 headers in *dir*. Enables **sftp** object that lets you
   transfer files and directories. If *dir* is "yes", the include files are
   searched in *prefix*/include, /usr/include and /usr/local/include.  The
   default is "yes".
 **--with-libssh2libdir=**\ *dir*   
   Find libssh2 libraries in *dir*. Enables **sftp** object that lets you
   transfer files and directories. If *dir* is "yes", the libraries are
   searched in *exec-prefix*/lib, /usr/lib and /usr/local/lib.  The default
   is "yes".

 **--with-xftincdir=**\ *dir*       
   Find Xft headers in *dir*. Enables antialiased and rotated font
   rendering. If *dir* is "yes", the include files are searched in
   *prefix*/include, /usr/include and /usr/local/include.  The default is
   "yes".
 **--with-xftlibdir=**\ *dir*       
   Find Xft libraries in *dir*. Enables antialiased and rotated font
   rendering.If *dir* is "yes", the libraries
   are searched in *exec-prefix*/lib, /usr/lib and /usr/local/lib.  The
   default is "yes".
 **--with-xrandrincdir=**\ *dir*    
   Find Xrandr headers in *dir*.  Enables handling of root screen size
   changes.  If *dir* is "yes", the include files are searched in
   *prefix*/include, /usr/include and /usr/local/include.  The default is
   "yes".
 **--with-xrandrlibdir=**\ *dir*    
   Find Xrandr libraries in *dir*. Enables handling of root screen size
   changes. If *dir* is "yes", the libraries are searched in
   *exec-prefix*/lib, /usr/lib and /usr/local/lib.  The default is "yes".
 **--with-zlibdir=**\ *dir*         
   Find zlib libraries in *dir*. Zlib is used with expat for XML parsing in
   the **blt::datatable** and **blt::tree** objects. If *dir* is "yes", the
   libraries are searched in *exec-prefix*/lib, /usr/lib and
   /usr/local/lib.  The default is "yes".

BUILD STEPS
===========

1. Unpack the BLT tar file.

 ::

       tar -xvf blt.tgz 

 This will create a "blt" directory.

2. Create a build directory.  You can build BLT either inside the source
   directory or in in a separate directory.

  ::

       mkdir build
       cd build

3. Run "configure". Specify what packages and options you want.

   ::

       ../blt/configure \
           --enable-stubs \
           --prefix=$HOME/blt \
           --exec-prefix=$HOME/blt 

   Add --enable-stubs to build stub-ed versions.  Configure will look 
   for Tcl/Tk in the usual locations (/usr, /usr/local) and install it
   in a "blt" directory off of your $HOME directory.

4. Compile BLT.  Run make.  

   ::

       make

   The default C compiler and flags can be overridden with the CC and
   CFLAGS variables.  

5. Install BLT in the *prefix* and *exec-prefix* directories.

   ::

       make install

  

CONFIGURE OPTIONS 
=================

 **--enable-shared**
   Created shared libraries.  This is enabled by default.
 **--enable-stubs**
   Build stubbed version of BLT libraries.  
 **--enable-symbols**
   Compile with debugging symbols.  
 **--enable-xshm**		    
   Use X Shared Memory extension for pixmaps.  This is enabled by default.
 **--with-blt=**\ *dir*             
   Install BLT scripts in *dir*. The default is to install BLT scripts in
   *exec-prefix*/lib/blt3.0.
 **--with-expatincdir=**\ *dir*     
   Find expat headers in *dir*.  Expat is used for XML parsing in the 
   **blt::datatable** and **blt::tree** objects.  If *dir* is "yes", the expat headers
   are searched in *prefix*/include, /usr/include and /usr/local/include.
   The default is "yes".
 **--with-expatlibdir=**\ *dir*     
   Find expat libraries in *dir*. Expat is used for XML parsing in the 
   **blt::datatable** and **blt::tree** objects.  If *dir* is "yes", the expat libraries
   are searched in *exec-prefix*/lib, /usr/lib, and /usr/local/lib.  The
   default is "yes".
 **--with-freetype2incdir=**\ *dir* 
   Find freetype2 headers in *dir*.  Freetype is used for rendering
   antialiased and rotated fonts and drawing text in **picture** images.
   If *dir* is "yes", the include files are searched in *prefix*/include,
   /usr/include and /usr/local/include.  The default is "yes".
 **--with-freetype2libdir=**\ *dir* 
   Find freetype2 libraries in *dir*.  Freetype is used for rendering
   antialiased and rotated fonts and drawing text in **picture** images.
   If *dir* is "yes", the freetype libraries are searched in
   *exec-prefix*/lib, /usr/lib, and /usr/local/lib.  The default is "yes".
 **--with-gnu-ld**                  
   Use GNU linker.
 **--with-jpegincdir=**\ *dir*      
   Find JPEG headers in *dir*.  Enables reading and writing of JPEG image
   files in the BLT **picture** image.  If *dir* is "yes", the
   include files are searched in *prefix*/include, /usr/include and
   /usr/local/include.  The default is "yes".
 **--with-jpeglibdir=**\ *dir*      
   Find JPEG libraries in *dir*. Enables reading and writing of JPEG image
   files in the BLT **picture** image. If *dir* is "yes", the JPEG libraries
   are searched in *exec-prefix*/lib, /usr/lib and /usr/local/lib.  The
   default is "yes".
 **--with-libssh2incdir=**\ *dir*   
   Find libssh2 headers in *dir*. Enables **sftp** object that lets you
   transfer files and directories. If *dir* is "yes", the include files are
   searched in *prefix*/include, /usr/include and /usr/local/include.  The
   default is "yes".
 **--with-libssh2libdir=**\ *dir*   
   Find libssh2 libraries in *dir*. Enables **sftp** object that lets you
   transfer files and directories. If *dir* is "yes", the libraries are
   searched in *exec-prefix*/lib, /usr/lib and /usr/local/lib.  The default
   is "yes".
 **--with-mysqlincdir=**\ *dir*     
   Find mysql headers in *dir*.  Enables reading and writing of MySql
   tables in the **blt::datatable** object. If *dir* is "yes", the include
   files are searched in *prefix*/include, /usr/include and
   /usr/local/include.  The default is "yes".
 **--with-mysqllibdir=**\ *dir*     
   Find mysql libraries in *dir*. Enables reading and writing of MySql
   tables in the **blt::datatable** object. If *dir* is "yes", the libraries
   are searched in *exec-prefix*/lib, /usr/lib and /usr/local/lib.  The
   default is "yes".
 **--with-openssllibdir=**\ *dir*   
   Find openssl libraries in *dir*.  Openssl is required for the **sftp**
   object that let you transfer files and directories.  If *dir* is "yes",
   the libraries are searched in *exec-prefix*/lib, /usr/lib and
   /usr/local/lib.  The default is "yes".
 **--with-pngincdir=**\ *dir*       
   Find PNG headers in *dir*. Enables reading and writing of PNG image
   files with the BLT **picture** image. If *dir* is "yes", the include
   files are searched in *prefix*/include, /usr/include and
   /usr/local/include.  The default is "yes".
 **--with-pnglibdir=**\ *dir*       
   Find PNG libraries in *dir*. Enables reading and writing of PNG image
   files with the BLT **picture** image. If *dir* is "yes", the libraries
   are searched in *exec-prefix*/lib, /usr/lib and /usr/local/lib.  The
   default is "yes".
 **--with-pqincdir=**\ *dir*        
   Find Postgres headers in *dir*. Enables reading and writing of Postgres
   tables in the **blt::datatable** object. If *dir* is "yes", the include files
   are searched in *prefix*/include, /usr/include and /usr/local/include.
   The default is "yes".
 **--with-pqlibdir=**\ *dir*        
   Find Postgres libraries in *dir*. Enables reading and writing of Postgres
   tables in the **blt::datatable** object. If *dir* is "yes", the libraries
   are searched in *exec-prefix*/lib, /usr/lib and /usr/local/lib.  The
   default is "yes".
 **--with-sqliteincdir=**\ *dir*    
   Find sqlite headers in *dir*. Enables reading and writing of MySql
   tables in the **blt::datatable** object. If *dir* is "yes", the include files
   are searched in *prefix*/include, /usr/include and /usr/local/include.
   The default is "yes".
 **--with-sqlitelibdir=**\ *dir*    
   Find sqlite libraries in *dir*. Enables reading and writing of MySql
   tables in the **blt::datatable** object. If *dir* is "yes", the libraries
   are searched in *exec-prefix*/lib, /usr/lib and /usr/local/lib.  The
   default is "yes".
 **--with-tcl=**\ *dir*             
   Find tclConfig.sh in *dir*.  Loads the configuration information from
   the tclConfig.sh file in *dir*.  This specifies the location of the TCL
   header files and libraries. If *dir* is "yes", the tclConfig.sh file is
   searched in *exec-prefix*/lib, /usr/lib and /usr/local/lib.  The default
   is "yes".
 **--with-tclincdir=**\ *dir*       
   Find Tcl includes in *dir*. Specifies the directory containing the TCL
   header files. This overrides the setting found with the **--with-tcl**
   switch.
 **--with-tcllibdir=**\ *dir*       
   Find Tcl libraries in *dir*. Specifies the directory containing the TCL
   libraries. This overrides the setting found with the **--with-tcl**
   switch.
 **--with-tiffincdir=**\ *dir*      
   Find TIFF headers in *dir*. Enables reading and writing of TIFF image
   files with the BLT **picture** image. If *dir* is "yes", the include
   files are searched in *prefix*/include, /usr/include and
   /usr/local/include.  The default is "yes".
 **--with-tifflibdir=**\ *dir*      
   Find TIFF libraries in *dir*. Enables reading and writing of TIFF image
   files with the BLT **picture** image. If *dir* is "yes", the libraries
   are searched in *exec-prefix*/lib, /usr/lib and /usr/local/lib.  The
   default is "yes".
 **--with-tk=**\ *dir*              
   Find tkConfig.sh in *dir*.  Loads the configuration information from
   the tkConfig.sh file in *dir*.  This specifies the location of the Tk
   header files and libraries. If *dir* is "yes", the tkConfig.sh file is
   searched in *exec-prefix*/lib, /usr/lib and /usr/local/lib.  The default
   is "yes".
 **--with-tkincdir=**\ *dir*        
   Find Tk includes in *dir*.  Specifies the directory containing the
   Tk header files. This overrides the setting found with the **--with-tk**
   switch.  
 **--with-tklibdir=**\ *dir*        
   Find Tk libraries in *dir*. Specifies the directory containing the Tk
   libraries. This overrides the setting found with the **--with-tk**
   switch.
 **--with-xftincdir=**\ *dir*       
   Find Xft headers in *dir*. Enables antialiased and rotated font
   rendering. If *dir* is "yes", the include files are searched in
   *prefix*/include, /usr/include and /usr/local/include.  The default is
   "yes".
 **--with-xftlibdir=**\ *dir*       
   Find Xft libraries in *dir*. Enables antialiased and rotated font
   rendering.If *dir* is "yes", the libraries
   are searched in *exec-prefix*/lib, /usr/lib and /usr/local/lib.  The
   default is "yes".
 **--with-xpmincdir=**\ *dir*       
   Find XPM headers in *dir*. Enables reading and writing of XPM image
   files with the BLT **picture** image. If *dir* is "yes", the include
   files are searched in *prefix*/include, /usr/include and
   /usr/local/include.  The default is "yes".
 **--with-xpmlibdir=**\ \ *dir*     
   Find XPM libraries in *dir*.  Enables reading and writing of XPM image
   files with the BLT **picture** image.  If *dir* is "yes", the libraries
   are searched in *exec-prefix*/lib, /usr/lib and /usr/local/lib.  The
   default is "yes".
 **--with-xrandrincdir=**\ *dir*    
   Find Xrandr headers in *dir*.  Enables handling of root screen size
   changes.  If *dir* is "yes", the include files are searched in
   *prefix*/include, /usr/include and /usr/local/include.  The default is
   "yes".
 **--with-xrandrlibdir=**\ *dir*    
   Find Xrandr libraries in *dir*. Enables handling of root screen size
   changes. If *dir* is "yes", the libraries are searched in
   *exec-prefix*/lib, /usr/lib and /usr/local/lib.  The default is "yes".
 **--with-zlibdir=**\ *dir*         
   Find zlib libraries in *dir*. Zlib is used with expat for XML parsing in
   the **blt::datatable** and **blt::tree** objects. If *dir* is "yes", the
   libraries are searched in *exec-prefix*/lib, /usr/lib and
   /usr/local/lib.  The default is "yes".


NOTES
=====

2.  The bltwish demo is a statically built executable. It doesn't
    work with --enable-stubs.

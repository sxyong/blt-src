/* -*- mode: c; c-basic-offset: 4; indent-tabs-mode: nil -*- */
#ifndef _BLT_TKINTPROCS_H
#define _BLT_TKINTPROCS_H

#include "bltTkInt.h"
#include "bltPaintBrush.h"
#include "bltBg.h"
#include "bltPainter.h"
#include "bltFont.h"
#include "bltBind.h"
#include "bltAfm.h"
#include "bltText.h"
#include "bltPage.h"
#include "bltImage.h"
#include "bltPdf.h"
#include "bltPs.h"
#include "bltStyledText.h"
#include "bltSvg.h"
#include "bltConfig.h"

/* !BEGIN!: Do not edit below this line. */

/*
 * Exported function declarations:
 */

/* Slot 0 is reserved */
#ifndef Blt_Draw3DRectangle_DECLARED
#define Blt_Draw3DRectangle_DECLARED
/* 1 */
BLT_EXTERN void		Blt_Draw3DRectangle(Tk_Window tkwin,
				Drawable drawable, Tk_3DBorder border, int x,
				int y, int width, int height,
				int borderWidth, int relief);
#endif
#ifndef Blt_Fill3DRectangle_DECLARED
#define Blt_Fill3DRectangle_DECLARED
/* 2 */
BLT_EXTERN void		Blt_Fill3DRectangle(Tk_Window tkwin,
				Drawable drawable, Tk_3DBorder border, int x,
				int y, int width, int height,
				int borderWidth, int relief);
#endif
#ifndef Blt_AdjustViewport_DECLARED
#define Blt_AdjustViewport_DECLARED
/* 3 */
BLT_EXTERN int		Blt_AdjustViewport(int offset, int worldSize,
				int windowSize, int scrollUnits,
				int scrollMode);
#endif
#ifndef Blt_GetScrollInfoFromObj_DECLARED
#define Blt_GetScrollInfoFromObj_DECLARED
/* 4 */
BLT_EXTERN int		Blt_GetScrollInfoFromObj(Tcl_Interp *interp,
				int objc, Tcl_Obj *const *objv,
				int *offsetPtr, int worldSize,
				int windowSize, int scrollUnits,
				int scrollMode);
#endif
#ifndef Blt_UpdateScrollbar_DECLARED
#define Blt_UpdateScrollbar_DECLARED
/* 5 */
BLT_EXTERN void		Blt_UpdateScrollbar(Tcl_Interp *interp,
				Tcl_Obj *scrollCmdObjPtr, int first,
				int last, int width);
#endif
#ifndef Blt_GetPrivateGC_DECLARED
#define Blt_GetPrivateGC_DECLARED
/* 6 */
BLT_EXTERN GC		Blt_GetPrivateGC(Tk_Window tkwin,
				unsigned long gcMask, XGCValues *valuePtr);
#endif
#ifndef Blt_GetPrivateGCFromDrawable_DECLARED
#define Blt_GetPrivateGCFromDrawable_DECLARED
/* 7 */
BLT_EXTERN GC		Blt_GetPrivateGCFromDrawable(Display *display,
				Drawable drawable, unsigned long gcMask,
				XGCValues *valuePtr);
#endif
#ifndef Blt_FreePrivateGC_DECLARED
#define Blt_FreePrivateGC_DECLARED
/* 8 */
BLT_EXTERN void		Blt_FreePrivateGC(Display *display, GC gc);
#endif
#ifndef Blt_GetWindowFromObj_DECLARED
#define Blt_GetWindowFromObj_DECLARED
/* 9 */
BLT_EXTERN int		Blt_GetWindowFromObj(Tcl_Interp *interp,
				Tcl_Obj *objPtr, Window *windowPtr);
#endif
#ifndef Blt_GetWindowName_DECLARED
#define Blt_GetWindowName_DECLARED
/* 10 */
BLT_EXTERN const char *	 Blt_GetWindowName(Display *display, Window window);
#endif
#ifndef Blt_GetChildrenFromWindow_DECLARED
#define Blt_GetChildrenFromWindow_DECLARED
/* 11 */
BLT_EXTERN Blt_Chain	Blt_GetChildrenFromWindow(Display *display,
				Window window);
#endif
#ifndef Blt_GetParentWindow_DECLARED
#define Blt_GetParentWindow_DECLARED
/* 12 */
BLT_EXTERN Window	Blt_GetParentWindow(Display *display, Window window);
#endif
#ifndef Blt_GetNameUid_DECLARED
#define Blt_GetNameUid_DECLARED
/* 13 */
BLT_EXTERN Tk_Uid	Blt_GetNameUid(Tk_Window tkwin);
#endif
#ifndef Blt_SetNameUid_DECLARED
#define Blt_SetNameUid_DECLARED
/* 14 */
BLT_EXTERN void		Blt_SetNameUid(Tk_Window tkwin, const char *name);
#endif
#ifndef Blt_FindChild_DECLARED
#define Blt_FindChild_DECLARED
/* 15 */
BLT_EXTERN Tk_Window	Blt_FindChild(Tk_Window parent, char *name);
#endif
#ifndef Blt_FirstChild_DECLARED
#define Blt_FirstChild_DECLARED
/* 16 */
BLT_EXTERN Tk_Window	Blt_FirstChild(Tk_Window parent);
#endif
#ifndef Blt_NextChild_DECLARED
#define Blt_NextChild_DECLARED
/* 17 */
BLT_EXTERN Tk_Window	Blt_NextChild(Tk_Window tkwin);
#endif
#ifndef Blt_RelinkWindow_DECLARED
#define Blt_RelinkWindow_DECLARED
/* 18 */
BLT_EXTERN void		Blt_RelinkWindow(Tk_Window tkwin,
				Tk_Window newParent, int x, int y);
#endif
#ifndef Blt_Toplevel_DECLARED
#define Blt_Toplevel_DECLARED
/* 19 */
BLT_EXTERN Tk_Window	Blt_Toplevel(Tk_Window tkwin);
#endif
#ifndef Blt_GetPixels_DECLARED
#define Blt_GetPixels_DECLARED
/* 20 */
BLT_EXTERN int		Blt_GetPixels(Tcl_Interp *interp, Tk_Window tkwin,
				const char *string, int check, int *valuePtr);
#endif
#ifndef Blt_GetXY_DECLARED
#define Blt_GetXY_DECLARED
/* 21 */
BLT_EXTERN int		Blt_GetXY(Tcl_Interp *interp, Tk_Window tkwin,
				const char *string, int *xPtr, int *yPtr);
#endif
#ifndef Blt_DrawArrowOld_DECLARED
#define Blt_DrawArrowOld_DECLARED
/* 22 */
BLT_EXTERN void		Blt_DrawArrowOld(Display *display, Drawable drawable,
				GC gc, int x, int y, int w, int h,
				int borderWidth, int orientation);
#endif
#ifndef Blt_DrawArrow_DECLARED
#define Blt_DrawArrow_DECLARED
/* 23 */
BLT_EXTERN void		Blt_DrawArrow(Display *display, Drawable drawable,
				XColor *color, int x, int y, int w, int h,
				int borderWidth, int orientation);
#endif
#ifndef Blt_MakeTransparentWindowExist_DECLARED
#define Blt_MakeTransparentWindowExist_DECLARED
/* 24 */
BLT_EXTERN void		Blt_MakeTransparentWindowExist(Tk_Window tkwin,
				Window parent, int isBusy);
#endif
#ifndef Blt_TranslateAnchor_DECLARED
#define Blt_TranslateAnchor_DECLARED
/* 25 */
BLT_EXTERN void		Blt_TranslateAnchor(int x, int y, int width,
				int height, Tk_Anchor anchor, int *transXPtr,
				int *transYPtr);
#endif
#ifndef Blt_AnchorPoint_DECLARED
#define Blt_AnchorPoint_DECLARED
/* 26 */
BLT_EXTERN Point2d	Blt_AnchorPoint(double x, double y, double width,
				double height, Tk_Anchor anchor);
#endif
#ifndef Blt_MaxRequestSize_DECLARED
#define Blt_MaxRequestSize_DECLARED
/* 27 */
BLT_EXTERN long		Blt_MaxRequestSize(Display *display, size_t elemSize);
#endif
#ifndef Blt_GetWindowId_DECLARED
#define Blt_GetWindowId_DECLARED
/* 28 */
BLT_EXTERN Window	Blt_GetWindowId(Tk_Window tkwin);
#endif
#ifndef Blt_InitXRandrConfig_DECLARED
#define Blt_InitXRandrConfig_DECLARED
/* 29 */
BLT_EXTERN void		Blt_InitXRandrConfig(Tcl_Interp *interp);
#endif
#ifndef Blt_SizeOfScreen_DECLARED
#define Blt_SizeOfScreen_DECLARED
/* 30 */
BLT_EXTERN void		Blt_SizeOfScreen(Tk_Window tkwin, int *widthPtr,
				int *heightPtr);
#endif
#ifndef Blt_RootX_DECLARED
#define Blt_RootX_DECLARED
/* 31 */
BLT_EXTERN int		Blt_RootX(Tk_Window tkwin);
#endif
#ifndef Blt_RootY_DECLARED
#define Blt_RootY_DECLARED
/* 32 */
BLT_EXTERN int		Blt_RootY(Tk_Window tkwin);
#endif
#ifndef Blt_RootCoordinates_DECLARED
#define Blt_RootCoordinates_DECLARED
/* 33 */
BLT_EXTERN void		Blt_RootCoordinates(Tk_Window tkwin, int x, int y,
				int *rootXPtr, int *rootYPtr);
#endif
#ifndef Blt_MapToplevelWindow_DECLARED
#define Blt_MapToplevelWindow_DECLARED
/* 34 */
BLT_EXTERN void		Blt_MapToplevelWindow(Tk_Window tkwin);
#endif
#ifndef Blt_UnmapToplevelWindow_DECLARED
#define Blt_UnmapToplevelWindow_DECLARED
/* 35 */
BLT_EXTERN void		Blt_UnmapToplevelWindow(Tk_Window tkwin);
#endif
#ifndef Blt_RaiseToplevelWindow_DECLARED
#define Blt_RaiseToplevelWindow_DECLARED
/* 36 */
BLT_EXTERN void		Blt_RaiseToplevelWindow(Tk_Window tkwin);
#endif
#ifndef Blt_LowerToplevelWindow_DECLARED
#define Blt_LowerToplevelWindow_DECLARED
/* 37 */
BLT_EXTERN void		Blt_LowerToplevelWindow(Tk_Window tkwin);
#endif
#ifndef Blt_ResizeToplevelWindow_DECLARED
#define Blt_ResizeToplevelWindow_DECLARED
/* 38 */
BLT_EXTERN void		Blt_ResizeToplevelWindow(Tk_Window tkwin, int w,
				int h);
#endif
#ifndef Blt_MoveToplevelWindow_DECLARED
#define Blt_MoveToplevelWindow_DECLARED
/* 39 */
BLT_EXTERN void		Blt_MoveToplevelWindow(Tk_Window tkwin, int x, int y);
#endif
#ifndef Blt_MoveResizeToplevelWindow_DECLARED
#define Blt_MoveResizeToplevelWindow_DECLARED
/* 40 */
BLT_EXTERN void		Blt_MoveResizeToplevelWindow(Tk_Window tkwin, int x,
				int y, int w, int h);
#endif
#ifndef Blt_GetWindowExtents_DECLARED
#define Blt_GetWindowExtents_DECLARED
/* 41 */
BLT_EXTERN int		Blt_GetWindowExtents(Display *display, Window window,
				int *xPtr, int *yPtr, int *widthPtr,
				int *heightPtr);
#endif
#ifndef Blt_GetWindowInstanceData_DECLARED
#define Blt_GetWindowInstanceData_DECLARED
/* 42 */
BLT_EXTERN ClientData	Blt_GetWindowInstanceData(Tk_Window tkwin);
#endif
#ifndef Blt_SetWindowInstanceData_DECLARED
#define Blt_SetWindowInstanceData_DECLARED
/* 43 */
BLT_EXTERN void		Blt_SetWindowInstanceData(Tk_Window tkwin,
				ClientData instanceData);
#endif
#ifndef Blt_DeleteWindowInstanceData_DECLARED
#define Blt_DeleteWindowInstanceData_DECLARED
/* 44 */
BLT_EXTERN void		Blt_DeleteWindowInstanceData(Tk_Window tkwin);
#endif
#ifndef Blt_ReparentWindow_DECLARED
#define Blt_ReparentWindow_DECLARED
/* 45 */
BLT_EXTERN int		Blt_ReparentWindow(Display *display, Window window,
				Window newParent, int x, int y);
#endif
#ifndef Blt_GetDrawableAttributes_DECLARED
#define Blt_GetDrawableAttributes_DECLARED
/* 46 */
BLT_EXTERN Blt_DrawableAttributes * Blt_GetDrawableAttributes(
				Display *display, Drawable drawable);
#endif
#ifndef Blt_SetDrawableAttributes_DECLARED
#define Blt_SetDrawableAttributes_DECLARED
/* 47 */
BLT_EXTERN void		Blt_SetDrawableAttributes(Display *display,
				Drawable drawable, int width, int height,
				int depth, Colormap colormap, Visual *visual);
#endif
#ifndef Blt_SetDrawableAttributesFromWindow_DECLARED
#define Blt_SetDrawableAttributesFromWindow_DECLARED
/* 48 */
BLT_EXTERN void		Blt_SetDrawableAttributesFromWindow(Tk_Window tkwin,
				Drawable drawable);
#endif
#ifndef Blt_FreeDrawableAttributes_DECLARED
#define Blt_FreeDrawableAttributes_DECLARED
/* 49 */
BLT_EXTERN void		Blt_FreeDrawableAttributes(Display *display,
				Drawable drawable);
#endif
#ifndef Blt_GetBitmapGC_DECLARED
#define Blt_GetBitmapGC_DECLARED
/* 50 */
BLT_EXTERN GC		Blt_GetBitmapGC(Tk_Window tkwin);
#endif
#ifndef Blt_GetPixmapAbortOnError_DECLARED
#define Blt_GetPixmapAbortOnError_DECLARED
/* 51 */
BLT_EXTERN Pixmap	Blt_GetPixmapAbortOnError(Display *dpy,
				Drawable draw, int w, int h, int depth,
				int lineNum, const char *fileName);
#endif
#ifndef Blt_ScreenDPI_DECLARED
#define Blt_ScreenDPI_DECLARED
/* 52 */
BLT_EXTERN void		Blt_ScreenDPI(Tk_Window tkwin, int *xPtr, int *yPtr);
#endif
#ifndef Blt_PushClipRegion_DECLARED
#define Blt_PushClipRegion_DECLARED
/* 53 */
BLT_EXTERN void		Blt_PushClipRegion(Display *display, GC gc,
				TkRegion rgn, int flags);
#endif
#ifndef Blt_PopClipRegion_DECLARED
#define Blt_PopClipRegion_DECLARED
/* 54 */
BLT_EXTERN void		Blt_PopClipRegion(Display *display, GC gc);
#endif
#ifndef Blt_OldConfigModified_DECLARED
#define Blt_OldConfigModified_DECLARED
/* 55 */
BLT_EXTERN int		Blt_OldConfigModified(Tk_ConfigSpec *specs, ...);
#endif
#ifndef Blt_GetLineExtents_DECLARED
#define Blt_GetLineExtents_DECLARED
/* 56 */
BLT_EXTERN void		Blt_GetLineExtents(size_t numPoints, Point2d *points,
				Region2d *r);
#endif
#ifndef Blt_GetBoundingBox_DECLARED
#define Blt_GetBoundingBox_DECLARED
/* 57 */
BLT_EXTERN void		Blt_GetBoundingBox(double width, double height,
				double angle, double *widthPtr,
				double *heightPtr, Point2d *points);
#endif
#ifndef Blt_ParseTifTags_DECLARED
#define Blt_ParseTifTags_DECLARED
/* 58 */
BLT_EXTERN int		Blt_ParseTifTags(Tcl_Interp *interp,
				const char *varName,
				const unsigned char *bytes, off_t offset,
				size_t numBytes);
#endif
#ifndef Blt_ComboMenu_FindItem_DECLARED
#define Blt_ComboMenu_FindItem_DECLARED
/* 59 */
BLT_EXTERN int		Blt_ComboMenu_FindItem(Tcl_Interp *interp,
				Tcl_Obj *menuObjPtr, Tcl_Obj *valueObjPtr,
				const char **textPtr, const char **iconPtr);
#endif
#ifndef Blt_NewTileBrush_DECLARED
#define Blt_NewTileBrush_DECLARED
/* 60 */
BLT_EXTERN Blt_PaintBrush Blt_NewTileBrush(void );
#endif
#ifndef Blt_NewLinearGradientBrush_DECLARED
#define Blt_NewLinearGradientBrush_DECLARED
/* 61 */
BLT_EXTERN Blt_PaintBrush Blt_NewLinearGradientBrush(void );
#endif
#ifndef Blt_NewStripesBrush_DECLARED
#define Blt_NewStripesBrush_DECLARED
/* 62 */
BLT_EXTERN Blt_PaintBrush Blt_NewStripesBrush(void );
#endif
#ifndef Blt_NewCheckersBrush_DECLARED
#define Blt_NewCheckersBrush_DECLARED
/* 63 */
BLT_EXTERN Blt_PaintBrush Blt_NewCheckersBrush(void );
#endif
#ifndef Blt_NewRadialGradientBrush_DECLARED
#define Blt_NewRadialGradientBrush_DECLARED
/* 64 */
BLT_EXTERN Blt_PaintBrush Blt_NewRadialGradientBrush(void );
#endif
#ifndef Blt_NewConicalGradientBrush_DECLARED
#define Blt_NewConicalGradientBrush_DECLARED
/* 65 */
BLT_EXTERN Blt_PaintBrush Blt_NewConicalGradientBrush(void );
#endif
#ifndef Blt_NewColorBrush_DECLARED
#define Blt_NewColorBrush_DECLARED
/* 66 */
BLT_EXTERN Blt_PaintBrush Blt_NewColorBrush(unsigned int color);
#endif
#ifndef Blt_GetBrushTypeName_DECLARED
#define Blt_GetBrushTypeName_DECLARED
/* 67 */
BLT_EXTERN const char *	 Blt_GetBrushTypeName(Blt_PaintBrush brush);
#endif
#ifndef Blt_GetBrushName_DECLARED
#define Blt_GetBrushName_DECLARED
/* 68 */
BLT_EXTERN const char *	 Blt_GetBrushName(Blt_PaintBrush brush);
#endif
#ifndef Blt_GetBrushColorName_DECLARED
#define Blt_GetBrushColorName_DECLARED
/* 69 */
BLT_EXTERN const char *	 Blt_GetBrushColorName(Blt_PaintBrush brush);
#endif
#ifndef Blt_GetBrushPixel_DECLARED
#define Blt_GetBrushPixel_DECLARED
/* 70 */
BLT_EXTERN Blt_Pixel *	Blt_GetBrushPixel(Blt_PaintBrush brush);
#endif
#ifndef Blt_GetBrushType_DECLARED
#define Blt_GetBrushType_DECLARED
/* 71 */
BLT_EXTERN Blt_PaintBrushType Blt_GetBrushType(Blt_PaintBrush brush);
#endif
#ifndef Blt_GetXColorFromBrush_DECLARED
#define Blt_GetXColorFromBrush_DECLARED
/* 72 */
BLT_EXTERN XColor *	Blt_GetXColorFromBrush(Tk_Window tkwin,
				Blt_PaintBrush brush);
#endif
#ifndef Blt_ConfigurePaintBrush_DECLARED
#define Blt_ConfigurePaintBrush_DECLARED
/* 73 */
BLT_EXTERN int		Blt_ConfigurePaintBrush(Tcl_Interp *interp,
				Blt_PaintBrush brush);
#endif
#ifndef Blt_GetBrushTypeFromObj_DECLARED
#define Blt_GetBrushTypeFromObj_DECLARED
/* 74 */
BLT_EXTERN int		Blt_GetBrushTypeFromObj(Tcl_Interp *interp,
				Tcl_Obj *objPtr, Blt_PaintBrushType *typePtr);
#endif
#ifndef Blt_FreeBrush_DECLARED
#define Blt_FreeBrush_DECLARED
/* 75 */
BLT_EXTERN void		Blt_FreeBrush(Blt_PaintBrush brush);
#endif
#ifndef Blt_GetPaintBrushFromObj_DECLARED
#define Blt_GetPaintBrushFromObj_DECLARED
/* 76 */
BLT_EXTERN int		Blt_GetPaintBrushFromObj(Tcl_Interp *interp,
				Tcl_Obj *objPtr, Blt_PaintBrush *brushPtr);
#endif
#ifndef Blt_GetPaintBrush_DECLARED
#define Blt_GetPaintBrush_DECLARED
/* 77 */
BLT_EXTERN int		Blt_GetPaintBrush(Tcl_Interp *interp,
				const char *string, Blt_PaintBrush *brushPtr);
#endif
#ifndef Blt_SetLinearGradientBrushPalette_DECLARED
#define Blt_SetLinearGradientBrushPalette_DECLARED
/* 78 */
BLT_EXTERN void		Blt_SetLinearGradientBrushPalette(
				Blt_PaintBrush brush, Blt_Palette palette);
#endif
#ifndef Blt_SetLinearGradientBrushCalcProc_DECLARED
#define Blt_SetLinearGradientBrushCalcProc_DECLARED
/* 79 */
BLT_EXTERN void		Blt_SetLinearGradientBrushCalcProc(
				Blt_PaintBrush brush,
				Blt_PaintBrushCalcProc *proc,
				ClientData clientData);
#endif
#ifndef Blt_SetLinearGradientBrushColors_DECLARED
#define Blt_SetLinearGradientBrushColors_DECLARED
/* 80 */
BLT_EXTERN void		Blt_SetLinearGradientBrushColors(
				Blt_PaintBrush brush, Blt_Pixel *lowPtr,
				Blt_Pixel *highPtr);
#endif
#ifndef Blt_SetTileBrushPicture_DECLARED
#define Blt_SetTileBrushPicture_DECLARED
/* 81 */
BLT_EXTERN void		Blt_SetTileBrushPicture(Blt_PaintBrush brush,
				Blt_Picture tile);
#endif
#ifndef Blt_SetColorBrushColor_DECLARED
#define Blt_SetColorBrushColor_DECLARED
/* 82 */
BLT_EXTERN void		Blt_SetColorBrushColor(Blt_PaintBrush brush,
				unsigned int value);
#endif
#ifndef Blt_SetBrushOrigin_DECLARED
#define Blt_SetBrushOrigin_DECLARED
/* 83 */
BLT_EXTERN void		Blt_SetBrushOrigin(Blt_PaintBrush brush, int x,
				int y);
#endif
#ifndef Blt_SetBrushOpacity_DECLARED
#define Blt_SetBrushOpacity_DECLARED
/* 84 */
BLT_EXTERN void		Blt_SetBrushOpacity(Blt_PaintBrush brush,
				double percent);
#endif
#ifndef Blt_SetBrushArea_DECLARED
#define Blt_SetBrushArea_DECLARED
/* 85 */
BLT_EXTERN void		Blt_SetBrushArea(Blt_PaintBrush brush, int x, int y,
				int w, int h);
#endif
#ifndef Blt_GetBrushAlpha_DECLARED
#define Blt_GetBrushAlpha_DECLARED
/* 86 */
BLT_EXTERN int		Blt_GetBrushAlpha(Blt_PaintBrush brush);
#endif
#ifndef Blt_GetBrushOrigin_DECLARED
#define Blt_GetBrushOrigin_DECLARED
/* 87 */
BLT_EXTERN void		Blt_GetBrushOrigin(Blt_PaintBrush brush, int *xPtr,
				int *yPtr);
#endif
#ifndef Blt_GetAssociatedColorFromBrush_DECLARED
#define Blt_GetAssociatedColorFromBrush_DECLARED
/* 88 */
BLT_EXTERN unsigned int	 Blt_GetAssociatedColorFromBrush(
				Blt_PaintBrush brush, int x, int y);
#endif
#ifndef Blt_IsVerticalLinearBrush_DECLARED
#define Blt_IsVerticalLinearBrush_DECLARED
/* 89 */
BLT_EXTERN int		Blt_IsVerticalLinearBrush(Blt_PaintBrush brush);
#endif
#ifndef Blt_IsHorizontalLinearBrush_DECLARED
#define Blt_IsHorizontalLinearBrush_DECLARED
/* 90 */
BLT_EXTERN int		Blt_IsHorizontalLinearBrush(Blt_PaintBrush brush);
#endif
#ifndef Blt_PaintRectangle_DECLARED
#define Blt_PaintRectangle_DECLARED
/* 91 */
BLT_EXTERN void		Blt_PaintRectangle(Blt_Picture picture, int x, int y,
				int w, int h, int dx, int dy,
				Blt_PaintBrush brush, int composite);
#endif
#ifndef Blt_PaintPolygon_DECLARED
#define Blt_PaintPolygon_DECLARED
/* 92 */
BLT_EXTERN void		Blt_PaintPolygon(Blt_Picture picture, int n,
				Point2d *vertices, Blt_PaintBrush brush);
#endif
#ifndef Blt_CreateBrushNotifier_DECLARED
#define Blt_CreateBrushNotifier_DECLARED
/* 93 */
BLT_EXTERN void		Blt_CreateBrushNotifier(Blt_PaintBrush brush,
				Blt_BrushChangedProc *notifyProc,
				ClientData clientData);
#endif
#ifndef Blt_DeleteBrushNotifier_DECLARED
#define Blt_DeleteBrushNotifier_DECLARED
/* 94 */
BLT_EXTERN void		Blt_DeleteBrushNotifier(Blt_PaintBrush brush,
				Blt_BrushChangedProc *notifyProc,
				ClientData clientData);
#endif
#ifndef Blt_GetBg_DECLARED
#define Blt_GetBg_DECLARED
/* 95 */
BLT_EXTERN int		Blt_GetBg(Tcl_Interp *interp, Tk_Window tkwin,
				const char *bgName, Blt_Bg *bgPtr);
#endif
#ifndef Blt_GetBgFromObj_DECLARED
#define Blt_GetBgFromObj_DECLARED
/* 96 */
BLT_EXTERN int		Blt_GetBgFromObj(Tcl_Interp *interp, Tk_Window tkwin,
				Tcl_Obj *objPtr, Blt_Bg *bgPtr);
#endif
#ifndef Blt_Bg_BorderColor_DECLARED
#define Blt_Bg_BorderColor_DECLARED
/* 97 */
BLT_EXTERN XColor *	Blt_Bg_BorderColor(Blt_Bg bg);
#endif
#ifndef Blt_Bg_Border_DECLARED
#define Blt_Bg_Border_DECLARED
/* 98 */
BLT_EXTERN Tk_3DBorder	Blt_Bg_Border(Blt_Bg bg);
#endif
#ifndef Blt_Bg_PaintBrush_DECLARED
#define Blt_Bg_PaintBrush_DECLARED
/* 99 */
BLT_EXTERN Blt_PaintBrush Blt_Bg_PaintBrush(Blt_Bg bg);
#endif
#ifndef Blt_Bg_Name_DECLARED
#define Blt_Bg_Name_DECLARED
/* 100 */
BLT_EXTERN const char *	 Blt_Bg_Name(Blt_Bg bg);
#endif
#ifndef Blt_Bg_Free_DECLARED
#define Blt_Bg_Free_DECLARED
/* 101 */
BLT_EXTERN void		Blt_Bg_Free(Blt_Bg bg);
#endif
#ifndef Blt_Bg_DrawRectangle_DECLARED
#define Blt_Bg_DrawRectangle_DECLARED
/* 102 */
BLT_EXTERN void		Blt_Bg_DrawRectangle(Tk_Window tkwin,
				Drawable drawable, Blt_Bg bg, int x, int y,
				int width, int height, int borderWidth,
				int relief);
#endif
#ifndef Blt_Bg_FillRectangle_DECLARED
#define Blt_Bg_FillRectangle_DECLARED
/* 103 */
BLT_EXTERN void		Blt_Bg_FillRectangle(Tk_Window tkwin,
				Drawable drawable, Blt_Bg bg, int x, int y,
				int width, int height, int borderWidth,
				int relief);
#endif
#ifndef Blt_Bg_DrawPolygon_DECLARED
#define Blt_Bg_DrawPolygon_DECLARED
/* 104 */
BLT_EXTERN void		Blt_Bg_DrawPolygon(Tk_Window tkwin,
				Drawable drawable, Blt_Bg bg, XPoint *points,
				int numPoints, int borderWidth,
				int leftRelief);
#endif
#ifndef Blt_Bg_FillPolygon_DECLARED
#define Blt_Bg_FillPolygon_DECLARED
/* 105 */
BLT_EXTERN void		Blt_Bg_FillPolygon(Tk_Window tkwin,
				Drawable drawable, Blt_Bg bg, XPoint *points,
				int numPoints, int borderWidth,
				int leftRelief);
#endif
#ifndef Blt_Bg_GetOrigin_DECLARED
#define Blt_Bg_GetOrigin_DECLARED
/* 106 */
BLT_EXTERN void		Blt_Bg_GetOrigin(Blt_Bg bg, int *xPtr, int *yPtr);
#endif
#ifndef Blt_Bg_SetChangedProc_DECLARED
#define Blt_Bg_SetChangedProc_DECLARED
/* 107 */
BLT_EXTERN void		Blt_Bg_SetChangedProc(Blt_Bg bg,
				Blt_BackgroundChangedProc *notifyProc,
				ClientData clientData);
#endif
#ifndef Blt_Bg_SetOrigin_DECLARED
#define Blt_Bg_SetOrigin_DECLARED
/* 108 */
BLT_EXTERN void		Blt_Bg_SetOrigin(Tk_Window tkwin, Blt_Bg bg, int x,
				int y);
#endif
#ifndef Blt_Bg_DrawFocus_DECLARED
#define Blt_Bg_DrawFocus_DECLARED
/* 109 */
BLT_EXTERN void		Blt_Bg_DrawFocus(Tk_Window tkwin, Blt_Bg bg,
				int highlightWidth, Drawable drawable);
#endif
#ifndef Blt_Bg_BorderGC_DECLARED
#define Blt_Bg_BorderGC_DECLARED
/* 110 */
BLT_EXTERN GC		Blt_Bg_BorderGC(Tk_Window tkwin, Blt_Bg bg,
				int which);
#endif
#ifndef Blt_Bg_SetFromBackground_DECLARED
#define Blt_Bg_SetFromBackground_DECLARED
/* 111 */
BLT_EXTERN void		Blt_Bg_SetFromBackground(Tk_Window tkwin, Blt_Bg bg);
#endif
#ifndef Blt_Bg_UnsetClipRegion_DECLARED
#define Blt_Bg_UnsetClipRegion_DECLARED
/* 112 */
BLT_EXTERN void		Blt_Bg_UnsetClipRegion(Tk_Window tkwin, Blt_Bg bg);
#endif
#ifndef Blt_Bg_SetClipRegion_DECLARED
#define Blt_Bg_SetClipRegion_DECLARED
/* 113 */
BLT_EXTERN void		Blt_Bg_SetClipRegion(Tk_Window tkwin, Blt_Bg bg,
				TkRegion rgn);
#endif
#ifndef Blt_Bg_GetColor_DECLARED
#define Blt_Bg_GetColor_DECLARED
/* 114 */
BLT_EXTERN unsigned int	 Blt_Bg_GetColor(Blt_Bg bg);
#endif
#ifndef Blt_3DBorder_SetClipRegion_DECLARED
#define Blt_3DBorder_SetClipRegion_DECLARED
/* 115 */
BLT_EXTERN void		Blt_3DBorder_SetClipRegion(Tk_Window tkwin,
				Tk_3DBorder border, TkRegion rgn);
#endif
#ifndef Blt_3DBorder_UnsetClipRegion_DECLARED
#define Blt_3DBorder_UnsetClipRegion_DECLARED
/* 116 */
BLT_EXTERN void		Blt_3DBorder_UnsetClipRegion(Tk_Window tkwin,
				Tk_3DBorder border);
#endif
#ifndef Blt_FreePainter_DECLARED
#define Blt_FreePainter_DECLARED
/* 117 */
BLT_EXTERN void		Blt_FreePainter(Blt_Painter painter);
#endif
#ifndef Blt_GetPainter_DECLARED
#define Blt_GetPainter_DECLARED
/* 118 */
BLT_EXTERN Blt_Painter	Blt_GetPainter(Tk_Window tkwin, float gamma);
#endif
#ifndef Blt_GetPainterFromDrawable_DECLARED
#define Blt_GetPainterFromDrawable_DECLARED
/* 119 */
BLT_EXTERN Blt_Painter	Blt_GetPainterFromDrawable(Display *display,
				Drawable drawable, float gamma);
#endif
#ifndef Blt_PainterGC_DECLARED
#define Blt_PainterGC_DECLARED
/* 120 */
BLT_EXTERN GC		Blt_PainterGC(Blt_Painter painter);
#endif
#ifndef Blt_PainterDepth_DECLARED
#define Blt_PainterDepth_DECLARED
/* 121 */
BLT_EXTERN int		Blt_PainterDepth(Blt_Painter painter);
#endif
#ifndef Blt_SetPainterClipRegion_DECLARED
#define Blt_SetPainterClipRegion_DECLARED
/* 122 */
BLT_EXTERN void		Blt_SetPainterClipRegion(Blt_Painter painter,
				TkRegion rgn);
#endif
#ifndef Blt_UnsetPainterClipRegion_DECLARED
#define Blt_UnsetPainterClipRegion_DECLARED
/* 123 */
BLT_EXTERN void		Blt_UnsetPainterClipRegion(Blt_Painter painter);
#endif
#ifndef Blt_PaintPicture_DECLARED
#define Blt_PaintPicture_DECLARED
/* 124 */
BLT_EXTERN int		Blt_PaintPicture(Blt_Painter painter,
				Drawable drawable, Blt_Picture src, int srcX,
				int srcY, int width, int height, int destX,
				int destY);
#endif
#ifndef Blt_PaintPictureWithBlend_DECLARED
#define Blt_PaintPictureWithBlend_DECLARED
/* 125 */
BLT_EXTERN int		Blt_PaintPictureWithBlend(Blt_Painter painter,
				Drawable drawable, Blt_Picture src, int srcX,
				int srcY, int width, int height, int destX,
				int destY);
#endif
#ifndef Blt_GetPaletteColors_DECLARED
#define Blt_GetPaletteColors_DECLARED
/* 126 */
BLT_EXTERN void		Blt_GetPaletteColors(Blt_Painter painter,
				Drawable drawable, Blt_Pixel *colors);
#endif
#ifndef Blt_PaintCheckbox_DECLARED
#define Blt_PaintCheckbox_DECLARED
/* 127 */
BLT_EXTERN Blt_Picture	Blt_PaintCheckbox(int width, int height,
				XColor *fillColor, XColor *outlineColor,
				XColor *checkColor, int isOn);
#endif
#ifndef Blt_PaintRadioButton_DECLARED
#define Blt_PaintRadioButton_DECLARED
/* 128 */
BLT_EXTERN Blt_Picture	Blt_PaintRadioButton(int width, int height,
				Blt_Bg bg, XColor *fill, XColor *outline,
				int isOn);
#endif
#ifndef Blt_PaintRadioButtonOld_DECLARED
#define Blt_PaintRadioButtonOld_DECLARED
/* 129 */
BLT_EXTERN Blt_Picture	Blt_PaintRadioButtonOld(int width, int height,
				XColor *bg, XColor *fill, XColor *outline,
				XColor *check, int isOn);
#endif
#ifndef Blt_PaintDelete_DECLARED
#define Blt_PaintDelete_DECLARED
/* 130 */
BLT_EXTERN Blt_Picture	Blt_PaintDelete(int width, int height,
				unsigned int fill, unsigned int symbol,
				int isActive);
#endif
#ifndef Blt_PaintArrowHead_DECLARED
#define Blt_PaintArrowHead_DECLARED
/* 131 */
BLT_EXTERN void		Blt_PaintArrowHead(Blt_Picture picture, int x, int y,
				int w, int h, unsigned int color,
				int direction);
#endif
#ifndef Blt_PaintArrowHead2_DECLARED
#define Blt_PaintArrowHead2_DECLARED
/* 132 */
BLT_EXTERN void		Blt_PaintArrowHead2(Blt_Picture picture, int x,
				int y, int w, int h, unsigned int color,
				int direction);
#endif
#ifndef Blt_PaintChevron_DECLARED
#define Blt_PaintChevron_DECLARED
/* 133 */
BLT_EXTERN void		Blt_PaintChevron(Blt_Picture picture, int x, int y,
				int w, int h, unsigned int color,
				int direction);
#endif
#ifndef Blt_PaintArrow_DECLARED
#define Blt_PaintArrow_DECLARED
/* 134 */
BLT_EXTERN void		Blt_PaintArrow(Blt_Picture picture, int x, int y,
				int w, int h, unsigned int color,
				int direction);
#endif
#ifndef Blt_GetFont_DECLARED
#define Blt_GetFont_DECLARED
/* 135 */
BLT_EXTERN Blt_Font	Blt_GetFont(Tcl_Interp *interp, Tk_Window tkwin,
				const char *string);
#endif
#ifndef Blt_AllocFontFromObj_DECLARED
#define Blt_AllocFontFromObj_DECLARED
/* 136 */
BLT_EXTERN Blt_Font	Blt_AllocFontFromObj(Tcl_Interp *interp,
				Tk_Window tkwin, Tcl_Obj *objPtr);
#endif
#ifndef Blt_DrawWithEllipsis_DECLARED
#define Blt_DrawWithEllipsis_DECLARED
/* 137 */
BLT_EXTERN void		Blt_DrawWithEllipsis(Tk_Window tkwin,
				Drawable drawable, GC gc, Blt_Font font,
				int depth, float angle, const char *string,
				int numBytes, int x, int y, int maxLength);
#endif
#ifndef Blt_GetFontFromObj_DECLARED
#define Blt_GetFontFromObj_DECLARED
/* 138 */
BLT_EXTERN Blt_Font	Blt_GetFontFromObj(Tcl_Interp *interp,
				Tk_Window tkwin, Tcl_Obj *objPtr);
#endif
#ifndef Blt_Font_GetMetrics_DECLARED
#define Blt_Font_GetMetrics_DECLARED
/* 139 */
BLT_EXTERN void		Blt_Font_GetMetrics(Blt_Font font,
				Blt_FontMetrics *fmPtr);
#endif
#ifndef Blt_TextWidth_DECLARED
#define Blt_TextWidth_DECLARED
/* 140 */
BLT_EXTERN int		Blt_TextWidth(Blt_Font font, const char *string,
				int length);
#endif
#ifndef Blt_Font_GetInterp_DECLARED
#define Blt_Font_GetInterp_DECLARED
/* 141 */
BLT_EXTERN Tcl_Interp *	 Blt_Font_GetInterp(Blt_Font font);
#endif
#ifndef Blt_Font_GetFile_DECLARED
#define Blt_Font_GetFile_DECLARED
/* 142 */
BLT_EXTERN Tcl_Obj *	Blt_Font_GetFile(Tcl_Interp *interp, Tcl_Obj *objPtr,
				double *sizePtr);
#endif
#ifndef Blt_DestroyBindingTable_DECLARED
#define Blt_DestroyBindingTable_DECLARED
/* 143 */
BLT_EXTERN void		Blt_DestroyBindingTable(Blt_BindTable table);
#endif
#ifndef Blt_CreateBindingTable_DECLARED
#define Blt_CreateBindingTable_DECLARED
/* 144 */
BLT_EXTERN Blt_BindTable Blt_CreateBindingTable(Tcl_Interp *interp,
				Tk_Window tkwin, ClientData clientData,
				Blt_BindPickProc *pickProc,
				Blt_BindAppendTagsProc *tagProc);
#endif
#ifndef Blt_ConfigureBindings_DECLARED
#define Blt_ConfigureBindings_DECLARED
/* 145 */
BLT_EXTERN int		Blt_ConfigureBindings(Tcl_Interp *interp,
				Blt_BindTable table, ClientData item,
				int argc, const char **argv);
#endif
#ifndef Blt_ConfigureBindingsFromObj_DECLARED
#define Blt_ConfigureBindingsFromObj_DECLARED
/* 146 */
BLT_EXTERN int		Blt_ConfigureBindingsFromObj(Tcl_Interp *interp,
				Blt_BindTable table, ClientData item,
				int objc, Tcl_Obj *const *objv);
#endif
#ifndef Blt_PickCurrentItem_DECLARED
#define Blt_PickCurrentItem_DECLARED
/* 147 */
BLT_EXTERN void		Blt_PickCurrentItem(Blt_BindTable table);
#endif
#ifndef Blt_DeleteBindings_DECLARED
#define Blt_DeleteBindings_DECLARED
/* 148 */
BLT_EXTERN void		Blt_DeleteBindings(Blt_BindTable table,
				ClientData object);
#endif
#ifndef Blt_MoveBindingTable_DECLARED
#define Blt_MoveBindingTable_DECLARED
/* 149 */
BLT_EXTERN void		Blt_MoveBindingTable(Blt_BindTable table,
				Tk_Window tkwin);
#endif
#ifndef Blt_Afm_SetPrinting_DECLARED
#define Blt_Afm_SetPrinting_DECLARED
/* 150 */
BLT_EXTERN void		Blt_Afm_SetPrinting(Tcl_Interp *interp, int value);
#endif
#ifndef Blt_Afm_IsPrinting_DECLARED
#define Blt_Afm_IsPrinting_DECLARED
/* 151 */
BLT_EXTERN int		Blt_Afm_IsPrinting(Tcl_Interp *interp);
#endif
#ifndef Blt_Afm_TextWidth_DECLARED
#define Blt_Afm_TextWidth_DECLARED
/* 152 */
BLT_EXTERN int		Blt_Afm_TextWidth(Blt_Font font, const char *s,
				int numBytes);
#endif
#ifndef Blt_Afm_GetMetrics_DECLARED
#define Blt_Afm_GetMetrics_DECLARED
/* 153 */
BLT_EXTERN int		Blt_Afm_GetMetrics(Blt_Font font,
				Blt_FontMetrics *fmPtr);
#endif
#ifndef Blt_Afm_SetDotsPerInch_DECLARED
#define Blt_Afm_SetDotsPerInch_DECLARED
/* 154 */
BLT_EXTERN int		Blt_Afm_SetDotsPerInch(Tcl_Interp *interp, int dpi);
#endif
#ifndef Blt_Afm_GetPostscriptFamily_DECLARED
#define Blt_Afm_GetPostscriptFamily_DECLARED
/* 155 */
BLT_EXTERN const char *	 Blt_Afm_GetPostscriptFamily(const char *family);
#endif
#ifndef Blt_Afm_GetPostscriptName_DECLARED
#define Blt_Afm_GetPostscriptName_DECLARED
/* 156 */
BLT_EXTERN void		Blt_Afm_GetPostscriptName(const char *family,
				int flags, Tcl_DString *resultPtr);
#endif
#ifndef Blt_DrawText_DECLARED
#define Blt_DrawText_DECLARED
/* 157 */
BLT_EXTERN void		Blt_DrawText(Tk_Window tkwin, Drawable drawable,
				const char *string, TextStyle *tsPtr, int x,
				int y);
#endif
#ifndef Blt_DrawText2_DECLARED
#define Blt_DrawText2_DECLARED
/* 158 */
BLT_EXTERN void		Blt_DrawText2(Tk_Window tkwin, Drawable drawable,
				const char *string, TextStyle *tsPtr, int x,
				int y, Dim2d *dimPtr);
#endif
#ifndef Blt_DrawTextWithRotatedFont_DECLARED
#define Blt_DrawTextWithRotatedFont_DECLARED
/* 159 */
BLT_EXTERN int		Blt_DrawTextWithRotatedFont(Tk_Window tkwin,
				Drawable drawable, float angle,
				TextStyle *tsPtr, TextLayout *textPtr, int x,
				int y);
#endif
#ifndef Blt_DrawLayout_DECLARED
#define Blt_DrawLayout_DECLARED
/* 160 */
BLT_EXTERN void		Blt_DrawLayout(Tk_Window tkwin, Drawable drawable,
				GC gc, Blt_Font font, int depth, float angle,
				int x, int y, TextLayout *layoutPtr,
				int maxLength);
#endif
#ifndef Blt_GetTextExtents_DECLARED
#define Blt_GetTextExtents_DECLARED
/* 161 */
BLT_EXTERN void		Blt_GetTextExtents(Blt_Font font, int leader,
				const char *text, int textLen,
				unsigned int *widthPtr,
				unsigned int *heightPtr);
#endif
#ifndef Blt_MeasureText_DECLARED
#define Blt_MeasureText_DECLARED
/* 162 */
BLT_EXTERN int		Blt_MeasureText(Blt_Font font, const char *text,
				int textLen, int maxLength, int *nBytesPtr);
#endif
#ifndef Blt_RotateStartingTextPositions_DECLARED
#define Blt_RotateStartingTextPositions_DECLARED
/* 163 */
BLT_EXTERN void		Blt_RotateStartingTextPositions(TextLayout *textPtr,
				float angle);
#endif
#ifndef Blt_TkTextLayout_CharBbox_DECLARED
#define Blt_TkTextLayout_CharBbox_DECLARED
/* 164 */
BLT_EXTERN int		Blt_TkTextLayout_CharBbox(Tk_TextLayout layout,
				int index, int *xPtr, int *yPtr,
				int *widthPtr, int *heightPtr);
#endif
#ifndef Blt_TkTextLayout_Compute_DECLARED
#define Blt_TkTextLayout_Compute_DECLARED
/* 165 */
BLT_EXTERN Tk_TextLayout Blt_TkTextLayout_Compute(Blt_Font font,
				const char *string, int numChars,
				int wrapLength, Tk_Justify justify,
				int flags, int *widthPtr, int *heightPtr);
#endif
#ifndef Blt_TkTextLayout_Draw_DECLARED
#define Blt_TkTextLayout_Draw_DECLARED
/* 166 */
BLT_EXTERN void		Blt_TkTextLayout_Draw(Display *display,
				Drawable drawable, GC gc,
				Tk_TextLayout layout, int x, int y,
				int firstChar, int lastChar);
#endif
#ifndef Blt_TkTextLayout_Free_DECLARED
#define Blt_TkTextLayout_Free_DECLARED
/* 167 */
BLT_EXTERN void		Blt_TkTextLayout_Free(Tk_TextLayout layout);
#endif
#ifndef Blt_TkTextLayout_UnderlineSingleChar_DECLARED
#define Blt_TkTextLayout_UnderlineSingleChar_DECLARED
/* 168 */
BLT_EXTERN void		Blt_TkTextLayout_UnderlineSingleChar(
				Display *display, Drawable drawable, GC gc,
				Tk_TextLayout layout, int x, int y,
				int underline);
#endif
#ifndef Blt_Ts_Bitmap_DECLARED
#define Blt_Ts_Bitmap_DECLARED
/* 169 */
BLT_EXTERN Pixmap	Blt_Ts_Bitmap(Tk_Window tkwin, TextLayout *textPtr,
				TextStyle *tsPtr, int *widthPtr,
				int *heightPtr);
#endif
#ifndef Blt_Ts_CreateLayout_DECLARED
#define Blt_Ts_CreateLayout_DECLARED
/* 170 */
BLT_EXTERN TextLayout *	 Blt_Ts_CreateLayout(const char *string, int length,
				TextStyle *tsPtr);
#endif
#ifndef Blt_Ts_DrawLayout_DECLARED
#define Blt_Ts_DrawLayout_DECLARED
/* 171 */
BLT_EXTERN void		Blt_Ts_DrawLayout(Tk_Window tkwin, Drawable drawable,
				TextLayout *textPtr, TextStyle *tsPtr, int x,
				int y);
#endif
#ifndef Blt_Ts_DrawText_DECLARED
#define Blt_Ts_DrawText_DECLARED
/* 172 */
BLT_EXTERN void		Blt_Ts_DrawText(Tk_Window tkwin, Drawable drawable,
				const char *text, int textLen,
				TextStyle *tsPtr, int x, int y);
#endif
#ifndef Blt_Ts_FreeStyle_DECLARED
#define Blt_Ts_FreeStyle_DECLARED
/* 173 */
BLT_EXTERN void		Blt_Ts_FreeStyle(Display *display, TextStyle *tsPtr);
#endif
#ifndef Blt_Ts_GetExtents_DECLARED
#define Blt_Ts_GetExtents_DECLARED
/* 174 */
BLT_EXTERN void		Blt_Ts_GetExtents(TextStyle *tsPtr, const char *text,
				unsigned int *widthPtr,
				unsigned int *heightPtr);
#endif
#ifndef Blt_Ts_ResetStyle_DECLARED
#define Blt_Ts_ResetStyle_DECLARED
/* 175 */
BLT_EXTERN void		Blt_Ts_ResetStyle(Tk_Window tkwin, TextStyle *tsPtr);
#endif
#ifndef Blt_Ts_SetDrawStyle_DECLARED
#define Blt_Ts_SetDrawStyle_DECLARED
/* 176 */
BLT_EXTERN void		Blt_Ts_SetDrawStyle(TextStyle *tsPtr, Blt_Font font,
				GC gc, XColor *fgColor, float angle,
				Tk_Anchor anchor, Tk_Justify justify,
				int leader);
#endif
#ifndef Blt_Ts_TitleLayout_DECLARED
#define Blt_Ts_TitleLayout_DECLARED
/* 177 */
BLT_EXTERN TextLayout *	 Blt_Ts_TitleLayout(const char *string, int length,
				TextStyle *tsPtr);
#endif
#ifndef Blt_Ts_UnderlineChars_DECLARED
#define Blt_Ts_UnderlineChars_DECLARED
/* 178 */
BLT_EXTERN void		Blt_Ts_UnderlineChars(Tk_Window tkwin,
				Drawable drawable, TextLayout *layoutPtr,
				TextStyle *tsPtr, int x, int y);
#endif
#ifndef Blt_GetPicaFromObj_DECLARED
#define Blt_GetPicaFromObj_DECLARED
/* 179 */
BLT_EXTERN int		Blt_GetPicaFromObj(Tcl_Interp *interp,
				Tcl_Obj *objPtr, int *picaPtr);
#endif
#ifndef Blt_GetPicaPadFromObj_DECLARED
#define Blt_GetPicaPadFromObj_DECLARED
/* 180 */
BLT_EXTERN int		Blt_GetPicaPadFromObj(Tcl_Interp *interp,
				Tcl_Obj *objPtr, Blt_Pad *padPtr);
#endif
#ifndef Blt_Image_IsDeleted_DECLARED
#define Blt_Image_IsDeleted_DECLARED
/* 181 */
BLT_EXTERN int		Blt_Image_IsDeleted(Tk_Image tkImage);
#endif
#ifndef Blt_Image_GetMaster_DECLARED
#define Blt_Image_GetMaster_DECLARED
/* 182 */
BLT_EXTERN Tk_ImageMaster Blt_Image_GetMaster(Tk_Image tkImage);
#endif
#ifndef Blt_Image_GetType_DECLARED
#define Blt_Image_GetType_DECLARED
/* 183 */
BLT_EXTERN Tk_ImageType * Blt_Image_GetType(Tk_Image tkImage);
#endif
#ifndef Blt_Image_GetInstanceData_DECLARED
#define Blt_Image_GetInstanceData_DECLARED
/* 184 */
BLT_EXTERN ClientData	Blt_Image_GetInstanceData(Tk_Image tkImage);
#endif
#ifndef Blt_Image_GetMasterData_DECLARED
#define Blt_Image_GetMasterData_DECLARED
/* 185 */
BLT_EXTERN ClientData	Blt_Image_GetMasterData(Tk_Image tkImage);
#endif
#ifndef Blt_Image_Name_DECLARED
#define Blt_Image_Name_DECLARED
/* 186 */
BLT_EXTERN const char *	 Blt_Image_Name(Tk_Image tkImage);
#endif
#ifndef Blt_Image_NameOfType_DECLARED
#define Blt_Image_NameOfType_DECLARED
/* 187 */
BLT_EXTERN const char *	 Blt_Image_NameOfType(Tk_Image tkImage);
#endif
#ifndef Blt_Pdf_Append_DECLARED
#define Blt_Pdf_Append_DECLARED
/* 188 */
BLT_EXTERN void		Blt_Pdf_Append(Blt_Pdf pdf, const char *string);
#endif
#ifndef Blt_Pdf_AppendBytes_DECLARED
#define Blt_Pdf_AppendBytes_DECLARED
/* 189 */
BLT_EXTERN void		Blt_Pdf_AppendBytes(Blt_Pdf pdf, const char *bytes,
				int length);
#endif
#ifndef Blt_Pdf_Create_DECLARED
#define Blt_Pdf_Create_DECLARED
/* 190 */
BLT_EXTERN Blt_Pdf	Blt_Pdf_Create(Tcl_Interp *interp,
				const char *producer, Page *pagePtr,
				Blt_DBuffer dbuffer);
#endif
#ifndef Blt_Pdf_Destroy_DECLARED
#define Blt_Pdf_Destroy_DECLARED
/* 191 */
BLT_EXTERN void		Blt_Pdf_Destroy(Blt_Pdf pdf);
#endif
#ifndef Blt_Pdf_Finish_DECLARED
#define Blt_Pdf_Finish_DECLARED
/* 192 */
BLT_EXTERN void		Blt_Pdf_Finish(Blt_Pdf pdf);
#endif
#ifndef Blt_Pdf_Format_DECLARED
#define Blt_Pdf_Format_DECLARED
/* 193 */
BLT_EXTERN void		Blt_Pdf_Format(Blt_Pdf pdf, const char *fmt, ...);
#endif
#ifndef Blt_Pdf_GetClientData_DECLARED
#define Blt_Pdf_GetClientData_DECLARED
/* 194 */
BLT_EXTERN ClientData	Blt_Pdf_GetClientData(Blt_Pdf pdf);
#endif
#ifndef Blt_Pdf_GetColorSpace_DECLARED
#define Blt_Pdf_GetColorSpace_DECLARED
/* 195 */
BLT_EXTERN int		Blt_Pdf_GetColorSpace(Blt_Pdf pdf, const char *ident);
#endif
#ifndef Blt_Pdf_GetDBuffer_DECLARED
#define Blt_Pdf_GetDBuffer_DECLARED
/* 196 */
BLT_EXTERN Blt_DBuffer	Blt_Pdf_GetDBuffer(Blt_Pdf pdf);
#endif
#ifndef Blt_Pdf_GetPage_DECLARED
#define Blt_Pdf_GetPage_DECLARED
/* 197 */
BLT_EXTERN Page *	Blt_Pdf_GetPage(Blt_Pdf pdf);
#endif
#ifndef Blt_Pdf_GetScratchBuffer_DECLARED
#define Blt_Pdf_GetScratchBuffer_DECLARED
/* 198 */
BLT_EXTERN char *	Blt_Pdf_GetScratchBuffer(Blt_Pdf pdf);
#endif
#ifndef Blt_Pdf_GetString_DECLARED
#define Blt_Pdf_GetString_DECLARED
/* 199 */
BLT_EXTERN const char *	 Blt_Pdf_GetString(Blt_Pdf pdf);
#endif
#ifndef Blt_Pdf_GetValue_DECLARED
#define Blt_Pdf_GetValue_DECLARED
/* 200 */
BLT_EXTERN const char *	 Blt_Pdf_GetValue(Blt_Pdf pdf, int *lengthPtr);
#endif
#ifndef Blt_Pdf_Line_DECLARED
#define Blt_Pdf_Line_DECLARED
/* 201 */
BLT_EXTERN void		Blt_Pdf_Line(Blt_Pdf pdf, double x1, double y1,
				double x2, double y2);
#endif
#ifndef Blt_Pdf_NextObjectId_DECLARED
#define Blt_Pdf_NextObjectId_DECLARED
/* 202 */
BLT_EXTERN int		Blt_Pdf_NextObjectId(Blt_Pdf pdf);
#endif
#ifndef Blt_Pdf_Offset_DECLARED
#define Blt_Pdf_Offset_DECLARED
/* 203 */
BLT_EXTERN int		Blt_Pdf_Offset(Blt_Pdf pdf);
#endif
#ifndef Blt_Pdf_Polygon_DECLARED
#define Blt_Pdf_Polygon_DECLARED
/* 204 */
BLT_EXTERN void		Blt_Pdf_Polygon(Blt_Pdf pdf, int n, Point2d *points);
#endif
#ifndef Blt_Pdf_Polyline_DECLARED
#define Blt_Pdf_Polyline_DECLARED
/* 205 */
BLT_EXTERN void		Blt_Pdf_Polyline(Blt_Pdf pdf, int n, Point2d *points);
#endif
#ifndef Blt_Pdf_PolylineFromXPoints_DECLARED
#define Blt_Pdf_PolylineFromXPoints_DECLARED
/* 206 */
BLT_EXTERN void		Blt_Pdf_PolylineFromXPoints(Blt_Pdf pdf, int n,
				XPoint *points);
#endif
#ifndef Blt_Pdf_Rectangle_DECLARED
#define Blt_Pdf_Rectangle_DECLARED
/* 207 */
BLT_EXTERN void		Blt_Pdf_Rectangle(Blt_Pdf pdf, int x, int y, int w,
				int h);
#endif
#ifndef Blt_Pdf_Rectangle2_DECLARED
#define Blt_Pdf_Rectangle2_DECLARED
/* 208 */
BLT_EXTERN void		Blt_Pdf_Rectangle2(Blt_Pdf pdf, double x1, double y1,
				double x2, double y2);
#endif
#ifndef Blt_Pdf_SaveFile_DECLARED
#define Blt_Pdf_SaveFile_DECLARED
/* 209 */
BLT_EXTERN int		Blt_Pdf_SaveFile(Tcl_Interp *interp, Blt_Pdf pdf,
				const char *fileName);
#endif
#ifndef Blt_Pdf_SetClientData_DECLARED
#define Blt_Pdf_SetClientData_DECLARED
/* 210 */
BLT_EXTERN void		Blt_Pdf_SetClientData(Blt_Pdf pdf,
				ClientData clientData);
#endif
#ifndef Blt_Pdf_SetPage_DECLARED
#define Blt_Pdf_SetPage_DECLARED
/* 211 */
BLT_EXTERN void		Blt_Pdf_SetPage(Blt_Pdf pdf, Page *pagePtr);
#endif
#ifndef Blt_Pdf_SetPrinting_DECLARED
#define Blt_Pdf_SetPrinting_DECLARED
/* 212 */
BLT_EXTERN void		Blt_Pdf_SetPrinting(Blt_Pdf pdf, int value);
#endif
#ifndef Blt_Pdf_SetStreamFinish_DECLARED
#define Blt_Pdf_SetStreamFinish_DECLARED
/* 213 */
BLT_EXTERN void		Blt_Pdf_SetStreamFinish(Blt_Pdf pdf);
#endif
#ifndef Blt_Pdf_SetStreamStart_DECLARED
#define Blt_Pdf_SetStreamStart_DECLARED
/* 214 */
BLT_EXTERN void		Blt_Pdf_SetStreamStart(Blt_Pdf pdf);
#endif
#ifndef Blt_Pdf_Start_DECLARED
#define Blt_Pdf_Start_DECLARED
/* 215 */
BLT_EXTERN void		Blt_Pdf_Start(Blt_Pdf pdf);
#endif
#ifndef Blt_Pdf_StreamLength_DECLARED
#define Blt_Pdf_StreamLength_DECLARED
/* 216 */
BLT_EXTERN int		Blt_Pdf_StreamLength(Blt_Pdf pdf);
#endif
#ifndef Blt_Pdf_ComputePageLayout_DECLARED
#define Blt_Pdf_ComputePageLayout_DECLARED
/* 217 */
BLT_EXTERN int		Blt_Pdf_ComputePageLayout(Page *pagePtr,
				Tk_Window tkwin, int sw, int sh);
#endif
#ifndef Blt_Pdf_Draw3DRectangle_DECLARED
#define Blt_Pdf_Draw3DRectangle_DECLARED
/* 218 */
BLT_EXTERN void		Blt_Pdf_Draw3DRectangle(Blt_Pdf pdf,
				Tk_3DBorder border, double x, double y,
				int width, int height, int borderWidth,
				int relief);
#endif
#ifndef Blt_Pdf_DrawCircle_DECLARED
#define Blt_Pdf_DrawCircle_DECLARED
/* 219 */
BLT_EXTERN void		Blt_Pdf_DrawCircle(Blt_Pdf pdf, double cx, double cy,
				double r);
#endif
#ifndef Blt_Pdf_DrawLine_DECLARED
#define Blt_Pdf_DrawLine_DECLARED
/* 220 */
BLT_EXTERN void		Blt_Pdf_DrawLine(Blt_Pdf pdf, double x1, double y1,
				double x2, double y2);
#endif
#ifndef Blt_Pdf_DrawOval_DECLARED
#define Blt_Pdf_DrawOval_DECLARED
/* 221 */
BLT_EXTERN void		Blt_Pdf_DrawOval(Blt_Pdf pdf, double cx, double cy,
				double w, double h);
#endif
#ifndef Blt_Pdf_DrawPolyline_DECLARED
#define Blt_Pdf_DrawPolyline_DECLARED
/* 222 */
BLT_EXTERN void		Blt_Pdf_DrawPolyline(Blt_Pdf pdf, int n,
				Point2d *points);
#endif
#ifndef Blt_Pdf_DrawSegments2d_DECLARED
#define Blt_Pdf_DrawSegments2d_DECLARED
/* 223 */
BLT_EXTERN void		Blt_Pdf_DrawSegments2d(Blt_Pdf pdf, int n,
				Segment2d *segments);
#endif
#ifndef Blt_Pdf_DrawText_DECLARED
#define Blt_Pdf_DrawText_DECLARED
/* 224 */
BLT_EXTERN void		Blt_Pdf_DrawText(Blt_Pdf pdf, const char *string,
				TextStyle *attrPtr, double x, double y);
#endif
#ifndef Blt_Pdf_Fill3DRectangle_DECLARED
#define Blt_Pdf_Fill3DRectangle_DECLARED
/* 225 */
BLT_EXTERN void		Blt_Pdf_Fill3DRectangle(Blt_Pdf pdf,
				Tk_3DBorder border, double x, double y,
				int width, int height, int borderWidth,
				int relief);
#endif
#ifndef Blt_Pdf_FillCircle_DECLARED
#define Blt_Pdf_FillCircle_DECLARED
/* 226 */
BLT_EXTERN void		Blt_Pdf_FillCircle(Blt_Pdf pdf, double cx, double cy,
				double r);
#endif
#ifndef Blt_Pdf_FillOval_DECLARED
#define Blt_Pdf_FillOval_DECLARED
/* 227 */
BLT_EXTERN void		Blt_Pdf_FillOval(Blt_Pdf pdf, double cx, double cy,
				double w, double h);
#endif
#ifndef Blt_Pdf_GetImageFlags_DECLARED
#define Blt_Pdf_GetImageFlags_DECLARED
/* 228 */
BLT_EXTERN int		Blt_Pdf_GetImageFlags(Blt_Pdf pdf, Tk_Image tkImage);
#endif
#ifndef Blt_Pdf_GetImageId_DECLARED
#define Blt_Pdf_GetImageId_DECLARED
/* 229 */
BLT_EXTERN int		Blt_Pdf_GetImageId(Blt_Pdf pdf, Tk_Image tkImage);
#endif
#ifndef Blt_Pdf_GetPicture_DECLARED
#define Blt_Pdf_GetPicture_DECLARED
/* 230 */
BLT_EXTERN int		Blt_Pdf_GetPicture(Blt_Pdf pdf, Blt_Picture picture);
#endif
#ifndef Blt_Pdf_GetTkImage_DECLARED
#define Blt_Pdf_GetTkImage_DECLARED
/* 231 */
BLT_EXTERN int		Blt_Pdf_GetTkImage(Blt_Pdf pdf, Tk_Image tkImage);
#endif
#ifndef Blt_Pdf_SetClearBackground_DECLARED
#define Blt_Pdf_SetClearBackground_DECLARED
/* 232 */
BLT_EXTERN void		Blt_Pdf_SetClearBackground(Blt_Pdf pdf);
#endif
#ifndef Blt_Pdf_SetFillColor_DECLARED
#define Blt_Pdf_SetFillColor_DECLARED
/* 233 */
BLT_EXTERN void		Blt_Pdf_SetFillColor(Blt_Pdf pdf, XColor *colorPtr);
#endif
#ifndef Blt_Pdf_SetStipple_DECLARED
#define Blt_Pdf_SetStipple_DECLARED
/* 234 */
BLT_EXTERN void		Blt_Pdf_SetStipple(Blt_Pdf pdf, Display *display,
				Pixmap bitmap, XColor *colorPtr);
#endif
#ifndef Blt_Pdf_SetStrokeColor_DECLARED
#define Blt_Pdf_SetStrokeColor_DECLARED
/* 235 */
BLT_EXTERN void		Blt_Pdf_SetStrokeColor(Blt_Pdf pdf, XColor *colorPtr);
#endif
#ifndef Blt_Pdf_FillPolygon_DECLARED
#define Blt_Pdf_FillPolygon_DECLARED
/* 236 */
BLT_EXTERN void		Blt_Pdf_FillPolygon(Blt_Pdf pdf, int n,
				Point2d *points);
#endif
#ifndef Blt_Pdf_XFillRectangle_DECLARED
#define Blt_Pdf_XFillRectangle_DECLARED
/* 237 */
BLT_EXTERN void		Blt_Pdf_XFillRectangle(Blt_Pdf pdf, double x,
				double y, double w, double h);
#endif
#ifndef Blt_Pdf_XFillRectangles_DECLARED
#define Blt_Pdf_XFillRectangles_DECLARED
/* 238 */
BLT_EXTERN void		Blt_Pdf_XFillRectangles(Blt_Pdf pdf, int n,
				XRectangle *rects);
#endif
#ifndef Blt_Pdf_XSetCapStyle_DECLARED
#define Blt_Pdf_XSetCapStyle_DECLARED
/* 239 */
BLT_EXTERN void		Blt_Pdf_XSetCapStyle(Blt_Pdf pdf, int capStyle);
#endif
#ifndef Blt_Pdf_XSetDashes_DECLARED
#define Blt_Pdf_XSetDashes_DECLARED
/* 240 */
BLT_EXTERN void		Blt_Pdf_XSetDashes(Blt_Pdf pdf,
				Blt_Dashes *dashesPtr);
#endif
#ifndef Blt_Pdf_XSetFont_DECLARED
#define Blt_Pdf_XSetFont_DECLARED
/* 241 */
BLT_EXTERN void		Blt_Pdf_XSetFont(Blt_Pdf pdf, Blt_Font font);
#endif
#ifndef Blt_Pdf_XSetJoinStyle_DECLARED
#define Blt_Pdf_XSetJoinStyle_DECLARED
/* 242 */
BLT_EXTERN void		Blt_Pdf_XSetJoinStyle(Blt_Pdf pdf, int joinStyle);
#endif
#ifndef Blt_Pdf_XSetLineAttributes_DECLARED
#define Blt_Pdf_XSetLineAttributes_DECLARED
/* 243 */
BLT_EXTERN void		Blt_Pdf_XSetLineAttributes(Blt_Pdf pdf,
				XColor *colorPtr, int lineWidth,
				Blt_Dashes *dashesPtr, int capStyle,
				int joinStyle);
#endif
#ifndef Blt_Pdf_XSetLineWidth_DECLARED
#define Blt_Pdf_XSetLineWidth_DECLARED
/* 244 */
BLT_EXTERN void		Blt_Pdf_XSetLineWidth(Blt_Pdf pdf, int lineWidth);
#endif
#ifndef Blt_Ps_Create_DECLARED
#define Blt_Ps_Create_DECLARED
/* 245 */
BLT_EXTERN Blt_Ps	Blt_Ps_Create(Tcl_Interp *interp, Page *pagePtr,
				Blt_DBuffer dbuffer);
#endif
#ifndef Blt_Ps_Free_DECLARED
#define Blt_Ps_Free_DECLARED
/* 246 */
BLT_EXTERN void		Blt_Ps_Free(Blt_Ps ps);
#endif
#ifndef Blt_Ps_GetValue_DECLARED
#define Blt_Ps_GetValue_DECLARED
/* 247 */
BLT_EXTERN const char *	 Blt_Ps_GetValue(Blt_Ps ps, int *lengthPtr);
#endif
#ifndef Blt_Ps_GetDBuffer_DECLARED
#define Blt_Ps_GetDBuffer_DECLARED
/* 248 */
BLT_EXTERN Blt_DBuffer	Blt_Ps_GetDBuffer(Blt_Ps ps);
#endif
#ifndef Blt_Ps_GetScratchBuffer_DECLARED
#define Blt_Ps_GetScratchBuffer_DECLARED
/* 249 */
BLT_EXTERN char *	Blt_Ps_GetScratchBuffer(Blt_Ps ps);
#endif
#ifndef Blt_Ps_SetInterp_DECLARED
#define Blt_Ps_SetInterp_DECLARED
/* 250 */
BLT_EXTERN void		Blt_Ps_SetInterp(Blt_Ps ps, Tcl_Interp *interp);
#endif
#ifndef Blt_Ps_Append_DECLARED
#define Blt_Ps_Append_DECLARED
/* 251 */
BLT_EXTERN void		Blt_Ps_Append(Blt_Ps ps, const char *string);
#endif
#ifndef Blt_Ps_AppendBytes_DECLARED
#define Blt_Ps_AppendBytes_DECLARED
/* 252 */
BLT_EXTERN void		Blt_Ps_AppendBytes(Blt_Ps ps, const char *string,
				int numBytes);
#endif
#ifndef Blt_Ps_VarAppend_DECLARED
#define Blt_Ps_VarAppend_DECLARED
/* 253 */
BLT_EXTERN void		Blt_Ps_VarAppend(Blt_Ps ps, ...);
#endif
#ifndef Blt_Ps_Format_DECLARED
#define Blt_Ps_Format_DECLARED
/* 254 */
BLT_EXTERN void		Blt_Ps_Format(Blt_Ps ps, const char *fmt, ...);
#endif
#ifndef Blt_Ps_SetClearBackground_DECLARED
#define Blt_Ps_SetClearBackground_DECLARED
/* 255 */
BLT_EXTERN void		Blt_Ps_SetClearBackground(Blt_Ps ps);
#endif
#ifndef Blt_Ps_IncludeFile_DECLARED
#define Blt_Ps_IncludeFile_DECLARED
/* 256 */
BLT_EXTERN int		Blt_Ps_IncludeFile(Tcl_Interp *interp, Blt_Ps ps,
				const char *fileName);
#endif
#ifndef Blt_Ps_ComputeBoundingBox_DECLARED
#define Blt_Ps_ComputeBoundingBox_DECLARED
/* 257 */
BLT_EXTERN int		Blt_Ps_ComputeBoundingBox(Page *pagePtr,
				Tk_Window tkwin, int w, int h);
#endif
#ifndef Blt_Ps_DrawPicture_DECLARED
#define Blt_Ps_DrawPicture_DECLARED
/* 258 */
BLT_EXTERN void		Blt_Ps_DrawPicture(Blt_Ps ps, Blt_Picture picture);
#endif
#ifndef Blt_Ps_Rectangle_DECLARED
#define Blt_Ps_Rectangle_DECLARED
/* 259 */
BLT_EXTERN void		Blt_Ps_Rectangle(Blt_Ps ps, double x, double y,
				double w, double h);
#endif
#ifndef Blt_Ps_Rectangle2_DECLARED
#define Blt_Ps_Rectangle2_DECLARED
/* 260 */
BLT_EXTERN void		Blt_Ps_Rectangle2(Blt_Ps ps, double x1, double y1,
				double x2, double y2);
#endif
#ifndef Blt_Ps_SaveFile_DECLARED
#define Blt_Ps_SaveFile_DECLARED
/* 261 */
BLT_EXTERN int		Blt_Ps_SaveFile(Tcl_Interp *interp, Blt_Ps ps,
				const char *fileName);
#endif
#ifndef Blt_Ps_PixelToPostScript_DECLARED
#define Blt_Ps_PixelToPostScript_DECLARED
/* 262 */
BLT_EXTERN void		Blt_Ps_PixelToPostScript(Blt_Ps ps,
				unsigned int pixel);
#endif
#ifndef Blt_Ps_GetClientData_DECLARED
#define Blt_Ps_GetClientData_DECLARED
/* 263 */
BLT_EXTERN ClientData	Blt_Ps_GetClientData(Blt_Ps ps);
#endif
#ifndef Blt_Ps_SetClientData_DECLARED
#define Blt_Ps_SetClientData_DECLARED
/* 264 */
BLT_EXTERN void		Blt_Ps_SetClientData(Blt_Ps ps,
				ClientData clientData);
#endif
#ifndef Blt_Ps_XSetLineWidth_DECLARED
#define Blt_Ps_XSetLineWidth_DECLARED
/* 265 */
BLT_EXTERN void		Blt_Ps_XSetLineWidth(Blt_Ps ps, int lineWidth);
#endif
#ifndef Blt_Ps_XSetBackground_DECLARED
#define Blt_Ps_XSetBackground_DECLARED
/* 266 */
BLT_EXTERN void		Blt_Ps_XSetBackground(Blt_Ps ps, XColor *colorPtr);
#endif
#ifndef Blt_Ps_XSetBitmapData_DECLARED
#define Blt_Ps_XSetBitmapData_DECLARED
/* 267 */
BLT_EXTERN void		Blt_Ps_XSetBitmapData(Blt_Ps ps, Display *display,
				Pixmap bitmap, int width, int height);
#endif
#ifndef Blt_Ps_XSetForeground_DECLARED
#define Blt_Ps_XSetForeground_DECLARED
/* 268 */
BLT_EXTERN void		Blt_Ps_XSetForeground(Blt_Ps ps, XColor *colorPtr);
#endif
#ifndef Blt_Ps_XSetFont_DECLARED
#define Blt_Ps_XSetFont_DECLARED
/* 269 */
BLT_EXTERN void		Blt_Ps_XSetFont(Blt_Ps ps, Blt_Font font);
#endif
#ifndef Blt_Ps_XSetDashes_DECLARED
#define Blt_Ps_XSetDashes_DECLARED
/* 270 */
BLT_EXTERN void		Blt_Ps_XSetDashes(Blt_Ps ps, Blt_Dashes *dashesPtr);
#endif
#ifndef Blt_Ps_XSetLineAttributes_DECLARED
#define Blt_Ps_XSetLineAttributes_DECLARED
/* 271 */
BLT_EXTERN void		Blt_Ps_XSetLineAttributes(Blt_Ps ps,
				XColor *colorPtr, int lineWidth,
				Blt_Dashes *dashesPtr, int capStyle,
				int joinStyle);
#endif
#ifndef Blt_Ps_StippleFill_DECLARED
#define Blt_Ps_StippleFill_DECLARED
/* 272 */
BLT_EXTERN void		Blt_Ps_StippleFill(Blt_Ps ps, Display *display,
				Pixmap bitmap);
#endif
#ifndef Blt_Ps_Polyline_DECLARED
#define Blt_Ps_Polyline_DECLARED
/* 273 */
BLT_EXTERN void		Blt_Ps_Polyline(Blt_Ps ps, int n, Point2d *points);
#endif
#ifndef Blt_Ps_XDrawLines_DECLARED
#define Blt_Ps_XDrawLines_DECLARED
/* 274 */
BLT_EXTERN void		Blt_Ps_XDrawLines(Blt_Ps ps, int n, XPoint *points);
#endif
#ifndef Blt_Ps_XDrawSegments_DECLARED
#define Blt_Ps_XDrawSegments_DECLARED
/* 275 */
BLT_EXTERN void		Blt_Ps_XDrawSegments(Blt_Ps ps, int n,
				XSegment *segments);
#endif
#ifndef Blt_Ps_DrawPolyline_DECLARED
#define Blt_Ps_DrawPolyline_DECLARED
/* 276 */
BLT_EXTERN void		Blt_Ps_DrawPolyline(Blt_Ps ps, int n,
				Point2d *points);
#endif
#ifndef Blt_Ps_DrawCircle_DECLARED
#define Blt_Ps_DrawCircle_DECLARED
/* 277 */
BLT_EXTERN void		Blt_Ps_DrawCircle(Blt_Ps ps, double x, double y,
				double r);
#endif
#ifndef Blt_Ps_DrawOval_DECLARED
#define Blt_Ps_DrawOval_DECLARED
/* 278 */
BLT_EXTERN void		Blt_Ps_DrawOval(Blt_Ps ps, double x, double y,
				double w, double h);
#endif
#ifndef Blt_Ps_DrawSegments2d_DECLARED
#define Blt_Ps_DrawSegments2d_DECLARED
/* 279 */
BLT_EXTERN void		Blt_Ps_DrawSegments2d(Blt_Ps ps, int n,
				Segment2d *segments);
#endif
#ifndef Blt_Ps_Draw3DRectangle_DECLARED
#define Blt_Ps_Draw3DRectangle_DECLARED
/* 280 */
BLT_EXTERN void		Blt_Ps_Draw3DRectangle(Blt_Ps ps, Tk_3DBorder border,
				double x, double y, double w, double h,
				int borderWidth, int relief);
#endif
#ifndef Blt_Ps_Fill3DRectangle_DECLARED
#define Blt_Ps_Fill3DRectangle_DECLARED
/* 281 */
BLT_EXTERN void		Blt_Ps_Fill3DRectangle(Blt_Ps ps, Tk_3DBorder border,
				double x, double y, double w, double h,
				int borderWidth, int relief);
#endif
#ifndef Blt_Ps_FillRectangle_DECLARED
#define Blt_Ps_FillRectangle_DECLARED
/* 282 */
BLT_EXTERN void		Blt_Ps_FillRectangle(Blt_Ps ps, double x, double y,
				double w, double h);
#endif
#ifndef Blt_Ps_XFillRectangles_DECLARED
#define Blt_Ps_XFillRectangles_DECLARED
/* 283 */
BLT_EXTERN void		Blt_Ps_XFillRectangles(Blt_Ps ps, int n,
				XRectangle *rects);
#endif
#ifndef Blt_Ps_FillPolygon_DECLARED
#define Blt_Ps_FillPolygon_DECLARED
/* 284 */
BLT_EXTERN void		Blt_Ps_FillPolygon(Blt_Ps ps, int n, Point2d *points);
#endif
#ifndef Blt_Ps_DrawPhoto_DECLARED
#define Blt_Ps_DrawPhoto_DECLARED
/* 285 */
BLT_EXTERN void		Blt_Ps_DrawPhoto(Blt_Ps ps,
				Tk_PhotoHandle photoToken, double x,
				double y);
#endif
#ifndef Blt_Ps_XDrawWindow_DECLARED
#define Blt_Ps_XDrawWindow_DECLARED
/* 286 */
BLT_EXTERN void		Blt_Ps_XDrawWindow(Blt_Ps ps, Tk_Window tkwin,
				double x, double y);
#endif
#ifndef Blt_Ps_DrawText_DECLARED
#define Blt_Ps_DrawText_DECLARED
/* 287 */
BLT_EXTERN void		Blt_Ps_DrawText(Blt_Ps ps, const char *string,
				TextStyle *attrPtr, double x, double y);
#endif
#ifndef Blt_Ps_DrawBitmap_DECLARED
#define Blt_Ps_DrawBitmap_DECLARED
/* 288 */
BLT_EXTERN void		Blt_Ps_DrawBitmap(Blt_Ps ps, Blt_Picture picture);
#endif
#ifndef Blt_Ps_XSetCapStyle_DECLARED
#define Blt_Ps_XSetCapStyle_DECLARED
/* 289 */
BLT_EXTERN void		Blt_Ps_XSetCapStyle(Blt_Ps ps, int capStyle);
#endif
#ifndef Blt_Ps_XSetJoinStyle_DECLARED
#define Blt_Ps_XSetJoinStyle_DECLARED
/* 290 */
BLT_EXTERN void		Blt_Ps_XSetJoinStyle(Blt_Ps ps, int joinStyle);
#endif
#ifndef Blt_Ps_PolylineFromXPoints_DECLARED
#define Blt_Ps_PolylineFromXPoints_DECLARED
/* 291 */
BLT_EXTERN void		Blt_Ps_PolylineFromXPoints(Blt_Ps ps, int n,
				XPoint *points);
#endif
#ifndef Blt_Ps_Polygon_DECLARED
#define Blt_Ps_Polygon_DECLARED
/* 292 */
BLT_EXTERN void		Blt_Ps_Polygon(Blt_Ps ps, Point2d *points,
				int numPoints);
#endif
#ifndef Blt_Ps_SetPrinting_DECLARED
#define Blt_Ps_SetPrinting_DECLARED
/* 293 */
BLT_EXTERN void		Blt_Ps_SetPrinting(Blt_Ps ps, int value);
#endif
#ifndef Blt_Ps_TextString_DECLARED
#define Blt_Ps_TextString_DECLARED
/* 294 */
BLT_EXTERN void		Blt_Ps_TextString(Blt_Ps ps, const char *string,
				int numBytes);
#endif
#ifndef Blt_Ps_GetString_DECLARED
#define Blt_Ps_GetString_DECLARED
/* 295 */
BLT_EXTERN const char *	 Blt_Ps_GetString(Blt_Ps ps);
#endif
#ifndef Blt_Ps_SetStrokeColor_DECLARED
#define Blt_Ps_SetStrokeColor_DECLARED
/* 296 */
BLT_EXTERN void		Blt_Ps_SetStrokeColor(Blt_Ps ps, XColor *colorPtr);
#endif
#ifndef Blt_Ps_SetFillColor_DECLARED
#define Blt_Ps_SetFillColor_DECLARED
/* 297 */
BLT_EXTERN void		Blt_Ps_SetFillColor(Blt_Ps ps, XColor *colorPtr);
#endif
#ifndef Blt_GetStyledText_DECLARED
#define Blt_GetStyledText_DECLARED
/* 298 */
BLT_EXTERN Blt_StyledText Blt_GetStyledText(Tcl_Interp *interp,
				Tk_Window tkwin, const char *name,
				Blt_StyledTextChangedProc proc,
				ClientData clientData);
#endif
#ifndef Blt_DrawStyledText_DECLARED
#define Blt_DrawStyledText_DECLARED
/* 299 */
BLT_EXTERN void		Blt_DrawStyledText(Tk_Window tkwin,
				Drawable drawable, Blt_StyledText text,
				int x, int y, Blt_TextStyle *tsPtr);
#endif
#ifndef Blt_FreeStyledText_DECLARED
#define Blt_FreeStyledText_DECLARED
/* 300 */
BLT_EXTERN void		Blt_FreeStyledText(Blt_StyledText text);
#endif
#ifndef Blt_LayoutStyledText_DECLARED
#define Blt_LayoutStyledText_DECLARED
/* 301 */
BLT_EXTERN void		Blt_LayoutStyledText(Blt_StyledText text,
				Blt_TextStyle *tsPtr, int *widthPtr,
				int *heightPtr);
#endif
#ifndef Blt_GetStyledTextExtents_DECLARED
#define Blt_GetStyledTextExtents_DECLARED
/* 302 */
BLT_EXTERN void		Blt_GetStyledTextExtents(Blt_StyledText text,
				Blt_TextStyle *tsPtr, int *widthPtr,
				int *heightPtr);
#endif
#ifndef Blt_IsStyledText_DECLARED
#define Blt_IsStyledText_DECLARED
/* 303 */
BLT_EXTERN int		Blt_IsStyledText(Tcl_Interp *interp,
				const char *name);
#endif
#ifndef Blt_NameOfStyledText_DECLARED
#define Blt_NameOfStyledText_DECLARED
/* 304 */
BLT_EXTERN const char *	 Blt_NameOfStyledText(Blt_StyledText text);
#endif
#ifndef Blt_Svg_SetInterpResult_DECLARED
#define Blt_Svg_SetInterpResult_DECLARED
/* 305 */
BLT_EXTERN void		Blt_Svg_SetInterpResult(Blt_Svg svg,
				Tcl_Interp *interp);
#endif
#ifndef Blt_Svg_NextId_DECLARED
#define Blt_Svg_NextId_DECLARED
/* 306 */
BLT_EXTERN int		Blt_Svg_NextId(Blt_Svg svg);
#endif
#ifndef Blt_Svg_ClipRectangle_DECLARED
#define Blt_Svg_ClipRectangle_DECLARED
/* 307 */
BLT_EXTERN void		Blt_Svg_ClipRectangle(Blt_Svg svg,
				const char *clipId, double x, double y,
				double w, double h);
#endif
#ifndef Blt_Svg_Polygon_DECLARED
#define Blt_Svg_Polygon_DECLARED
/* 308 */
BLT_EXTERN void		Blt_Svg_Polygon(Blt_Svg svg, int n, Point2d *points);
#endif
#ifndef Blt_Svg_Circle_DECLARED
#define Blt_Svg_Circle_DECLARED
/* 309 */
BLT_EXTERN void		Blt_Svg_Circle(Blt_Svg svg, double x, double y,
				double r);
#endif
#ifndef Blt_Svg_Oval_DECLARED
#define Blt_Svg_Oval_DECLARED
/* 310 */
BLT_EXTERN void		Blt_Svg_Oval(Blt_Svg svg, double x, double y,
				double w, double h);
#endif
#ifndef Blt_Svg_Line_DECLARED
#define Blt_Svg_Line_DECLARED
/* 311 */
BLT_EXTERN void		Blt_Svg_Line(Blt_Svg svg, double x1, double y1,
				double x2, double y2);
#endif
#ifndef Blt_Svg_Rectangle_DECLARED
#define Blt_Svg_Rectangle_DECLARED
/* 312 */
BLT_EXTERN void		Blt_Svg_Rectangle(Blt_Svg svg, double x, double y,
				double w, double h);
#endif
#ifndef Blt_Svg_RectangleUsingCorners_DECLARED
#define Blt_Svg_RectangleUsingCorners_DECLARED
/* 313 */
BLT_EXTERN void		Blt_Svg_RectangleUsingCorners(Blt_Svg svg, double x1,
				double y1, double x2, double y2);
#endif
#ifndef Blt_Svg_Create_DECLARED
#define Blt_Svg_Create_DECLARED
/* 314 */
BLT_EXTERN Blt_Svg	Blt_Svg_Create(Tcl_Interp *interp, SvgPage *pagePtr);
#endif
#ifndef Blt_Svg_SetPage_DECLARED
#define Blt_Svg_SetPage_DECLARED
/* 315 */
BLT_EXTERN void		Blt_Svg_SetPage(Blt_Svg svg, SvgPage *pagePtr);
#endif
#ifndef Blt_Svg_Destroy_DECLARED
#define Blt_Svg_Destroy_DECLARED
/* 316 */
BLT_EXTERN void		Blt_Svg_Destroy(Blt_Svg svg);
#endif
#ifndef Blt_Svg_GetValue_DECLARED
#define Blt_Svg_GetValue_DECLARED
/* 317 */
BLT_EXTERN const char *	 Blt_Svg_GetValue(Blt_Svg svg, int *lengthPtr);
#endif
#ifndef Blt_Svg_Append_DECLARED
#define Blt_Svg_Append_DECLARED
/* 318 */
BLT_EXTERN void		Blt_Svg_Append(Blt_Svg svg, const char *string);
#endif
#ifndef Blt_Svg_AppendBytes_DECLARED
#define Blt_Svg_AppendBytes_DECLARED
/* 319 */
BLT_EXTERN void		Blt_Svg_AppendBytes(Blt_Svg svg, const char *string,
				int numBytes);
#endif
#ifndef Blt_Svg_Format_DECLARED
#define Blt_Svg_Format_DECLARED
/* 320 */
BLT_EXTERN void		Blt_Svg_Format(Blt_Svg svg, const char *fmt, ...);
#endif
#ifndef Blt_Svg_DrawPicture_DECLARED
#define Blt_Svg_DrawPicture_DECLARED
/* 321 */
BLT_EXTERN void		Blt_Svg_DrawPicture(Blt_Svg svg, Blt_Picture picture);
#endif
#ifndef Blt_Svg_GetClientData_DECLARED
#define Blt_Svg_GetClientData_DECLARED
/* 322 */
BLT_EXTERN ClientData	Blt_Svg_GetClientData(Blt_Svg svg);
#endif
#ifndef Blt_Svg_SetClientData_DECLARED
#define Blt_Svg_SetClientData_DECLARED
/* 323 */
BLT_EXTERN void		Blt_Svg_SetClientData(Blt_Svg svg,
				ClientData clientData);
#endif
#ifndef Blt_Svg_AttributeAppend_DECLARED
#define Blt_Svg_AttributeAppend_DECLARED
/* 324 */
BLT_EXTERN void		Blt_Svg_AttributeAppend(Blt_Svg svg,
				const char *string);
#endif
#ifndef Blt_Svg_FormatAttribute_DECLARED
#define Blt_Svg_FormatAttribute_DECLARED
/* 325 */
BLT_EXTERN void		Blt_Svg_FormatAttribute(Blt_Svg svg, const char *fmt, ...);
#endif
#ifndef Blt_Svg_GetAttributes_DECLARED
#define Blt_Svg_GetAttributes_DECLARED
/* 326 */
BLT_EXTERN const char *	 Blt_Svg_GetAttributes(Blt_Svg svg);
#endif
#ifndef Blt_Svg_ResetAttributes_DECLARED
#define Blt_Svg_ResetAttributes_DECLARED
/* 327 */
BLT_EXTERN void		Blt_Svg_ResetAttributes(Blt_Svg svg);
#endif
#ifndef Blt_Svg_SetLineWidth_DECLARED
#define Blt_Svg_SetLineWidth_DECLARED
/* 328 */
BLT_EXTERN void		Blt_Svg_SetLineWidth(Blt_Svg svg, double lineWidth);
#endif
#ifndef Blt_Svg_SetDashes_DECLARED
#define Blt_Svg_SetDashes_DECLARED
/* 329 */
BLT_EXTERN void		Blt_Svg_SetDashes(Blt_Svg svg, int dash);
#endif
#ifndef Blt_Svg_XSetLineWidth_DECLARED
#define Blt_Svg_XSetLineWidth_DECLARED
/* 330 */
BLT_EXTERN void		Blt_Svg_XSetLineWidth(Blt_Svg svg, int lineWidth);
#endif
#ifndef Blt_Svg_XSetBackground_DECLARED
#define Blt_Svg_XSetBackground_DECLARED
/* 331 */
BLT_EXTERN void		Blt_Svg_XSetBackground(Blt_Svg svg, XColor *colorPtr);
#endif
#ifndef Blt_Svg_XSetBitmapData_DECLARED
#define Blt_Svg_XSetBitmapData_DECLARED
/* 332 */
BLT_EXTERN void		Blt_Svg_XSetBitmapData(Blt_Svg svg, Display *display,
				Pixmap bitmap, int width, int height);
#endif
#ifndef Blt_Svg_XSetForeground_DECLARED
#define Blt_Svg_XSetForeground_DECLARED
/* 333 */
BLT_EXTERN void		Blt_Svg_XSetForeground(Blt_Svg svg, XColor *colorPtr);
#endif
#ifndef Blt_Svg_XSetFont_DECLARED
#define Blt_Svg_XSetFont_DECLARED
/* 334 */
BLT_EXTERN void		Blt_Svg_XSetFont(Blt_Svg svg, Blt_Font font);
#endif
#ifndef Blt_Svg_XSetDashes_DECLARED
#define Blt_Svg_XSetDashes_DECLARED
/* 335 */
BLT_EXTERN void		Blt_Svg_XSetDashes(Blt_Svg svg,
				Blt_Dashes *dashesPtr);
#endif
#ifndef Blt_Svg_XSetLineAttributes_DECLARED
#define Blt_Svg_XSetLineAttributes_DECLARED
/* 336 */
BLT_EXTERN void		Blt_Svg_XSetLineAttributes(Blt_Svg svg,
				XColor *colorPtr, int lineWidth,
				Blt_Dashes *dashesPtr, int casvgtyle,
				int joinStyle);
#endif
#ifndef Blt_Svg_SetStipple_DECLARED
#define Blt_Svg_SetStipple_DECLARED
/* 337 */
BLT_EXTERN void		Blt_Svg_SetStipple(Blt_Svg svg, Display *display,
				Pixmap bitmap, double x, double y, double w,
				double h);
#endif
#ifndef Blt_Svg_Polyline_DECLARED
#define Blt_Svg_Polyline_DECLARED
/* 338 */
BLT_EXTERN void		Blt_Svg_Polyline(Blt_Svg svg, int n, Point2d *points);
#endif
#ifndef Blt_Svg_DrawSegments2d_DECLARED
#define Blt_Svg_DrawSegments2d_DECLARED
/* 339 */
BLT_EXTERN void		Blt_Svg_DrawSegments2d(Blt_Svg svg, int n,
				Segment2d *segments);
#endif
#ifndef Blt_Svg_Draw3DRectangle_DECLARED
#define Blt_Svg_Draw3DRectangle_DECLARED
/* 340 */
BLT_EXTERN void		Blt_Svg_Draw3DRectangle(Blt_Svg svg,
				Tk_3DBorder border, double x, double y,
				double w, double h, int borderWidth,
				int relief);
#endif
#ifndef Blt_Svg_Fill3DRectangle_DECLARED
#define Blt_Svg_Fill3DRectangle_DECLARED
/* 341 */
BLT_EXTERN void		Blt_Svg_Fill3DRectangle(Blt_Svg svg,
				Tk_3DBorder border, double x, double y,
				double w, double h, int borderWidth,
				int relief);
#endif
#ifndef Blt_Svg_XFillRectangles_DECLARED
#define Blt_Svg_XFillRectangles_DECLARED
/* 342 */
BLT_EXTERN void		Blt_Svg_XFillRectangles(Blt_Svg svg, int n,
				XRectangle *rects);
#endif
#ifndef Blt_Svg_DrawText_DECLARED
#define Blt_Svg_DrawText_DECLARED
/* 343 */
BLT_EXTERN void		Blt_Svg_DrawText(Blt_Svg svg, const char *string,
				TextStyle *attrPtr, double x, double y);
#endif
#ifndef Blt_Svg_XSetCapStyle_DECLARED
#define Blt_Svg_XSetCapStyle_DECLARED
/* 344 */
BLT_EXTERN void		Blt_Svg_XSetCapStyle(Blt_Svg svg, int capStyle);
#endif
#ifndef Blt_Svg_XSetJoinStyle_DECLARED
#define Blt_Svg_XSetJoinStyle_DECLARED
/* 345 */
BLT_EXTERN void		Blt_Svg_XSetJoinStyle(Blt_Svg svg, int joinStyle);
#endif
#ifndef Blt_Svg_SetStrokeColor_DECLARED
#define Blt_Svg_SetStrokeColor_DECLARED
/* 346 */
BLT_EXTERN void		Blt_Svg_SetStrokeColor(Blt_Svg svg, XColor *colorPtr);
#endif
#ifndef Blt_Svg_SetFillColor_DECLARED
#define Blt_Svg_SetFillColor_DECLARED
/* 347 */
BLT_EXTERN void		Blt_Svg_SetFillColor(Blt_Svg svg, XColor *colorPtr);
#endif
#ifndef Blt_Svg_PixelToSvg_DECLARED
#define Blt_Svg_PixelToSvg_DECLARED
/* 348 */
BLT_EXTERN const char *	 Blt_Svg_PixelToSvg(Blt_Svg svg, Blt_Pixel *p);
#endif
#ifndef Blt_Svg_XFillRectangle_DECLARED
#define Blt_Svg_XFillRectangle_DECLARED
/* 349 */
BLT_EXTERN void		Blt_Svg_XFillRectangle(Blt_Svg svg, int x, int y,
				int w, int h);
#endif
#ifndef Blt_Svg_XDrawRectangle_DECLARED
#define Blt_Svg_XDrawRectangle_DECLARED
/* 350 */
BLT_EXTERN void		Blt_Svg_XDrawRectangle(Blt_Svg svg, int x, int y,
				int w, int h);
#endif
#ifndef Blt_SetDashes_DECLARED
#define Blt_SetDashes_DECLARED
/* 351 */
BLT_EXTERN void		Blt_SetDashes(Display *display, GC gc,
				Blt_Dashes *dashesPtr);
#endif
#ifndef Blt_ResetLimits_DECLARED
#define Blt_ResetLimits_DECLARED
/* 352 */
BLT_EXTERN void		Blt_ResetLimits(Blt_Limits *limitsPtr);
#endif
#ifndef Blt_GetLimitsFromObj_DECLARED
#define Blt_GetLimitsFromObj_DECLARED
/* 353 */
BLT_EXTERN int		Blt_GetLimitsFromObj(Tcl_Interp *interp,
				Tk_Window tkwin, Tcl_Obj *objPtr,
				Blt_Limits *limitsPtr);
#endif
#ifndef Blt_ConfigureInfoFromObj_DECLARED
#define Blt_ConfigureInfoFromObj_DECLARED
/* 354 */
BLT_EXTERN int		Blt_ConfigureInfoFromObj(Tcl_Interp *interp,
				Tk_Window tkwin, Blt_ConfigSpec *specs,
				char *widgRec, Tcl_Obj *objPtr, int flags);
#endif
#ifndef Blt_ConfigureValueFromObj_DECLARED
#define Blt_ConfigureValueFromObj_DECLARED
/* 355 */
BLT_EXTERN int		Blt_ConfigureValueFromObj(Tcl_Interp *interp,
				Tk_Window tkwin, Blt_ConfigSpec *specs,
				char *widgRec, Tcl_Obj *objPtr, int flags);
#endif
#ifndef Blt_ConfigureWidgetFromObj_DECLARED
#define Blt_ConfigureWidgetFromObj_DECLARED
/* 356 */
BLT_EXTERN int		Blt_ConfigureWidgetFromObj(Tcl_Interp *interp,
				Tk_Window tkwin, Blt_ConfigSpec *specs,
				int objc, Tcl_Obj *const *objv,
				char *widgRec, int flags);
#endif
#ifndef Blt_ConfigureComponentFromObj_DECLARED
#define Blt_ConfigureComponentFromObj_DECLARED
/* 357 */
BLT_EXTERN int		Blt_ConfigureComponentFromObj(Tcl_Interp *interp,
				Tk_Window tkwin, const char *name,
				const char *className, Blt_ConfigSpec *specs,
				int objc, Tcl_Obj *const *objv,
				char *widgRec, int flags);
#endif
#ifndef Blt_ConfigModified_DECLARED
#define Blt_ConfigModified_DECLARED
/* 358 */
BLT_EXTERN int		Blt_ConfigModified(Blt_ConfigSpec *specs, ...);
#endif
#ifndef Blt_FreeOptions_DECLARED
#define Blt_FreeOptions_DECLARED
/* 359 */
BLT_EXTERN void		Blt_FreeOptions(Blt_ConfigSpec *specs, char *widgRec,
				Display *display, int needFlags);
#endif
#ifndef Blt_ObjIsOption_DECLARED
#define Blt_ObjIsOption_DECLARED
/* 360 */
BLT_EXTERN int		Blt_ObjIsOption(Blt_ConfigSpec *specs,
				Tcl_Obj *objPtr, int flags);
#endif
#ifndef Blt_GetPixelsFromObj_DECLARED
#define Blt_GetPixelsFromObj_DECLARED
/* 361 */
BLT_EXTERN int		Blt_GetPixelsFromObj(Tcl_Interp *interp,
				Tk_Window tkwin, Tcl_Obj *objPtr,
				double *valuePtr);
#endif
#ifndef Blt_GetIntegerPixelsFromObj_DECLARED
#define Blt_GetIntegerPixelsFromObj_DECLARED
/* 362 */
BLT_EXTERN int		Blt_GetIntegerPixelsFromObj(Tcl_Interp *interp,
				Tk_Window tkwin, Tcl_Obj *objPtr, int flags,
				int *valuePtr);
#endif
#ifndef Blt_GetDoublePixelsFromObj_DECLARED
#define Blt_GetDoublePixelsFromObj_DECLARED
/* 363 */
BLT_EXTERN int		Blt_GetDoublePixelsFromObj(Tcl_Interp *interp,
				Tk_Window tkwin, Tcl_Obj *objPtr, int flags,
				double *valuePtr);
#endif
#ifndef Blt_GetPadFromObj_DECLARED
#define Blt_GetPadFromObj_DECLARED
/* 364 */
BLT_EXTERN int		Blt_GetPadFromObj(Tcl_Interp *interp,
				Tk_Window tkwin, Tcl_Obj *objPtr,
				Blt_Pad *padPtr);
#endif
#ifndef Blt_GetDashesFromObj_DECLARED
#define Blt_GetDashesFromObj_DECLARED
/* 365 */
BLT_EXTERN int		Blt_GetDashesFromObj(Tcl_Interp *interp,
				Tcl_Obj *objPtr, Blt_Dashes *dashesPtr);
#endif

typedef struct BltTkIntProcs {
    int magic;
    struct BltTkIntStubHooks *hooks;

    void *reserved0;
    void (*blt_Draw3DRectangle) (Tk_Window tkwin, Drawable drawable, Tk_3DBorder border, int x, int y, int width, int height, int borderWidth, int relief); /* 1 */
    void (*blt_Fill3DRectangle) (Tk_Window tkwin, Drawable drawable, Tk_3DBorder border, int x, int y, int width, int height, int borderWidth, int relief); /* 2 */
    int (*blt_AdjustViewport) (int offset, int worldSize, int windowSize, int scrollUnits, int scrollMode); /* 3 */
    int (*blt_GetScrollInfoFromObj) (Tcl_Interp *interp, int objc, Tcl_Obj *const *objv, int *offsetPtr, int worldSize, int windowSize, int scrollUnits, int scrollMode); /* 4 */
    void (*blt_UpdateScrollbar) (Tcl_Interp *interp, Tcl_Obj *scrollCmdObjPtr, int first, int last, int width); /* 5 */
    GC (*blt_GetPrivateGC) (Tk_Window tkwin, unsigned long gcMask, XGCValues *valuePtr); /* 6 */
    GC (*blt_GetPrivateGCFromDrawable) (Display *display, Drawable drawable, unsigned long gcMask, XGCValues *valuePtr); /* 7 */
    void (*blt_FreePrivateGC) (Display *display, GC gc); /* 8 */
    int (*blt_GetWindowFromObj) (Tcl_Interp *interp, Tcl_Obj *objPtr, Window *windowPtr); /* 9 */
    const char * (*blt_GetWindowName) (Display *display, Window window); /* 10 */
    Blt_Chain (*blt_GetChildrenFromWindow) (Display *display, Window window); /* 11 */
    Window (*blt_GetParentWindow) (Display *display, Window window); /* 12 */
    Tk_Uid (*blt_GetNameUid) (Tk_Window tkwin); /* 13 */
    void (*blt_SetNameUid) (Tk_Window tkwin, const char *name); /* 14 */
    Tk_Window (*blt_FindChild) (Tk_Window parent, char *name); /* 15 */
    Tk_Window (*blt_FirstChild) (Tk_Window parent); /* 16 */
    Tk_Window (*blt_NextChild) (Tk_Window tkwin); /* 17 */
    void (*blt_RelinkWindow) (Tk_Window tkwin, Tk_Window newParent, int x, int y); /* 18 */
    Tk_Window (*blt_Toplevel) (Tk_Window tkwin); /* 19 */
    int (*blt_GetPixels) (Tcl_Interp *interp, Tk_Window tkwin, const char *string, int check, int *valuePtr); /* 20 */
    int (*blt_GetXY) (Tcl_Interp *interp, Tk_Window tkwin, const char *string, int *xPtr, int *yPtr); /* 21 */
    void (*blt_DrawArrowOld) (Display *display, Drawable drawable, GC gc, int x, int y, int w, int h, int borderWidth, int orientation); /* 22 */
    void (*blt_DrawArrow) (Display *display, Drawable drawable, XColor *color, int x, int y, int w, int h, int borderWidth, int orientation); /* 23 */
    void (*blt_MakeTransparentWindowExist) (Tk_Window tkwin, Window parent, int isBusy); /* 24 */
    void (*blt_TranslateAnchor) (int x, int y, int width, int height, Tk_Anchor anchor, int *transXPtr, int *transYPtr); /* 25 */
    Point2d (*blt_AnchorPoint) (double x, double y, double width, double height, Tk_Anchor anchor); /* 26 */
    long (*blt_MaxRequestSize) (Display *display, size_t elemSize); /* 27 */
    Window (*blt_GetWindowId) (Tk_Window tkwin); /* 28 */
    void (*blt_InitXRandrConfig) (Tcl_Interp *interp); /* 29 */
    void (*blt_SizeOfScreen) (Tk_Window tkwin, int *widthPtr, int *heightPtr); /* 30 */
    int (*blt_RootX) (Tk_Window tkwin); /* 31 */
    int (*blt_RootY) (Tk_Window tkwin); /* 32 */
    void (*blt_RootCoordinates) (Tk_Window tkwin, int x, int y, int *rootXPtr, int *rootYPtr); /* 33 */
    void (*blt_MapToplevelWindow) (Tk_Window tkwin); /* 34 */
    void (*blt_UnmapToplevelWindow) (Tk_Window tkwin); /* 35 */
    void (*blt_RaiseToplevelWindow) (Tk_Window tkwin); /* 36 */
    void (*blt_LowerToplevelWindow) (Tk_Window tkwin); /* 37 */
    void (*blt_ResizeToplevelWindow) (Tk_Window tkwin, int w, int h); /* 38 */
    void (*blt_MoveToplevelWindow) (Tk_Window tkwin, int x, int y); /* 39 */
    void (*blt_MoveResizeToplevelWindow) (Tk_Window tkwin, int x, int y, int w, int h); /* 40 */
    int (*blt_GetWindowExtents) (Display *display, Window window, int *xPtr, int *yPtr, int *widthPtr, int *heightPtr); /* 41 */
    ClientData (*blt_GetWindowInstanceData) (Tk_Window tkwin); /* 42 */
    void (*blt_SetWindowInstanceData) (Tk_Window tkwin, ClientData instanceData); /* 43 */
    void (*blt_DeleteWindowInstanceData) (Tk_Window tkwin); /* 44 */
    int (*blt_ReparentWindow) (Display *display, Window window, Window newParent, int x, int y); /* 45 */
    Blt_DrawableAttributes * (*blt_GetDrawableAttributes) (Display *display, Drawable drawable); /* 46 */
    void (*blt_SetDrawableAttributes) (Display *display, Drawable drawable, int width, int height, int depth, Colormap colormap, Visual *visual); /* 47 */
    void (*blt_SetDrawableAttributesFromWindow) (Tk_Window tkwin, Drawable drawable); /* 48 */
    void (*blt_FreeDrawableAttributes) (Display *display, Drawable drawable); /* 49 */
    GC (*blt_GetBitmapGC) (Tk_Window tkwin); /* 50 */
    Pixmap (*blt_GetPixmapAbortOnError) (Display *dpy, Drawable draw, int w, int h, int depth, int lineNum, const char *fileName); /* 51 */
    void (*blt_ScreenDPI) (Tk_Window tkwin, int *xPtr, int *yPtr); /* 52 */
    void (*blt_PushClipRegion) (Display *display, GC gc, TkRegion rgn, int flags); /* 53 */
    void (*blt_PopClipRegion) (Display *display, GC gc); /* 54 */
    int (*blt_OldConfigModified) (Tk_ConfigSpec *specs, ...); /* 55 */
    void (*blt_GetLineExtents) (size_t numPoints, Point2d *points, Region2d *r); /* 56 */
    void (*blt_GetBoundingBox) (double width, double height, double angle, double *widthPtr, double *heightPtr, Point2d *points); /* 57 */
    int (*blt_ParseTifTags) (Tcl_Interp *interp, const char *varName, const unsigned char *bytes, off_t offset, size_t numBytes); /* 58 */
    int (*blt_ComboMenu_FindItem) (Tcl_Interp *interp, Tcl_Obj *menuObjPtr, Tcl_Obj *valueObjPtr, const char **textPtr, const char **iconPtr); /* 59 */
    Blt_PaintBrush (*blt_NewTileBrush) (void); /* 60 */
    Blt_PaintBrush (*blt_NewLinearGradientBrush) (void); /* 61 */
    Blt_PaintBrush (*blt_NewStripesBrush) (void); /* 62 */
    Blt_PaintBrush (*blt_NewCheckersBrush) (void); /* 63 */
    Blt_PaintBrush (*blt_NewRadialGradientBrush) (void); /* 64 */
    Blt_PaintBrush (*blt_NewConicalGradientBrush) (void); /* 65 */
    Blt_PaintBrush (*blt_NewColorBrush) (unsigned int color); /* 66 */
    const char * (*blt_GetBrushTypeName) (Blt_PaintBrush brush); /* 67 */
    const char * (*blt_GetBrushName) (Blt_PaintBrush brush); /* 68 */
    const char * (*blt_GetBrushColorName) (Blt_PaintBrush brush); /* 69 */
    Blt_Pixel * (*blt_GetBrushPixel) (Blt_PaintBrush brush); /* 70 */
    Blt_PaintBrushType (*blt_GetBrushType) (Blt_PaintBrush brush); /* 71 */
    XColor * (*blt_GetXColorFromBrush) (Tk_Window tkwin, Blt_PaintBrush brush); /* 72 */
    int (*blt_ConfigurePaintBrush) (Tcl_Interp *interp, Blt_PaintBrush brush); /* 73 */
    int (*blt_GetBrushTypeFromObj) (Tcl_Interp *interp, Tcl_Obj *objPtr, Blt_PaintBrushType *typePtr); /* 74 */
    void (*blt_FreeBrush) (Blt_PaintBrush brush); /* 75 */
    int (*blt_GetPaintBrushFromObj) (Tcl_Interp *interp, Tcl_Obj *objPtr, Blt_PaintBrush *brushPtr); /* 76 */
    int (*blt_GetPaintBrush) (Tcl_Interp *interp, const char *string, Blt_PaintBrush *brushPtr); /* 77 */
    void (*blt_SetLinearGradientBrushPalette) (Blt_PaintBrush brush, Blt_Palette palette); /* 78 */
    void (*blt_SetLinearGradientBrushCalcProc) (Blt_PaintBrush brush, Blt_PaintBrushCalcProc *proc, ClientData clientData); /* 79 */
    void (*blt_SetLinearGradientBrushColors) (Blt_PaintBrush brush, Blt_Pixel *lowPtr, Blt_Pixel *highPtr); /* 80 */
    void (*blt_SetTileBrushPicture) (Blt_PaintBrush brush, Blt_Picture tile); /* 81 */
    void (*blt_SetColorBrushColor) (Blt_PaintBrush brush, unsigned int value); /* 82 */
    void (*blt_SetBrushOrigin) (Blt_PaintBrush brush, int x, int y); /* 83 */
    void (*blt_SetBrushOpacity) (Blt_PaintBrush brush, double percent); /* 84 */
    void (*blt_SetBrushArea) (Blt_PaintBrush brush, int x, int y, int w, int h); /* 85 */
    int (*blt_GetBrushAlpha) (Blt_PaintBrush brush); /* 86 */
    void (*blt_GetBrushOrigin) (Blt_PaintBrush brush, int *xPtr, int *yPtr); /* 87 */
    unsigned int (*blt_GetAssociatedColorFromBrush) (Blt_PaintBrush brush, int x, int y); /* 88 */
    int (*blt_IsVerticalLinearBrush) (Blt_PaintBrush brush); /* 89 */
    int (*blt_IsHorizontalLinearBrush) (Blt_PaintBrush brush); /* 90 */
    void (*blt_PaintRectangle) (Blt_Picture picture, int x, int y, int w, int h, int dx, int dy, Blt_PaintBrush brush, int composite); /* 91 */
    void (*blt_PaintPolygon) (Blt_Picture picture, int n, Point2d *vertices, Blt_PaintBrush brush); /* 92 */
    void (*blt_CreateBrushNotifier) (Blt_PaintBrush brush, Blt_BrushChangedProc *notifyProc, ClientData clientData); /* 93 */
    void (*blt_DeleteBrushNotifier) (Blt_PaintBrush brush, Blt_BrushChangedProc *notifyProc, ClientData clientData); /* 94 */
    int (*blt_GetBg) (Tcl_Interp *interp, Tk_Window tkwin, const char *bgName, Blt_Bg *bgPtr); /* 95 */
    int (*blt_GetBgFromObj) (Tcl_Interp *interp, Tk_Window tkwin, Tcl_Obj *objPtr, Blt_Bg *bgPtr); /* 96 */
    XColor * (*blt_Bg_BorderColor) (Blt_Bg bg); /* 97 */
    Tk_3DBorder (*blt_Bg_Border) (Blt_Bg bg); /* 98 */
    Blt_PaintBrush (*blt_Bg_PaintBrush) (Blt_Bg bg); /* 99 */
    const char * (*blt_Bg_Name) (Blt_Bg bg); /* 100 */
    void (*blt_Bg_Free) (Blt_Bg bg); /* 101 */
    void (*blt_Bg_DrawRectangle) (Tk_Window tkwin, Drawable drawable, Blt_Bg bg, int x, int y, int width, int height, int borderWidth, int relief); /* 102 */
    void (*blt_Bg_FillRectangle) (Tk_Window tkwin, Drawable drawable, Blt_Bg bg, int x, int y, int width, int height, int borderWidth, int relief); /* 103 */
    void (*blt_Bg_DrawPolygon) (Tk_Window tkwin, Drawable drawable, Blt_Bg bg, XPoint *points, int numPoints, int borderWidth, int leftRelief); /* 104 */
    void (*blt_Bg_FillPolygon) (Tk_Window tkwin, Drawable drawable, Blt_Bg bg, XPoint *points, int numPoints, int borderWidth, int leftRelief); /* 105 */
    void (*blt_Bg_GetOrigin) (Blt_Bg bg, int *xPtr, int *yPtr); /* 106 */
    void (*blt_Bg_SetChangedProc) (Blt_Bg bg, Blt_BackgroundChangedProc *notifyProc, ClientData clientData); /* 107 */
    void (*blt_Bg_SetOrigin) (Tk_Window tkwin, Blt_Bg bg, int x, int y); /* 108 */
    void (*blt_Bg_DrawFocus) (Tk_Window tkwin, Blt_Bg bg, int highlightWidth, Drawable drawable); /* 109 */
    GC (*blt_Bg_BorderGC) (Tk_Window tkwin, Blt_Bg bg, int which); /* 110 */
    void (*blt_Bg_SetFromBackground) (Tk_Window tkwin, Blt_Bg bg); /* 111 */
    void (*blt_Bg_UnsetClipRegion) (Tk_Window tkwin, Blt_Bg bg); /* 112 */
    void (*blt_Bg_SetClipRegion) (Tk_Window tkwin, Blt_Bg bg, TkRegion rgn); /* 113 */
    unsigned int (*blt_Bg_GetColor) (Blt_Bg bg); /* 114 */
    void (*blt_3DBorder_SetClipRegion) (Tk_Window tkwin, Tk_3DBorder border, TkRegion rgn); /* 115 */
    void (*blt_3DBorder_UnsetClipRegion) (Tk_Window tkwin, Tk_3DBorder border); /* 116 */
    void (*blt_FreePainter) (Blt_Painter painter); /* 117 */
    Blt_Painter (*blt_GetPainter) (Tk_Window tkwin, float gamma); /* 118 */
    Blt_Painter (*blt_GetPainterFromDrawable) (Display *display, Drawable drawable, float gamma); /* 119 */
    GC (*blt_PainterGC) (Blt_Painter painter); /* 120 */
    int (*blt_PainterDepth) (Blt_Painter painter); /* 121 */
    void (*blt_SetPainterClipRegion) (Blt_Painter painter, TkRegion rgn); /* 122 */
    void (*blt_UnsetPainterClipRegion) (Blt_Painter painter); /* 123 */
    int (*blt_PaintPicture) (Blt_Painter painter, Drawable drawable, Blt_Picture src, int srcX, int srcY, int width, int height, int destX, int destY); /* 124 */
    int (*blt_PaintPictureWithBlend) (Blt_Painter painter, Drawable drawable, Blt_Picture src, int srcX, int srcY, int width, int height, int destX, int destY); /* 125 */
    void (*blt_GetPaletteColors) (Blt_Painter painter, Drawable drawable, Blt_Pixel *colors); /* 126 */
    Blt_Picture (*blt_PaintCheckbox) (int width, int height, XColor *fillColor, XColor *outlineColor, XColor *checkColor, int isOn); /* 127 */
    Blt_Picture (*blt_PaintRadioButton) (int width, int height, Blt_Bg bg, XColor *fill, XColor *outline, int isOn); /* 128 */
    Blt_Picture (*blt_PaintRadioButtonOld) (int width, int height, XColor *bg, XColor *fill, XColor *outline, XColor *check, int isOn); /* 129 */
    Blt_Picture (*blt_PaintDelete) (int width, int height, unsigned int fill, unsigned int symbol, int isActive); /* 130 */
    void (*blt_PaintArrowHead) (Blt_Picture picture, int x, int y, int w, int h, unsigned int color, int direction); /* 131 */
    void (*blt_PaintArrowHead2) (Blt_Picture picture, int x, int y, int w, int h, unsigned int color, int direction); /* 132 */
    void (*blt_PaintChevron) (Blt_Picture picture, int x, int y, int w, int h, unsigned int color, int direction); /* 133 */
    void (*blt_PaintArrow) (Blt_Picture picture, int x, int y, int w, int h, unsigned int color, int direction); /* 134 */
    Blt_Font (*blt_GetFont) (Tcl_Interp *interp, Tk_Window tkwin, const char *string); /* 135 */
    Blt_Font (*blt_AllocFontFromObj) (Tcl_Interp *interp, Tk_Window tkwin, Tcl_Obj *objPtr); /* 136 */
    void (*blt_DrawWithEllipsis) (Tk_Window tkwin, Drawable drawable, GC gc, Blt_Font font, int depth, float angle, const char *string, int numBytes, int x, int y, int maxLength); /* 137 */
    Blt_Font (*blt_GetFontFromObj) (Tcl_Interp *interp, Tk_Window tkwin, Tcl_Obj *objPtr); /* 138 */
    void (*blt_Font_GetMetrics) (Blt_Font font, Blt_FontMetrics *fmPtr); /* 139 */
    int (*blt_TextWidth) (Blt_Font font, const char *string, int length); /* 140 */
    Tcl_Interp * (*blt_Font_GetInterp) (Blt_Font font); /* 141 */
    Tcl_Obj * (*blt_Font_GetFile) (Tcl_Interp *interp, Tcl_Obj *objPtr, double *sizePtr); /* 142 */
    void (*blt_DestroyBindingTable) (Blt_BindTable table); /* 143 */
    Blt_BindTable (*blt_CreateBindingTable) (Tcl_Interp *interp, Tk_Window tkwin, ClientData clientData, Blt_BindPickProc *pickProc, Blt_BindAppendTagsProc *tagProc); /* 144 */
    int (*blt_ConfigureBindings) (Tcl_Interp *interp, Blt_BindTable table, ClientData item, int argc, const char **argv); /* 145 */
    int (*blt_ConfigureBindingsFromObj) (Tcl_Interp *interp, Blt_BindTable table, ClientData item, int objc, Tcl_Obj *const *objv); /* 146 */
    void (*blt_PickCurrentItem) (Blt_BindTable table); /* 147 */
    void (*blt_DeleteBindings) (Blt_BindTable table, ClientData object); /* 148 */
    void (*blt_MoveBindingTable) (Blt_BindTable table, Tk_Window tkwin); /* 149 */
    void (*blt_Afm_SetPrinting) (Tcl_Interp *interp, int value); /* 150 */
    int (*blt_Afm_IsPrinting) (Tcl_Interp *interp); /* 151 */
    int (*blt_Afm_TextWidth) (Blt_Font font, const char *s, int numBytes); /* 152 */
    int (*blt_Afm_GetMetrics) (Blt_Font font, Blt_FontMetrics *fmPtr); /* 153 */
    int (*blt_Afm_SetDotsPerInch) (Tcl_Interp *interp, int dpi); /* 154 */
    const char * (*blt_Afm_GetPostscriptFamily) (const char *family); /* 155 */
    void (*blt_Afm_GetPostscriptName) (const char *family, int flags, Tcl_DString *resultPtr); /* 156 */
    void (*blt_DrawText) (Tk_Window tkwin, Drawable drawable, const char *string, TextStyle *tsPtr, int x, int y); /* 157 */
    void (*blt_DrawText2) (Tk_Window tkwin, Drawable drawable, const char *string, TextStyle *tsPtr, int x, int y, Dim2d *dimPtr); /* 158 */
    int (*blt_DrawTextWithRotatedFont) (Tk_Window tkwin, Drawable drawable, float angle, TextStyle *tsPtr, TextLayout *textPtr, int x, int y); /* 159 */
    void (*blt_DrawLayout) (Tk_Window tkwin, Drawable drawable, GC gc, Blt_Font font, int depth, float angle, int x, int y, TextLayout *layoutPtr, int maxLength); /* 160 */
    void (*blt_GetTextExtents) (Blt_Font font, int leader, const char *text, int textLen, unsigned int *widthPtr, unsigned int *heightPtr); /* 161 */
    int (*blt_MeasureText) (Blt_Font font, const char *text, int textLen, int maxLength, int *nBytesPtr); /* 162 */
    void (*blt_RotateStartingTextPositions) (TextLayout *textPtr, float angle); /* 163 */
    int (*blt_TkTextLayout_CharBbox) (Tk_TextLayout layout, int index, int *xPtr, int *yPtr, int *widthPtr, int *heightPtr); /* 164 */
    Tk_TextLayout (*blt_TkTextLayout_Compute) (Blt_Font font, const char *string, int numChars, int wrapLength, Tk_Justify justify, int flags, int *widthPtr, int *heightPtr); /* 165 */
    void (*blt_TkTextLayout_Draw) (Display *display, Drawable drawable, GC gc, Tk_TextLayout layout, int x, int y, int firstChar, int lastChar); /* 166 */
    void (*blt_TkTextLayout_Free) (Tk_TextLayout layout); /* 167 */
    void (*blt_TkTextLayout_UnderlineSingleChar) (Display *display, Drawable drawable, GC gc, Tk_TextLayout layout, int x, int y, int underline); /* 168 */
    Pixmap (*blt_Ts_Bitmap) (Tk_Window tkwin, TextLayout *textPtr, TextStyle *tsPtr, int *widthPtr, int *heightPtr); /* 169 */
    TextLayout * (*blt_Ts_CreateLayout) (const char *string, int length, TextStyle *tsPtr); /* 170 */
    void (*blt_Ts_DrawLayout) (Tk_Window tkwin, Drawable drawable, TextLayout *textPtr, TextStyle *tsPtr, int x, int y); /* 171 */
    void (*blt_Ts_DrawText) (Tk_Window tkwin, Drawable drawable, const char *text, int textLen, TextStyle *tsPtr, int x, int y); /* 172 */
    void (*blt_Ts_FreeStyle) (Display *display, TextStyle *tsPtr); /* 173 */
    void (*blt_Ts_GetExtents) (TextStyle *tsPtr, const char *text, unsigned int *widthPtr, unsigned int *heightPtr); /* 174 */
    void (*blt_Ts_ResetStyle) (Tk_Window tkwin, TextStyle *tsPtr); /* 175 */
    void (*blt_Ts_SetDrawStyle) (TextStyle *tsPtr, Blt_Font font, GC gc, XColor *fgColor, float angle, Tk_Anchor anchor, Tk_Justify justify, int leader); /* 176 */
    TextLayout * (*blt_Ts_TitleLayout) (const char *string, int length, TextStyle *tsPtr); /* 177 */
    void (*blt_Ts_UnderlineChars) (Tk_Window tkwin, Drawable drawable, TextLayout *layoutPtr, TextStyle *tsPtr, int x, int y); /* 178 */
    int (*blt_GetPicaFromObj) (Tcl_Interp *interp, Tcl_Obj *objPtr, int *picaPtr); /* 179 */
    int (*blt_GetPicaPadFromObj) (Tcl_Interp *interp, Tcl_Obj *objPtr, Blt_Pad *padPtr); /* 180 */
    int (*blt_Image_IsDeleted) (Tk_Image tkImage); /* 181 */
    Tk_ImageMaster (*blt_Image_GetMaster) (Tk_Image tkImage); /* 182 */
    Tk_ImageType * (*blt_Image_GetType) (Tk_Image tkImage); /* 183 */
    ClientData (*blt_Image_GetInstanceData) (Tk_Image tkImage); /* 184 */
    ClientData (*blt_Image_GetMasterData) (Tk_Image tkImage); /* 185 */
    const char * (*blt_Image_Name) (Tk_Image tkImage); /* 186 */
    const char * (*blt_Image_NameOfType) (Tk_Image tkImage); /* 187 */
    void (*blt_Pdf_Append) (Blt_Pdf pdf, const char *string); /* 188 */
    void (*blt_Pdf_AppendBytes) (Blt_Pdf pdf, const char *bytes, int length); /* 189 */
    Blt_Pdf (*blt_Pdf_Create) (Tcl_Interp *interp, const char *producer, Page *pagePtr, Blt_DBuffer dbuffer); /* 190 */
    void (*blt_Pdf_Destroy) (Blt_Pdf pdf); /* 191 */
    void (*blt_Pdf_Finish) (Blt_Pdf pdf); /* 192 */
    void (*blt_Pdf_Format) (Blt_Pdf pdf, const char *fmt, ...); /* 193 */
    ClientData (*blt_Pdf_GetClientData) (Blt_Pdf pdf); /* 194 */
    int (*blt_Pdf_GetColorSpace) (Blt_Pdf pdf, const char *ident); /* 195 */
    Blt_DBuffer (*blt_Pdf_GetDBuffer) (Blt_Pdf pdf); /* 196 */
    Page * (*blt_Pdf_GetPage) (Blt_Pdf pdf); /* 197 */
    char * (*blt_Pdf_GetScratchBuffer) (Blt_Pdf pdf); /* 198 */
    const char * (*blt_Pdf_GetString) (Blt_Pdf pdf); /* 199 */
    const char * (*blt_Pdf_GetValue) (Blt_Pdf pdf, int *lengthPtr); /* 200 */
    void (*blt_Pdf_Line) (Blt_Pdf pdf, double x1, double y1, double x2, double y2); /* 201 */
    int (*blt_Pdf_NextObjectId) (Blt_Pdf pdf); /* 202 */
    int (*blt_Pdf_Offset) (Blt_Pdf pdf); /* 203 */
    void (*blt_Pdf_Polygon) (Blt_Pdf pdf, int n, Point2d *points); /* 204 */
    void (*blt_Pdf_Polyline) (Blt_Pdf pdf, int n, Point2d *points); /* 205 */
    void (*blt_Pdf_PolylineFromXPoints) (Blt_Pdf pdf, int n, XPoint *points); /* 206 */
    void (*blt_Pdf_Rectangle) (Blt_Pdf pdf, int x, int y, int w, int h); /* 207 */
    void (*blt_Pdf_Rectangle2) (Blt_Pdf pdf, double x1, double y1, double x2, double y2); /* 208 */
    int (*blt_Pdf_SaveFile) (Tcl_Interp *interp, Blt_Pdf pdf, const char *fileName); /* 209 */
    void (*blt_Pdf_SetClientData) (Blt_Pdf pdf, ClientData clientData); /* 210 */
    void (*blt_Pdf_SetPage) (Blt_Pdf pdf, Page *pagePtr); /* 211 */
    void (*blt_Pdf_SetPrinting) (Blt_Pdf pdf, int value); /* 212 */
    void (*blt_Pdf_SetStreamFinish) (Blt_Pdf pdf); /* 213 */
    void (*blt_Pdf_SetStreamStart) (Blt_Pdf pdf); /* 214 */
    void (*blt_Pdf_Start) (Blt_Pdf pdf); /* 215 */
    int (*blt_Pdf_StreamLength) (Blt_Pdf pdf); /* 216 */
    int (*blt_Pdf_ComputePageLayout) (Page *pagePtr, Tk_Window tkwin, int sw, int sh); /* 217 */
    void (*blt_Pdf_Draw3DRectangle) (Blt_Pdf pdf, Tk_3DBorder border, double x, double y, int width, int height, int borderWidth, int relief); /* 218 */
    void (*blt_Pdf_DrawCircle) (Blt_Pdf pdf, double cx, double cy, double r); /* 219 */
    void (*blt_Pdf_DrawLine) (Blt_Pdf pdf, double x1, double y1, double x2, double y2); /* 220 */
    void (*blt_Pdf_DrawOval) (Blt_Pdf pdf, double cx, double cy, double w, double h); /* 221 */
    void (*blt_Pdf_DrawPolyline) (Blt_Pdf pdf, int n, Point2d *points); /* 222 */
    void (*blt_Pdf_DrawSegments2d) (Blt_Pdf pdf, int n, Segment2d *segments); /* 223 */
    void (*blt_Pdf_DrawText) (Blt_Pdf pdf, const char *string, TextStyle *attrPtr, double x, double y); /* 224 */
    void (*blt_Pdf_Fill3DRectangle) (Blt_Pdf pdf, Tk_3DBorder border, double x, double y, int width, int height, int borderWidth, int relief); /* 225 */
    void (*blt_Pdf_FillCircle) (Blt_Pdf pdf, double cx, double cy, double r); /* 226 */
    void (*blt_Pdf_FillOval) (Blt_Pdf pdf, double cx, double cy, double w, double h); /* 227 */
    int (*blt_Pdf_GetImageFlags) (Blt_Pdf pdf, Tk_Image tkImage); /* 228 */
    int (*blt_Pdf_GetImageId) (Blt_Pdf pdf, Tk_Image tkImage); /* 229 */
    int (*blt_Pdf_GetPicture) (Blt_Pdf pdf, Blt_Picture picture); /* 230 */
    int (*blt_Pdf_GetTkImage) (Blt_Pdf pdf, Tk_Image tkImage); /* 231 */
    void (*blt_Pdf_SetClearBackground) (Blt_Pdf pdf); /* 232 */
    void (*blt_Pdf_SetFillColor) (Blt_Pdf pdf, XColor *colorPtr); /* 233 */
    void (*blt_Pdf_SetStipple) (Blt_Pdf pdf, Display *display, Pixmap bitmap, XColor *colorPtr); /* 234 */
    void (*blt_Pdf_SetStrokeColor) (Blt_Pdf pdf, XColor *colorPtr); /* 235 */
    void (*blt_Pdf_FillPolygon) (Blt_Pdf pdf, int n, Point2d *points); /* 236 */
    void (*blt_Pdf_XFillRectangle) (Blt_Pdf pdf, double x, double y, double w, double h); /* 237 */
    void (*blt_Pdf_XFillRectangles) (Blt_Pdf pdf, int n, XRectangle *rects); /* 238 */
    void (*blt_Pdf_XSetCapStyle) (Blt_Pdf pdf, int capStyle); /* 239 */
    void (*blt_Pdf_XSetDashes) (Blt_Pdf pdf, Blt_Dashes *dashesPtr); /* 240 */
    void (*blt_Pdf_XSetFont) (Blt_Pdf pdf, Blt_Font font); /* 241 */
    void (*blt_Pdf_XSetJoinStyle) (Blt_Pdf pdf, int joinStyle); /* 242 */
    void (*blt_Pdf_XSetLineAttributes) (Blt_Pdf pdf, XColor *colorPtr, int lineWidth, Blt_Dashes *dashesPtr, int capStyle, int joinStyle); /* 243 */
    void (*blt_Pdf_XSetLineWidth) (Blt_Pdf pdf, int lineWidth); /* 244 */
    Blt_Ps (*blt_Ps_Create) (Tcl_Interp *interp, Page *pagePtr, Blt_DBuffer dbuffer); /* 245 */
    void (*blt_Ps_Free) (Blt_Ps ps); /* 246 */
    const char * (*blt_Ps_GetValue) (Blt_Ps ps, int *lengthPtr); /* 247 */
    Blt_DBuffer (*blt_Ps_GetDBuffer) (Blt_Ps ps); /* 248 */
    char * (*blt_Ps_GetScratchBuffer) (Blt_Ps ps); /* 249 */
    void (*blt_Ps_SetInterp) (Blt_Ps ps, Tcl_Interp *interp); /* 250 */
    void (*blt_Ps_Append) (Blt_Ps ps, const char *string); /* 251 */
    void (*blt_Ps_AppendBytes) (Blt_Ps ps, const char *string, int numBytes); /* 252 */
    void (*blt_Ps_VarAppend) (Blt_Ps ps, ...); /* 253 */
    void (*blt_Ps_Format) (Blt_Ps ps, const char *fmt, ...); /* 254 */
    void (*blt_Ps_SetClearBackground) (Blt_Ps ps); /* 255 */
    int (*blt_Ps_IncludeFile) (Tcl_Interp *interp, Blt_Ps ps, const char *fileName); /* 256 */
    int (*blt_Ps_ComputeBoundingBox) (Page *pagePtr, Tk_Window tkwin, int w, int h); /* 257 */
    void (*blt_Ps_DrawPicture) (Blt_Ps ps, Blt_Picture picture); /* 258 */
    void (*blt_Ps_Rectangle) (Blt_Ps ps, double x, double y, double w, double h); /* 259 */
    void (*blt_Ps_Rectangle2) (Blt_Ps ps, double x1, double y1, double x2, double y2); /* 260 */
    int (*blt_Ps_SaveFile) (Tcl_Interp *interp, Blt_Ps ps, const char *fileName); /* 261 */
    void (*blt_Ps_PixelToPostScript) (Blt_Ps ps, unsigned int pixel); /* 262 */
    ClientData (*blt_Ps_GetClientData) (Blt_Ps ps); /* 263 */
    void (*blt_Ps_SetClientData) (Blt_Ps ps, ClientData clientData); /* 264 */
    void (*blt_Ps_XSetLineWidth) (Blt_Ps ps, int lineWidth); /* 265 */
    void (*blt_Ps_XSetBackground) (Blt_Ps ps, XColor *colorPtr); /* 266 */
    void (*blt_Ps_XSetBitmapData) (Blt_Ps ps, Display *display, Pixmap bitmap, int width, int height); /* 267 */
    void (*blt_Ps_XSetForeground) (Blt_Ps ps, XColor *colorPtr); /* 268 */
    void (*blt_Ps_XSetFont) (Blt_Ps ps, Blt_Font font); /* 269 */
    void (*blt_Ps_XSetDashes) (Blt_Ps ps, Blt_Dashes *dashesPtr); /* 270 */
    void (*blt_Ps_XSetLineAttributes) (Blt_Ps ps, XColor *colorPtr, int lineWidth, Blt_Dashes *dashesPtr, int capStyle, int joinStyle); /* 271 */
    void (*blt_Ps_StippleFill) (Blt_Ps ps, Display *display, Pixmap bitmap); /* 272 */
    void (*blt_Ps_Polyline) (Blt_Ps ps, int n, Point2d *points); /* 273 */
    void (*blt_Ps_XDrawLines) (Blt_Ps ps, int n, XPoint *points); /* 274 */
    void (*blt_Ps_XDrawSegments) (Blt_Ps ps, int n, XSegment *segments); /* 275 */
    void (*blt_Ps_DrawPolyline) (Blt_Ps ps, int n, Point2d *points); /* 276 */
    void (*blt_Ps_DrawCircle) (Blt_Ps ps, double x, double y, double r); /* 277 */
    void (*blt_Ps_DrawOval) (Blt_Ps ps, double x, double y, double w, double h); /* 278 */
    void (*blt_Ps_DrawSegments2d) (Blt_Ps ps, int n, Segment2d *segments); /* 279 */
    void (*blt_Ps_Draw3DRectangle) (Blt_Ps ps, Tk_3DBorder border, double x, double y, double w, double h, int borderWidth, int relief); /* 280 */
    void (*blt_Ps_Fill3DRectangle) (Blt_Ps ps, Tk_3DBorder border, double x, double y, double w, double h, int borderWidth, int relief); /* 281 */
    void (*blt_Ps_FillRectangle) (Blt_Ps ps, double x, double y, double w, double h); /* 282 */
    void (*blt_Ps_XFillRectangles) (Blt_Ps ps, int n, XRectangle *rects); /* 283 */
    void (*blt_Ps_FillPolygon) (Blt_Ps ps, int n, Point2d *points); /* 284 */
    void (*blt_Ps_DrawPhoto) (Blt_Ps ps, Tk_PhotoHandle photoToken, double x, double y); /* 285 */
    void (*blt_Ps_XDrawWindow) (Blt_Ps ps, Tk_Window tkwin, double x, double y); /* 286 */
    void (*blt_Ps_DrawText) (Blt_Ps ps, const char *string, TextStyle *attrPtr, double x, double y); /* 287 */
    void (*blt_Ps_DrawBitmap) (Blt_Ps ps, Blt_Picture picture); /* 288 */
    void (*blt_Ps_XSetCapStyle) (Blt_Ps ps, int capStyle); /* 289 */
    void (*blt_Ps_XSetJoinStyle) (Blt_Ps ps, int joinStyle); /* 290 */
    void (*blt_Ps_PolylineFromXPoints) (Blt_Ps ps, int n, XPoint *points); /* 291 */
    void (*blt_Ps_Polygon) (Blt_Ps ps, Point2d *points, int numPoints); /* 292 */
    void (*blt_Ps_SetPrinting) (Blt_Ps ps, int value); /* 293 */
    void (*blt_Ps_TextString) (Blt_Ps ps, const char *string, int numBytes); /* 294 */
    const char * (*blt_Ps_GetString) (Blt_Ps ps); /* 295 */
    void (*blt_Ps_SetStrokeColor) (Blt_Ps ps, XColor *colorPtr); /* 296 */
    void (*blt_Ps_SetFillColor) (Blt_Ps ps, XColor *colorPtr); /* 297 */
    Blt_StyledText (*blt_GetStyledText) (Tcl_Interp *interp, Tk_Window tkwin, const char *name, Blt_StyledTextChangedProc proc, ClientData clientData); /* 298 */
    void (*blt_DrawStyledText) (Tk_Window tkwin, Drawable drawable, Blt_StyledText text, int x, int y, Blt_TextStyle *tsPtr); /* 299 */
    void (*blt_FreeStyledText) (Blt_StyledText text); /* 300 */
    void (*blt_LayoutStyledText) (Blt_StyledText text, Blt_TextStyle *tsPtr, int *widthPtr, int *heightPtr); /* 301 */
    void (*blt_GetStyledTextExtents) (Blt_StyledText text, Blt_TextStyle *tsPtr, int *widthPtr, int *heightPtr); /* 302 */
    int (*blt_IsStyledText) (Tcl_Interp *interp, const char *name); /* 303 */
    const char * (*blt_NameOfStyledText) (Blt_StyledText text); /* 304 */
    void (*blt_Svg_SetInterpResult) (Blt_Svg svg, Tcl_Interp *interp); /* 305 */
    int (*blt_Svg_NextId) (Blt_Svg svg); /* 306 */
    void (*blt_Svg_ClipRectangle) (Blt_Svg svg, const char *clipId, double x, double y, double w, double h); /* 307 */
    void (*blt_Svg_Polygon) (Blt_Svg svg, int n, Point2d *points); /* 308 */
    void (*blt_Svg_Circle) (Blt_Svg svg, double x, double y, double r); /* 309 */
    void (*blt_Svg_Oval) (Blt_Svg svg, double x, double y, double w, double h); /* 310 */
    void (*blt_Svg_Line) (Blt_Svg svg, double x1, double y1, double x2, double y2); /* 311 */
    void (*blt_Svg_Rectangle) (Blt_Svg svg, double x, double y, double w, double h); /* 312 */
    void (*blt_Svg_RectangleUsingCorners) (Blt_Svg svg, double x1, double y1, double x2, double y2); /* 313 */
    Blt_Svg (*blt_Svg_Create) (Tcl_Interp *interp, SvgPage *pagePtr); /* 314 */
    void (*blt_Svg_SetPage) (Blt_Svg svg, SvgPage *pagePtr); /* 315 */
    void (*blt_Svg_Destroy) (Blt_Svg svg); /* 316 */
    const char * (*blt_Svg_GetValue) (Blt_Svg svg, int *lengthPtr); /* 317 */
    void (*blt_Svg_Append) (Blt_Svg svg, const char *string); /* 318 */
    void (*blt_Svg_AppendBytes) (Blt_Svg svg, const char *string, int numBytes); /* 319 */
    void (*blt_Svg_Format) (Blt_Svg svg, const char *fmt, ...); /* 320 */
    void (*blt_Svg_DrawPicture) (Blt_Svg svg, Blt_Picture picture); /* 321 */
    ClientData (*blt_Svg_GetClientData) (Blt_Svg svg); /* 322 */
    void (*blt_Svg_SetClientData) (Blt_Svg svg, ClientData clientData); /* 323 */
    void (*blt_Svg_AttributeAppend) (Blt_Svg svg, const char *string); /* 324 */
    void (*blt_Svg_FormatAttribute) (Blt_Svg svg, const char *fmt, ...); /* 325 */
    const char * (*blt_Svg_GetAttributes) (Blt_Svg svg); /* 326 */
    void (*blt_Svg_ResetAttributes) (Blt_Svg svg); /* 327 */
    void (*blt_Svg_SetLineWidth) (Blt_Svg svg, double lineWidth); /* 328 */
    void (*blt_Svg_SetDashes) (Blt_Svg svg, int dash); /* 329 */
    void (*blt_Svg_XSetLineWidth) (Blt_Svg svg, int lineWidth); /* 330 */
    void (*blt_Svg_XSetBackground) (Blt_Svg svg, XColor *colorPtr); /* 331 */
    void (*blt_Svg_XSetBitmapData) (Blt_Svg svg, Display *display, Pixmap bitmap, int width, int height); /* 332 */
    void (*blt_Svg_XSetForeground) (Blt_Svg svg, XColor *colorPtr); /* 333 */
    void (*blt_Svg_XSetFont) (Blt_Svg svg, Blt_Font font); /* 334 */
    void (*blt_Svg_XSetDashes) (Blt_Svg svg, Blt_Dashes *dashesPtr); /* 335 */
    void (*blt_Svg_XSetLineAttributes) (Blt_Svg svg, XColor *colorPtr, int lineWidth, Blt_Dashes *dashesPtr, int casvgtyle, int joinStyle); /* 336 */
    void (*blt_Svg_SetStipple) (Blt_Svg svg, Display *display, Pixmap bitmap, double x, double y, double w, double h); /* 337 */
    void (*blt_Svg_Polyline) (Blt_Svg svg, int n, Point2d *points); /* 338 */
    void (*blt_Svg_DrawSegments2d) (Blt_Svg svg, int n, Segment2d *segments); /* 339 */
    void (*blt_Svg_Draw3DRectangle) (Blt_Svg svg, Tk_3DBorder border, double x, double y, double w, double h, int borderWidth, int relief); /* 340 */
    void (*blt_Svg_Fill3DRectangle) (Blt_Svg svg, Tk_3DBorder border, double x, double y, double w, double h, int borderWidth, int relief); /* 341 */
    void (*blt_Svg_XFillRectangles) (Blt_Svg svg, int n, XRectangle *rects); /* 342 */
    void (*blt_Svg_DrawText) (Blt_Svg svg, const char *string, TextStyle *attrPtr, double x, double y); /* 343 */
    void (*blt_Svg_XSetCapStyle) (Blt_Svg svg, int capStyle); /* 344 */
    void (*blt_Svg_XSetJoinStyle) (Blt_Svg svg, int joinStyle); /* 345 */
    void (*blt_Svg_SetStrokeColor) (Blt_Svg svg, XColor *colorPtr); /* 346 */
    void (*blt_Svg_SetFillColor) (Blt_Svg svg, XColor *colorPtr); /* 347 */
    const char * (*blt_Svg_PixelToSvg) (Blt_Svg svg, Blt_Pixel *p); /* 348 */
    void (*blt_Svg_XFillRectangle) (Blt_Svg svg, int x, int y, int w, int h); /* 349 */
    void (*blt_Svg_XDrawRectangle) (Blt_Svg svg, int x, int y, int w, int h); /* 350 */
    void (*blt_SetDashes) (Display *display, GC gc, Blt_Dashes *dashesPtr); /* 351 */
    void (*blt_ResetLimits) (Blt_Limits *limitsPtr); /* 352 */
    int (*blt_GetLimitsFromObj) (Tcl_Interp *interp, Tk_Window tkwin, Tcl_Obj *objPtr, Blt_Limits *limitsPtr); /* 353 */
    int (*blt_ConfigureInfoFromObj) (Tcl_Interp *interp, Tk_Window tkwin, Blt_ConfigSpec *specs, char *widgRec, Tcl_Obj *objPtr, int flags); /* 354 */
    int (*blt_ConfigureValueFromObj) (Tcl_Interp *interp, Tk_Window tkwin, Blt_ConfigSpec *specs, char *widgRec, Tcl_Obj *objPtr, int flags); /* 355 */
    int (*blt_ConfigureWidgetFromObj) (Tcl_Interp *interp, Tk_Window tkwin, Blt_ConfigSpec *specs, int objc, Tcl_Obj *const *objv, char *widgRec, int flags); /* 356 */
    int (*blt_ConfigureComponentFromObj) (Tcl_Interp *interp, Tk_Window tkwin, const char *name, const char *className, Blt_ConfigSpec *specs, int objc, Tcl_Obj *const *objv, char *widgRec, int flags); /* 357 */
    int (*blt_ConfigModified) (Blt_ConfigSpec *specs, ...); /* 358 */
    void (*blt_FreeOptions) (Blt_ConfigSpec *specs, char *widgRec, Display *display, int needFlags); /* 359 */
    int (*blt_ObjIsOption) (Blt_ConfigSpec *specs, Tcl_Obj *objPtr, int flags); /* 360 */
    int (*blt_GetPixelsFromObj) (Tcl_Interp *interp, Tk_Window tkwin, Tcl_Obj *objPtr, double *valuePtr); /* 361 */
    int (*blt_GetIntegerPixelsFromObj) (Tcl_Interp *interp, Tk_Window tkwin, Tcl_Obj *objPtr, int flags, int *valuePtr); /* 362 */
    int (*blt_GetDoublePixelsFromObj) (Tcl_Interp *interp, Tk_Window tkwin, Tcl_Obj *objPtr, int flags, double *valuePtr); /* 363 */
    int (*blt_GetPadFromObj) (Tcl_Interp *interp, Tk_Window tkwin, Tcl_Obj *objPtr, Blt_Pad *padPtr); /* 364 */
    int (*blt_GetDashesFromObj) (Tcl_Interp *interp, Tcl_Obj *objPtr, Blt_Dashes *dashesPtr); /* 365 */
} BltTkIntProcs;

#ifdef __cplusplus
extern "C" {
#endif
extern BltTkIntProcs *bltTkIntProcsPtr;
#ifdef __cplusplus
}
#endif

#if defined(USE_BLT_STUBS) && !defined(BUILD_BLT_TK_PROCS)

/*
 * Inline function declarations:
 */

/* Slot 0 is reserved */
#ifndef Blt_Draw3DRectangle
#define Blt_Draw3DRectangle \
	(bltTkIntProcsPtr->blt_Draw3DRectangle) /* 1 */
#endif
#ifndef Blt_Fill3DRectangle
#define Blt_Fill3DRectangle \
	(bltTkIntProcsPtr->blt_Fill3DRectangle) /* 2 */
#endif
#ifndef Blt_AdjustViewport
#define Blt_AdjustViewport \
	(bltTkIntProcsPtr->blt_AdjustViewport) /* 3 */
#endif
#ifndef Blt_GetScrollInfoFromObj
#define Blt_GetScrollInfoFromObj \
	(bltTkIntProcsPtr->blt_GetScrollInfoFromObj) /* 4 */
#endif
#ifndef Blt_UpdateScrollbar
#define Blt_UpdateScrollbar \
	(bltTkIntProcsPtr->blt_UpdateScrollbar) /* 5 */
#endif
#ifndef Blt_GetPrivateGC
#define Blt_GetPrivateGC \
	(bltTkIntProcsPtr->blt_GetPrivateGC) /* 6 */
#endif
#ifndef Blt_GetPrivateGCFromDrawable
#define Blt_GetPrivateGCFromDrawable \
	(bltTkIntProcsPtr->blt_GetPrivateGCFromDrawable) /* 7 */
#endif
#ifndef Blt_FreePrivateGC
#define Blt_FreePrivateGC \
	(bltTkIntProcsPtr->blt_FreePrivateGC) /* 8 */
#endif
#ifndef Blt_GetWindowFromObj
#define Blt_GetWindowFromObj \
	(bltTkIntProcsPtr->blt_GetWindowFromObj) /* 9 */
#endif
#ifndef Blt_GetWindowName
#define Blt_GetWindowName \
	(bltTkIntProcsPtr->blt_GetWindowName) /* 10 */
#endif
#ifndef Blt_GetChildrenFromWindow
#define Blt_GetChildrenFromWindow \
	(bltTkIntProcsPtr->blt_GetChildrenFromWindow) /* 11 */
#endif
#ifndef Blt_GetParentWindow
#define Blt_GetParentWindow \
	(bltTkIntProcsPtr->blt_GetParentWindow) /* 12 */
#endif
#ifndef Blt_GetNameUid
#define Blt_GetNameUid \
	(bltTkIntProcsPtr->blt_GetNameUid) /* 13 */
#endif
#ifndef Blt_SetNameUid
#define Blt_SetNameUid \
	(bltTkIntProcsPtr->blt_SetNameUid) /* 14 */
#endif
#ifndef Blt_FindChild
#define Blt_FindChild \
	(bltTkIntProcsPtr->blt_FindChild) /* 15 */
#endif
#ifndef Blt_FirstChild
#define Blt_FirstChild \
	(bltTkIntProcsPtr->blt_FirstChild) /* 16 */
#endif
#ifndef Blt_NextChild
#define Blt_NextChild \
	(bltTkIntProcsPtr->blt_NextChild) /* 17 */
#endif
#ifndef Blt_RelinkWindow
#define Blt_RelinkWindow \
	(bltTkIntProcsPtr->blt_RelinkWindow) /* 18 */
#endif
#ifndef Blt_Toplevel
#define Blt_Toplevel \
	(bltTkIntProcsPtr->blt_Toplevel) /* 19 */
#endif
#ifndef Blt_GetPixels
#define Blt_GetPixels \
	(bltTkIntProcsPtr->blt_GetPixels) /* 20 */
#endif
#ifndef Blt_GetXY
#define Blt_GetXY \
	(bltTkIntProcsPtr->blt_GetXY) /* 21 */
#endif
#ifndef Blt_DrawArrowOld
#define Blt_DrawArrowOld \
	(bltTkIntProcsPtr->blt_DrawArrowOld) /* 22 */
#endif
#ifndef Blt_DrawArrow
#define Blt_DrawArrow \
	(bltTkIntProcsPtr->blt_DrawArrow) /* 23 */
#endif
#ifndef Blt_MakeTransparentWindowExist
#define Blt_MakeTransparentWindowExist \
	(bltTkIntProcsPtr->blt_MakeTransparentWindowExist) /* 24 */
#endif
#ifndef Blt_TranslateAnchor
#define Blt_TranslateAnchor \
	(bltTkIntProcsPtr->blt_TranslateAnchor) /* 25 */
#endif
#ifndef Blt_AnchorPoint
#define Blt_AnchorPoint \
	(bltTkIntProcsPtr->blt_AnchorPoint) /* 26 */
#endif
#ifndef Blt_MaxRequestSize
#define Blt_MaxRequestSize \
	(bltTkIntProcsPtr->blt_MaxRequestSize) /* 27 */
#endif
#ifndef Blt_GetWindowId
#define Blt_GetWindowId \
	(bltTkIntProcsPtr->blt_GetWindowId) /* 28 */
#endif
#ifndef Blt_InitXRandrConfig
#define Blt_InitXRandrConfig \
	(bltTkIntProcsPtr->blt_InitXRandrConfig) /* 29 */
#endif
#ifndef Blt_SizeOfScreen
#define Blt_SizeOfScreen \
	(bltTkIntProcsPtr->blt_SizeOfScreen) /* 30 */
#endif
#ifndef Blt_RootX
#define Blt_RootX \
	(bltTkIntProcsPtr->blt_RootX) /* 31 */
#endif
#ifndef Blt_RootY
#define Blt_RootY \
	(bltTkIntProcsPtr->blt_RootY) /* 32 */
#endif
#ifndef Blt_RootCoordinates
#define Blt_RootCoordinates \
	(bltTkIntProcsPtr->blt_RootCoordinates) /* 33 */
#endif
#ifndef Blt_MapToplevelWindow
#define Blt_MapToplevelWindow \
	(bltTkIntProcsPtr->blt_MapToplevelWindow) /* 34 */
#endif
#ifndef Blt_UnmapToplevelWindow
#define Blt_UnmapToplevelWindow \
	(bltTkIntProcsPtr->blt_UnmapToplevelWindow) /* 35 */
#endif
#ifndef Blt_RaiseToplevelWindow
#define Blt_RaiseToplevelWindow \
	(bltTkIntProcsPtr->blt_RaiseToplevelWindow) /* 36 */
#endif
#ifndef Blt_LowerToplevelWindow
#define Blt_LowerToplevelWindow \
	(bltTkIntProcsPtr->blt_LowerToplevelWindow) /* 37 */
#endif
#ifndef Blt_ResizeToplevelWindow
#define Blt_ResizeToplevelWindow \
	(bltTkIntProcsPtr->blt_ResizeToplevelWindow) /* 38 */
#endif
#ifndef Blt_MoveToplevelWindow
#define Blt_MoveToplevelWindow \
	(bltTkIntProcsPtr->blt_MoveToplevelWindow) /* 39 */
#endif
#ifndef Blt_MoveResizeToplevelWindow
#define Blt_MoveResizeToplevelWindow \
	(bltTkIntProcsPtr->blt_MoveResizeToplevelWindow) /* 40 */
#endif
#ifndef Blt_GetWindowExtents
#define Blt_GetWindowExtents \
	(bltTkIntProcsPtr->blt_GetWindowExtents) /* 41 */
#endif
#ifndef Blt_GetWindowInstanceData
#define Blt_GetWindowInstanceData \
	(bltTkIntProcsPtr->blt_GetWindowInstanceData) /* 42 */
#endif
#ifndef Blt_SetWindowInstanceData
#define Blt_SetWindowInstanceData \
	(bltTkIntProcsPtr->blt_SetWindowInstanceData) /* 43 */
#endif
#ifndef Blt_DeleteWindowInstanceData
#define Blt_DeleteWindowInstanceData \
	(bltTkIntProcsPtr->blt_DeleteWindowInstanceData) /* 44 */
#endif
#ifndef Blt_ReparentWindow
#define Blt_ReparentWindow \
	(bltTkIntProcsPtr->blt_ReparentWindow) /* 45 */
#endif
#ifndef Blt_GetDrawableAttributes
#define Blt_GetDrawableAttributes \
	(bltTkIntProcsPtr->blt_GetDrawableAttributes) /* 46 */
#endif
#ifndef Blt_SetDrawableAttributes
#define Blt_SetDrawableAttributes \
	(bltTkIntProcsPtr->blt_SetDrawableAttributes) /* 47 */
#endif
#ifndef Blt_SetDrawableAttributesFromWindow
#define Blt_SetDrawableAttributesFromWindow \
	(bltTkIntProcsPtr->blt_SetDrawableAttributesFromWindow) /* 48 */
#endif
#ifndef Blt_FreeDrawableAttributes
#define Blt_FreeDrawableAttributes \
	(bltTkIntProcsPtr->blt_FreeDrawableAttributes) /* 49 */
#endif
#ifndef Blt_GetBitmapGC
#define Blt_GetBitmapGC \
	(bltTkIntProcsPtr->blt_GetBitmapGC) /* 50 */
#endif
#ifndef Blt_GetPixmapAbortOnError
#define Blt_GetPixmapAbortOnError \
	(bltTkIntProcsPtr->blt_GetPixmapAbortOnError) /* 51 */
#endif
#ifndef Blt_ScreenDPI
#define Blt_ScreenDPI \
	(bltTkIntProcsPtr->blt_ScreenDPI) /* 52 */
#endif
#ifndef Blt_PushClipRegion
#define Blt_PushClipRegion \
	(bltTkIntProcsPtr->blt_PushClipRegion) /* 53 */
#endif
#ifndef Blt_PopClipRegion
#define Blt_PopClipRegion \
	(bltTkIntProcsPtr->blt_PopClipRegion) /* 54 */
#endif
#ifndef Blt_OldConfigModified
#define Blt_OldConfigModified \
	(bltTkIntProcsPtr->blt_OldConfigModified) /* 55 */
#endif
#ifndef Blt_GetLineExtents
#define Blt_GetLineExtents \
	(bltTkIntProcsPtr->blt_GetLineExtents) /* 56 */
#endif
#ifndef Blt_GetBoundingBox
#define Blt_GetBoundingBox \
	(bltTkIntProcsPtr->blt_GetBoundingBox) /* 57 */
#endif
#ifndef Blt_ParseTifTags
#define Blt_ParseTifTags \
	(bltTkIntProcsPtr->blt_ParseTifTags) /* 58 */
#endif
#ifndef Blt_ComboMenu_FindItem
#define Blt_ComboMenu_FindItem \
	(bltTkIntProcsPtr->blt_ComboMenu_FindItem) /* 59 */
#endif
#ifndef Blt_NewTileBrush
#define Blt_NewTileBrush \
	(bltTkIntProcsPtr->blt_NewTileBrush) /* 60 */
#endif
#ifndef Blt_NewLinearGradientBrush
#define Blt_NewLinearGradientBrush \
	(bltTkIntProcsPtr->blt_NewLinearGradientBrush) /* 61 */
#endif
#ifndef Blt_NewStripesBrush
#define Blt_NewStripesBrush \
	(bltTkIntProcsPtr->blt_NewStripesBrush) /* 62 */
#endif
#ifndef Blt_NewCheckersBrush
#define Blt_NewCheckersBrush \
	(bltTkIntProcsPtr->blt_NewCheckersBrush) /* 63 */
#endif
#ifndef Blt_NewRadialGradientBrush
#define Blt_NewRadialGradientBrush \
	(bltTkIntProcsPtr->blt_NewRadialGradientBrush) /* 64 */
#endif
#ifndef Blt_NewConicalGradientBrush
#define Blt_NewConicalGradientBrush \
	(bltTkIntProcsPtr->blt_NewConicalGradientBrush) /* 65 */
#endif
#ifndef Blt_NewColorBrush
#define Blt_NewColorBrush \
	(bltTkIntProcsPtr->blt_NewColorBrush) /* 66 */
#endif
#ifndef Blt_GetBrushTypeName
#define Blt_GetBrushTypeName \
	(bltTkIntProcsPtr->blt_GetBrushTypeName) /* 67 */
#endif
#ifndef Blt_GetBrushName
#define Blt_GetBrushName \
	(bltTkIntProcsPtr->blt_GetBrushName) /* 68 */
#endif
#ifndef Blt_GetBrushColorName
#define Blt_GetBrushColorName \
	(bltTkIntProcsPtr->blt_GetBrushColorName) /* 69 */
#endif
#ifndef Blt_GetBrushPixel
#define Blt_GetBrushPixel \
	(bltTkIntProcsPtr->blt_GetBrushPixel) /* 70 */
#endif
#ifndef Blt_GetBrushType
#define Blt_GetBrushType \
	(bltTkIntProcsPtr->blt_GetBrushType) /* 71 */
#endif
#ifndef Blt_GetXColorFromBrush
#define Blt_GetXColorFromBrush \
	(bltTkIntProcsPtr->blt_GetXColorFromBrush) /* 72 */
#endif
#ifndef Blt_ConfigurePaintBrush
#define Blt_ConfigurePaintBrush \
	(bltTkIntProcsPtr->blt_ConfigurePaintBrush) /* 73 */
#endif
#ifndef Blt_GetBrushTypeFromObj
#define Blt_GetBrushTypeFromObj \
	(bltTkIntProcsPtr->blt_GetBrushTypeFromObj) /* 74 */
#endif
#ifndef Blt_FreeBrush
#define Blt_FreeBrush \
	(bltTkIntProcsPtr->blt_FreeBrush) /* 75 */
#endif
#ifndef Blt_GetPaintBrushFromObj
#define Blt_GetPaintBrushFromObj \
	(bltTkIntProcsPtr->blt_GetPaintBrushFromObj) /* 76 */
#endif
#ifndef Blt_GetPaintBrush
#define Blt_GetPaintBrush \
	(bltTkIntProcsPtr->blt_GetPaintBrush) /* 77 */
#endif
#ifndef Blt_SetLinearGradientBrushPalette
#define Blt_SetLinearGradientBrushPalette \
	(bltTkIntProcsPtr->blt_SetLinearGradientBrushPalette) /* 78 */
#endif
#ifndef Blt_SetLinearGradientBrushCalcProc
#define Blt_SetLinearGradientBrushCalcProc \
	(bltTkIntProcsPtr->blt_SetLinearGradientBrushCalcProc) /* 79 */
#endif
#ifndef Blt_SetLinearGradientBrushColors
#define Blt_SetLinearGradientBrushColors \
	(bltTkIntProcsPtr->blt_SetLinearGradientBrushColors) /* 80 */
#endif
#ifndef Blt_SetTileBrushPicture
#define Blt_SetTileBrushPicture \
	(bltTkIntProcsPtr->blt_SetTileBrushPicture) /* 81 */
#endif
#ifndef Blt_SetColorBrushColor
#define Blt_SetColorBrushColor \
	(bltTkIntProcsPtr->blt_SetColorBrushColor) /* 82 */
#endif
#ifndef Blt_SetBrushOrigin
#define Blt_SetBrushOrigin \
	(bltTkIntProcsPtr->blt_SetBrushOrigin) /* 83 */
#endif
#ifndef Blt_SetBrushOpacity
#define Blt_SetBrushOpacity \
	(bltTkIntProcsPtr->blt_SetBrushOpacity) /* 84 */
#endif
#ifndef Blt_SetBrushArea
#define Blt_SetBrushArea \
	(bltTkIntProcsPtr->blt_SetBrushArea) /* 85 */
#endif
#ifndef Blt_GetBrushAlpha
#define Blt_GetBrushAlpha \
	(bltTkIntProcsPtr->blt_GetBrushAlpha) /* 86 */
#endif
#ifndef Blt_GetBrushOrigin
#define Blt_GetBrushOrigin \
	(bltTkIntProcsPtr->blt_GetBrushOrigin) /* 87 */
#endif
#ifndef Blt_GetAssociatedColorFromBrush
#define Blt_GetAssociatedColorFromBrush \
	(bltTkIntProcsPtr->blt_GetAssociatedColorFromBrush) /* 88 */
#endif
#ifndef Blt_IsVerticalLinearBrush
#define Blt_IsVerticalLinearBrush \
	(bltTkIntProcsPtr->blt_IsVerticalLinearBrush) /* 89 */
#endif
#ifndef Blt_IsHorizontalLinearBrush
#define Blt_IsHorizontalLinearBrush \
	(bltTkIntProcsPtr->blt_IsHorizontalLinearBrush) /* 90 */
#endif
#ifndef Blt_PaintRectangle
#define Blt_PaintRectangle \
	(bltTkIntProcsPtr->blt_PaintRectangle) /* 91 */
#endif
#ifndef Blt_PaintPolygon
#define Blt_PaintPolygon \
	(bltTkIntProcsPtr->blt_PaintPolygon) /* 92 */
#endif
#ifndef Blt_CreateBrushNotifier
#define Blt_CreateBrushNotifier \
	(bltTkIntProcsPtr->blt_CreateBrushNotifier) /* 93 */
#endif
#ifndef Blt_DeleteBrushNotifier
#define Blt_DeleteBrushNotifier \
	(bltTkIntProcsPtr->blt_DeleteBrushNotifier) /* 94 */
#endif
#ifndef Blt_GetBg
#define Blt_GetBg \
	(bltTkIntProcsPtr->blt_GetBg) /* 95 */
#endif
#ifndef Blt_GetBgFromObj
#define Blt_GetBgFromObj \
	(bltTkIntProcsPtr->blt_GetBgFromObj) /* 96 */
#endif
#ifndef Blt_Bg_BorderColor
#define Blt_Bg_BorderColor \
	(bltTkIntProcsPtr->blt_Bg_BorderColor) /* 97 */
#endif
#ifndef Blt_Bg_Border
#define Blt_Bg_Border \
	(bltTkIntProcsPtr->blt_Bg_Border) /* 98 */
#endif
#ifndef Blt_Bg_PaintBrush
#define Blt_Bg_PaintBrush \
	(bltTkIntProcsPtr->blt_Bg_PaintBrush) /* 99 */
#endif
#ifndef Blt_Bg_Name
#define Blt_Bg_Name \
	(bltTkIntProcsPtr->blt_Bg_Name) /* 100 */
#endif
#ifndef Blt_Bg_Free
#define Blt_Bg_Free \
	(bltTkIntProcsPtr->blt_Bg_Free) /* 101 */
#endif
#ifndef Blt_Bg_DrawRectangle
#define Blt_Bg_DrawRectangle \
	(bltTkIntProcsPtr->blt_Bg_DrawRectangle) /* 102 */
#endif
#ifndef Blt_Bg_FillRectangle
#define Blt_Bg_FillRectangle \
	(bltTkIntProcsPtr->blt_Bg_FillRectangle) /* 103 */
#endif
#ifndef Blt_Bg_DrawPolygon
#define Blt_Bg_DrawPolygon \
	(bltTkIntProcsPtr->blt_Bg_DrawPolygon) /* 104 */
#endif
#ifndef Blt_Bg_FillPolygon
#define Blt_Bg_FillPolygon \
	(bltTkIntProcsPtr->blt_Bg_FillPolygon) /* 105 */
#endif
#ifndef Blt_Bg_GetOrigin
#define Blt_Bg_GetOrigin \
	(bltTkIntProcsPtr->blt_Bg_GetOrigin) /* 106 */
#endif
#ifndef Blt_Bg_SetChangedProc
#define Blt_Bg_SetChangedProc \
	(bltTkIntProcsPtr->blt_Bg_SetChangedProc) /* 107 */
#endif
#ifndef Blt_Bg_SetOrigin
#define Blt_Bg_SetOrigin \
	(bltTkIntProcsPtr->blt_Bg_SetOrigin) /* 108 */
#endif
#ifndef Blt_Bg_DrawFocus
#define Blt_Bg_DrawFocus \
	(bltTkIntProcsPtr->blt_Bg_DrawFocus) /* 109 */
#endif
#ifndef Blt_Bg_BorderGC
#define Blt_Bg_BorderGC \
	(bltTkIntProcsPtr->blt_Bg_BorderGC) /* 110 */
#endif
#ifndef Blt_Bg_SetFromBackground
#define Blt_Bg_SetFromBackground \
	(bltTkIntProcsPtr->blt_Bg_SetFromBackground) /* 111 */
#endif
#ifndef Blt_Bg_UnsetClipRegion
#define Blt_Bg_UnsetClipRegion \
	(bltTkIntProcsPtr->blt_Bg_UnsetClipRegion) /* 112 */
#endif
#ifndef Blt_Bg_SetClipRegion
#define Blt_Bg_SetClipRegion \
	(bltTkIntProcsPtr->blt_Bg_SetClipRegion) /* 113 */
#endif
#ifndef Blt_Bg_GetColor
#define Blt_Bg_GetColor \
	(bltTkIntProcsPtr->blt_Bg_GetColor) /* 114 */
#endif
#ifndef Blt_3DBorder_SetClipRegion
#define Blt_3DBorder_SetClipRegion \
	(bltTkIntProcsPtr->blt_3DBorder_SetClipRegion) /* 115 */
#endif
#ifndef Blt_3DBorder_UnsetClipRegion
#define Blt_3DBorder_UnsetClipRegion \
	(bltTkIntProcsPtr->blt_3DBorder_UnsetClipRegion) /* 116 */
#endif
#ifndef Blt_FreePainter
#define Blt_FreePainter \
	(bltTkIntProcsPtr->blt_FreePainter) /* 117 */
#endif
#ifndef Blt_GetPainter
#define Blt_GetPainter \
	(bltTkIntProcsPtr->blt_GetPainter) /* 118 */
#endif
#ifndef Blt_GetPainterFromDrawable
#define Blt_GetPainterFromDrawable \
	(bltTkIntProcsPtr->blt_GetPainterFromDrawable) /* 119 */
#endif
#ifndef Blt_PainterGC
#define Blt_PainterGC \
	(bltTkIntProcsPtr->blt_PainterGC) /* 120 */
#endif
#ifndef Blt_PainterDepth
#define Blt_PainterDepth \
	(bltTkIntProcsPtr->blt_PainterDepth) /* 121 */
#endif
#ifndef Blt_SetPainterClipRegion
#define Blt_SetPainterClipRegion \
	(bltTkIntProcsPtr->blt_SetPainterClipRegion) /* 122 */
#endif
#ifndef Blt_UnsetPainterClipRegion
#define Blt_UnsetPainterClipRegion \
	(bltTkIntProcsPtr->blt_UnsetPainterClipRegion) /* 123 */
#endif
#ifndef Blt_PaintPicture
#define Blt_PaintPicture \
	(bltTkIntProcsPtr->blt_PaintPicture) /* 124 */
#endif
#ifndef Blt_PaintPictureWithBlend
#define Blt_PaintPictureWithBlend \
	(bltTkIntProcsPtr->blt_PaintPictureWithBlend) /* 125 */
#endif
#ifndef Blt_GetPaletteColors
#define Blt_GetPaletteColors \
	(bltTkIntProcsPtr->blt_GetPaletteColors) /* 126 */
#endif
#ifndef Blt_PaintCheckbox
#define Blt_PaintCheckbox \
	(bltTkIntProcsPtr->blt_PaintCheckbox) /* 127 */
#endif
#ifndef Blt_PaintRadioButton
#define Blt_PaintRadioButton \
	(bltTkIntProcsPtr->blt_PaintRadioButton) /* 128 */
#endif
#ifndef Blt_PaintRadioButtonOld
#define Blt_PaintRadioButtonOld \
	(bltTkIntProcsPtr->blt_PaintRadioButtonOld) /* 129 */
#endif
#ifndef Blt_PaintDelete
#define Blt_PaintDelete \
	(bltTkIntProcsPtr->blt_PaintDelete) /* 130 */
#endif
#ifndef Blt_PaintArrowHead
#define Blt_PaintArrowHead \
	(bltTkIntProcsPtr->blt_PaintArrowHead) /* 131 */
#endif
#ifndef Blt_PaintArrowHead2
#define Blt_PaintArrowHead2 \
	(bltTkIntProcsPtr->blt_PaintArrowHead2) /* 132 */
#endif
#ifndef Blt_PaintChevron
#define Blt_PaintChevron \
	(bltTkIntProcsPtr->blt_PaintChevron) /* 133 */
#endif
#ifndef Blt_PaintArrow
#define Blt_PaintArrow \
	(bltTkIntProcsPtr->blt_PaintArrow) /* 134 */
#endif
#ifndef Blt_GetFont
#define Blt_GetFont \
	(bltTkIntProcsPtr->blt_GetFont) /* 135 */
#endif
#ifndef Blt_AllocFontFromObj
#define Blt_AllocFontFromObj \
	(bltTkIntProcsPtr->blt_AllocFontFromObj) /* 136 */
#endif
#ifndef Blt_DrawWithEllipsis
#define Blt_DrawWithEllipsis \
	(bltTkIntProcsPtr->blt_DrawWithEllipsis) /* 137 */
#endif
#ifndef Blt_GetFontFromObj
#define Blt_GetFontFromObj \
	(bltTkIntProcsPtr->blt_GetFontFromObj) /* 138 */
#endif
#ifndef Blt_Font_GetMetrics
#define Blt_Font_GetMetrics \
	(bltTkIntProcsPtr->blt_Font_GetMetrics) /* 139 */
#endif
#ifndef Blt_TextWidth
#define Blt_TextWidth \
	(bltTkIntProcsPtr->blt_TextWidth) /* 140 */
#endif
#ifndef Blt_Font_GetInterp
#define Blt_Font_GetInterp \
	(bltTkIntProcsPtr->blt_Font_GetInterp) /* 141 */
#endif
#ifndef Blt_Font_GetFile
#define Blt_Font_GetFile \
	(bltTkIntProcsPtr->blt_Font_GetFile) /* 142 */
#endif
#ifndef Blt_DestroyBindingTable
#define Blt_DestroyBindingTable \
	(bltTkIntProcsPtr->blt_DestroyBindingTable) /* 143 */
#endif
#ifndef Blt_CreateBindingTable
#define Blt_CreateBindingTable \
	(bltTkIntProcsPtr->blt_CreateBindingTable) /* 144 */
#endif
#ifndef Blt_ConfigureBindings
#define Blt_ConfigureBindings \
	(bltTkIntProcsPtr->blt_ConfigureBindings) /* 145 */
#endif
#ifndef Blt_ConfigureBindingsFromObj
#define Blt_ConfigureBindingsFromObj \
	(bltTkIntProcsPtr->blt_ConfigureBindingsFromObj) /* 146 */
#endif
#ifndef Blt_PickCurrentItem
#define Blt_PickCurrentItem \
	(bltTkIntProcsPtr->blt_PickCurrentItem) /* 147 */
#endif
#ifndef Blt_DeleteBindings
#define Blt_DeleteBindings \
	(bltTkIntProcsPtr->blt_DeleteBindings) /* 148 */
#endif
#ifndef Blt_MoveBindingTable
#define Blt_MoveBindingTable \
	(bltTkIntProcsPtr->blt_MoveBindingTable) /* 149 */
#endif
#ifndef Blt_Afm_SetPrinting
#define Blt_Afm_SetPrinting \
	(bltTkIntProcsPtr->blt_Afm_SetPrinting) /* 150 */
#endif
#ifndef Blt_Afm_IsPrinting
#define Blt_Afm_IsPrinting \
	(bltTkIntProcsPtr->blt_Afm_IsPrinting) /* 151 */
#endif
#ifndef Blt_Afm_TextWidth
#define Blt_Afm_TextWidth \
	(bltTkIntProcsPtr->blt_Afm_TextWidth) /* 152 */
#endif
#ifndef Blt_Afm_GetMetrics
#define Blt_Afm_GetMetrics \
	(bltTkIntProcsPtr->blt_Afm_GetMetrics) /* 153 */
#endif
#ifndef Blt_Afm_SetDotsPerInch
#define Blt_Afm_SetDotsPerInch \
	(bltTkIntProcsPtr->blt_Afm_SetDotsPerInch) /* 154 */
#endif
#ifndef Blt_Afm_GetPostscriptFamily
#define Blt_Afm_GetPostscriptFamily \
	(bltTkIntProcsPtr->blt_Afm_GetPostscriptFamily) /* 155 */
#endif
#ifndef Blt_Afm_GetPostscriptName
#define Blt_Afm_GetPostscriptName \
	(bltTkIntProcsPtr->blt_Afm_GetPostscriptName) /* 156 */
#endif
#ifndef Blt_DrawText
#define Blt_DrawText \
	(bltTkIntProcsPtr->blt_DrawText) /* 157 */
#endif
#ifndef Blt_DrawText2
#define Blt_DrawText2 \
	(bltTkIntProcsPtr->blt_DrawText2) /* 158 */
#endif
#ifndef Blt_DrawTextWithRotatedFont
#define Blt_DrawTextWithRotatedFont \
	(bltTkIntProcsPtr->blt_DrawTextWithRotatedFont) /* 159 */
#endif
#ifndef Blt_DrawLayout
#define Blt_DrawLayout \
	(bltTkIntProcsPtr->blt_DrawLayout) /* 160 */
#endif
#ifndef Blt_GetTextExtents
#define Blt_GetTextExtents \
	(bltTkIntProcsPtr->blt_GetTextExtents) /* 161 */
#endif
#ifndef Blt_MeasureText
#define Blt_MeasureText \
	(bltTkIntProcsPtr->blt_MeasureText) /* 162 */
#endif
#ifndef Blt_RotateStartingTextPositions
#define Blt_RotateStartingTextPositions \
	(bltTkIntProcsPtr->blt_RotateStartingTextPositions) /* 163 */
#endif
#ifndef Blt_TkTextLayout_CharBbox
#define Blt_TkTextLayout_CharBbox \
	(bltTkIntProcsPtr->blt_TkTextLayout_CharBbox) /* 164 */
#endif
#ifndef Blt_TkTextLayout_Compute
#define Blt_TkTextLayout_Compute \
	(bltTkIntProcsPtr->blt_TkTextLayout_Compute) /* 165 */
#endif
#ifndef Blt_TkTextLayout_Draw
#define Blt_TkTextLayout_Draw \
	(bltTkIntProcsPtr->blt_TkTextLayout_Draw) /* 166 */
#endif
#ifndef Blt_TkTextLayout_Free
#define Blt_TkTextLayout_Free \
	(bltTkIntProcsPtr->blt_TkTextLayout_Free) /* 167 */
#endif
#ifndef Blt_TkTextLayout_UnderlineSingleChar
#define Blt_TkTextLayout_UnderlineSingleChar \
	(bltTkIntProcsPtr->blt_TkTextLayout_UnderlineSingleChar) /* 168 */
#endif
#ifndef Blt_Ts_Bitmap
#define Blt_Ts_Bitmap \
	(bltTkIntProcsPtr->blt_Ts_Bitmap) /* 169 */
#endif
#ifndef Blt_Ts_CreateLayout
#define Blt_Ts_CreateLayout \
	(bltTkIntProcsPtr->blt_Ts_CreateLayout) /* 170 */
#endif
#ifndef Blt_Ts_DrawLayout
#define Blt_Ts_DrawLayout \
	(bltTkIntProcsPtr->blt_Ts_DrawLayout) /* 171 */
#endif
#ifndef Blt_Ts_DrawText
#define Blt_Ts_DrawText \
	(bltTkIntProcsPtr->blt_Ts_DrawText) /* 172 */
#endif
#ifndef Blt_Ts_FreeStyle
#define Blt_Ts_FreeStyle \
	(bltTkIntProcsPtr->blt_Ts_FreeStyle) /* 173 */
#endif
#ifndef Blt_Ts_GetExtents
#define Blt_Ts_GetExtents \
	(bltTkIntProcsPtr->blt_Ts_GetExtents) /* 174 */
#endif
#ifndef Blt_Ts_ResetStyle
#define Blt_Ts_ResetStyle \
	(bltTkIntProcsPtr->blt_Ts_ResetStyle) /* 175 */
#endif
#ifndef Blt_Ts_SetDrawStyle
#define Blt_Ts_SetDrawStyle \
	(bltTkIntProcsPtr->blt_Ts_SetDrawStyle) /* 176 */
#endif
#ifndef Blt_Ts_TitleLayout
#define Blt_Ts_TitleLayout \
	(bltTkIntProcsPtr->blt_Ts_TitleLayout) /* 177 */
#endif
#ifndef Blt_Ts_UnderlineChars
#define Blt_Ts_UnderlineChars \
	(bltTkIntProcsPtr->blt_Ts_UnderlineChars) /* 178 */
#endif
#ifndef Blt_GetPicaFromObj
#define Blt_GetPicaFromObj \
	(bltTkIntProcsPtr->blt_GetPicaFromObj) /* 179 */
#endif
#ifndef Blt_GetPicaPadFromObj
#define Blt_GetPicaPadFromObj \
	(bltTkIntProcsPtr->blt_GetPicaPadFromObj) /* 180 */
#endif
#ifndef Blt_Image_IsDeleted
#define Blt_Image_IsDeleted \
	(bltTkIntProcsPtr->blt_Image_IsDeleted) /* 181 */
#endif
#ifndef Blt_Image_GetMaster
#define Blt_Image_GetMaster \
	(bltTkIntProcsPtr->blt_Image_GetMaster) /* 182 */
#endif
#ifndef Blt_Image_GetType
#define Blt_Image_GetType \
	(bltTkIntProcsPtr->blt_Image_GetType) /* 183 */
#endif
#ifndef Blt_Image_GetInstanceData
#define Blt_Image_GetInstanceData \
	(bltTkIntProcsPtr->blt_Image_GetInstanceData) /* 184 */
#endif
#ifndef Blt_Image_GetMasterData
#define Blt_Image_GetMasterData \
	(bltTkIntProcsPtr->blt_Image_GetMasterData) /* 185 */
#endif
#ifndef Blt_Image_Name
#define Blt_Image_Name \
	(bltTkIntProcsPtr->blt_Image_Name) /* 186 */
#endif
#ifndef Blt_Image_NameOfType
#define Blt_Image_NameOfType \
	(bltTkIntProcsPtr->blt_Image_NameOfType) /* 187 */
#endif
#ifndef Blt_Pdf_Append
#define Blt_Pdf_Append \
	(bltTkIntProcsPtr->blt_Pdf_Append) /* 188 */
#endif
#ifndef Blt_Pdf_AppendBytes
#define Blt_Pdf_AppendBytes \
	(bltTkIntProcsPtr->blt_Pdf_AppendBytes) /* 189 */
#endif
#ifndef Blt_Pdf_Create
#define Blt_Pdf_Create \
	(bltTkIntProcsPtr->blt_Pdf_Create) /* 190 */
#endif
#ifndef Blt_Pdf_Destroy
#define Blt_Pdf_Destroy \
	(bltTkIntProcsPtr->blt_Pdf_Destroy) /* 191 */
#endif
#ifndef Blt_Pdf_Finish
#define Blt_Pdf_Finish \
	(bltTkIntProcsPtr->blt_Pdf_Finish) /* 192 */
#endif
#ifndef Blt_Pdf_Format
#define Blt_Pdf_Format \
	(bltTkIntProcsPtr->blt_Pdf_Format) /* 193 */
#endif
#ifndef Blt_Pdf_GetClientData
#define Blt_Pdf_GetClientData \
	(bltTkIntProcsPtr->blt_Pdf_GetClientData) /* 194 */
#endif
#ifndef Blt_Pdf_GetColorSpace
#define Blt_Pdf_GetColorSpace \
	(bltTkIntProcsPtr->blt_Pdf_GetColorSpace) /* 195 */
#endif
#ifndef Blt_Pdf_GetDBuffer
#define Blt_Pdf_GetDBuffer \
	(bltTkIntProcsPtr->blt_Pdf_GetDBuffer) /* 196 */
#endif
#ifndef Blt_Pdf_GetPage
#define Blt_Pdf_GetPage \
	(bltTkIntProcsPtr->blt_Pdf_GetPage) /* 197 */
#endif
#ifndef Blt_Pdf_GetScratchBuffer
#define Blt_Pdf_GetScratchBuffer \
	(bltTkIntProcsPtr->blt_Pdf_GetScratchBuffer) /* 198 */
#endif
#ifndef Blt_Pdf_GetString
#define Blt_Pdf_GetString \
	(bltTkIntProcsPtr->blt_Pdf_GetString) /* 199 */
#endif
#ifndef Blt_Pdf_GetValue
#define Blt_Pdf_GetValue \
	(bltTkIntProcsPtr->blt_Pdf_GetValue) /* 200 */
#endif
#ifndef Blt_Pdf_Line
#define Blt_Pdf_Line \
	(bltTkIntProcsPtr->blt_Pdf_Line) /* 201 */
#endif
#ifndef Blt_Pdf_NextObjectId
#define Blt_Pdf_NextObjectId \
	(bltTkIntProcsPtr->blt_Pdf_NextObjectId) /* 202 */
#endif
#ifndef Blt_Pdf_Offset
#define Blt_Pdf_Offset \
	(bltTkIntProcsPtr->blt_Pdf_Offset) /* 203 */
#endif
#ifndef Blt_Pdf_Polygon
#define Blt_Pdf_Polygon \
	(bltTkIntProcsPtr->blt_Pdf_Polygon) /* 204 */
#endif
#ifndef Blt_Pdf_Polyline
#define Blt_Pdf_Polyline \
	(bltTkIntProcsPtr->blt_Pdf_Polyline) /* 205 */
#endif
#ifndef Blt_Pdf_PolylineFromXPoints
#define Blt_Pdf_PolylineFromXPoints \
	(bltTkIntProcsPtr->blt_Pdf_PolylineFromXPoints) /* 206 */
#endif
#ifndef Blt_Pdf_Rectangle
#define Blt_Pdf_Rectangle \
	(bltTkIntProcsPtr->blt_Pdf_Rectangle) /* 207 */
#endif
#ifndef Blt_Pdf_Rectangle2
#define Blt_Pdf_Rectangle2 \
	(bltTkIntProcsPtr->blt_Pdf_Rectangle2) /* 208 */
#endif
#ifndef Blt_Pdf_SaveFile
#define Blt_Pdf_SaveFile \
	(bltTkIntProcsPtr->blt_Pdf_SaveFile) /* 209 */
#endif
#ifndef Blt_Pdf_SetClientData
#define Blt_Pdf_SetClientData \
	(bltTkIntProcsPtr->blt_Pdf_SetClientData) /* 210 */
#endif
#ifndef Blt_Pdf_SetPage
#define Blt_Pdf_SetPage \
	(bltTkIntProcsPtr->blt_Pdf_SetPage) /* 211 */
#endif
#ifndef Blt_Pdf_SetPrinting
#define Blt_Pdf_SetPrinting \
	(bltTkIntProcsPtr->blt_Pdf_SetPrinting) /* 212 */
#endif
#ifndef Blt_Pdf_SetStreamFinish
#define Blt_Pdf_SetStreamFinish \
	(bltTkIntProcsPtr->blt_Pdf_SetStreamFinish) /* 213 */
#endif
#ifndef Blt_Pdf_SetStreamStart
#define Blt_Pdf_SetStreamStart \
	(bltTkIntProcsPtr->blt_Pdf_SetStreamStart) /* 214 */
#endif
#ifndef Blt_Pdf_Start
#define Blt_Pdf_Start \
	(bltTkIntProcsPtr->blt_Pdf_Start) /* 215 */
#endif
#ifndef Blt_Pdf_StreamLength
#define Blt_Pdf_StreamLength \
	(bltTkIntProcsPtr->blt_Pdf_StreamLength) /* 216 */
#endif
#ifndef Blt_Pdf_ComputePageLayout
#define Blt_Pdf_ComputePageLayout \
	(bltTkIntProcsPtr->blt_Pdf_ComputePageLayout) /* 217 */
#endif
#ifndef Blt_Pdf_Draw3DRectangle
#define Blt_Pdf_Draw3DRectangle \
	(bltTkIntProcsPtr->blt_Pdf_Draw3DRectangle) /* 218 */
#endif
#ifndef Blt_Pdf_DrawCircle
#define Blt_Pdf_DrawCircle \
	(bltTkIntProcsPtr->blt_Pdf_DrawCircle) /* 219 */
#endif
#ifndef Blt_Pdf_DrawLine
#define Blt_Pdf_DrawLine \
	(bltTkIntProcsPtr->blt_Pdf_DrawLine) /* 220 */
#endif
#ifndef Blt_Pdf_DrawOval
#define Blt_Pdf_DrawOval \
	(bltTkIntProcsPtr->blt_Pdf_DrawOval) /* 221 */
#endif
#ifndef Blt_Pdf_DrawPolyline
#define Blt_Pdf_DrawPolyline \
	(bltTkIntProcsPtr->blt_Pdf_DrawPolyline) /* 222 */
#endif
#ifndef Blt_Pdf_DrawSegments2d
#define Blt_Pdf_DrawSegments2d \
	(bltTkIntProcsPtr->blt_Pdf_DrawSegments2d) /* 223 */
#endif
#ifndef Blt_Pdf_DrawText
#define Blt_Pdf_DrawText \
	(bltTkIntProcsPtr->blt_Pdf_DrawText) /* 224 */
#endif
#ifndef Blt_Pdf_Fill3DRectangle
#define Blt_Pdf_Fill3DRectangle \
	(bltTkIntProcsPtr->blt_Pdf_Fill3DRectangle) /* 225 */
#endif
#ifndef Blt_Pdf_FillCircle
#define Blt_Pdf_FillCircle \
	(bltTkIntProcsPtr->blt_Pdf_FillCircle) /* 226 */
#endif
#ifndef Blt_Pdf_FillOval
#define Blt_Pdf_FillOval \
	(bltTkIntProcsPtr->blt_Pdf_FillOval) /* 227 */
#endif
#ifndef Blt_Pdf_GetImageFlags
#define Blt_Pdf_GetImageFlags \
	(bltTkIntProcsPtr->blt_Pdf_GetImageFlags) /* 228 */
#endif
#ifndef Blt_Pdf_GetImageId
#define Blt_Pdf_GetImageId \
	(bltTkIntProcsPtr->blt_Pdf_GetImageId) /* 229 */
#endif
#ifndef Blt_Pdf_GetPicture
#define Blt_Pdf_GetPicture \
	(bltTkIntProcsPtr->blt_Pdf_GetPicture) /* 230 */
#endif
#ifndef Blt_Pdf_GetTkImage
#define Blt_Pdf_GetTkImage \
	(bltTkIntProcsPtr->blt_Pdf_GetTkImage) /* 231 */
#endif
#ifndef Blt_Pdf_SetClearBackground
#define Blt_Pdf_SetClearBackground \
	(bltTkIntProcsPtr->blt_Pdf_SetClearBackground) /* 232 */
#endif
#ifndef Blt_Pdf_SetFillColor
#define Blt_Pdf_SetFillColor \
	(bltTkIntProcsPtr->blt_Pdf_SetFillColor) /* 233 */
#endif
#ifndef Blt_Pdf_SetStipple
#define Blt_Pdf_SetStipple \
	(bltTkIntProcsPtr->blt_Pdf_SetStipple) /* 234 */
#endif
#ifndef Blt_Pdf_SetStrokeColor
#define Blt_Pdf_SetStrokeColor \
	(bltTkIntProcsPtr->blt_Pdf_SetStrokeColor) /* 235 */
#endif
#ifndef Blt_Pdf_FillPolygon
#define Blt_Pdf_FillPolygon \
	(bltTkIntProcsPtr->blt_Pdf_FillPolygon) /* 236 */
#endif
#ifndef Blt_Pdf_XFillRectangle
#define Blt_Pdf_XFillRectangle \
	(bltTkIntProcsPtr->blt_Pdf_XFillRectangle) /* 237 */
#endif
#ifndef Blt_Pdf_XFillRectangles
#define Blt_Pdf_XFillRectangles \
	(bltTkIntProcsPtr->blt_Pdf_XFillRectangles) /* 238 */
#endif
#ifndef Blt_Pdf_XSetCapStyle
#define Blt_Pdf_XSetCapStyle \
	(bltTkIntProcsPtr->blt_Pdf_XSetCapStyle) /* 239 */
#endif
#ifndef Blt_Pdf_XSetDashes
#define Blt_Pdf_XSetDashes \
	(bltTkIntProcsPtr->blt_Pdf_XSetDashes) /* 240 */
#endif
#ifndef Blt_Pdf_XSetFont
#define Blt_Pdf_XSetFont \
	(bltTkIntProcsPtr->blt_Pdf_XSetFont) /* 241 */
#endif
#ifndef Blt_Pdf_XSetJoinStyle
#define Blt_Pdf_XSetJoinStyle \
	(bltTkIntProcsPtr->blt_Pdf_XSetJoinStyle) /* 242 */
#endif
#ifndef Blt_Pdf_XSetLineAttributes
#define Blt_Pdf_XSetLineAttributes \
	(bltTkIntProcsPtr->blt_Pdf_XSetLineAttributes) /* 243 */
#endif
#ifndef Blt_Pdf_XSetLineWidth
#define Blt_Pdf_XSetLineWidth \
	(bltTkIntProcsPtr->blt_Pdf_XSetLineWidth) /* 244 */
#endif
#ifndef Blt_Ps_Create
#define Blt_Ps_Create \
	(bltTkIntProcsPtr->blt_Ps_Create) /* 245 */
#endif
#ifndef Blt_Ps_Free
#define Blt_Ps_Free \
	(bltTkIntProcsPtr->blt_Ps_Free) /* 246 */
#endif
#ifndef Blt_Ps_GetValue
#define Blt_Ps_GetValue \
	(bltTkIntProcsPtr->blt_Ps_GetValue) /* 247 */
#endif
#ifndef Blt_Ps_GetDBuffer
#define Blt_Ps_GetDBuffer \
	(bltTkIntProcsPtr->blt_Ps_GetDBuffer) /* 248 */
#endif
#ifndef Blt_Ps_GetScratchBuffer
#define Blt_Ps_GetScratchBuffer \
	(bltTkIntProcsPtr->blt_Ps_GetScratchBuffer) /* 249 */
#endif
#ifndef Blt_Ps_SetInterp
#define Blt_Ps_SetInterp \
	(bltTkIntProcsPtr->blt_Ps_SetInterp) /* 250 */
#endif
#ifndef Blt_Ps_Append
#define Blt_Ps_Append \
	(bltTkIntProcsPtr->blt_Ps_Append) /* 251 */
#endif
#ifndef Blt_Ps_AppendBytes
#define Blt_Ps_AppendBytes \
	(bltTkIntProcsPtr->blt_Ps_AppendBytes) /* 252 */
#endif
#ifndef Blt_Ps_VarAppend
#define Blt_Ps_VarAppend \
	(bltTkIntProcsPtr->blt_Ps_VarAppend) /* 253 */
#endif
#ifndef Blt_Ps_Format
#define Blt_Ps_Format \
	(bltTkIntProcsPtr->blt_Ps_Format) /* 254 */
#endif
#ifndef Blt_Ps_SetClearBackground
#define Blt_Ps_SetClearBackground \
	(bltTkIntProcsPtr->blt_Ps_SetClearBackground) /* 255 */
#endif
#ifndef Blt_Ps_IncludeFile
#define Blt_Ps_IncludeFile \
	(bltTkIntProcsPtr->blt_Ps_IncludeFile) /* 256 */
#endif
#ifndef Blt_Ps_ComputeBoundingBox
#define Blt_Ps_ComputeBoundingBox \
	(bltTkIntProcsPtr->blt_Ps_ComputeBoundingBox) /* 257 */
#endif
#ifndef Blt_Ps_DrawPicture
#define Blt_Ps_DrawPicture \
	(bltTkIntProcsPtr->blt_Ps_DrawPicture) /* 258 */
#endif
#ifndef Blt_Ps_Rectangle
#define Blt_Ps_Rectangle \
	(bltTkIntProcsPtr->blt_Ps_Rectangle) /* 259 */
#endif
#ifndef Blt_Ps_Rectangle2
#define Blt_Ps_Rectangle2 \
	(bltTkIntProcsPtr->blt_Ps_Rectangle2) /* 260 */
#endif
#ifndef Blt_Ps_SaveFile
#define Blt_Ps_SaveFile \
	(bltTkIntProcsPtr->blt_Ps_SaveFile) /* 261 */
#endif
#ifndef Blt_Ps_PixelToPostScript
#define Blt_Ps_PixelToPostScript \
	(bltTkIntProcsPtr->blt_Ps_PixelToPostScript) /* 262 */
#endif
#ifndef Blt_Ps_GetClientData
#define Blt_Ps_GetClientData \
	(bltTkIntProcsPtr->blt_Ps_GetClientData) /* 263 */
#endif
#ifndef Blt_Ps_SetClientData
#define Blt_Ps_SetClientData \
	(bltTkIntProcsPtr->blt_Ps_SetClientData) /* 264 */
#endif
#ifndef Blt_Ps_XSetLineWidth
#define Blt_Ps_XSetLineWidth \
	(bltTkIntProcsPtr->blt_Ps_XSetLineWidth) /* 265 */
#endif
#ifndef Blt_Ps_XSetBackground
#define Blt_Ps_XSetBackground \
	(bltTkIntProcsPtr->blt_Ps_XSetBackground) /* 266 */
#endif
#ifndef Blt_Ps_XSetBitmapData
#define Blt_Ps_XSetBitmapData \
	(bltTkIntProcsPtr->blt_Ps_XSetBitmapData) /* 267 */
#endif
#ifndef Blt_Ps_XSetForeground
#define Blt_Ps_XSetForeground \
	(bltTkIntProcsPtr->blt_Ps_XSetForeground) /* 268 */
#endif
#ifndef Blt_Ps_XSetFont
#define Blt_Ps_XSetFont \
	(bltTkIntProcsPtr->blt_Ps_XSetFont) /* 269 */
#endif
#ifndef Blt_Ps_XSetDashes
#define Blt_Ps_XSetDashes \
	(bltTkIntProcsPtr->blt_Ps_XSetDashes) /* 270 */
#endif
#ifndef Blt_Ps_XSetLineAttributes
#define Blt_Ps_XSetLineAttributes \
	(bltTkIntProcsPtr->blt_Ps_XSetLineAttributes) /* 271 */
#endif
#ifndef Blt_Ps_StippleFill
#define Blt_Ps_StippleFill \
	(bltTkIntProcsPtr->blt_Ps_StippleFill) /* 272 */
#endif
#ifndef Blt_Ps_Polyline
#define Blt_Ps_Polyline \
	(bltTkIntProcsPtr->blt_Ps_Polyline) /* 273 */
#endif
#ifndef Blt_Ps_XDrawLines
#define Blt_Ps_XDrawLines \
	(bltTkIntProcsPtr->blt_Ps_XDrawLines) /* 274 */
#endif
#ifndef Blt_Ps_XDrawSegments
#define Blt_Ps_XDrawSegments \
	(bltTkIntProcsPtr->blt_Ps_XDrawSegments) /* 275 */
#endif
#ifndef Blt_Ps_DrawPolyline
#define Blt_Ps_DrawPolyline \
	(bltTkIntProcsPtr->blt_Ps_DrawPolyline) /* 276 */
#endif
#ifndef Blt_Ps_DrawCircle
#define Blt_Ps_DrawCircle \
	(bltTkIntProcsPtr->blt_Ps_DrawCircle) /* 277 */
#endif
#ifndef Blt_Ps_DrawOval
#define Blt_Ps_DrawOval \
	(bltTkIntProcsPtr->blt_Ps_DrawOval) /* 278 */
#endif
#ifndef Blt_Ps_DrawSegments2d
#define Blt_Ps_DrawSegments2d \
	(bltTkIntProcsPtr->blt_Ps_DrawSegments2d) /* 279 */
#endif
#ifndef Blt_Ps_Draw3DRectangle
#define Blt_Ps_Draw3DRectangle \
	(bltTkIntProcsPtr->blt_Ps_Draw3DRectangle) /* 280 */
#endif
#ifndef Blt_Ps_Fill3DRectangle
#define Blt_Ps_Fill3DRectangle \
	(bltTkIntProcsPtr->blt_Ps_Fill3DRectangle) /* 281 */
#endif
#ifndef Blt_Ps_FillRectangle
#define Blt_Ps_FillRectangle \
	(bltTkIntProcsPtr->blt_Ps_FillRectangle) /* 282 */
#endif
#ifndef Blt_Ps_XFillRectangles
#define Blt_Ps_XFillRectangles \
	(bltTkIntProcsPtr->blt_Ps_XFillRectangles) /* 283 */
#endif
#ifndef Blt_Ps_FillPolygon
#define Blt_Ps_FillPolygon \
	(bltTkIntProcsPtr->blt_Ps_FillPolygon) /* 284 */
#endif
#ifndef Blt_Ps_DrawPhoto
#define Blt_Ps_DrawPhoto \
	(bltTkIntProcsPtr->blt_Ps_DrawPhoto) /* 285 */
#endif
#ifndef Blt_Ps_XDrawWindow
#define Blt_Ps_XDrawWindow \
	(bltTkIntProcsPtr->blt_Ps_XDrawWindow) /* 286 */
#endif
#ifndef Blt_Ps_DrawText
#define Blt_Ps_DrawText \
	(bltTkIntProcsPtr->blt_Ps_DrawText) /* 287 */
#endif
#ifndef Blt_Ps_DrawBitmap
#define Blt_Ps_DrawBitmap \
	(bltTkIntProcsPtr->blt_Ps_DrawBitmap) /* 288 */
#endif
#ifndef Blt_Ps_XSetCapStyle
#define Blt_Ps_XSetCapStyle \
	(bltTkIntProcsPtr->blt_Ps_XSetCapStyle) /* 289 */
#endif
#ifndef Blt_Ps_XSetJoinStyle
#define Blt_Ps_XSetJoinStyle \
	(bltTkIntProcsPtr->blt_Ps_XSetJoinStyle) /* 290 */
#endif
#ifndef Blt_Ps_PolylineFromXPoints
#define Blt_Ps_PolylineFromXPoints \
	(bltTkIntProcsPtr->blt_Ps_PolylineFromXPoints) /* 291 */
#endif
#ifndef Blt_Ps_Polygon
#define Blt_Ps_Polygon \
	(bltTkIntProcsPtr->blt_Ps_Polygon) /* 292 */
#endif
#ifndef Blt_Ps_SetPrinting
#define Blt_Ps_SetPrinting \
	(bltTkIntProcsPtr->blt_Ps_SetPrinting) /* 293 */
#endif
#ifndef Blt_Ps_TextString
#define Blt_Ps_TextString \
	(bltTkIntProcsPtr->blt_Ps_TextString) /* 294 */
#endif
#ifndef Blt_Ps_GetString
#define Blt_Ps_GetString \
	(bltTkIntProcsPtr->blt_Ps_GetString) /* 295 */
#endif
#ifndef Blt_Ps_SetStrokeColor
#define Blt_Ps_SetStrokeColor \
	(bltTkIntProcsPtr->blt_Ps_SetStrokeColor) /* 296 */
#endif
#ifndef Blt_Ps_SetFillColor
#define Blt_Ps_SetFillColor \
	(bltTkIntProcsPtr->blt_Ps_SetFillColor) /* 297 */
#endif
#ifndef Blt_GetStyledText
#define Blt_GetStyledText \
	(bltTkIntProcsPtr->blt_GetStyledText) /* 298 */
#endif
#ifndef Blt_DrawStyledText
#define Blt_DrawStyledText \
	(bltTkIntProcsPtr->blt_DrawStyledText) /* 299 */
#endif
#ifndef Blt_FreeStyledText
#define Blt_FreeStyledText \
	(bltTkIntProcsPtr->blt_FreeStyledText) /* 300 */
#endif
#ifndef Blt_LayoutStyledText
#define Blt_LayoutStyledText \
	(bltTkIntProcsPtr->blt_LayoutStyledText) /* 301 */
#endif
#ifndef Blt_GetStyledTextExtents
#define Blt_GetStyledTextExtents \
	(bltTkIntProcsPtr->blt_GetStyledTextExtents) /* 302 */
#endif
#ifndef Blt_IsStyledText
#define Blt_IsStyledText \
	(bltTkIntProcsPtr->blt_IsStyledText) /* 303 */
#endif
#ifndef Blt_NameOfStyledText
#define Blt_NameOfStyledText \
	(bltTkIntProcsPtr->blt_NameOfStyledText) /* 304 */
#endif
#ifndef Blt_Svg_SetInterpResult
#define Blt_Svg_SetInterpResult \
	(bltTkIntProcsPtr->blt_Svg_SetInterpResult) /* 305 */
#endif
#ifndef Blt_Svg_NextId
#define Blt_Svg_NextId \
	(bltTkIntProcsPtr->blt_Svg_NextId) /* 306 */
#endif
#ifndef Blt_Svg_ClipRectangle
#define Blt_Svg_ClipRectangle \
	(bltTkIntProcsPtr->blt_Svg_ClipRectangle) /* 307 */
#endif
#ifndef Blt_Svg_Polygon
#define Blt_Svg_Polygon \
	(bltTkIntProcsPtr->blt_Svg_Polygon) /* 308 */
#endif
#ifndef Blt_Svg_Circle
#define Blt_Svg_Circle \
	(bltTkIntProcsPtr->blt_Svg_Circle) /* 309 */
#endif
#ifndef Blt_Svg_Oval
#define Blt_Svg_Oval \
	(bltTkIntProcsPtr->blt_Svg_Oval) /* 310 */
#endif
#ifndef Blt_Svg_Line
#define Blt_Svg_Line \
	(bltTkIntProcsPtr->blt_Svg_Line) /* 311 */
#endif
#ifndef Blt_Svg_Rectangle
#define Blt_Svg_Rectangle \
	(bltTkIntProcsPtr->blt_Svg_Rectangle) /* 312 */
#endif
#ifndef Blt_Svg_RectangleUsingCorners
#define Blt_Svg_RectangleUsingCorners \
	(bltTkIntProcsPtr->blt_Svg_RectangleUsingCorners) /* 313 */
#endif
#ifndef Blt_Svg_Create
#define Blt_Svg_Create \
	(bltTkIntProcsPtr->blt_Svg_Create) /* 314 */
#endif
#ifndef Blt_Svg_SetPage
#define Blt_Svg_SetPage \
	(bltTkIntProcsPtr->blt_Svg_SetPage) /* 315 */
#endif
#ifndef Blt_Svg_Destroy
#define Blt_Svg_Destroy \
	(bltTkIntProcsPtr->blt_Svg_Destroy) /* 316 */
#endif
#ifndef Blt_Svg_GetValue
#define Blt_Svg_GetValue \
	(bltTkIntProcsPtr->blt_Svg_GetValue) /* 317 */
#endif
#ifndef Blt_Svg_Append
#define Blt_Svg_Append \
	(bltTkIntProcsPtr->blt_Svg_Append) /* 318 */
#endif
#ifndef Blt_Svg_AppendBytes
#define Blt_Svg_AppendBytes \
	(bltTkIntProcsPtr->blt_Svg_AppendBytes) /* 319 */
#endif
#ifndef Blt_Svg_Format
#define Blt_Svg_Format \
	(bltTkIntProcsPtr->blt_Svg_Format) /* 320 */
#endif
#ifndef Blt_Svg_DrawPicture
#define Blt_Svg_DrawPicture \
	(bltTkIntProcsPtr->blt_Svg_DrawPicture) /* 321 */
#endif
#ifndef Blt_Svg_GetClientData
#define Blt_Svg_GetClientData \
	(bltTkIntProcsPtr->blt_Svg_GetClientData) /* 322 */
#endif
#ifndef Blt_Svg_SetClientData
#define Blt_Svg_SetClientData \
	(bltTkIntProcsPtr->blt_Svg_SetClientData) /* 323 */
#endif
#ifndef Blt_Svg_AttributeAppend
#define Blt_Svg_AttributeAppend \
	(bltTkIntProcsPtr->blt_Svg_AttributeAppend) /* 324 */
#endif
#ifndef Blt_Svg_FormatAttribute
#define Blt_Svg_FormatAttribute \
	(bltTkIntProcsPtr->blt_Svg_FormatAttribute) /* 325 */
#endif
#ifndef Blt_Svg_GetAttributes
#define Blt_Svg_GetAttributes \
	(bltTkIntProcsPtr->blt_Svg_GetAttributes) /* 326 */
#endif
#ifndef Blt_Svg_ResetAttributes
#define Blt_Svg_ResetAttributes \
	(bltTkIntProcsPtr->blt_Svg_ResetAttributes) /* 327 */
#endif
#ifndef Blt_Svg_SetLineWidth
#define Blt_Svg_SetLineWidth \
	(bltTkIntProcsPtr->blt_Svg_SetLineWidth) /* 328 */
#endif
#ifndef Blt_Svg_SetDashes
#define Blt_Svg_SetDashes \
	(bltTkIntProcsPtr->blt_Svg_SetDashes) /* 329 */
#endif
#ifndef Blt_Svg_XSetLineWidth
#define Blt_Svg_XSetLineWidth \
	(bltTkIntProcsPtr->blt_Svg_XSetLineWidth) /* 330 */
#endif
#ifndef Blt_Svg_XSetBackground
#define Blt_Svg_XSetBackground \
	(bltTkIntProcsPtr->blt_Svg_XSetBackground) /* 331 */
#endif
#ifndef Blt_Svg_XSetBitmapData
#define Blt_Svg_XSetBitmapData \
	(bltTkIntProcsPtr->blt_Svg_XSetBitmapData) /* 332 */
#endif
#ifndef Blt_Svg_XSetForeground
#define Blt_Svg_XSetForeground \
	(bltTkIntProcsPtr->blt_Svg_XSetForeground) /* 333 */
#endif
#ifndef Blt_Svg_XSetFont
#define Blt_Svg_XSetFont \
	(bltTkIntProcsPtr->blt_Svg_XSetFont) /* 334 */
#endif
#ifndef Blt_Svg_XSetDashes
#define Blt_Svg_XSetDashes \
	(bltTkIntProcsPtr->blt_Svg_XSetDashes) /* 335 */
#endif
#ifndef Blt_Svg_XSetLineAttributes
#define Blt_Svg_XSetLineAttributes \
	(bltTkIntProcsPtr->blt_Svg_XSetLineAttributes) /* 336 */
#endif
#ifndef Blt_Svg_SetStipple
#define Blt_Svg_SetStipple \
	(bltTkIntProcsPtr->blt_Svg_SetStipple) /* 337 */
#endif
#ifndef Blt_Svg_Polyline
#define Blt_Svg_Polyline \
	(bltTkIntProcsPtr->blt_Svg_Polyline) /* 338 */
#endif
#ifndef Blt_Svg_DrawSegments2d
#define Blt_Svg_DrawSegments2d \
	(bltTkIntProcsPtr->blt_Svg_DrawSegments2d) /* 339 */
#endif
#ifndef Blt_Svg_Draw3DRectangle
#define Blt_Svg_Draw3DRectangle \
	(bltTkIntProcsPtr->blt_Svg_Draw3DRectangle) /* 340 */
#endif
#ifndef Blt_Svg_Fill3DRectangle
#define Blt_Svg_Fill3DRectangle \
	(bltTkIntProcsPtr->blt_Svg_Fill3DRectangle) /* 341 */
#endif
#ifndef Blt_Svg_XFillRectangles
#define Blt_Svg_XFillRectangles \
	(bltTkIntProcsPtr->blt_Svg_XFillRectangles) /* 342 */
#endif
#ifndef Blt_Svg_DrawText
#define Blt_Svg_DrawText \
	(bltTkIntProcsPtr->blt_Svg_DrawText) /* 343 */
#endif
#ifndef Blt_Svg_XSetCapStyle
#define Blt_Svg_XSetCapStyle \
	(bltTkIntProcsPtr->blt_Svg_XSetCapStyle) /* 344 */
#endif
#ifndef Blt_Svg_XSetJoinStyle
#define Blt_Svg_XSetJoinStyle \
	(bltTkIntProcsPtr->blt_Svg_XSetJoinStyle) /* 345 */
#endif
#ifndef Blt_Svg_SetStrokeColor
#define Blt_Svg_SetStrokeColor \
	(bltTkIntProcsPtr->blt_Svg_SetStrokeColor) /* 346 */
#endif
#ifndef Blt_Svg_SetFillColor
#define Blt_Svg_SetFillColor \
	(bltTkIntProcsPtr->blt_Svg_SetFillColor) /* 347 */
#endif
#ifndef Blt_Svg_PixelToSvg
#define Blt_Svg_PixelToSvg \
	(bltTkIntProcsPtr->blt_Svg_PixelToSvg) /* 348 */
#endif
#ifndef Blt_Svg_XFillRectangle
#define Blt_Svg_XFillRectangle \
	(bltTkIntProcsPtr->blt_Svg_XFillRectangle) /* 349 */
#endif
#ifndef Blt_Svg_XDrawRectangle
#define Blt_Svg_XDrawRectangle \
	(bltTkIntProcsPtr->blt_Svg_XDrawRectangle) /* 350 */
#endif
#ifndef Blt_SetDashes
#define Blt_SetDashes \
	(bltTkIntProcsPtr->blt_SetDashes) /* 351 */
#endif
#ifndef Blt_ResetLimits
#define Blt_ResetLimits \
	(bltTkIntProcsPtr->blt_ResetLimits) /* 352 */
#endif
#ifndef Blt_GetLimitsFromObj
#define Blt_GetLimitsFromObj \
	(bltTkIntProcsPtr->blt_GetLimitsFromObj) /* 353 */
#endif
#ifndef Blt_ConfigureInfoFromObj
#define Blt_ConfigureInfoFromObj \
	(bltTkIntProcsPtr->blt_ConfigureInfoFromObj) /* 354 */
#endif
#ifndef Blt_ConfigureValueFromObj
#define Blt_ConfigureValueFromObj \
	(bltTkIntProcsPtr->blt_ConfigureValueFromObj) /* 355 */
#endif
#ifndef Blt_ConfigureWidgetFromObj
#define Blt_ConfigureWidgetFromObj \
	(bltTkIntProcsPtr->blt_ConfigureWidgetFromObj) /* 356 */
#endif
#ifndef Blt_ConfigureComponentFromObj
#define Blt_ConfigureComponentFromObj \
	(bltTkIntProcsPtr->blt_ConfigureComponentFromObj) /* 357 */
#endif
#ifndef Blt_ConfigModified
#define Blt_ConfigModified \
	(bltTkIntProcsPtr->blt_ConfigModified) /* 358 */
#endif
#ifndef Blt_FreeOptions
#define Blt_FreeOptions \
	(bltTkIntProcsPtr->blt_FreeOptions) /* 359 */
#endif
#ifndef Blt_ObjIsOption
#define Blt_ObjIsOption \
	(bltTkIntProcsPtr->blt_ObjIsOption) /* 360 */
#endif
#ifndef Blt_GetPixelsFromObj
#define Blt_GetPixelsFromObj \
	(bltTkIntProcsPtr->blt_GetPixelsFromObj) /* 361 */
#endif
#ifndef Blt_GetIntegerPixelsFromObj
#define Blt_GetIntegerPixelsFromObj \
	(bltTkIntProcsPtr->blt_GetIntegerPixelsFromObj) /* 362 */
#endif
#ifndef Blt_GetDoublePixelsFromObj
#define Blt_GetDoublePixelsFromObj \
	(bltTkIntProcsPtr->blt_GetDoublePixelsFromObj) /* 363 */
#endif
#ifndef Blt_GetPadFromObj
#define Blt_GetPadFromObj \
	(bltTkIntProcsPtr->blt_GetPadFromObj) /* 364 */
#endif
#ifndef Blt_GetDashesFromObj
#define Blt_GetDashesFromObj \
	(bltTkIntProcsPtr->blt_GetDashesFromObj) /* 365 */
#endif

#endif /* defined(USE_BLT_STUBS) && !defined(BUILD_BLT_TK_PROCS) */

/* !END!: Do not edit above this line. */
#endif /* _BLT_TKINTPROCS_H */

/* -*- mode: c; c-basic-offset: 4; indent-tabs-mode: nil -*- */
#ifndef _BLT_TCLINTPROCS_H
#define _BLT_TCLINTPROCS_H

#include "bltArrayObj.h"
#include "bltAssert.h"
#include "bltDBuffer.h"
#include "bltGeomUtil.h"
#include "bltInitCmd.h"
#include "bltInt.h"
#include "bltMath.h"
#include "bltMesh.h"
#include "bltNsUtil.h"
#include "bltOp.h"
#include "bltSpline.h"
#include "bltTags.h"
#include "bltVar.h"
#include "bltTclInt.h"

/* !BEGIN!: Do not edit below this line. */

/*
 * Exported function declarations:
 */

/* Slot 0 is reserved */
#ifndef Blt_GetArrayFromObj_DECLARED
#define Blt_GetArrayFromObj_DECLARED
/* 1 */
BLT_EXTERN int		Blt_GetArrayFromObj(Tcl_Interp *interp,
				Tcl_Obj *objPtr, Blt_HashTable **tablePtrPtr);
#endif
#ifndef Blt_NewArrayObj_DECLARED
#define Blt_NewArrayObj_DECLARED
/* 2 */
BLT_EXTERN Tcl_Obj *	Blt_NewArrayObj(int objc, Tcl_Obj *objv[]);
#endif
#ifndef Blt_IsArrayObj_DECLARED
#define Blt_IsArrayObj_DECLARED
/* 3 */
BLT_EXTERN int		Blt_IsArrayObj(Tcl_Obj *obj);
#endif
#ifndef Blt_Assert_DECLARED
#define Blt_Assert_DECLARED
/* 4 */
BLT_EXTERN void		Blt_Assert(const char *expr, const char *file,
				int line);
#endif
#ifndef Blt_DBuffer_VarAppend_DECLARED
#define Blt_DBuffer_VarAppend_DECLARED
/* 5 */
BLT_EXTERN void		Blt_DBuffer_VarAppend(Blt_DBuffer buffer, ...);
#endif
#ifndef Blt_DBuffer_Format_DECLARED
#define Blt_DBuffer_Format_DECLARED
/* 6 */
BLT_EXTERN int		Blt_DBuffer_Format(Blt_DBuffer buffer,
				const char *fmt, ...);
#endif
#ifndef Blt_DBuffer_Init_DECLARED
#define Blt_DBuffer_Init_DECLARED
/* 7 */
BLT_EXTERN void		Blt_DBuffer_Init(Blt_DBuffer buffer);
#endif
#ifndef Blt_DBuffer_Reset_DECLARED
#define Blt_DBuffer_Reset_DECLARED
/* 8 */
BLT_EXTERN void		Blt_DBuffer_Reset(Blt_DBuffer buffer);
#endif
#ifndef Blt_DBuffer_Extend_DECLARED
#define Blt_DBuffer_Extend_DECLARED
/* 9 */
BLT_EXTERN unsigned char * Blt_DBuffer_Extend(Blt_DBuffer buffer,
				size_t extra);
#endif
#ifndef Blt_DBuffer_AppendData_DECLARED
#define Blt_DBuffer_AppendData_DECLARED
/* 10 */
BLT_EXTERN int		Blt_DBuffer_AppendData(Blt_DBuffer buffer,
				const unsigned char *bytes, size_t extra);
#endif
#ifndef Blt_DBuffer_AppendString_DECLARED
#define Blt_DBuffer_AppendString_DECLARED
/* 11 */
BLT_EXTERN int		Blt_DBuffer_AppendString(Blt_DBuffer buffer,
				const char *string, int length);
#endif
#ifndef Blt_DBuffer_DeleteData_DECLARED
#define Blt_DBuffer_DeleteData_DECLARED
/* 12 */
BLT_EXTERN int		Blt_DBuffer_DeleteData(Blt_DBuffer buffer,
				size_t index, size_t numBytes);
#endif
#ifndef Blt_DBuffer_InsertData_DECLARED
#define Blt_DBuffer_InsertData_DECLARED
/* 13 */
BLT_EXTERN int		Blt_DBuffer_InsertData(Blt_DBuffer buffer,
				const unsigned char *bytes, size_t extra,
				size_t index);
#endif
#ifndef Blt_DBuffer_SetFromObj_DECLARED
#define Blt_DBuffer_SetFromObj_DECLARED
/* 14 */
BLT_EXTERN unsigned char * Blt_DBuffer_SetFromObj(Blt_DBuffer buffer,
				Tcl_Obj *objPtr);
#endif
#ifndef Blt_DBuffer_Concat_DECLARED
#define Blt_DBuffer_Concat_DECLARED
/* 15 */
BLT_EXTERN int		Blt_DBuffer_Concat(Blt_DBuffer dest, Blt_DBuffer src);
#endif
#ifndef Blt_DBuffer_Resize_DECLARED
#define Blt_DBuffer_Resize_DECLARED
/* 16 */
BLT_EXTERN int		Blt_DBuffer_Resize(Blt_DBuffer buffer, size_t length);
#endif
#ifndef Blt_DBuffer_SetLength_DECLARED
#define Blt_DBuffer_SetLength_DECLARED
/* 17 */
BLT_EXTERN int		Blt_DBuffer_SetLength(Blt_DBuffer buffer,
				size_t length);
#endif
#ifndef Blt_DBuffer_Create_DECLARED
#define Blt_DBuffer_Create_DECLARED
/* 18 */
BLT_EXTERN Blt_DBuffer	Blt_DBuffer_Create(void );
#endif
#ifndef Blt_DBuffer_Destroy_DECLARED
#define Blt_DBuffer_Destroy_DECLARED
/* 19 */
BLT_EXTERN void		Blt_DBuffer_Destroy(Blt_DBuffer buffer);
#endif
#ifndef Blt_DBuffer_ReadFile_DECLARED
#define Blt_DBuffer_ReadFile_DECLARED
/* 20 */
BLT_EXTERN int		Blt_DBuffer_ReadFile(Tcl_Interp *interp,
				Blt_DBuffer dbuffer, const char *fileName);
#endif
#ifndef Blt_DBuffer_WriteFile_DECLARED
#define Blt_DBuffer_WriteFile_DECLARED
/* 21 */
BLT_EXTERN int		Blt_DBuffer_WriteFile(Tcl_Interp *interp,
				Blt_DBuffer dbuffer, const char *fileName);
#endif
#ifndef Blt_DBuffer_AppendByte_DECLARED
#define Blt_DBuffer_AppendByte_DECLARED
/* 22 */
BLT_EXTERN void		Blt_DBuffer_AppendByte(Blt_DBuffer buffer,
				unsigned char byte);
#endif
#ifndef Blt_DBuffer_AppendShort_DECLARED
#define Blt_DBuffer_AppendShort_DECLARED
/* 23 */
BLT_EXTERN void		Blt_DBuffer_AppendShort(Blt_DBuffer buffer,
				unsigned short value);
#endif
#ifndef Blt_DBuffer_AppendInt_DECLARED
#define Blt_DBuffer_AppendInt_DECLARED
/* 24 */
BLT_EXTERN void		Blt_DBuffer_AppendInt(Blt_DBuffer buffer,
				unsigned int value);
#endif
#ifndef Blt_DBuffer_ByteArrayObj_DECLARED
#define Blt_DBuffer_ByteArrayObj_DECLARED
/* 25 */
BLT_EXTERN Tcl_Obj *	Blt_DBuffer_ByteArrayObj(Blt_DBuffer buffer);
#endif
#ifndef Blt_DBuffer_StringObj_DECLARED
#define Blt_DBuffer_StringObj_DECLARED
/* 26 */
BLT_EXTERN Tcl_Obj *	Blt_DBuffer_StringObj(Blt_DBuffer buffer);
#endif
#ifndef Blt_DBuffer_String_DECLARED
#define Blt_DBuffer_String_DECLARED
/* 27 */
BLT_EXTERN const char *	 Blt_DBuffer_String(Blt_DBuffer buffer);
#endif
#ifndef Blt_DBuffer_DecodeBase16_DECLARED
#define Blt_DBuffer_DecodeBase16_DECLARED
/* 28 */
BLT_EXTERN int		Blt_DBuffer_DecodeBase16(Tcl_Interp *interp,
				const char *string, size_t length,
				Blt_DBuffer buffer);
#endif
#ifndef Blt_DBuffer_DecodeBase64_DECLARED
#define Blt_DBuffer_DecodeBase64_DECLARED
/* 29 */
BLT_EXTERN int		Blt_DBuffer_DecodeBase64(Tcl_Interp *interp,
				const char *string, size_t length,
				Blt_DBuffer buffer);
#endif
#ifndef Blt_DBuffer_DecodeBase85_DECLARED
#define Blt_DBuffer_DecodeBase85_DECLARED
/* 30 */
BLT_EXTERN int		Blt_DBuffer_DecodeBase85(Tcl_Interp *interp,
				const char *string, size_t length,
				Blt_DBuffer buffer);
#endif
#ifndef Blt_DBuffer_EncodeBase16ToObj_DECLARED
#define Blt_DBuffer_EncodeBase16ToObj_DECLARED
/* 31 */
BLT_EXTERN Tcl_Obj *	Blt_DBuffer_EncodeBase16ToObj(Blt_DBuffer buffer);
#endif
#ifndef Blt_DBuffer_EncodeBase64ToObj_DECLARED
#define Blt_DBuffer_EncodeBase64ToObj_DECLARED
/* 32 */
BLT_EXTERN Tcl_Obj *	Blt_DBuffer_EncodeBase64ToObj(Blt_DBuffer buffer);
#endif
#ifndef Blt_DBuffer_EncodeBase85ToObj_DECLARED
#define Blt_DBuffer_EncodeBase85ToObj_DECLARED
/* 33 */
BLT_EXTERN Tcl_Obj *	Blt_DBuffer_EncodeBase85ToObj(Blt_DBuffer buffer);
#endif
#ifndef Blt_DBuffer_EncodeBase85_DECLARED
#define Blt_DBuffer_EncodeBase85_DECLARED
/* 34 */
BLT_EXTERN int		Blt_DBuffer_EncodeBase85(Blt_DBuffer buffer,
				const unsigned char *bytes, size_t numBytes);
#endif
#ifndef Blt_DBuffer_EncodeBase64_DECLARED
#define Blt_DBuffer_EncodeBase64_DECLARED
/* 35 */
BLT_EXTERN int		Blt_DBuffer_EncodeBase64(Blt_DBuffer buffer,
				const unsigned char *bytes, size_t numBytes);
#endif
#ifndef Blt_DBuffer_EncodeBase16_DECLARED
#define Blt_DBuffer_EncodeBase16_DECLARED
/* 36 */
BLT_EXTERN int		Blt_DBuffer_EncodeBase16(Blt_DBuffer buffer,
				const unsigned char *bytes, size_t numBytes);
#endif
#ifndef Blt_DBuffer_Deflate_DECLARED
#define Blt_DBuffer_Deflate_DECLARED
/* 37 */
BLT_EXTERN int		Blt_DBuffer_Deflate(Blt_DBuffer dbuffer,
				const unsigned char *src, size_t srcNumBytes);
#endif
#ifndef Blt_SimplifyLine_DECLARED
#define Blt_SimplifyLine_DECLARED
/* 38 */
BLT_EXTERN long		Blt_SimplifyLine(Point2d *origPts, long low,
				long high, double tolerance, long *indices);
#endif
#ifndef Blt_LineRectClip_DECLARED
#define Blt_LineRectClip_DECLARED
/* 39 */
BLT_EXTERN int		Blt_LineRectClip(Region2d *regionPtr, Point2d *p,
				Point2d *q);
#endif
#ifndef Blt_PointInPolygon_DECLARED
#define Blt_PointInPolygon_DECLARED
/* 40 */
BLT_EXTERN int		Blt_PointInPolygon(Point2d *samplePtr,
				Point2d *points, int numPoints);
#endif
#ifndef Blt_PolygonInRegion_DECLARED
#define Blt_PolygonInRegion_DECLARED
/* 41 */
BLT_EXTERN int		Blt_PolygonInRegion(Point2d *points, int numPoints,
				Region2d *extsPtr, int enclosed);
#endif
#ifndef Blt_PointInSegments_DECLARED
#define Blt_PointInSegments_DECLARED
/* 42 */
BLT_EXTERN int		Blt_PointInSegments(Point2d *samplePtr,
				Segment2d *segments, int numSegments,
				double halo);
#endif
#ifndef Blt_PolyRectClip_DECLARED
#define Blt_PolyRectClip_DECLARED
/* 43 */
BLT_EXTERN int		Blt_PolyRectClip(Region2d *extsPtr,
				Point2d *inputPts, int numInputPts,
				Point2d *outputPts);
#endif
#ifndef Blt_GetProjection_DECLARED
#define Blt_GetProjection_DECLARED
/* 44 */
BLT_EXTERN Point2d	Blt_GetProjection(double x, double y, Point2d *p,
				Point2d *q);
#endif
#ifndef Blt_GetProjection2_DECLARED
#define Blt_GetProjection2_DECLARED
/* 45 */
BLT_EXTERN Point2d	Blt_GetProjection2(double x, double y, double x1,
				double y1, double x2, double y2);
#endif
#ifndef Blt_ConvexHull_DECLARED
#define Blt_ConvexHull_DECLARED
/* 46 */
BLT_EXTERN int *	Blt_ConvexHull(int numPoints, Point2d *points,
				int *numHullPtsPtr);
#endif
#ifndef Blt_GetPolygonBBox_DECLARED
#define Blt_GetPolygonBBox_DECLARED
/* 47 */
BLT_EXTERN void		Blt_GetPolygonBBox(XPoint *points, int n, int *x1Ptr,
				int *y1Ptr, int *x2Ptr, int *y2Ptr);
#endif
#ifndef Blt_GetPolygonBoundingBox_DECLARED
#define Blt_GetPolygonBoundingBox_DECLARED
/* 48 */
BLT_EXTERN void		Blt_GetPolygonBoundingBox(Point2d *points, int n,
				double *x1Ptr, double *y1Ptr, double *x2Ptr,
				double *y2Ptr);
#endif
#ifndef Blt_InitCmd_DECLARED
#define Blt_InitCmd_DECLARED
/* 49 */
BLT_EXTERN int		Blt_InitCmd(Tcl_Interp *interp,
				const char *namespace, Blt_CmdSpec *specPtr);
#endif
#ifndef Blt_InitCmds_DECLARED
#define Blt_InitCmds_DECLARED
/* 50 */
BLT_EXTERN int		Blt_InitCmds(Tcl_Interp *interp,
				const char *namespace, Blt_CmdSpec *specPtr,
				int numCmds);
#endif
#ifndef Blt_FreeMesh_DECLARED
#define Blt_FreeMesh_DECLARED
/* 51 */
BLT_EXTERN void		Blt_FreeMesh(Blt_Mesh mesh);
#endif
#ifndef Blt_GetMeshFromObj_DECLARED
#define Blt_GetMeshFromObj_DECLARED
/* 52 */
BLT_EXTERN int		Blt_GetMeshFromObj(Tcl_Interp *interp,
				Tcl_Obj *objPtr, Blt_Mesh *meshPtr);
#endif
#ifndef Blt_GetMesh_DECLARED
#define Blt_GetMesh_DECLARED
/* 53 */
BLT_EXTERN int		Blt_GetMesh(Tcl_Interp *interp, const char *string,
				Blt_Mesh *meshPtr);
#endif
#ifndef Blt_Triangulate_DECLARED
#define Blt_Triangulate_DECLARED
/* 54 */
BLT_EXTERN int		Blt_Triangulate(Tcl_Interp *interp, int numPoints,
				Point2d *points, int sorted,
				Blt_MeshTriangle *triangles);
#endif
#ifndef Blt_Mesh_CreateNotifier_DECLARED
#define Blt_Mesh_CreateNotifier_DECLARED
/* 55 */
BLT_EXTERN void		Blt_Mesh_CreateNotifier(Blt_Mesh mesh,
				Blt_MeshChangedProc *proc,
				ClientData clientData);
#endif
#ifndef Blt_Mesh_DeleteNotifier_DECLARED
#define Blt_Mesh_DeleteNotifier_DECLARED
/* 56 */
BLT_EXTERN void		Blt_Mesh_DeleteNotifier(Blt_Mesh mesh,
				Blt_MeshChangedProc *proc,
				ClientData clientData);
#endif
#ifndef Blt_Mesh_Name_DECLARED
#define Blt_Mesh_Name_DECLARED
/* 57 */
BLT_EXTERN const char *	 Blt_Mesh_Name(Blt_Mesh mesh);
#endif
#ifndef Blt_Mesh_Type_DECLARED
#define Blt_Mesh_Type_DECLARED
/* 58 */
BLT_EXTERN int		Blt_Mesh_Type(Blt_Mesh mesh);
#endif
#ifndef Blt_Mesh_GetVertices_DECLARED
#define Blt_Mesh_GetVertices_DECLARED
/* 59 */
BLT_EXTERN Point2d *	Blt_Mesh_GetVertices(Blt_Mesh mesh,
				int *numVerticesPtr);
#endif
#ifndef Blt_Mesh_GetHull_DECLARED
#define Blt_Mesh_GetHull_DECLARED
/* 60 */
BLT_EXTERN int *	Blt_Mesh_GetHull(Blt_Mesh mesh, int *numHullPtsPtr);
#endif
#ifndef Blt_Mesh_GetExtents_DECLARED
#define Blt_Mesh_GetExtents_DECLARED
/* 61 */
BLT_EXTERN void		Blt_Mesh_GetExtents(Blt_Mesh mesh, float *x1Ptr,
				float *y1Ptr, float *x2Ptr, float *y2Ptr);
#endif
#ifndef Blt_Mesh_GetTriangles_DECLARED
#define Blt_Mesh_GetTriangles_DECLARED
/* 62 */
BLT_EXTERN Blt_MeshTriangle * Blt_Mesh_GetTriangles(Blt_Mesh mesh,
				int *numTrianglesPtr);
#endif
#ifndef Blt_GetVariableNamespace_DECLARED
#define Blt_GetVariableNamespace_DECLARED
/* 63 */
BLT_EXTERN Tcl_Namespace * Blt_GetVariableNamespace(Tcl_Interp *interp,
				const char *varName);
#endif
#ifndef Blt_GetCommandNamespace_DECLARED
#define Blt_GetCommandNamespace_DECLARED
/* 64 */
BLT_EXTERN Tcl_Namespace * Blt_GetCommandNamespace(Tcl_Command cmdToken);
#endif
#ifndef Blt_EnterNamespace_DECLARED
#define Blt_EnterNamespace_DECLARED
/* 65 */
BLT_EXTERN Tcl_CallFrame * Blt_EnterNamespace(Tcl_Interp *interp,
				Tcl_Namespace *nsPtr);
#endif
#ifndef Blt_LeaveNamespace_DECLARED
#define Blt_LeaveNamespace_DECLARED
/* 66 */
BLT_EXTERN void		Blt_LeaveNamespace(Tcl_Interp *interp,
				Tcl_CallFrame *framePtr);
#endif
#ifndef Blt_ParseObjectName_DECLARED
#define Blt_ParseObjectName_DECLARED
/* 67 */
BLT_EXTERN int		Blt_ParseObjectName(Tcl_Interp *interp,
				const char *name, Blt_ObjectName *objNamePtr,
				unsigned int flags);
#endif
#ifndef Blt_MakeQualifiedName_DECLARED
#define Blt_MakeQualifiedName_DECLARED
/* 68 */
BLT_EXTERN const char *	 Blt_MakeQualifiedName(Blt_ObjectName *objNamePtr,
				Tcl_DString *resultPtr);
#endif
#ifndef Blt_MakeQualifiedNameObj_DECLARED
#define Blt_MakeQualifiedNameObj_DECLARED
/* 69 */
BLT_EXTERN Tcl_Obj *	Blt_MakeQualifiedNameObj(Blt_ObjectName *objNamePtr);
#endif
#ifndef Blt_CommandExists_DECLARED
#define Blt_CommandExists_DECLARED
/* 70 */
BLT_EXTERN int		Blt_CommandExists(Tcl_Interp *interp,
				const char *string);
#endif
#ifndef Blt_GetOpFromObj_DECLARED
#define Blt_GetOpFromObj_DECLARED
/* 71 */
BLT_EXTERN void *	Blt_GetOpFromObj(Tcl_Interp *interp, int numSpecs,
				Blt_OpSpec *specs, int operPos, int objc,
				Tcl_Obj *const *objv, int flags);
#endif
#ifndef Blt_CreateSpline_DECLARED
#define Blt_CreateSpline_DECLARED
/* 72 */
BLT_EXTERN Blt_Spline	Blt_CreateSpline(Point2d *points, int n, int type);
#endif
#ifndef Blt_EvaluateSpline_DECLARED
#define Blt_EvaluateSpline_DECLARED
/* 73 */
BLT_EXTERN Point2d	Blt_EvaluateSpline(Blt_Spline spline, int index,
				double x);
#endif
#ifndef Blt_FreeSpline_DECLARED
#define Blt_FreeSpline_DECLARED
/* 74 */
BLT_EXTERN void		Blt_FreeSpline(Blt_Spline spline);
#endif
#ifndef Blt_CreateParametricCubicSpline_DECLARED
#define Blt_CreateParametricCubicSpline_DECLARED
/* 75 */
BLT_EXTERN Blt_Spline	Blt_CreateParametricCubicSpline(Point2d *points,
				int n, int w, int h);
#endif
#ifndef Blt_EvaluateParametricCubicSpline_DECLARED
#define Blt_EvaluateParametricCubicSpline_DECLARED
/* 76 */
BLT_EXTERN Point2d	Blt_EvaluateParametricCubicSpline(Blt_Spline spline,
				int index, double x);
#endif
#ifndef Blt_FreeParametricCubicSpline_DECLARED
#define Blt_FreeParametricCubicSpline_DECLARED
/* 77 */
BLT_EXTERN void		Blt_FreeParametricCubicSpline(Blt_Spline spline);
#endif
#ifndef Blt_CreateCatromSpline_DECLARED
#define Blt_CreateCatromSpline_DECLARED
/* 78 */
BLT_EXTERN Blt_Spline	Blt_CreateCatromSpline(Point2d *points, int n);
#endif
#ifndef Blt_EvaluateCatromSpline_DECLARED
#define Blt_EvaluateCatromSpline_DECLARED
/* 79 */
BLT_EXTERN Point2d	Blt_EvaluateCatromSpline(Blt_Spline spline, int i,
				double t);
#endif
#ifndef Blt_FreeCatromSpline_DECLARED
#define Blt_FreeCatromSpline_DECLARED
/* 80 */
BLT_EXTERN void		Blt_FreeCatromSpline(Blt_Spline spline);
#endif
#ifndef Blt_ComputeNaturalSpline_DECLARED
#define Blt_ComputeNaturalSpline_DECLARED
/* 81 */
BLT_EXTERN int		Blt_ComputeNaturalSpline(Point2d *origPts,
				int numOrigPts, Point2d *intpPts,
				int numIntpPts);
#endif
#ifndef Blt_ComputeQuadraticSpline_DECLARED
#define Blt_ComputeQuadraticSpline_DECLARED
/* 82 */
BLT_EXTERN int		Blt_ComputeQuadraticSpline(Point2d *origPts,
				int numOrigPts, Point2d *intpPts,
				int numIntpPts);
#endif
#ifndef Blt_ComputeNaturalParametricSpline_DECLARED
#define Blt_ComputeNaturalParametricSpline_DECLARED
/* 83 */
BLT_EXTERN int		Blt_ComputeNaturalParametricSpline(Point2d *origPts,
				int numOrigPts, Region2d *extsPtr,
				int isClosed, Point2d *intpPts,
				int numIntpPts);
#endif
#ifndef Blt_ComputeCatromParametricSpline_DECLARED
#define Blt_ComputeCatromParametricSpline_DECLARED
/* 84 */
BLT_EXTERN int		Blt_ComputeCatromParametricSpline(Point2d *origPts,
				int numOrigPts, Point2d *intpPts,
				int numIntpPts);
#endif
#ifndef Blt_Tags_Create_DECLARED
#define Blt_Tags_Create_DECLARED
/* 85 */
BLT_EXTERN Blt_Tags	Blt_Tags_Create(void );
#endif
#ifndef Blt_Tags_Destroy_DECLARED
#define Blt_Tags_Destroy_DECLARED
/* 86 */
BLT_EXTERN void		Blt_Tags_Destroy(Blt_Tags tags);
#endif
#ifndef Blt_Tags_Init_DECLARED
#define Blt_Tags_Init_DECLARED
/* 87 */
BLT_EXTERN void		Blt_Tags_Init(Blt_Tags tags);
#endif
#ifndef Blt_Tags_Reset_DECLARED
#define Blt_Tags_Reset_DECLARED
/* 88 */
BLT_EXTERN void		Blt_Tags_Reset(Blt_Tags tags);
#endif
#ifndef Blt_Tags_ItemHasTag_DECLARED
#define Blt_Tags_ItemHasTag_DECLARED
/* 89 */
BLT_EXTERN int		Blt_Tags_ItemHasTag(Blt_Tags tags, ClientData item,
				const char *tag);
#endif
#ifndef Blt_Tags_AddTag_DECLARED
#define Blt_Tags_AddTag_DECLARED
/* 90 */
BLT_EXTERN void		Blt_Tags_AddTag(Blt_Tags tags, const char *tag);
#endif
#ifndef Blt_Tags_AddItemToTag_DECLARED
#define Blt_Tags_AddItemToTag_DECLARED
/* 91 */
BLT_EXTERN void		Blt_Tags_AddItemToTag(Blt_Tags tags, const char *tag,
				ClientData item);
#endif
#ifndef Blt_Tags_ForgetTag_DECLARED
#define Blt_Tags_ForgetTag_DECLARED
/* 92 */
BLT_EXTERN void		Blt_Tags_ForgetTag(Blt_Tags tags, const char *tag);
#endif
#ifndef Blt_Tags_RemoveItemFromTag_DECLARED
#define Blt_Tags_RemoveItemFromTag_DECLARED
/* 93 */
BLT_EXTERN void		Blt_Tags_RemoveItemFromTag(Blt_Tags tags,
				const char *tag, ClientData item);
#endif
#ifndef Blt_Tags_ClearTagsFromItem_DECLARED
#define Blt_Tags_ClearTagsFromItem_DECLARED
/* 94 */
BLT_EXTERN void		Blt_Tags_ClearTagsFromItem(Blt_Tags tags,
				ClientData item);
#endif
#ifndef Blt_Tags_AppendTagsToChain_DECLARED
#define Blt_Tags_AppendTagsToChain_DECLARED
/* 95 */
BLT_EXTERN void		Blt_Tags_AppendTagsToChain(Blt_Tags tags,
				ClientData item, Blt_Chain list);
#endif
#ifndef Blt_Tags_AppendTagsToObj_DECLARED
#define Blt_Tags_AppendTagsToObj_DECLARED
/* 96 */
BLT_EXTERN void		Blt_Tags_AppendTagsToObj(Blt_Tags tags,
				ClientData item, Tcl_Obj *objPtr);
#endif
#ifndef Blt_Tags_AppendAllTagsToObj_DECLARED
#define Blt_Tags_AppendAllTagsToObj_DECLARED
/* 97 */
BLT_EXTERN void		Blt_Tags_AppendAllTagsToObj(Blt_Tags tags,
				Tcl_Obj *objPtr);
#endif
#ifndef Blt_Tags_GetItemList_DECLARED
#define Blt_Tags_GetItemList_DECLARED
/* 98 */
BLT_EXTERN Blt_Chain	Blt_Tags_GetItemList(Blt_Tags tags, const char *tag);
#endif
#ifndef Blt_Tags_GetTable_DECLARED
#define Blt_Tags_GetTable_DECLARED
/* 99 */
BLT_EXTERN Blt_HashTable * Blt_Tags_GetTable(Blt_Tags tags);
#endif
#ifndef Blt_GetCachedVar_DECLARED
#define Blt_GetCachedVar_DECLARED
/* 100 */
BLT_EXTERN Tcl_Var	Blt_GetCachedVar(Blt_HashTable *tablePtr,
				const char *label, Tcl_Obj *objPtr);
#endif
#ifndef Blt_FreeCachedVars_DECLARED
#define Blt_FreeCachedVars_DECLARED
/* 101 */
BLT_EXTERN void		Blt_FreeCachedVars(Blt_HashTable *tablePtr);
#endif
#ifndef Blt_DictionaryCompare_DECLARED
#define Blt_DictionaryCompare_DECLARED
/* 102 */
BLT_EXTERN int		Blt_DictionaryCompare(const char *s1, const char *s2);
#endif
#ifndef Blt_GetUid_DECLARED
#define Blt_GetUid_DECLARED
/* 103 */
BLT_EXTERN Blt_Uid	Blt_GetUid(const char *string);
#endif
#ifndef Blt_FreeUid_DECLARED
#define Blt_FreeUid_DECLARED
/* 104 */
BLT_EXTERN void		Blt_FreeUid(Blt_Uid uid);
#endif
#ifndef Blt_FindUid_DECLARED
#define Blt_FindUid_DECLARED
/* 105 */
BLT_EXTERN Blt_Uid	Blt_FindUid(const char *string);
#endif
#ifndef Blt_CreatePipeline_DECLARED
#define Blt_CreatePipeline_DECLARED
/* 106 */
BLT_EXTERN int		Blt_CreatePipeline(Tcl_Interp *interp, int objc,
				Tcl_Obj *const *objv, Blt_Pid **pidArrayPtr,
				void *inPipePtr, void *outPipePtr,
				void *errPipePtr, char *const *env);
#endif
#ifndef Blt_DetachPids_DECLARED
#define Blt_DetachPids_DECLARED
/* 107 */
BLT_EXTERN void		Blt_DetachPids(int numPids, Blt_Pid *pids);
#endif
#ifndef Blt_InitHexTable_DECLARED
#define Blt_InitHexTable_DECLARED
/* 108 */
BLT_EXTERN void		Blt_InitHexTable(unsigned char *table);
#endif
#ifndef Blt_DStringAppendElements_DECLARED
#define Blt_DStringAppendElements_DECLARED
/* 109 */
BLT_EXTERN void		Blt_DStringAppendElements(Tcl_DString *dsPtr, ...);
#endif
#ifndef Blt_LoadLibrary_DECLARED
#define Blt_LoadLibrary_DECLARED
/* 110 */
BLT_EXTERN int		Blt_LoadLibrary(Tcl_Interp *interp,
				const char *libPath,
				const char *initProcName,
				const char *safeProcName);
#endif
#ifndef Blt_Panic_DECLARED
#define Blt_Panic_DECLARED
/* 111 */
BLT_EXTERN void		Blt_Panic(const char *fmt, ...);
#endif
#ifndef Blt_Warn_DECLARED
#define Blt_Warn_DECLARED
/* 112 */
BLT_EXTERN void		Blt_Warn(const char *fmt, ...);
#endif
#ifndef Blt_OpenFile_DECLARED
#define Blt_OpenFile_DECLARED
/* 113 */
BLT_EXTERN FILE *	Blt_OpenFile(Tcl_Interp *interp,
				const char *fileName, const char *mode);
#endif
#ifndef Blt_Itoa_DECLARED
#define Blt_Itoa_DECLARED
/* 114 */
BLT_EXTERN const char *	 Blt_Itoa(int value);
#endif
#ifndef Blt_Ltoa_DECLARED
#define Blt_Ltoa_DECLARED
/* 115 */
BLT_EXTERN const char *	 Blt_Ltoa(long value);
#endif
#ifndef Blt_Utoa_DECLARED
#define Blt_Utoa_DECLARED
/* 116 */
BLT_EXTERN const char *	 Blt_Utoa(unsigned int value);
#endif
#ifndef Blt_Dtoa_DECLARED
#define Blt_Dtoa_DECLARED
/* 117 */
BLT_EXTERN const char *	 Blt_Dtoa(Tcl_Interp *interp, double value);
#endif
#ifndef Blt_Base16_Decode_DECLARED
#define Blt_Base16_Decode_DECLARED
/* 118 */
BLT_EXTERN int		Blt_Base16_Decode(Tcl_Interp *interp,
				const char *src, size_t numChars,
				unsigned char *dest, size_t *numBytesPtr,
				BinaryDecoder *switchesPtr);
#endif
#ifndef Blt_Base64_Decode_DECLARED
#define Blt_Base64_Decode_DECLARED
/* 119 */
BLT_EXTERN int		Blt_Base64_Decode(Tcl_Interp *interp,
				const char *src, size_t numChars,
				unsigned char *dest, size_t *numBytesPtr,
				BinaryDecoder *switchesPtr);
#endif
#ifndef Blt_Base85_Decode_DECLARED
#define Blt_Base85_Decode_DECLARED
/* 120 */
BLT_EXTERN int		Blt_Base85_Decode(Tcl_Interp *interp,
				const char *src, size_t numChars,
				unsigned char *dest, size_t *numBytesPtr,
				BinaryDecoder *switchesPtr);
#endif
#ifndef Blt_Base64_DecodeToBuffer_DECLARED
#define Blt_Base64_DecodeToBuffer_DECLARED
/* 121 */
BLT_EXTERN Blt_DBuffer	Blt_Base64_DecodeToBuffer(Tcl_Interp *interp,
				const char *src, size_t numChars);
#endif
#ifndef Blt_Base16_DecodeToObj_DECLARED
#define Blt_Base16_DecodeToObj_DECLARED
/* 122 */
BLT_EXTERN Tcl_Obj *	Blt_Base16_DecodeToObj(Tcl_Interp *interp,
				const char *src, size_t numChars);
#endif
#ifndef Blt_Base64_DecodeToObj_DECLARED
#define Blt_Base64_DecodeToObj_DECLARED
/* 123 */
BLT_EXTERN Tcl_Obj *	Blt_Base64_DecodeToObj(Tcl_Interp *interp,
				const char *src, size_t numChars);
#endif
#ifndef Blt_Base85_DecodeToObj_DECLARED
#define Blt_Base85_DecodeToObj_DECLARED
/* 124 */
BLT_EXTERN Tcl_Obj *	Blt_Base85_DecodeToObj(Tcl_Interp *interp,
				const char *src, size_t numChars);
#endif
#ifndef Blt_Base16_Encode_DECLARED
#define Blt_Base16_Encode_DECLARED
/* 125 */
BLT_EXTERN int		Blt_Base16_Encode(const unsigned char *src,
				size_t numBytes, char *dest,
				size_t *numCharsPtr,
				BinaryEncoder *switchesPtr);
#endif
#ifndef Blt_Base64_Encode_DECLARED
#define Blt_Base64_Encode_DECLARED
/* 126 */
BLT_EXTERN int		Blt_Base64_Encode(const unsigned char *src,
				size_t numBytes, char *dest,
				size_t *numCharsPtr,
				BinaryEncoder *switchesPtr);
#endif
#ifndef Blt_Base85_Encode_DECLARED
#define Blt_Base85_Encode_DECLARED
/* 127 */
BLT_EXTERN int		Blt_Base85_Encode(const unsigned char *src,
				size_t numBytes, char *dest,
				size_t *numCharsPtr,
				BinaryEncoder *switchesPtr);
#endif
#ifndef Blt_Base16_EncodeToObj_DECLARED
#define Blt_Base16_EncodeToObj_DECLARED
/* 128 */
BLT_EXTERN Tcl_Obj *	Blt_Base16_EncodeToObj(const unsigned char *src,
				size_t numBytes);
#endif
#ifndef Blt_Base64_EncodeToObj_DECLARED
#define Blt_Base64_EncodeToObj_DECLARED
/* 129 */
BLT_EXTERN Tcl_Obj *	Blt_Base64_EncodeToObj(const unsigned char *src,
				size_t numBytes);
#endif
#ifndef Blt_Base85_EncodeToObj_DECLARED
#define Blt_Base85_EncodeToObj_DECLARED
/* 130 */
BLT_EXTERN Tcl_Obj *	Blt_Base85_EncodeToObj(const unsigned char *src,
				size_t numBytes);
#endif
#ifndef Blt_Base16_DecodeBufferSize_DECLARED
#define Blt_Base16_DecodeBufferSize_DECLARED
/* 131 */
BLT_EXTERN size_t	Blt_Base16_DecodeBufferSize(size_t numBytes,
				BinaryDecoder *switchesPtr);
#endif
#ifndef Blt_Base16_EncodeBufferSize_DECLARED
#define Blt_Base16_EncodeBufferSize_DECLARED
/* 132 */
BLT_EXTERN size_t	Blt_Base16_EncodeBufferSize(size_t numChars,
				BinaryEncoder *switchesPtr);
#endif
#ifndef Blt_Base64_DecodeBufferSize_DECLARED
#define Blt_Base64_DecodeBufferSize_DECLARED
/* 133 */
BLT_EXTERN size_t	Blt_Base64_DecodeBufferSize(size_t numBytes,
				BinaryDecoder *switchesPtr);
#endif
#ifndef Blt_Base64_EncodeBufferSize_DECLARED
#define Blt_Base64_EncodeBufferSize_DECLARED
/* 134 */
BLT_EXTERN size_t	Blt_Base64_EncodeBufferSize(size_t numChars,
				BinaryEncoder *switchesPtr);
#endif
#ifndef Blt_Base85_DecodeBufferSize_DECLARED
#define Blt_Base85_DecodeBufferSize_DECLARED
/* 135 */
BLT_EXTERN size_t	Blt_Base85_DecodeBufferSize(size_t numBytes,
				BinaryDecoder *switchesPtr);
#endif
#ifndef Blt_Base85_EncodeBufferSize_DECLARED
#define Blt_Base85_EncodeBufferSize_DECLARED
/* 136 */
BLT_EXTERN size_t	Blt_Base85_EncodeBufferSize(size_t numChars,
				BinaryEncoder *switchesPtr);
#endif
#ifndef Blt_Zlib_DeflateBufferSize_DECLARED
#define Blt_Zlib_DeflateBufferSize_DECLARED
/* 137 */
BLT_EXTERN size_t	Blt_Zlib_DeflateBufferSize(size_t numBytes);
#endif
#ifndef Blt_Zlib_Deflate_DECLARED
#define Blt_Zlib_Deflate_DECLARED
/* 138 */
BLT_EXTERN int		Blt_Zlib_Deflate(const unsigned char *src,
				size_t srcNumBytes, unsigned char *dest,
				size_t *destNumBytesPtr);
#endif
#ifndef Blt_IsBase64_DECLARED
#define Blt_IsBase64_DECLARED
/* 139 */
BLT_EXTERN int		Blt_IsBase64(const char *buf, size_t length);
#endif
#ifndef Blt_GetTimeFromObj_DECLARED
#define Blt_GetTimeFromObj_DECLARED
/* 140 */
BLT_EXTERN int		Blt_GetTimeFromObj(Tcl_Interp *interp,
				Tcl_Obj *objPtr, double *secondsPtr);
#endif
#ifndef Blt_GetTime_DECLARED
#define Blt_GetTime_DECLARED
/* 141 */
BLT_EXTERN int		Blt_GetTime(Tcl_Interp *interp, const char *string,
				double *secondsPtr);
#endif
#ifndef Blt_SecondsToDate_DECLARED
#define Blt_SecondsToDate_DECLARED
/* 142 */
BLT_EXTERN void		Blt_SecondsToDate(double seconds,
				Blt_DateTime *datePtr);
#endif
#ifndef Blt_DateToSeconds_DECLARED
#define Blt_DateToSeconds_DECLARED
/* 143 */
BLT_EXTERN void		Blt_DateToSeconds(Blt_DateTime *datePtr,
				double *secondsPtr);
#endif
#ifndef Blt_FormatDate_DECLARED
#define Blt_FormatDate_DECLARED
/* 144 */
BLT_EXTERN void		Blt_FormatDate(Blt_DateTime *datePtr,
				const char *format, Tcl_DString *resultPtr);
#endif
#ifndef Blt_GetPositionFromObj_DECLARED
#define Blt_GetPositionFromObj_DECLARED
/* 145 */
BLT_EXTERN int		Blt_GetPositionFromObj(Tcl_Interp *interp,
				Tcl_Obj *objPtr, long *indexPtr);
#endif
#ifndef Blt_ObjIsInteger_DECLARED
#define Blt_ObjIsInteger_DECLARED
/* 146 */
BLT_EXTERN int		Blt_ObjIsInteger(Tcl_Obj *objPtr);
#endif
#ifndef Blt_GetLong_DECLARED
#define Blt_GetLong_DECLARED
/* 147 */
BLT_EXTERN int		Blt_GetLong(Tcl_Interp *interp, const char *s,
				long *valuePtr);
#endif
#ifndef Blt_GetLongFromObj_DECLARED
#define Blt_GetLongFromObj_DECLARED
/* 148 */
BLT_EXTERN int		Blt_GetLongFromObj(Tcl_Interp *interp,
				Tcl_Obj *objPtr, long *valuePtr);
#endif
#ifndef Blt_SetLongObj_DECLARED
#define Blt_SetLongObj_DECLARED
/* 149 */
BLT_EXTERN int		Blt_SetLongObj(Tcl_Obj *objPtr, long value);
#endif
#ifndef Blt_NewLongObj_DECLARED
#define Blt_NewLongObj_DECLARED
/* 150 */
BLT_EXTERN Tcl_Obj *	Blt_NewLongObj(long value);
#endif
#ifndef Blt_IsLongObj_DECLARED
#define Blt_IsLongObj_DECLARED
/* 151 */
BLT_EXTERN int		Blt_IsLongObj(Tcl_Obj *objPtr);
#endif
#ifndef Blt_GetUnsignedLong_DECLARED
#define Blt_GetUnsignedLong_DECLARED
/* 152 */
BLT_EXTERN int		Blt_GetUnsignedLong(Tcl_Interp *interp,
				const char *s, unsigned long *valuePtr);
#endif
#ifndef Blt_GetUnsignedLongFromObj_DECLARED
#define Blt_GetUnsignedLongFromObj_DECLARED
/* 153 */
BLT_EXTERN int		Blt_GetUnsignedLongFromObj(Tcl_Interp *interp,
				Tcl_Obj *objPtr, unsigned long *valuePtr);
#endif
#ifndef Blt_SetUnsignedLongObj_DECLARED
#define Blt_SetUnsignedLongObj_DECLARED
/* 154 */
BLT_EXTERN int		Blt_SetUnsignedLongObj(Tcl_Obj *objPtr,
				unsigned long value);
#endif
#ifndef Blt_NewUnsignedLongObj_DECLARED
#define Blt_NewUnsignedLongObj_DECLARED
/* 155 */
BLT_EXTERN Tcl_Obj *	Blt_NewUnsignedLongObj(unsigned long value);
#endif
#ifndef Blt_IsUnsignedLongObj_DECLARED
#define Blt_IsUnsignedLongObj_DECLARED
/* 156 */
BLT_EXTERN int		Blt_IsUnsignedLongObj(Tcl_Obj *objPtr);
#endif
#ifndef Blt_GetInt64_DECLARED
#define Blt_GetInt64_DECLARED
/* 157 */
BLT_EXTERN int		Blt_GetInt64(Tcl_Interp *interp, const char *s,
				int64_t *valuePtr);
#endif
#ifndef Blt_GetInt64FromObj_DECLARED
#define Blt_GetInt64FromObj_DECLARED
/* 158 */
BLT_EXTERN int		Blt_GetInt64FromObj(Tcl_Interp *interp,
				Tcl_Obj *objPtr, int64_t *valuePtr);
#endif
#ifndef Blt_SetInt64Obj_DECLARED
#define Blt_SetInt64Obj_DECLARED
/* 159 */
BLT_EXTERN int		Blt_SetInt64Obj(Tcl_Obj *objPtr, int64_t value);
#endif
#ifndef Blt_NewInt64Obj_DECLARED
#define Blt_NewInt64Obj_DECLARED
/* 160 */
BLT_EXTERN Tcl_Obj *	Blt_NewInt64Obj(int64_t value);
#endif
#ifndef Blt_IsInt64Obj_DECLARED
#define Blt_IsInt64Obj_DECLARED
/* 161 */
BLT_EXTERN int		Blt_IsInt64Obj(Tcl_Obj *objPtr);
#endif
#ifndef Blt_GetDouble_DECLARED
#define Blt_GetDouble_DECLARED
/* 162 */
BLT_EXTERN int		Blt_GetDouble(Tcl_Interp *interp, const char *s,
				double *valuePtr);
#endif
#ifndef Blt_GetDoubleFromObj_DECLARED
#define Blt_GetDoubleFromObj_DECLARED
/* 163 */
BLT_EXTERN int		Blt_GetDoubleFromObj(Tcl_Interp *interp,
				Tcl_Obj *objPtr, double *valuePtr);
#endif
#ifndef Blt_SetDoubleObj_DECLARED
#define Blt_SetDoubleObj_DECLARED
/* 164 */
BLT_EXTERN int		Blt_SetDoubleObj(Tcl_Obj *objPtr, double value);
#endif
#ifndef Blt_NewDoubleObj_DECLARED
#define Blt_NewDoubleObj_DECLARED
/* 165 */
BLT_EXTERN Tcl_Obj *	Blt_NewDoubleObj(double value);
#endif
#ifndef Blt_IsDoubleObj_DECLARED
#define Blt_IsDoubleObj_DECLARED
/* 166 */
BLT_EXTERN int		Blt_IsDoubleObj(Tcl_Obj *objPtr);
#endif
#ifndef Blt_FmtString_DECLARED
#define Blt_FmtString_DECLARED
/* 167 */
BLT_EXTERN int		Blt_FmtString(char *s, size_t size, const char *fmt, ...);
#endif
#ifndef Blt_LowerCase_DECLARED
#define Blt_LowerCase_DECLARED
/* 168 */
BLT_EXTERN void		Blt_LowerCase(char *s);
#endif
#ifndef Blt_UpperCase_DECLARED
#define Blt_UpperCase_DECLARED
/* 169 */
BLT_EXTERN void		Blt_UpperCase(char *s);
#endif
#ifndef Blt_GetPlatformId_DECLARED
#define Blt_GetPlatformId_DECLARED
/* 170 */
BLT_EXTERN int		Blt_GetPlatformId(void );
#endif
#ifndef Blt_LastError_DECLARED
#define Blt_LastError_DECLARED
/* 171 */
BLT_EXTERN const char *	 Blt_LastError(void );
#endif
#ifndef Blt_NaN_DECLARED
#define Blt_NaN_DECLARED
/* 172 */
BLT_EXTERN double	Blt_NaN(void );
#endif
#ifndef Blt_AlmostEquals_DECLARED
#define Blt_AlmostEquals_DECLARED
/* 173 */
BLT_EXTERN int		Blt_AlmostEquals(double x, double y);
#endif
#ifndef Blt_ConvertListToList_DECLARED
#define Blt_ConvertListToList_DECLARED
/* 174 */
BLT_EXTERN const char ** Blt_ConvertListToList(int argc, const char **argv);
#endif
#ifndef Blt_RegisterObjTypes_DECLARED
#define Blt_RegisterObjTypes_DECLARED
/* 175 */
BLT_EXTERN void		Blt_RegisterObjTypes(void );
#endif

typedef struct BltTclIntProcs {
    int magic;
    struct BltTclIntStubHooks *hooks;

    void *reserved0;
    int (*blt_GetArrayFromObj) (Tcl_Interp *interp, Tcl_Obj *objPtr, Blt_HashTable **tablePtrPtr); /* 1 */
    Tcl_Obj * (*blt_NewArrayObj) (int objc, Tcl_Obj *objv[]); /* 2 */
    int (*blt_IsArrayObj) (Tcl_Obj *obj); /* 3 */
    void (*blt_Assert) (const char *expr, const char *file, int line); /* 4 */
    void (*blt_DBuffer_VarAppend) (Blt_DBuffer buffer, ...); /* 5 */
    int (*blt_DBuffer_Format) (Blt_DBuffer buffer, const char *fmt, ...); /* 6 */
    void (*blt_DBuffer_Init) (Blt_DBuffer buffer); /* 7 */
    void (*blt_DBuffer_Reset) (Blt_DBuffer buffer); /* 8 */
    unsigned char * (*blt_DBuffer_Extend) (Blt_DBuffer buffer, size_t extra); /* 9 */
    int (*blt_DBuffer_AppendData) (Blt_DBuffer buffer, const unsigned char *bytes, size_t extra); /* 10 */
    int (*blt_DBuffer_AppendString) (Blt_DBuffer buffer, const char *string, int length); /* 11 */
    int (*blt_DBuffer_DeleteData) (Blt_DBuffer buffer, size_t index, size_t numBytes); /* 12 */
    int (*blt_DBuffer_InsertData) (Blt_DBuffer buffer, const unsigned char *bytes, size_t extra, size_t index); /* 13 */
    unsigned char * (*blt_DBuffer_SetFromObj) (Blt_DBuffer buffer, Tcl_Obj *objPtr); /* 14 */
    int (*blt_DBuffer_Concat) (Blt_DBuffer dest, Blt_DBuffer src); /* 15 */
    int (*blt_DBuffer_Resize) (Blt_DBuffer buffer, size_t length); /* 16 */
    int (*blt_DBuffer_SetLength) (Blt_DBuffer buffer, size_t length); /* 17 */
    Blt_DBuffer (*blt_DBuffer_Create) (void); /* 18 */
    void (*blt_DBuffer_Destroy) (Blt_DBuffer buffer); /* 19 */
    int (*blt_DBuffer_ReadFile) (Tcl_Interp *interp, Blt_DBuffer dbuffer, const char *fileName); /* 20 */
    int (*blt_DBuffer_WriteFile) (Tcl_Interp *interp, Blt_DBuffer dbuffer, const char *fileName); /* 21 */
    void (*blt_DBuffer_AppendByte) (Blt_DBuffer buffer, unsigned char byte); /* 22 */
    void (*blt_DBuffer_AppendShort) (Blt_DBuffer buffer, unsigned short value); /* 23 */
    void (*blt_DBuffer_AppendInt) (Blt_DBuffer buffer, unsigned int value); /* 24 */
    Tcl_Obj * (*blt_DBuffer_ByteArrayObj) (Blt_DBuffer buffer); /* 25 */
    Tcl_Obj * (*blt_DBuffer_StringObj) (Blt_DBuffer buffer); /* 26 */
    const char * (*blt_DBuffer_String) (Blt_DBuffer buffer); /* 27 */
    int (*blt_DBuffer_DecodeBase16) (Tcl_Interp *interp, const char *string, size_t length, Blt_DBuffer buffer); /* 28 */
    int (*blt_DBuffer_DecodeBase64) (Tcl_Interp *interp, const char *string, size_t length, Blt_DBuffer buffer); /* 29 */
    int (*blt_DBuffer_DecodeBase85) (Tcl_Interp *interp, const char *string, size_t length, Blt_DBuffer buffer); /* 30 */
    Tcl_Obj * (*blt_DBuffer_EncodeBase16ToObj) (Blt_DBuffer buffer); /* 31 */
    Tcl_Obj * (*blt_DBuffer_EncodeBase64ToObj) (Blt_DBuffer buffer); /* 32 */
    Tcl_Obj * (*blt_DBuffer_EncodeBase85ToObj) (Blt_DBuffer buffer); /* 33 */
    int (*blt_DBuffer_EncodeBase85) (Blt_DBuffer buffer, const unsigned char *bytes, size_t numBytes); /* 34 */
    int (*blt_DBuffer_EncodeBase64) (Blt_DBuffer buffer, const unsigned char *bytes, size_t numBytes); /* 35 */
    int (*blt_DBuffer_EncodeBase16) (Blt_DBuffer buffer, const unsigned char *bytes, size_t numBytes); /* 36 */
    int (*blt_DBuffer_Deflate) (Blt_DBuffer dbuffer, const unsigned char *src, size_t srcNumBytes); /* 37 */
    long (*blt_SimplifyLine) (Point2d *origPts, long low, long high, double tolerance, long *indices); /* 38 */
    int (*blt_LineRectClip) (Region2d *regionPtr, Point2d *p, Point2d *q); /* 39 */
    int (*blt_PointInPolygon) (Point2d *samplePtr, Point2d *points, int numPoints); /* 40 */
    int (*blt_PolygonInRegion) (Point2d *points, int numPoints, Region2d *extsPtr, int enclosed); /* 41 */
    int (*blt_PointInSegments) (Point2d *samplePtr, Segment2d *segments, int numSegments, double halo); /* 42 */
    int (*blt_PolyRectClip) (Region2d *extsPtr, Point2d *inputPts, int numInputPts, Point2d *outputPts); /* 43 */
    Point2d (*blt_GetProjection) (double x, double y, Point2d *p, Point2d *q); /* 44 */
    Point2d (*blt_GetProjection2) (double x, double y, double x1, double y1, double x2, double y2); /* 45 */
    int * (*blt_ConvexHull) (int numPoints, Point2d *points, int *numHullPtsPtr); /* 46 */
    void (*blt_GetPolygonBBox) (XPoint *points, int n, int *x1Ptr, int *y1Ptr, int *x2Ptr, int *y2Ptr); /* 47 */
    void (*blt_GetPolygonBoundingBox) (Point2d *points, int n, double *x1Ptr, double *y1Ptr, double *x2Ptr, double *y2Ptr); /* 48 */
    int (*blt_InitCmd) (Tcl_Interp *interp, const char *namespace, Blt_CmdSpec *specPtr); /* 49 */
    int (*blt_InitCmds) (Tcl_Interp *interp, const char *namespace, Blt_CmdSpec *specPtr, int numCmds); /* 50 */
    void (*blt_FreeMesh) (Blt_Mesh mesh); /* 51 */
    int (*blt_GetMeshFromObj) (Tcl_Interp *interp, Tcl_Obj *objPtr, Blt_Mesh *meshPtr); /* 52 */
    int (*blt_GetMesh) (Tcl_Interp *interp, const char *string, Blt_Mesh *meshPtr); /* 53 */
    int (*blt_Triangulate) (Tcl_Interp *interp, int numPoints, Point2d *points, int sorted, Blt_MeshTriangle *triangles); /* 54 */
    void (*blt_Mesh_CreateNotifier) (Blt_Mesh mesh, Blt_MeshChangedProc *proc, ClientData clientData); /* 55 */
    void (*blt_Mesh_DeleteNotifier) (Blt_Mesh mesh, Blt_MeshChangedProc *proc, ClientData clientData); /* 56 */
    const char * (*blt_Mesh_Name) (Blt_Mesh mesh); /* 57 */
    int (*blt_Mesh_Type) (Blt_Mesh mesh); /* 58 */
    Point2d * (*blt_Mesh_GetVertices) (Blt_Mesh mesh, int *numVerticesPtr); /* 59 */
    int * (*blt_Mesh_GetHull) (Blt_Mesh mesh, int *numHullPtsPtr); /* 60 */
    void (*blt_Mesh_GetExtents) (Blt_Mesh mesh, float *x1Ptr, float *y1Ptr, float *x2Ptr, float *y2Ptr); /* 61 */
    Blt_MeshTriangle * (*blt_Mesh_GetTriangles) (Blt_Mesh mesh, int *numTrianglesPtr); /* 62 */
    Tcl_Namespace * (*blt_GetVariableNamespace) (Tcl_Interp *interp, const char *varName); /* 63 */
    Tcl_Namespace * (*blt_GetCommandNamespace) (Tcl_Command cmdToken); /* 64 */
    Tcl_CallFrame * (*blt_EnterNamespace) (Tcl_Interp *interp, Tcl_Namespace *nsPtr); /* 65 */
    void (*blt_LeaveNamespace) (Tcl_Interp *interp, Tcl_CallFrame *framePtr); /* 66 */
    int (*blt_ParseObjectName) (Tcl_Interp *interp, const char *name, Blt_ObjectName *objNamePtr, unsigned int flags); /* 67 */
    const char * (*blt_MakeQualifiedName) (Blt_ObjectName *objNamePtr, Tcl_DString *resultPtr); /* 68 */
    Tcl_Obj * (*blt_MakeQualifiedNameObj) (Blt_ObjectName *objNamePtr); /* 69 */
    int (*blt_CommandExists) (Tcl_Interp *interp, const char *string); /* 70 */
    VOID * (*blt_GetOpFromObj) (Tcl_Interp *interp, int numSpecs, Blt_OpSpec *specs, int operPos, int objc, Tcl_Obj *const *objv, int flags); /* 71 */
    Blt_Spline (*blt_CreateSpline) (Point2d *points, int n, int type); /* 72 */
    Point2d (*blt_EvaluateSpline) (Blt_Spline spline, int index, double x); /* 73 */
    void (*blt_FreeSpline) (Blt_Spline spline); /* 74 */
    Blt_Spline (*blt_CreateParametricCubicSpline) (Point2d *points, int n, int w, int h); /* 75 */
    Point2d (*blt_EvaluateParametricCubicSpline) (Blt_Spline spline, int index, double x); /* 76 */
    void (*blt_FreeParametricCubicSpline) (Blt_Spline spline); /* 77 */
    Blt_Spline (*blt_CreateCatromSpline) (Point2d *points, int n); /* 78 */
    Point2d (*blt_EvaluateCatromSpline) (Blt_Spline spline, int i, double t); /* 79 */
    void (*blt_FreeCatromSpline) (Blt_Spline spline); /* 80 */
    int (*blt_ComputeNaturalSpline) (Point2d *origPts, int numOrigPts, Point2d *intpPts, int numIntpPts); /* 81 */
    int (*blt_ComputeQuadraticSpline) (Point2d *origPts, int numOrigPts, Point2d *intpPts, int numIntpPts); /* 82 */
    int (*blt_ComputeNaturalParametricSpline) (Point2d *origPts, int numOrigPts, Region2d *extsPtr, int isClosed, Point2d *intpPts, int numIntpPts); /* 83 */
    int (*blt_ComputeCatromParametricSpline) (Point2d *origPts, int numOrigPts, Point2d *intpPts, int numIntpPts); /* 84 */
    Blt_Tags (*blt_Tags_Create) (void); /* 85 */
    void (*blt_Tags_Destroy) (Blt_Tags tags); /* 86 */
    void (*blt_Tags_Init) (Blt_Tags tags); /* 87 */
    void (*blt_Tags_Reset) (Blt_Tags tags); /* 88 */
    int (*blt_Tags_ItemHasTag) (Blt_Tags tags, ClientData item, const char *tag); /* 89 */
    void (*blt_Tags_AddTag) (Blt_Tags tags, const char *tag); /* 90 */
    void (*blt_Tags_AddItemToTag) (Blt_Tags tags, const char *tag, ClientData item); /* 91 */
    void (*blt_Tags_ForgetTag) (Blt_Tags tags, const char *tag); /* 92 */
    void (*blt_Tags_RemoveItemFromTag) (Blt_Tags tags, const char *tag, ClientData item); /* 93 */
    void (*blt_Tags_ClearTagsFromItem) (Blt_Tags tags, ClientData item); /* 94 */
    void (*blt_Tags_AppendTagsToChain) (Blt_Tags tags, ClientData item, Blt_Chain list); /* 95 */
    void (*blt_Tags_AppendTagsToObj) (Blt_Tags tags, ClientData item, Tcl_Obj *objPtr); /* 96 */
    void (*blt_Tags_AppendAllTagsToObj) (Blt_Tags tags, Tcl_Obj *objPtr); /* 97 */
    Blt_Chain (*blt_Tags_GetItemList) (Blt_Tags tags, const char *tag); /* 98 */
    Blt_HashTable * (*blt_Tags_GetTable) (Blt_Tags tags); /* 99 */
    Tcl_Var (*blt_GetCachedVar) (Blt_HashTable *tablePtr, const char *label, Tcl_Obj *objPtr); /* 100 */
    void (*blt_FreeCachedVars) (Blt_HashTable *tablePtr); /* 101 */
    int (*blt_DictionaryCompare) (const char *s1, const char *s2); /* 102 */
    Blt_Uid (*blt_GetUid) (const char *string); /* 103 */
    void (*blt_FreeUid) (Blt_Uid uid); /* 104 */
    Blt_Uid (*blt_FindUid) (const char *string); /* 105 */
    int (*blt_CreatePipeline) (Tcl_Interp *interp, int objc, Tcl_Obj *const *objv, Blt_Pid **pidArrayPtr, VOID *inPipePtr, VOID *outPipePtr, VOID *errPipePtr, char *const *env); /* 106 */
    void (*blt_DetachPids) (int numPids, Blt_Pid *pids); /* 107 */
    void (*blt_InitHexTable) (unsigned char *table); /* 108 */
    void (*blt_DStringAppendElements) (Tcl_DString *dsPtr, ...); /* 109 */
    int (*blt_LoadLibrary) (Tcl_Interp *interp, const char *libPath, const char *initProcName, const char *safeProcName); /* 110 */
    void (*blt_Panic) (const char *fmt, ...); /* 111 */
    void (*blt_Warn) (const char *fmt, ...); /* 112 */
    FILE * (*blt_OpenFile) (Tcl_Interp *interp, const char *fileName, const char *mode); /* 113 */
    const char * (*blt_Itoa) (int value); /* 114 */
    const char * (*blt_Ltoa) (long value); /* 115 */
    const char * (*blt_Utoa) (unsigned int value); /* 116 */
    const char * (*blt_Dtoa) (Tcl_Interp *interp, double value); /* 117 */
    int (*blt_Base16_Decode) (Tcl_Interp *interp, const char *src, size_t numChars, unsigned char *dest, size_t *numBytesPtr, BinaryDecoder *switchesPtr); /* 118 */
    int (*blt_Base64_Decode) (Tcl_Interp *interp, const char *src, size_t numChars, unsigned char *dest, size_t *numBytesPtr, BinaryDecoder *switchesPtr); /* 119 */
    int (*blt_Base85_Decode) (Tcl_Interp *interp, const char *src, size_t numChars, unsigned char *dest, size_t *numBytesPtr, BinaryDecoder *switchesPtr); /* 120 */
    Blt_DBuffer (*blt_Base64_DecodeToBuffer) (Tcl_Interp *interp, const char *src, size_t numChars); /* 121 */
    Tcl_Obj * (*blt_Base16_DecodeToObj) (Tcl_Interp *interp, const char *src, size_t numChars); /* 122 */
    Tcl_Obj * (*blt_Base64_DecodeToObj) (Tcl_Interp *interp, const char *src, size_t numChars); /* 123 */
    Tcl_Obj * (*blt_Base85_DecodeToObj) (Tcl_Interp *interp, const char *src, size_t numChars); /* 124 */
    int (*blt_Base16_Encode) (const unsigned char *src, size_t numBytes, char *dest, size_t *numCharsPtr, BinaryEncoder *switchesPtr); /* 125 */
    int (*blt_Base64_Encode) (const unsigned char *src, size_t numBytes, char *dest, size_t *numCharsPtr, BinaryEncoder *switchesPtr); /* 126 */
    int (*blt_Base85_Encode) (const unsigned char *src, size_t numBytes, char *dest, size_t *numCharsPtr, BinaryEncoder *switchesPtr); /* 127 */
    Tcl_Obj * (*blt_Base16_EncodeToObj) (const unsigned char *src, size_t numBytes); /* 128 */
    Tcl_Obj * (*blt_Base64_EncodeToObj) (const unsigned char *src, size_t numBytes); /* 129 */
    Tcl_Obj * (*blt_Base85_EncodeToObj) (const unsigned char *src, size_t numBytes); /* 130 */
    size_t (*blt_Base16_DecodeBufferSize) (size_t numBytes, BinaryDecoder *switchesPtr); /* 131 */
    size_t (*blt_Base16_EncodeBufferSize) (size_t numChars, BinaryEncoder *switchesPtr); /* 132 */
    size_t (*blt_Base64_DecodeBufferSize) (size_t numBytes, BinaryDecoder *switchesPtr); /* 133 */
    size_t (*blt_Base64_EncodeBufferSize) (size_t numChars, BinaryEncoder *switchesPtr); /* 134 */
    size_t (*blt_Base85_DecodeBufferSize) (size_t numBytes, BinaryDecoder *switchesPtr); /* 135 */
    size_t (*blt_Base85_EncodeBufferSize) (size_t numChars, BinaryEncoder *switchesPtr); /* 136 */
    size_t (*blt_Zlib_DeflateBufferSize) (size_t numBytes); /* 137 */
    int (*blt_Zlib_Deflate) (const unsigned char *src, size_t srcNumBytes, unsigned char *dest, size_t *destNumBytesPtr); /* 138 */
    int (*blt_IsBase64) (const char *buf, size_t length); /* 139 */
    int (*blt_GetTimeFromObj) (Tcl_Interp *interp, Tcl_Obj *objPtr, double *secondsPtr); /* 140 */
    int (*blt_GetTime) (Tcl_Interp *interp, const char *string, double *secondsPtr); /* 141 */
    void (*blt_SecondsToDate) (double seconds, Blt_DateTime *datePtr); /* 142 */
    void (*blt_DateToSeconds) (Blt_DateTime *datePtr, double *secondsPtr); /* 143 */
    void (*blt_FormatDate) (Blt_DateTime *datePtr, const char *format, Tcl_DString *resultPtr); /* 144 */
    int (*blt_GetPositionFromObj) (Tcl_Interp *interp, Tcl_Obj *objPtr, long *indexPtr); /* 145 */
    int (*blt_ObjIsInteger) (Tcl_Obj *objPtr); /* 146 */
    int (*blt_GetLong) (Tcl_Interp *interp, const char *s, long *valuePtr); /* 147 */
    int (*blt_GetLongFromObj) (Tcl_Interp *interp, Tcl_Obj *objPtr, long *valuePtr); /* 148 */
    int (*blt_SetLongObj) (Tcl_Obj *objPtr, long value); /* 149 */
    Tcl_Obj * (*blt_NewLongObj) (long value); /* 150 */
    int (*blt_IsLongObj) (Tcl_Obj *objPtr); /* 151 */
    int (*blt_GetUnsignedLong) (Tcl_Interp *interp, const char *s, unsigned long *valuePtr); /* 152 */
    int (*blt_GetUnsignedLongFromObj) (Tcl_Interp *interp, Tcl_Obj *objPtr, unsigned long *valuePtr); /* 153 */
    int (*blt_SetUnsignedLongObj) (Tcl_Obj *objPtr, unsigned long value); /* 154 */
    Tcl_Obj * (*blt_NewUnsignedLongObj) (unsigned long value); /* 155 */
    int (*blt_IsUnsignedLongObj) (Tcl_Obj *objPtr); /* 156 */
    int (*blt_GetInt64) (Tcl_Interp *interp, const char *s, int64_t *valuePtr); /* 157 */
    int (*blt_GetInt64FromObj) (Tcl_Interp *interp, Tcl_Obj *objPtr, int64_t *valuePtr); /* 158 */
    int (*blt_SetInt64Obj) (Tcl_Obj *objPtr, int64_t value); /* 159 */
    Tcl_Obj * (*blt_NewInt64Obj) (int64_t value); /* 160 */
    int (*blt_IsInt64Obj) (Tcl_Obj *objPtr); /* 161 */
    int (*blt_GetDouble) (Tcl_Interp *interp, const char *s, double *valuePtr); /* 162 */
    int (*blt_GetDoubleFromObj) (Tcl_Interp *interp, Tcl_Obj *objPtr, double *valuePtr); /* 163 */
    int (*blt_SetDoubleObj) (Tcl_Obj *objPtr, double value); /* 164 */
    Tcl_Obj * (*blt_NewDoubleObj) (double value); /* 165 */
    int (*blt_IsDoubleObj) (Tcl_Obj *objPtr); /* 166 */
    int (*blt_FmtString) (char *s, size_t size, const char *fmt, ...); /* 167 */
    void (*blt_LowerCase) (char *s); /* 168 */
    void (*blt_UpperCase) (char *s); /* 169 */
    int (*blt_GetPlatformId) (void); /* 170 */
    const char * (*blt_LastError) (void); /* 171 */
    double (*blt_NaN) (void); /* 172 */
    int (*blt_AlmostEquals) (double x, double y); /* 173 */
    const char ** (*blt_ConvertListToList) (int argc, const char **argv); /* 174 */
    void (*blt_RegisterObjTypes) (void); /* 175 */
} BltTclIntProcs;

#ifdef __cplusplus
extern "C" {
#endif
extern BltTclIntProcs *bltTclIntProcsPtr;
#ifdef __cplusplus
}
#endif

#if defined(USE_BLT_STUBS) && !defined(BUILD_BLT_TCL_PROCS)

/*
 * Inline function declarations:
 */

/* Slot 0 is reserved */
#ifndef Blt_GetArrayFromObj
#define Blt_GetArrayFromObj \
	(bltTclIntProcsPtr->blt_GetArrayFromObj) /* 1 */
#endif
#ifndef Blt_NewArrayObj
#define Blt_NewArrayObj \
	(bltTclIntProcsPtr->blt_NewArrayObj) /* 2 */
#endif
#ifndef Blt_IsArrayObj
#define Blt_IsArrayObj \
	(bltTclIntProcsPtr->blt_IsArrayObj) /* 3 */
#endif
#ifndef Blt_Assert
#define Blt_Assert \
	(bltTclIntProcsPtr->blt_Assert) /* 4 */
#endif
#ifndef Blt_DBuffer_VarAppend
#define Blt_DBuffer_VarAppend \
	(bltTclIntProcsPtr->blt_DBuffer_VarAppend) /* 5 */
#endif
#ifndef Blt_DBuffer_Format
#define Blt_DBuffer_Format \
	(bltTclIntProcsPtr->blt_DBuffer_Format) /* 6 */
#endif
#ifndef Blt_DBuffer_Init
#define Blt_DBuffer_Init \
	(bltTclIntProcsPtr->blt_DBuffer_Init) /* 7 */
#endif
#ifndef Blt_DBuffer_Reset
#define Blt_DBuffer_Reset \
	(bltTclIntProcsPtr->blt_DBuffer_Reset) /* 8 */
#endif
#ifndef Blt_DBuffer_Extend
#define Blt_DBuffer_Extend \
	(bltTclIntProcsPtr->blt_DBuffer_Extend) /* 9 */
#endif
#ifndef Blt_DBuffer_AppendData
#define Blt_DBuffer_AppendData \
	(bltTclIntProcsPtr->blt_DBuffer_AppendData) /* 10 */
#endif
#ifndef Blt_DBuffer_AppendString
#define Blt_DBuffer_AppendString \
	(bltTclIntProcsPtr->blt_DBuffer_AppendString) /* 11 */
#endif
#ifndef Blt_DBuffer_DeleteData
#define Blt_DBuffer_DeleteData \
	(bltTclIntProcsPtr->blt_DBuffer_DeleteData) /* 12 */
#endif
#ifndef Blt_DBuffer_InsertData
#define Blt_DBuffer_InsertData \
	(bltTclIntProcsPtr->blt_DBuffer_InsertData) /* 13 */
#endif
#ifndef Blt_DBuffer_SetFromObj
#define Blt_DBuffer_SetFromObj \
	(bltTclIntProcsPtr->blt_DBuffer_SetFromObj) /* 14 */
#endif
#ifndef Blt_DBuffer_Concat
#define Blt_DBuffer_Concat \
	(bltTclIntProcsPtr->blt_DBuffer_Concat) /* 15 */
#endif
#ifndef Blt_DBuffer_Resize
#define Blt_DBuffer_Resize \
	(bltTclIntProcsPtr->blt_DBuffer_Resize) /* 16 */
#endif
#ifndef Blt_DBuffer_SetLength
#define Blt_DBuffer_SetLength \
	(bltTclIntProcsPtr->blt_DBuffer_SetLength) /* 17 */
#endif
#ifndef Blt_DBuffer_Create
#define Blt_DBuffer_Create \
	(bltTclIntProcsPtr->blt_DBuffer_Create) /* 18 */
#endif
#ifndef Blt_DBuffer_Destroy
#define Blt_DBuffer_Destroy \
	(bltTclIntProcsPtr->blt_DBuffer_Destroy) /* 19 */
#endif
#ifndef Blt_DBuffer_ReadFile
#define Blt_DBuffer_ReadFile \
	(bltTclIntProcsPtr->blt_DBuffer_ReadFile) /* 20 */
#endif
#ifndef Blt_DBuffer_WriteFile
#define Blt_DBuffer_WriteFile \
	(bltTclIntProcsPtr->blt_DBuffer_WriteFile) /* 21 */
#endif
#ifndef Blt_DBuffer_AppendByte
#define Blt_DBuffer_AppendByte \
	(bltTclIntProcsPtr->blt_DBuffer_AppendByte) /* 22 */
#endif
#ifndef Blt_DBuffer_AppendShort
#define Blt_DBuffer_AppendShort \
	(bltTclIntProcsPtr->blt_DBuffer_AppendShort) /* 23 */
#endif
#ifndef Blt_DBuffer_AppendInt
#define Blt_DBuffer_AppendInt \
	(bltTclIntProcsPtr->blt_DBuffer_AppendInt) /* 24 */
#endif
#ifndef Blt_DBuffer_ByteArrayObj
#define Blt_DBuffer_ByteArrayObj \
	(bltTclIntProcsPtr->blt_DBuffer_ByteArrayObj) /* 25 */
#endif
#ifndef Blt_DBuffer_StringObj
#define Blt_DBuffer_StringObj \
	(bltTclIntProcsPtr->blt_DBuffer_StringObj) /* 26 */
#endif
#ifndef Blt_DBuffer_String
#define Blt_DBuffer_String \
	(bltTclIntProcsPtr->blt_DBuffer_String) /* 27 */
#endif
#ifndef Blt_DBuffer_DecodeBase16
#define Blt_DBuffer_DecodeBase16 \
	(bltTclIntProcsPtr->blt_DBuffer_DecodeBase16) /* 28 */
#endif
#ifndef Blt_DBuffer_DecodeBase64
#define Blt_DBuffer_DecodeBase64 \
	(bltTclIntProcsPtr->blt_DBuffer_DecodeBase64) /* 29 */
#endif
#ifndef Blt_DBuffer_DecodeBase85
#define Blt_DBuffer_DecodeBase85 \
	(bltTclIntProcsPtr->blt_DBuffer_DecodeBase85) /* 30 */
#endif
#ifndef Blt_DBuffer_EncodeBase16ToObj
#define Blt_DBuffer_EncodeBase16ToObj \
	(bltTclIntProcsPtr->blt_DBuffer_EncodeBase16ToObj) /* 31 */
#endif
#ifndef Blt_DBuffer_EncodeBase64ToObj
#define Blt_DBuffer_EncodeBase64ToObj \
	(bltTclIntProcsPtr->blt_DBuffer_EncodeBase64ToObj) /* 32 */
#endif
#ifndef Blt_DBuffer_EncodeBase85ToObj
#define Blt_DBuffer_EncodeBase85ToObj \
	(bltTclIntProcsPtr->blt_DBuffer_EncodeBase85ToObj) /* 33 */
#endif
#ifndef Blt_DBuffer_EncodeBase85
#define Blt_DBuffer_EncodeBase85 \
	(bltTclIntProcsPtr->blt_DBuffer_EncodeBase85) /* 34 */
#endif
#ifndef Blt_DBuffer_EncodeBase64
#define Blt_DBuffer_EncodeBase64 \
	(bltTclIntProcsPtr->blt_DBuffer_EncodeBase64) /* 35 */
#endif
#ifndef Blt_DBuffer_EncodeBase16
#define Blt_DBuffer_EncodeBase16 \
	(bltTclIntProcsPtr->blt_DBuffer_EncodeBase16) /* 36 */
#endif
#ifndef Blt_DBuffer_Deflate
#define Blt_DBuffer_Deflate \
	(bltTclIntProcsPtr->blt_DBuffer_Deflate) /* 37 */
#endif
#ifndef Blt_SimplifyLine
#define Blt_SimplifyLine \
	(bltTclIntProcsPtr->blt_SimplifyLine) /* 38 */
#endif
#ifndef Blt_LineRectClip
#define Blt_LineRectClip \
	(bltTclIntProcsPtr->blt_LineRectClip) /* 39 */
#endif
#ifndef Blt_PointInPolygon
#define Blt_PointInPolygon \
	(bltTclIntProcsPtr->blt_PointInPolygon) /* 40 */
#endif
#ifndef Blt_PolygonInRegion
#define Blt_PolygonInRegion \
	(bltTclIntProcsPtr->blt_PolygonInRegion) /* 41 */
#endif
#ifndef Blt_PointInSegments
#define Blt_PointInSegments \
	(bltTclIntProcsPtr->blt_PointInSegments) /* 42 */
#endif
#ifndef Blt_PolyRectClip
#define Blt_PolyRectClip \
	(bltTclIntProcsPtr->blt_PolyRectClip) /* 43 */
#endif
#ifndef Blt_GetProjection
#define Blt_GetProjection \
	(bltTclIntProcsPtr->blt_GetProjection) /* 44 */
#endif
#ifndef Blt_GetProjection2
#define Blt_GetProjection2 \
	(bltTclIntProcsPtr->blt_GetProjection2) /* 45 */
#endif
#ifndef Blt_ConvexHull
#define Blt_ConvexHull \
	(bltTclIntProcsPtr->blt_ConvexHull) /* 46 */
#endif
#ifndef Blt_GetPolygonBBox
#define Blt_GetPolygonBBox \
	(bltTclIntProcsPtr->blt_GetPolygonBBox) /* 47 */
#endif
#ifndef Blt_GetPolygonBoundingBox
#define Blt_GetPolygonBoundingBox \
	(bltTclIntProcsPtr->blt_GetPolygonBoundingBox) /* 48 */
#endif
#ifndef Blt_InitCmd
#define Blt_InitCmd \
	(bltTclIntProcsPtr->blt_InitCmd) /* 49 */
#endif
#ifndef Blt_InitCmds
#define Blt_InitCmds \
	(bltTclIntProcsPtr->blt_InitCmds) /* 50 */
#endif
#ifndef Blt_FreeMesh
#define Blt_FreeMesh \
	(bltTclIntProcsPtr->blt_FreeMesh) /* 51 */
#endif
#ifndef Blt_GetMeshFromObj
#define Blt_GetMeshFromObj \
	(bltTclIntProcsPtr->blt_GetMeshFromObj) /* 52 */
#endif
#ifndef Blt_GetMesh
#define Blt_GetMesh \
	(bltTclIntProcsPtr->blt_GetMesh) /* 53 */
#endif
#ifndef Blt_Triangulate
#define Blt_Triangulate \
	(bltTclIntProcsPtr->blt_Triangulate) /* 54 */
#endif
#ifndef Blt_Mesh_CreateNotifier
#define Blt_Mesh_CreateNotifier \
	(bltTclIntProcsPtr->blt_Mesh_CreateNotifier) /* 55 */
#endif
#ifndef Blt_Mesh_DeleteNotifier
#define Blt_Mesh_DeleteNotifier \
	(bltTclIntProcsPtr->blt_Mesh_DeleteNotifier) /* 56 */
#endif
#ifndef Blt_Mesh_Name
#define Blt_Mesh_Name \
	(bltTclIntProcsPtr->blt_Mesh_Name) /* 57 */
#endif
#ifndef Blt_Mesh_Type
#define Blt_Mesh_Type \
	(bltTclIntProcsPtr->blt_Mesh_Type) /* 58 */
#endif
#ifndef Blt_Mesh_GetVertices
#define Blt_Mesh_GetVertices \
	(bltTclIntProcsPtr->blt_Mesh_GetVertices) /* 59 */
#endif
#ifndef Blt_Mesh_GetHull
#define Blt_Mesh_GetHull \
	(bltTclIntProcsPtr->blt_Mesh_GetHull) /* 60 */
#endif
#ifndef Blt_Mesh_GetExtents
#define Blt_Mesh_GetExtents \
	(bltTclIntProcsPtr->blt_Mesh_GetExtents) /* 61 */
#endif
#ifndef Blt_Mesh_GetTriangles
#define Blt_Mesh_GetTriangles \
	(bltTclIntProcsPtr->blt_Mesh_GetTriangles) /* 62 */
#endif
#ifndef Blt_GetVariableNamespace
#define Blt_GetVariableNamespace \
	(bltTclIntProcsPtr->blt_GetVariableNamespace) /* 63 */
#endif
#ifndef Blt_GetCommandNamespace
#define Blt_GetCommandNamespace \
	(bltTclIntProcsPtr->blt_GetCommandNamespace) /* 64 */
#endif
#ifndef Blt_EnterNamespace
#define Blt_EnterNamespace \
	(bltTclIntProcsPtr->blt_EnterNamespace) /* 65 */
#endif
#ifndef Blt_LeaveNamespace
#define Blt_LeaveNamespace \
	(bltTclIntProcsPtr->blt_LeaveNamespace) /* 66 */
#endif
#ifndef Blt_ParseObjectName
#define Blt_ParseObjectName \
	(bltTclIntProcsPtr->blt_ParseObjectName) /* 67 */
#endif
#ifndef Blt_MakeQualifiedName
#define Blt_MakeQualifiedName \
	(bltTclIntProcsPtr->blt_MakeQualifiedName) /* 68 */
#endif
#ifndef Blt_MakeQualifiedNameObj
#define Blt_MakeQualifiedNameObj \
	(bltTclIntProcsPtr->blt_MakeQualifiedNameObj) /* 69 */
#endif
#ifndef Blt_CommandExists
#define Blt_CommandExists \
	(bltTclIntProcsPtr->blt_CommandExists) /* 70 */
#endif
#ifndef Blt_GetOpFromObj
#define Blt_GetOpFromObj \
	(bltTclIntProcsPtr->blt_GetOpFromObj) /* 71 */
#endif
#ifndef Blt_CreateSpline
#define Blt_CreateSpline \
	(bltTclIntProcsPtr->blt_CreateSpline) /* 72 */
#endif
#ifndef Blt_EvaluateSpline
#define Blt_EvaluateSpline \
	(bltTclIntProcsPtr->blt_EvaluateSpline) /* 73 */
#endif
#ifndef Blt_FreeSpline
#define Blt_FreeSpline \
	(bltTclIntProcsPtr->blt_FreeSpline) /* 74 */
#endif
#ifndef Blt_CreateParametricCubicSpline
#define Blt_CreateParametricCubicSpline \
	(bltTclIntProcsPtr->blt_CreateParametricCubicSpline) /* 75 */
#endif
#ifndef Blt_EvaluateParametricCubicSpline
#define Blt_EvaluateParametricCubicSpline \
	(bltTclIntProcsPtr->blt_EvaluateParametricCubicSpline) /* 76 */
#endif
#ifndef Blt_FreeParametricCubicSpline
#define Blt_FreeParametricCubicSpline \
	(bltTclIntProcsPtr->blt_FreeParametricCubicSpline) /* 77 */
#endif
#ifndef Blt_CreateCatromSpline
#define Blt_CreateCatromSpline \
	(bltTclIntProcsPtr->blt_CreateCatromSpline) /* 78 */
#endif
#ifndef Blt_EvaluateCatromSpline
#define Blt_EvaluateCatromSpline \
	(bltTclIntProcsPtr->blt_EvaluateCatromSpline) /* 79 */
#endif
#ifndef Blt_FreeCatromSpline
#define Blt_FreeCatromSpline \
	(bltTclIntProcsPtr->blt_FreeCatromSpline) /* 80 */
#endif
#ifndef Blt_ComputeNaturalSpline
#define Blt_ComputeNaturalSpline \
	(bltTclIntProcsPtr->blt_ComputeNaturalSpline) /* 81 */
#endif
#ifndef Blt_ComputeQuadraticSpline
#define Blt_ComputeQuadraticSpline \
	(bltTclIntProcsPtr->blt_ComputeQuadraticSpline) /* 82 */
#endif
#ifndef Blt_ComputeNaturalParametricSpline
#define Blt_ComputeNaturalParametricSpline \
	(bltTclIntProcsPtr->blt_ComputeNaturalParametricSpline) /* 83 */
#endif
#ifndef Blt_ComputeCatromParametricSpline
#define Blt_ComputeCatromParametricSpline \
	(bltTclIntProcsPtr->blt_ComputeCatromParametricSpline) /* 84 */
#endif
#ifndef Blt_Tags_Create
#define Blt_Tags_Create \
	(bltTclIntProcsPtr->blt_Tags_Create) /* 85 */
#endif
#ifndef Blt_Tags_Destroy
#define Blt_Tags_Destroy \
	(bltTclIntProcsPtr->blt_Tags_Destroy) /* 86 */
#endif
#ifndef Blt_Tags_Init
#define Blt_Tags_Init \
	(bltTclIntProcsPtr->blt_Tags_Init) /* 87 */
#endif
#ifndef Blt_Tags_Reset
#define Blt_Tags_Reset \
	(bltTclIntProcsPtr->blt_Tags_Reset) /* 88 */
#endif
#ifndef Blt_Tags_ItemHasTag
#define Blt_Tags_ItemHasTag \
	(bltTclIntProcsPtr->blt_Tags_ItemHasTag) /* 89 */
#endif
#ifndef Blt_Tags_AddTag
#define Blt_Tags_AddTag \
	(bltTclIntProcsPtr->blt_Tags_AddTag) /* 90 */
#endif
#ifndef Blt_Tags_AddItemToTag
#define Blt_Tags_AddItemToTag \
	(bltTclIntProcsPtr->blt_Tags_AddItemToTag) /* 91 */
#endif
#ifndef Blt_Tags_ForgetTag
#define Blt_Tags_ForgetTag \
	(bltTclIntProcsPtr->blt_Tags_ForgetTag) /* 92 */
#endif
#ifndef Blt_Tags_RemoveItemFromTag
#define Blt_Tags_RemoveItemFromTag \
	(bltTclIntProcsPtr->blt_Tags_RemoveItemFromTag) /* 93 */
#endif
#ifndef Blt_Tags_ClearTagsFromItem
#define Blt_Tags_ClearTagsFromItem \
	(bltTclIntProcsPtr->blt_Tags_ClearTagsFromItem) /* 94 */
#endif
#ifndef Blt_Tags_AppendTagsToChain
#define Blt_Tags_AppendTagsToChain \
	(bltTclIntProcsPtr->blt_Tags_AppendTagsToChain) /* 95 */
#endif
#ifndef Blt_Tags_AppendTagsToObj
#define Blt_Tags_AppendTagsToObj \
	(bltTclIntProcsPtr->blt_Tags_AppendTagsToObj) /* 96 */
#endif
#ifndef Blt_Tags_AppendAllTagsToObj
#define Blt_Tags_AppendAllTagsToObj \
	(bltTclIntProcsPtr->blt_Tags_AppendAllTagsToObj) /* 97 */
#endif
#ifndef Blt_Tags_GetItemList
#define Blt_Tags_GetItemList \
	(bltTclIntProcsPtr->blt_Tags_GetItemList) /* 98 */
#endif
#ifndef Blt_Tags_GetTable
#define Blt_Tags_GetTable \
	(bltTclIntProcsPtr->blt_Tags_GetTable) /* 99 */
#endif
#ifndef Blt_GetCachedVar
#define Blt_GetCachedVar \
	(bltTclIntProcsPtr->blt_GetCachedVar) /* 100 */
#endif
#ifndef Blt_FreeCachedVars
#define Blt_FreeCachedVars \
	(bltTclIntProcsPtr->blt_FreeCachedVars) /* 101 */
#endif
#ifndef Blt_DictionaryCompare
#define Blt_DictionaryCompare \
	(bltTclIntProcsPtr->blt_DictionaryCompare) /* 102 */
#endif
#ifndef Blt_GetUid
#define Blt_GetUid \
	(bltTclIntProcsPtr->blt_GetUid) /* 103 */
#endif
#ifndef Blt_FreeUid
#define Blt_FreeUid \
	(bltTclIntProcsPtr->blt_FreeUid) /* 104 */
#endif
#ifndef Blt_FindUid
#define Blt_FindUid \
	(bltTclIntProcsPtr->blt_FindUid) /* 105 */
#endif
#ifndef Blt_CreatePipeline
#define Blt_CreatePipeline \
	(bltTclIntProcsPtr->blt_CreatePipeline) /* 106 */
#endif
#ifndef Blt_DetachPids
#define Blt_DetachPids \
	(bltTclIntProcsPtr->blt_DetachPids) /* 107 */
#endif
#ifndef Blt_InitHexTable
#define Blt_InitHexTable \
	(bltTclIntProcsPtr->blt_InitHexTable) /* 108 */
#endif
#ifndef Blt_DStringAppendElements
#define Blt_DStringAppendElements \
	(bltTclIntProcsPtr->blt_DStringAppendElements) /* 109 */
#endif
#ifndef Blt_LoadLibrary
#define Blt_LoadLibrary \
	(bltTclIntProcsPtr->blt_LoadLibrary) /* 110 */
#endif
#ifndef Blt_Panic
#define Blt_Panic \
	(bltTclIntProcsPtr->blt_Panic) /* 111 */
#endif
#ifndef Blt_Warn
#define Blt_Warn \
	(bltTclIntProcsPtr->blt_Warn) /* 112 */
#endif
#ifndef Blt_OpenFile
#define Blt_OpenFile \
	(bltTclIntProcsPtr->blt_OpenFile) /* 113 */
#endif
#ifndef Blt_Itoa
#define Blt_Itoa \
	(bltTclIntProcsPtr->blt_Itoa) /* 114 */
#endif
#ifndef Blt_Ltoa
#define Blt_Ltoa \
	(bltTclIntProcsPtr->blt_Ltoa) /* 115 */
#endif
#ifndef Blt_Utoa
#define Blt_Utoa \
	(bltTclIntProcsPtr->blt_Utoa) /* 116 */
#endif
#ifndef Blt_Dtoa
#define Blt_Dtoa \
	(bltTclIntProcsPtr->blt_Dtoa) /* 117 */
#endif
#ifndef Blt_Base16_Decode
#define Blt_Base16_Decode \
	(bltTclIntProcsPtr->blt_Base16_Decode) /* 118 */
#endif
#ifndef Blt_Base64_Decode
#define Blt_Base64_Decode \
	(bltTclIntProcsPtr->blt_Base64_Decode) /* 119 */
#endif
#ifndef Blt_Base85_Decode
#define Blt_Base85_Decode \
	(bltTclIntProcsPtr->blt_Base85_Decode) /* 120 */
#endif
#ifndef Blt_Base64_DecodeToBuffer
#define Blt_Base64_DecodeToBuffer \
	(bltTclIntProcsPtr->blt_Base64_DecodeToBuffer) /* 121 */
#endif
#ifndef Blt_Base16_DecodeToObj
#define Blt_Base16_DecodeToObj \
	(bltTclIntProcsPtr->blt_Base16_DecodeToObj) /* 122 */
#endif
#ifndef Blt_Base64_DecodeToObj
#define Blt_Base64_DecodeToObj \
	(bltTclIntProcsPtr->blt_Base64_DecodeToObj) /* 123 */
#endif
#ifndef Blt_Base85_DecodeToObj
#define Blt_Base85_DecodeToObj \
	(bltTclIntProcsPtr->blt_Base85_DecodeToObj) /* 124 */
#endif
#ifndef Blt_Base16_Encode
#define Blt_Base16_Encode \
	(bltTclIntProcsPtr->blt_Base16_Encode) /* 125 */
#endif
#ifndef Blt_Base64_Encode
#define Blt_Base64_Encode \
	(bltTclIntProcsPtr->blt_Base64_Encode) /* 126 */
#endif
#ifndef Blt_Base85_Encode
#define Blt_Base85_Encode \
	(bltTclIntProcsPtr->blt_Base85_Encode) /* 127 */
#endif
#ifndef Blt_Base16_EncodeToObj
#define Blt_Base16_EncodeToObj \
	(bltTclIntProcsPtr->blt_Base16_EncodeToObj) /* 128 */
#endif
#ifndef Blt_Base64_EncodeToObj
#define Blt_Base64_EncodeToObj \
	(bltTclIntProcsPtr->blt_Base64_EncodeToObj) /* 129 */
#endif
#ifndef Blt_Base85_EncodeToObj
#define Blt_Base85_EncodeToObj \
	(bltTclIntProcsPtr->blt_Base85_EncodeToObj) /* 130 */
#endif
#ifndef Blt_Base16_DecodeBufferSize
#define Blt_Base16_DecodeBufferSize \
	(bltTclIntProcsPtr->blt_Base16_DecodeBufferSize) /* 131 */
#endif
#ifndef Blt_Base16_EncodeBufferSize
#define Blt_Base16_EncodeBufferSize \
	(bltTclIntProcsPtr->blt_Base16_EncodeBufferSize) /* 132 */
#endif
#ifndef Blt_Base64_DecodeBufferSize
#define Blt_Base64_DecodeBufferSize \
	(bltTclIntProcsPtr->blt_Base64_DecodeBufferSize) /* 133 */
#endif
#ifndef Blt_Base64_EncodeBufferSize
#define Blt_Base64_EncodeBufferSize \
	(bltTclIntProcsPtr->blt_Base64_EncodeBufferSize) /* 134 */
#endif
#ifndef Blt_Base85_DecodeBufferSize
#define Blt_Base85_DecodeBufferSize \
	(bltTclIntProcsPtr->blt_Base85_DecodeBufferSize) /* 135 */
#endif
#ifndef Blt_Base85_EncodeBufferSize
#define Blt_Base85_EncodeBufferSize \
	(bltTclIntProcsPtr->blt_Base85_EncodeBufferSize) /* 136 */
#endif
#ifndef Blt_Zlib_DeflateBufferSize
#define Blt_Zlib_DeflateBufferSize \
	(bltTclIntProcsPtr->blt_Zlib_DeflateBufferSize) /* 137 */
#endif
#ifndef Blt_Zlib_Deflate
#define Blt_Zlib_Deflate \
	(bltTclIntProcsPtr->blt_Zlib_Deflate) /* 138 */
#endif
#ifndef Blt_IsBase64
#define Blt_IsBase64 \
	(bltTclIntProcsPtr->blt_IsBase64) /* 139 */
#endif
#ifndef Blt_GetTimeFromObj
#define Blt_GetTimeFromObj \
	(bltTclIntProcsPtr->blt_GetTimeFromObj) /* 140 */
#endif
#ifndef Blt_GetTime
#define Blt_GetTime \
	(bltTclIntProcsPtr->blt_GetTime) /* 141 */
#endif
#ifndef Blt_SecondsToDate
#define Blt_SecondsToDate \
	(bltTclIntProcsPtr->blt_SecondsToDate) /* 142 */
#endif
#ifndef Blt_DateToSeconds
#define Blt_DateToSeconds \
	(bltTclIntProcsPtr->blt_DateToSeconds) /* 143 */
#endif
#ifndef Blt_FormatDate
#define Blt_FormatDate \
	(bltTclIntProcsPtr->blt_FormatDate) /* 144 */
#endif
#ifndef Blt_GetPositionFromObj
#define Blt_GetPositionFromObj \
	(bltTclIntProcsPtr->blt_GetPositionFromObj) /* 145 */
#endif
#ifndef Blt_ObjIsInteger
#define Blt_ObjIsInteger \
	(bltTclIntProcsPtr->blt_ObjIsInteger) /* 146 */
#endif
#ifndef Blt_GetLong
#define Blt_GetLong \
	(bltTclIntProcsPtr->blt_GetLong) /* 147 */
#endif
#ifndef Blt_GetLongFromObj
#define Blt_GetLongFromObj \
	(bltTclIntProcsPtr->blt_GetLongFromObj) /* 148 */
#endif
#ifndef Blt_SetLongObj
#define Blt_SetLongObj \
	(bltTclIntProcsPtr->blt_SetLongObj) /* 149 */
#endif
#ifndef Blt_NewLongObj
#define Blt_NewLongObj \
	(bltTclIntProcsPtr->blt_NewLongObj) /* 150 */
#endif
#ifndef Blt_IsLongObj
#define Blt_IsLongObj \
	(bltTclIntProcsPtr->blt_IsLongObj) /* 151 */
#endif
#ifndef Blt_GetUnsignedLong
#define Blt_GetUnsignedLong \
	(bltTclIntProcsPtr->blt_GetUnsignedLong) /* 152 */
#endif
#ifndef Blt_GetUnsignedLongFromObj
#define Blt_GetUnsignedLongFromObj \
	(bltTclIntProcsPtr->blt_GetUnsignedLongFromObj) /* 153 */
#endif
#ifndef Blt_SetUnsignedLongObj
#define Blt_SetUnsignedLongObj \
	(bltTclIntProcsPtr->blt_SetUnsignedLongObj) /* 154 */
#endif
#ifndef Blt_NewUnsignedLongObj
#define Blt_NewUnsignedLongObj \
	(bltTclIntProcsPtr->blt_NewUnsignedLongObj) /* 155 */
#endif
#ifndef Blt_IsUnsignedLongObj
#define Blt_IsUnsignedLongObj \
	(bltTclIntProcsPtr->blt_IsUnsignedLongObj) /* 156 */
#endif
#ifndef Blt_GetInt64
#define Blt_GetInt64 \
	(bltTclIntProcsPtr->blt_GetInt64) /* 157 */
#endif
#ifndef Blt_GetInt64FromObj
#define Blt_GetInt64FromObj \
	(bltTclIntProcsPtr->blt_GetInt64FromObj) /* 158 */
#endif
#ifndef Blt_SetInt64Obj
#define Blt_SetInt64Obj \
	(bltTclIntProcsPtr->blt_SetInt64Obj) /* 159 */
#endif
#ifndef Blt_NewInt64Obj
#define Blt_NewInt64Obj \
	(bltTclIntProcsPtr->blt_NewInt64Obj) /* 160 */
#endif
#ifndef Blt_IsInt64Obj
#define Blt_IsInt64Obj \
	(bltTclIntProcsPtr->blt_IsInt64Obj) /* 161 */
#endif
#ifndef Blt_GetDouble
#define Blt_GetDouble \
	(bltTclIntProcsPtr->blt_GetDouble) /* 162 */
#endif
#ifndef Blt_GetDoubleFromObj
#define Blt_GetDoubleFromObj \
	(bltTclIntProcsPtr->blt_GetDoubleFromObj) /* 163 */
#endif
#ifndef Blt_SetDoubleObj
#define Blt_SetDoubleObj \
	(bltTclIntProcsPtr->blt_SetDoubleObj) /* 164 */
#endif
#ifndef Blt_NewDoubleObj
#define Blt_NewDoubleObj \
	(bltTclIntProcsPtr->blt_NewDoubleObj) /* 165 */
#endif
#ifndef Blt_IsDoubleObj
#define Blt_IsDoubleObj \
	(bltTclIntProcsPtr->blt_IsDoubleObj) /* 166 */
#endif
#ifndef Blt_FmtString
#define Blt_FmtString \
	(bltTclIntProcsPtr->blt_FmtString) /* 167 */
#endif
#ifndef Blt_LowerCase
#define Blt_LowerCase \
	(bltTclIntProcsPtr->blt_LowerCase) /* 168 */
#endif
#ifndef Blt_UpperCase
#define Blt_UpperCase \
	(bltTclIntProcsPtr->blt_UpperCase) /* 169 */
#endif
#ifndef Blt_GetPlatformId
#define Blt_GetPlatformId \
	(bltTclIntProcsPtr->blt_GetPlatformId) /* 170 */
#endif
#ifndef Blt_LastError
#define Blt_LastError \
	(bltTclIntProcsPtr->blt_LastError) /* 171 */
#endif
#ifndef Blt_NaN
#define Blt_NaN \
	(bltTclIntProcsPtr->blt_NaN) /* 172 */
#endif
#ifndef Blt_AlmostEquals
#define Blt_AlmostEquals \
	(bltTclIntProcsPtr->blt_AlmostEquals) /* 173 */
#endif
#ifndef Blt_ConvertListToList
#define Blt_ConvertListToList \
	(bltTclIntProcsPtr->blt_ConvertListToList) /* 174 */
#endif
#ifndef Blt_RegisterObjTypes
#define Blt_RegisterObjTypes \
	(bltTclIntProcsPtr->blt_RegisterObjTypes) /* 175 */
#endif

#endif /* defined(USE_BLT_STUBS) && !defined(BUILD_BLT_TCL_PROCS) */

/* !END!: Do not edit above this line. */
#endif /* _BLT_TCLINTPROCS_H */

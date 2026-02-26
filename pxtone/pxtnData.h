#include "pxStdDef.h"
#ifdef pxINCLUDE_PT4i
b32 pxtnPT4i_LoadWoices   ();
#endif
b32 ddv_Read( void *p, s32 size, s32 num, void *p_read );
s32 ddv_Variable_CheckSize( s32 value );
s32 ddv_Variable_Write    ( s32 value, FILE *fp, s32 *p_add );
b32 ddv_Variable_Read     ( s32 *p   , void *p_read );
b32 ddv_Variable_Read     ( u16 *p   , FILE *fp );
b32 ddv_Variable_Read     ( s16 *p   , FILE *fp );
b32 ddv_Variable_Read     ( s8  *p   , FILE *fp );
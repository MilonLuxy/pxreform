#include "pxStdDef.h"
char *pxtnError_Get             ();
void pxtnService_Clear          ();
b32  pxtnService_Write          ( const char *path, s8  mode    );
s32  pxtnService_Pre_Count_Event( FILE *fp,         s32 p_count );
b32  pxtnService_Read           ( FILE *fp,         b32 *b_tune );
#ifdef pxINCLUDE_PT4i
b32  pxtnService_ReadPTI        ( FILE *fp, const char *path, s8 mode );
b32  pxtnService_CheckPTIFormat ( FILE *fp,         b32 *b_pti  );
#endif
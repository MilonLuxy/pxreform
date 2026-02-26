#pragma once
#include "pxStdDef.h"
#include "pxtnEffects.h"
#include "pxtnUnit.h"
#include "pxtnWoice.h"

static const char *_eve_kind[ 16 ] = // EVENTKIND_NUM
{
	"",
	"On",
	"key",
	"pan",
	"vel",
	"vol",
	"portament",
	"beat-clock",
	"beat-tempo",
	"beat-num",
	"repeat",
	"last",
	"voice-no",
	"group-no",
	"correct",
	"pan-time",
};

// === V5 ===
// Write..
b32 pxtnIO_assiUNIT_Write         ( FILE *fp, TUNEUNITTONESTRUCT *p_u         , s32 idx    );
b32 pxtnIO_num_UNIT_Write         ( FILE *fp                                  , s32 num    );
b32 pxtnIO_assiWOIC_Write         ( FILE *fp, WOICE_STRUCT       *p_w         , s32 idx    );
b32 pxtnIO_effeOVER_Write         ( FILE *fp, OVERDRIVE_STRUCT   *p_ovdrv                  );
b32 pxtnIO_effeDELA_Write         ( FILE *fp, DELAYSTRUCT        *p_dela                   );
b32 pxtnIO_textCOMM_Write         ( FILE *fp                                               );
b32 pxtnIO_textNAME_Write         ( FILE *fp                                               );
b32 pxtnIO_Event_V5_Write         ( FILE *fp                                  , s32 rough  );
b32 pxtnIO_MasterV5_Write         ( FILE *fp                                  , s32 rough  );

// Read..
b32 pxtnIO_assiUNIT_Read          ( FILE *fp,                                   b32 *pbNew );
b32 pxtnIO_num_UNIT_Read          ( FILE *fp,                                   b32 *pbNew );
b32 pxtnIO_assiWOIC_Read          ( FILE *fp,                                   b32 *pbNew );
b32 pxtnIO_effeOVER_Read          ( FILE *fp,                                   b32 *pbNew );
b32 pxtnIO_effeDELA_Read          ( FILE *fp,                                   b32 *pbNew );
b32 pxtnIO_textCOMM_Read          ( FILE *fp                                               );
b32 pxtnIO_textNAME_Read          ( FILE *fp                                               );
b32 pxtnIO_Event_V5_Read          ( FILE *fp                                               );
b32 pxtnIO_MasterV5_Read          ( FILE *fp,                                   b32 *pbNew );
s32 pxtnIO_v5_EventNum_Read       ( FILE *fp                                               );
s32 pxtnIO_Master_v5_EventNum_Read( FILE *fp                                               );

// === x4x ===
// Write..
b32 pxtnIO_pxtnUNIT_Write    ( FILE *fp, s32 type                                            );
b32 pxtnIO_UnitOld_Write     ( FILE *fp, TUNEUNITTONESTRUCT *p_u                             );
b32 pxtnIO_effeSTRA_Write    ( FILE *fp, OVERDRIVE_STRUCT   *p_ovdrv                         );
b32 pxtnIO_effeOVER_old_Write( FILE *fp, OVERDRIVE_STRUCT   *p_ovdrv                         );
b32 pxtnIO_Master_x4x_Write  ( FILE *fp                                          , s32 rough );
b32 pxtnIO_Event_x4x_Write   ( FILE *fp, s32 unit_no, s32 kind, b32 bTailAbsolute, s32 rough );
b32 pxtnIO_x1x_Project_Write ( FILE *fp                                          , s32 rough );

// Read..
b32 pxtnIO_Unit_Read               ( FILE *fp,                                   b32 *pbNew );
b32 pxtnIO_UnitOld_Read            ( FILE *fp                                               );
b32 pxtnIO_effeSTRA_Read           ( FILE *fp,                                   b32 *pbNew );
b32 pxtnIO_effeOVER_old_Read       ( FILE *fp                                               );
b32 pxtnIO_Event_x4x_Read          ( FILE *fp, b32 bTailAbsolute, b32 bCheckRRR, b32 *pbNew );
b32 pxtnIO_Master_x4x_Read         ( FILE *fp,                                   b32 *pbNew );
b32 pxtnIO_x1x_Project_Read        ( FILE *fp                                               );
s32 pxtnIO_x4x_EventNum_Read       ( FILE *fp                                               );
s32 pxtnIO_Master_x4x_EventNum_Read( FILE *fp                                               );

// === Material ===
// Write..
b32 pxtnIO_matePCM_Write             ( FILE *fp, WOICE_STRUCT *p_voice           , s32 x3x_unit_no );
b32 pxtnIO_matePTN_Write             ( FILE *fp, WOICE_STRUCT *p_voice, b32 b_old, s32 x3x_unit_no );
b32 pxtnIO_matePTV_Write             ( FILE *fp, WOICE_STRUCT *p_voice, s32 ver  , s32 x3x_unit_no );
b32 pxtnIO_mateOGGV_Write            ( FILE *fp, WOICE_STRUCT *p_voice           , s32 x3x_unit_no );
b32 pxtnIO_matePTV_Convert_and_Write ( FILE *fp, WOICE_STRUCT *p_voice           , s32 x3x_unit_no );
b32 pxtnIO_matePTN_Convert_and_Write ( FILE *fp, WOICE_STRUCT *p_voice           , s32 x3x_unit_no );
b32 pxtnIO_mateOGGV_Convert_and_Write( FILE *fp, WOICE_STRUCT *p_voice           , s32 x3x_unit_no );

// Read..
b32 pxtnIO_matePCM_Read              ( FILE *fp,                        b32 *pbNew );
b32 pxtnIO_matePTN_Read              ( FILE *fp,                        b32 *pbNew );
b32 pxtnIO_matePTV_Read              ( FILE *fp,                        b32 *pbNew );
b32 pxtnIO_mateOGGV_Read             ( FILE *fp,                        b32 *pbNew );

#ifdef pxINCLUDE_PT4i
// === PTI ===
// Write..
b32 pxtnIO_PTI_Write                 ( FILE *fp_pti, FILE *fp_txt, s32 beat_divide );

// Read..
s32 pxtnIO_PTI_Event_Count           ( FILE *fp,                   s8  mode        );
b32 pxtnIO_PTI_Master_Read           ( FILE *fp                                    );
b32 pxtnIO_PTI_Event_Read            ( FILE *fp,                   s8  mode        );
#endif

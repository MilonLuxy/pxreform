#pragma once
#include "pxStdDef.h"

// (40byte) =================
typedef struct DELAYSTRUCT
{
	b32  _b_played ;
	b32  _b_enabled;
	s32  _unit     ;
	s32  _group    ;
	f32  _freq     ;
	f32  _rate     ;
	s32  _smp_num  ;
	s32  _offset   ;
	s32 *_bufs[ 2 ];
	s32  _rate_s32 ;
};

// (24byte) =================
typedef struct OVERDRIVE_STRUCT
{
	b32 _b_played     ;
	b32 _b_enabled    ;

	s32 _group        ;
	f32 _cut          ;
	f32 _amp          ;
	s32 _cut_16bit_top;
	s32 _amp_16bit_top;
};

b32  pxtnDelay_Initialize         ( s32 delay_num );
void pxtnDelay_Release            ();
s32  pxtnDelay_Add                ( s32 unit, f32 freq, f32 rate, s32 group );
s32  pxtnDelay_Count              ();
void pxtnDelay_RemoveAll          ();
DELAYSTRUCT *pxtnDelay_GetVariable( s32 index );
s32  pxtnDelay_Get_NumMax         ();

b32  pxtnOverDrive_Initialize              ( s32 overdrive_num );
void pxtnOverDrive_Release                 ();
s32  pxtnOverDrive_Add                     ( f32 cut, f32 amp, s32 group );
s32  pxtnOverDrive_Count                   ();
void pxtnOverDrive_RemoveAll               ();
OVERDRIVE_STRUCT *pxtnOverDrive_GetVariable( s32 index );
s32  pxtnOverDrive_Get_NumMax              ();
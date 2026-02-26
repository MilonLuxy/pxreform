#pragma once
#include "pxStdDef.h"

typedef struct
{
	s32  _ch      ;
	s32  _sps     ;
	s32  _bps     ;
	s32  _smp_head; // no use. 0
	s32  _smp_body;
	s32  _smp_tail; // no use. 0
	u8  *_p_smp;
}
pcmFORMAT;

void pxtnGroup_Set ( s32 group );
s32  pxtnGroup_Get (           );

void pxtnMaster_Reset         ();
void pxtnMaster_Set           ( s32    beat_num, f32    beat_tempo, s32    beat_clock );
void pxtnMaster_Get           ( s32 *p_beat_num, f32 *p_beat_tempo, s32 *p_beat_clock );
void pxtnMaster_Set_RepeatMeas( s32 meas  );
void pxtnMaster_Set_LastMeas  ( s32 meas  );
void pxtnMaster_Adjust_MeasNum( s32 clock );
s32  pxtnMaster_Get_BeatNum   ();
s32  pxtnMaster_Get_BeatClock ();
s32  pxtnMaster_Get_RepeatMeas();
s32  pxtnMaster_Get_LastMeas  ();
s32  pxtnMaster_Get_LastClock ();

b32  pxtnPCM_Create( pcmFORMAT *p_pcm, s32 ch, s32 sps, s32 bps, s32 sample_num );

#ifdef pxINCLUDE_PT4i
b32 pxtnPT4i_LoadWoices();
#endif

void        pxtnText_Release    ();
void        pxtnText_Set_Comment( const char *comment );
const char *pxtnText_Get_Comment(                     );
void        pxtnText_Set_Name   ( const char *name    );
const char *pxtnText_Get_Name   (                     );

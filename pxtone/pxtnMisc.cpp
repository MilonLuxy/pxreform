#include "pxtnMisc.h"

static s32   _p_group_num;
static s32   _beat_num;
static f32   _beat_tempo;
static s32   _beat_clock;
static s32   _meas_num;
static s32   _repeat_meas;
static s32   _last_meas;
static char *_p_comment_buf = NULL;
static char *_p_name_buf    = NULL;


////////////////////////////
// グローバル関数 //////////
////////////////////////////

void pxtnGroup_Set( s32 group ){ _p_group_num = group; }
s32  pxtnGroup_Get(           ){ return _p_group_num;  }


void pxtnMaster_Reset()
{
	_beat_num    = 4;
	_beat_tempo  = 120.0f;
	_beat_clock  = 480;
	_meas_num    = 1;
	_repeat_meas = 0;
	_last_meas   = 0;
}
void pxtnMaster_Set( s32 n, f32 t, s32 c ){ _beat_num = n; _beat_tempo = t; _beat_clock = c; }
void pxtnMaster_Get( s32 *p_beat_num, f32 *p_beat_tempo, s32 *p_beat_clock )
{
	if( p_beat_num   ) *p_beat_num   = _beat_num  ;
	if( p_beat_tempo ) *p_beat_tempo = _beat_tempo;
	if( p_beat_clock ) *p_beat_clock = _beat_clock;
}
void pxtnMaster_Set_RepeatMeas( s32 meas ){ _repeat_meas = ( meas < 0 ? 0 : meas ); }
void pxtnMaster_Set_LastMeas  ( s32 meas ){ _last_meas   = ( meas < 0 ? 0 : meas ); }
void pxtnMaster_Adjust_MeasNum( s32 clock )
{
	s32 m_num = ( (( clock + _beat_clock - 1 ) / _beat_clock) + _beat_num - 1 ) / _beat_num;
	if( _meas_num    <= m_num     ) _meas_num    = m_num;
	if( _repeat_meas >= _meas_num ) _repeat_meas = 0;
	if( _last_meas   >  _meas_num ) _last_meas   = _meas_num;
}
s32  pxtnMaster_Get_BeatNum   (){ return _beat_num   ; }
s32  pxtnMaster_Get_BeatClock (){ return _beat_clock ; }
s32  pxtnMaster_Get_RepeatMeas(){ return _repeat_meas; }
s32  pxtnMaster_Get_LastMeas  (){ return _last_meas  ; }
s32  pxtnMaster_Get_LastClock (){ return _last_meas * _beat_clock * _beat_num; }

b32 pxtnPCM_Create( pcmFORMAT *p_pcm, s32 ch, s32 sps, s32 bps, s32 sample_num )
{
	if( bps != 8 && bps != 16 ) return _false;
	
	if( p_pcm->_p_smp ){ free( p_pcm->_p_smp ); p_pcm->_p_smp = NULL; }
	p_pcm->_ch       = ch  ;
	p_pcm->_sps      = sps ;
	p_pcm->_bps      = bps ;
	p_pcm->_smp_head =    0;
	p_pcm->_smp_body = sample_num;
	p_pcm->_smp_tail =    0;

	// bit / sample is 8 or 16
	s32 size = p_pcm->_smp_body * p_pcm->_bps * p_pcm->_ch / 8;

	if( !(p_pcm->_p_smp = (u8 *)malloc( size )) ) return _false;
	memset( p_pcm->_p_smp, (p_pcm->_bps == 8) ? 128 : 0, size );

	return _true;
}

static b32 _CopyText( char **p_dst, const char *p_src )
{
	if( *p_dst ){ free( *p_dst ); *p_dst = NULL; }
	
	if( !p_src ) return _false;
	s32 len = strlen( p_src );

	if( !(*p_dst = (char*)malloc( len + 1 )) ) return _false;
	memset( *p_dst, 0, len + 1 );
	memcpy( *p_dst, p_src, len );
	return _true;
}
void pxtnText_Release()
{
	if( _p_comment_buf ){ free( _p_comment_buf ); _p_comment_buf = NULL; }
	if( _p_name_buf    ){ free( _p_name_buf    ); _p_name_buf    = NULL; }
}
void        pxtnText_Set_Comment( const char *comment ){ _CopyText( &_p_comment_buf, comment ); }
const char *pxtnText_Get_Comment(                     ){ return      _p_comment_buf;            }
void        pxtnText_Set_Name   ( const char *name    ){ _CopyText( &_p_name_buf   , name    ); }
const char *pxtnText_Get_Name   (                     ){ return      _p_name_buf   ;            }

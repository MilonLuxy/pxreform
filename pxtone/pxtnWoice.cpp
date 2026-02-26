#include "pxtnPulse_Oscillator.h"
#include "pxtnEvelist.h"
#include "pxtnWoice.h"
#include <shlwapi.h>

#define _DEFAULT_SMP_SIZE             400
#define _DEFAULT_PAN                   64
#define _DEFAULT_NAMESIZE              16

static s32            _woice_num  =   0 ;
static WOICE_STRUCT **_woice_main = NULL;



////////////////////////////
// ローカル関数 ////////////
////////////////////////////

static void _Voice_Release( WOICE_STRUCT *p_voice )
{
	if( !p_voice ) return;

	for( s32 v = 0; v < p_voice->_voice_num; v++ )
	{
		ptvUNIT     *p_vc = &p_voice->_voices [ v ];
		ptvINSTANCE *p_vi = &p_voice->_voinsts[ v ];

		if( p_vc )
		{
			if( p_vc->p_pcm ){ free( p_vc->p_pcm ); p_vc->p_pcm = NULL; }
			if( p_vc->p_ptn ) pxtnNoise_Design_Release( p_vc->p_ptn );
#ifdef  pxINCLUDE_OGGVORBIS
			extern void (* ogg_free)(oggvUNIT *p_ogg);
			if( ogg_free ){ ogg_free( p_vc->p_oggv ); p_vc->p_oggv = NULL; }
#endif
			if( p_vc->envelope.points ){ free( p_vc->envelope.points ); p_vc->envelope.points = NULL; }
			if( p_vc->wave.points     ){ free( p_vc->wave.points     ); p_vc->wave.points     = NULL; }
		}
		if( p_vi )
		{
			if( p_vi->p_env   ){ free( p_vi->p_env   ); p_vi->p_env   = NULL; }
			if( p_vi->p_smp_w ){ free( p_vi->p_smp_w ); p_vi->p_smp_w = NULL; }
		}
	}
	if( p_voice->_voices  ){ free( p_voice->_voices  ); p_voice->_voices  = NULL; }
	if( p_voice->_voinsts ){ free( p_voice->_voinsts ); p_voice->_voinsts = NULL; }
	p_voice->_voice_num = 0;
}

static s32 _Get_EmptySlot(){ for( s32 idx = 0; idx < _woice_num; idx++ ){ if( !_woice_main[ idx ] ) return idx; } return -1; }

static void _UpdateWavePTV( ptvUNIT *p_vc, ptvINSTANCE *p_vi, s32 ch_num, s32 sps, s32 bps )
{
	f64 work, osc;
	s32 s32_;
	s32 pan_volume[ 2 ] = {_DEFAULT_PAN, _DEFAULT_PAN};
	b32 b_ovt;

	pxtnOscillator osci;

	if( ch_num == 2 )
	{
		if( p_vc->pan > _DEFAULT_PAN ) pan_volume[ 0 ] = ( 128 - p_vc->pan );
		if( p_vc->pan < _DEFAULT_PAN ) pan_volume[ 1 ] = (       p_vc->pan );
	}

	osci.ReadyGetSample( p_vc->wave.points, p_vc->wave.num, p_vc->volume, p_vi->smp_body_w, p_vc->wave.reso );
	
	b_ovt = (p_vc->type == VOICETYPE_Overtone) ? _true : _false;

	//  8bit
	if( bps == 8 )
	{
		u8 *p = (u8 *)p_vi->p_smp_w;
		for( s32 s = 0; s < p_vi->smp_body_w; s++ )
		{
			if( b_ovt ) osc = osci.GetOneSample_Overtone ( s );
			else        osc = osci.GetOneSample_Coodinate( s );
			for( s32 c = 0; c < ch_num; c++ )
			{
				work = osc * pan_volume[ c ] / _DEFAULT_PAN;
				if( work >  1 ) work =  1;
				if( work < -1 ) work = -1;
				s32_  = (s32 )( work * MAX_S8BIT );
				p[ s * ch_num + c ] = (u8)(s32_ + 128);
			}
		}
	}
	// 16bit
	else
	{
		s16 *p = (s16*)p_vi->p_smp_w;
		for( s32 s = 0; s < p_vi->smp_body_w; s++ )
		{
			if( b_ovt ) osc = osci.GetOneSample_Overtone ( s );
			else        osc = osci.GetOneSample_Coodinate( s );
			for( s32 c = 0; c < ch_num; c++ )
			{
				work = osc * pan_volume[ c ] / _DEFAULT_PAN;
				if( work >  1 ) work =  1;
				if( work < -1 ) work = -1;
				s32_  = (s32 )( work * MAX_S16BIT );
				p[ s * ch_num + c ] = (s16)s32_;
			}
		}
	}
}



////////////////////////////
// グローバル関数 //////////
////////////////////////////

b32 pxtnWoice_Initialize( s32 woice_num )
{
	if( !(_woice_main = (WOICE_STRUCT**)malloc( woice_num * sizeof(WOICE_STRUCT*) )) ) return _false;
	memset( _woice_main, 0, woice_num * sizeof(WOICE_STRUCT*) );
	_woice_num = woice_num;
	return _true;
}

b32 pxtnWoice_Remove( s32 index )
{
	if( index < 0 || index >= _woice_num ) return _false;

	_Voice_Release( _woice_main[ index ] );
	if( _woice_main[ index ] ){ free( _woice_main[ index ] ); _woice_main[ index ] = NULL; }
	return _true;
}

void pxtnWoice_RemoveAll(){ for( s32 w = 0; w < _woice_num; w++ ) pxtnWoice_Remove( w ); }

void pxtnWoice_Release()
{
	pxtnWoice_RemoveAll();
	if( _woice_main ){ free( _woice_main ); _woice_main = NULL; }
	_woice_num = 0;
}

b32 pxtnWoice_Voice_Allocate( WOICE_STRUCT *p_voice, s32 voice_num )
{
	b32 b_ret = _false;

	_Voice_Release( p_voice );

	if( !(p_voice->_voices  = (ptvUNIT    *)malloc( sizeof(ptvUNIT    ) * voice_num )) ) goto End;
	if( !(p_voice->_voinsts = (ptvINSTANCE*)malloc( sizeof(ptvINSTANCE) * voice_num )) ) goto End;
	memset( p_voice->_voices , 0, sizeof(ptvUNIT    ) * voice_num );
	memset( p_voice->_voinsts, 0, sizeof(ptvINSTANCE) * voice_num );
	p_voice->_voice_num = voice_num;

	b_ret = _true;
End:
	if( !b_ret ) _Voice_Release( p_voice );

	return b_ret;
}

void pxtnWoice_Voice_Init( ptvUNIT *p_vc, VOICETYPE type )
{
	p_vc->basic_key   = EVENTDEFAULT_BASICKEY;
	p_vc->volume      = 128;
	p_vc->pan         = _DEFAULT_PAN;
	p_vc->tuning      = 1.0f;
	p_vc->voice_flags = PTV_VOICEFLAG_SMOOTH;
	p_vc->data_flags  = PTV_DATAFLAG_WAVE;
	p_vc->type        = type;
	
	if( !(p_vc->p_pcm  = (pcmFORMAT*)malloc( sizeof(pcmFORMAT) )) ) return;
	if( !(p_vc->p_ptn  = (ptnDESIGN*)malloc( sizeof(ptnDESIGN) )) ) return;
#ifdef  pxINCLUDE_OGGVORBIS
	if( !(p_vc->p_oggv = (oggvUNIT *)malloc( sizeof(oggvUNIT ) )) ) return;
	memset( p_vc->p_oggv, 0, sizeof(oggvUNIT ) );
#endif
	
	memset(  p_vc->p_pcm   , 0, sizeof(pcmFORMAT  ) );
	memset(  p_vc->p_ptn   , 0, sizeof(ptnDESIGN  ) );
	memset( &p_vc->envelope, 0, sizeof(ptvENVELOPE) );
	memset( &p_vc->wave    , 0, sizeof(ptvWAVE    ) );
}

void pxtnWoice_BuildPTV( WOICE_STRUCT *p_voice, s32 smp_size, s32 ch_num, s32 sps, s32 bps )
{
	for( s32 v = 0; v < p_voice->_voice_num; v++ )
	{
		ptvINSTANCE *p_vi = &p_voice->_voinsts[ v ];
		ptvUNIT     *p_vc = &p_voice->_voices [ v ];

		if( p_vc->type == VOICETYPE_Overtone || p_vc->type == VOICETYPE_Coodinate )
		{
			p_vi->smp_body_w = smp_size;
			s32 size = p_vi->smp_body_w * ch_num * bps / 8;
			if( !(p_vi->p_smp_w = (u8*)malloc( size )) ) return;
			memset( p_vi->p_smp_w, 0, size );
			_UpdateWavePTV( p_vc, p_vi, ch_num, sps, bps );
		}
	}
}

s32 pxtnWoice_Count(){ s32 w = 0; while( w < _woice_num && _woice_main[ w ] ) w++; return w; }

WOICE_STRUCT *pxtnWoice_GetVariable( s32 index ){ return ( index < 0 || index >= _woice_num ) ? NULL : _woice_main[ index ]; }

WOICE_STRUCT *pxtnWoice_Create( void )
{
	s32 index = _Get_EmptySlot();

	if( index < 0 ) return NULL;
	if( !(_woice_main[ index ] = (WOICE_STRUCT*)malloc( sizeof(WOICE_STRUCT) )) ) return NULL;
	memset( _woice_main[ index ], 0, sizeof(WOICE_STRUCT) );

	sprintf( _woice_main[ index ]->_name, "voice_%02d", index );
	_woice_main[ index ]->_name_size = _DEFAULT_NAMESIZE;
	return _woice_main[ index ];
}

#include "pxtnEffects.h"
#include "pxtnMisc.h"


static DELAYSTRUCT      *_delays     = NULL;
static OVERDRIVE_STRUCT *_overdrives = NULL;
static s32               _delay_num  =   0 ;
static s32               _odrv_num   =   0 ;

// ---------------------------
// Delay..
// ---------------------------

b32 pxtnDelay_Initialize( s32 delay_num )
{
	if( !(_delays = (DELAYSTRUCT*)malloc( sizeof(DELAYSTRUCT) * delay_num )) ) return _false;
	memset( _delays, 0, sizeof(DELAYSTRUCT) * delay_num );
	_delay_num = delay_num;
	return _true;
}

void pxtnDelay_Release(){ pxtnDelay_RemoveAll(); if( _delays ){ free( _delays ); _delays = NULL; } _delay_num = 0; }

void pxtnDelay_RemoveAll()
{
	for( s32 d = 0; d < _delay_num; d++ )
	{
		if( _delays[ d ]._b_played )
		{
			if( _delays[ d ]._bufs[ 0 ] ){ free( _delays[ d ]._bufs[ 0 ] ); _delays[ d ]._bufs[ 0 ] = NULL; }
			if( _delays[ d ]._bufs[ 1 ] ){ free( _delays[ d ]._bufs[ 1 ] ); _delays[ d ]._bufs[ 1 ] = NULL; }
			_delays[ d ]._smp_num = 0;
			_delays[ d ]._offset  = 0;
			memset( &_delays[ d ], 0, sizeof(DELAYSTRUCT) );
		}
	}
}

s32 pxtnDelay_Add( s32 unit, f32 freq, f32 rate, s32 group )
{
	s32 idx = 0;
	while( idx < _delay_num && _delays[ idx ]._b_played ) idx++;
	if( idx == _delay_num ) return -1;

	DELAYSTRUCT *delay = &_delays[ idx ];
	delay->_b_played  = _true;
	delay->_b_enabled = _true;
	delay->_unit      = unit;
	delay->_freq      = freq;
	delay->_rate      = rate;
	delay->_group     = ( group >= pxtnGroup_Get() ? 0 : group );
	return idx;
}

s32          pxtnDelay_Count      (         ){ s32 d = 0; while( d < _delay_num && _delays[ d ]._b_played ) d++; return d; }
DELAYSTRUCT *pxtnDelay_GetVariable( s32 idx ){ return ( idx >= _delay_num ? NULL : &_delays[ idx ] ); }
s32          pxtnDelay_Get_NumMax (         ){ return _delay_num; }

// ---------------------------
// Over Drive..
// ---------------------------

b32 pxtnOverDrive_Initialize( s32 overdrive_num )
{
	if( !(_overdrives = (OVERDRIVE_STRUCT*)malloc( overdrive_num * sizeof(OVERDRIVE_STRUCT) )) ) return _false;
	memset( _overdrives, 0, overdrive_num * sizeof(OVERDRIVE_STRUCT) );
	_odrv_num = overdrive_num;
	return _true;
}

void pxtnOverDrive_Release(){ if( _overdrives ){ free( _overdrives ); _overdrives = NULL; } _odrv_num = 0; }

void pxtnOverDrive_RemoveAll()
{
	for( s32 o = 0; o < _odrv_num; o++ )
	{
		if( _overdrives[ o ]._b_played ) memset( &_overdrives[ o ], 0, sizeof(OVERDRIVE_STRUCT) );
	}
}

s32 pxtnOverDrive_Add( f32 cut, f32 amp, s32 group )
{
	s32 idx = 0;
	while( idx < _odrv_num && _overdrives[ idx ]._b_played ) idx++;
	if( idx == _odrv_num ) return -1;

	OVERDRIVE_STRUCT *p_ovdrv = &_overdrives[ idx ];
	p_ovdrv->_b_played  = _true;
	p_ovdrv->_b_enabled = _true;

	p_ovdrv->_cut       = cut;
	p_ovdrv->_amp       = amp;
	p_ovdrv->_group     = ( group >= pxtnGroup_Get() ? 0 : group );
	return idx;
}

s32               pxtnOverDrive_Count      (         ){ s32 o = 0; while( o < _odrv_num && _overdrives[ o ]._b_played ) o++; return o; }
OVERDRIVE_STRUCT *pxtnOverDrive_GetVariable( s32 idx ){ return ( idx >= _odrv_num ? NULL : &_overdrives[ idx ] ); }
s32               pxtnOverDrive_Get_NumMax (         ){ return _odrv_num; }

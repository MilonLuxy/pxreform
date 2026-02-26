#include "pxtnEffects.h"
#include "pxtnEvelist.h"
#include "pxtnMisc.h"
#include "pxtnPulse_Frequency.h"
#include "pxtnPulse_Oggv.h"
#include "pxtnService.h"
#include "pxtnUnit.h"
#include "pxtnWoice.h"


static char _error_msg[ 64 ]; // receives all error messages below
static void _SetError( const char *msg ){ strncpy( _error_msg, msg, sizeof(_error_msg) - 1 ); }

static b32 _Initialize_Pxtone()
{
		 pxtnService_Clear       (     );
		 pxtnGroup_Set           (   7 );
	if( !pxtnWoice_Initialize    ( 100 ) ){ _SetError( "Init woices"    ); return _false; }
	if( !pxtnEvelist_Initialize  (   0 ) ){ _SetError( "Init event"     ); return _false; }
	if( !pxtnUnit_Initialize     (  50 ) ){ _SetError( "Init units"     ); return _false; }
	if( !pxtnDelay_Initialize    (   4 ) ){ _SetError( "Init delay"     ); return _false; }
	if( !pxtnOverDrive_Initialize(   2 ) ){ _SetError( "Init overdrive" ); return _false; }
		 pxtnFrequency_Initialize(     );

#ifdef pxINCLUDE_OGGVORBIS
		 pxtnOggv_Initialize( pxtn_free, pxtn_decode, pxtn_size, pxtn_write, pxtn_read );
#endif

	return _true;
}
static b32 _Read_File( const char *path, const char mode, b32 *b_tune )
{
	b32 b_ret = _false;
	b32 b_pti = _false;
	FILE *fp  = NULL;

	if( !(fp = fopen( path, "rb" )) ){ _SetError( "File not found!" ); goto End; }

#ifdef pxINCLUDE_PT4i
	if( !pxtnService_CheckPTIFormat( fp, &b_pti ) ){ _SetError( pxtnError_Get() ); goto End; }
	if( b_pti )
	{
		b_ret = pxtnService_ReadPTI( fp, path, mode );
		if( !b_ret ) _SetError( pxtnError_Get() );
		goto End;
	}
#endif

	int event_num = 0;
	if( !(event_num = pxtnService_Pre_Count_Event( fp, 50 )) ){ _SetError( "Can't read event" ); goto End; }
	fseek( fp, 0, SEEK_SET );

	pxtnUnit_Release   ();
	pxtnEvelist_Release();
	if( !pxtnEvelist_Initialize ( event_num  ) ){ _SetError( "Initialize events" ); goto End; }
	if( !pxtnUnit_Initialize    (        50  ) ){ _SetError( "Initialize units"  ); goto End; }
	if( !pxtnService_Read       ( fp, b_tune ) ){ _SetError( pxtnError_Get()     ); goto End; }

	b_ret = _true;
End:
	if( fp ) fclose( fp );
	return b_ret;
}
b32 pxtone_Read( const char *file_path, const char mode, b32 *b_tune )
{
	if( !_Initialize_Pxtone(                 ) ) return _false;
	if( !_Read_File( file_path, mode, b_tune ) ) return _false;
	return _true;
}

static void _Release_Pxtone()
{
	pxtnFrequency_Release();
	pxtnOverDrive_Release();
	pxtnDelay_Release    ();
	pxtnUnit_Release     ();
	pxtnEvelist_Release  ();
	pxtnWoice_Release    ();
}
b32 pxtone_Write( const char *file_path, const char mode )
{
	if( !pxtnService_Write( file_path, mode ) ){ _SetError( pxtnError_Get() ); return _false; }
	_Release_Pxtone();
	return _true;
}

const char *pxtone_GetLastError(){ return _error_msg; }

#include "pxtnData.h"
#include "pxtnEvelist.h"
#include "pxtnMisc.h"
#include "pxtnIO.h"

#define TUNEOVERDRIVE_CUT_MAX      99.9f
#define TUNEOVERDRIVE_CUT_MIN      50.0f
#define TUNEOVERDRIVE_AMP_MAX       8.0f
#define TUNEOVERDRIVE_AMP_MIN       0.1f
#define _MAX_TUNEUNITNAME             16


////////////////////////////////////////
// Structs            //////////////////
////////////////////////////////////////

typedef struct
{
	u16  unit_index;
	u16  rrr;
	char name[ _MAX_TUNEUNITNAME ];
}
_ASSIST_UNIT;

typedef struct
{
	s16  num;
	s16  rrr;
}
_NUM_UNIT;

typedef struct
{
	u16  woice_index;
	u16  rrr;
	char name[ _MAX_TUNEUNITNAME ];
}
_ASSIST_WOICE;

// (12byte) =================
typedef struct
{
	u16  unit ;
	u16  group;
	f32  rate ;
	f32  freq ;
}
_EFFECT_DELAY;

// (8byte) =================
typedef struct
{
	u16  xxx  ;
	u16  group;
	f32  cut  ;
	f32  amp  ;
	f32  yyy  ;
}
_EFFECT_OVERDRIVE;



////////////////////////////////////////
// Write              //////////////////
////////////////////////////////////////

b32 pxtnIO_assiUNIT_Write( FILE *fp, TUNEUNITTONESTRUCT *p_u, s32 idx )
{
	_ASSIST_UNIT assi = {0};
	memcpy( assi.name, p_u->_name_buf, p_u->_name_size );
	assi.unit_index = (u16)idx;

	s32 size = sizeof(_ASSIST_UNIT);
	if( fwrite( &size, sizeof(s32), 1, fp ) != 1 ) return _false;
	if( fwrite( &assi, size       , 1, fp ) != 1 ) return _false;
	return _true;
}

b32 pxtnIO_num_UNIT_Write( FILE *fp, s32 num )
{
	_NUM_UNIT data = {0};
	data.num = (s16)num;

	s32 size = sizeof(_NUM_UNIT);
	if( fwrite( &size, sizeof(s32), 1, fp ) != 1 ) return _false;
	if( fwrite( &data, size       , 1, fp ) != 1 ) return _false;
	return _true;
}

b32 pxtnIO_assiWOIC_Write( FILE *fp, WOICE_STRUCT *p_w, s32 idx )
{
	_ASSIST_WOICE assi = {0};
	memcpy( assi.name, p_w->_name, p_w->_name_size );
	assi.woice_index = (u16)idx;

	s32 size = sizeof(_ASSIST_WOICE);
	if( fwrite( &size, sizeof(s32), 1, fp ) != 1 ) return _false;
	if( fwrite( &assi, size,        1, fp ) != 1 ) return _false;
	return _true;
}

b32 pxtnIO_effeOVER_Write( FILE *fp, OVERDRIVE_STRUCT *p_ovdrv )
{
	_EFFECT_OVERDRIVE over = {0};

	over.group = (u16)p_ovdrv->_group;
	over.cut   =      p_ovdrv->_cut  ;
	over.amp   =      p_ovdrv->_amp  ;

	// ovdrv ----------
	s32 size = sizeof(_EFFECT_OVERDRIVE);
	if( fwrite( &size, sizeof(s32), 1, fp ) != 1 ) return _false;
	if( fwrite( &over, size,        1, fp ) != 1 ) return _false;
	return _true;
}

b32 pxtnIO_effeDELA_Write( FILE *fp, DELAYSTRUCT *p_dela )
{
	_EFFECT_DELAY dela = {0};
	dela.unit  = (u16)p_dela->_unit ;
	dela.group = (u16)p_dela->_group;
	dela.rate  =      p_dela->_rate ;
	dela.freq  =      p_dela->_freq ;

	// dela ----------
	s32 size = sizeof(_EFFECT_DELAY);
	if( fwrite( &size, sizeof(s32), 1, fp ) != 1 ) return _false;
	if( fwrite( &dela, size,        1, fp ) != 1 ) return _false;
	return _true;
}

static b32 _Text_Write( const char *p, FILE *fp )
{
	if( !p ) return _false;
	u32 len = strlen( p );
	if( fwrite( &len, sizeof(u32 ),   1, fp ) !=   1 ) return _false;
	if( fwrite(  p  , sizeof(char), len, fp ) != len ) return _false;
	return _true;
}
b32 pxtnIO_textCOMM_Write( FILE *fp ){ return _Text_Write( pxtnText_Get_Comment(), fp ); }
b32 pxtnIO_textNAME_Write( FILE *fp ){ return _Text_Write( pxtnText_Get_Name   (), fp ); }

b32 pxtnIO_Event_V5_Write( FILE *fp, s32 rough )
{
	s32 clock          = 0;
	s32 relatived_size = 0;
	s32 absolute       = 0;
	for( const EVERECORD *p = pxtnEvelist_Get_Records(); p; p = p->next )
	{
		clock = p->clock - absolute;

		relatived_size += ddv_Variable_CheckSize( p->clock );
		relatived_size += 1;
		relatived_size += 1;
		relatived_size += ddv_Variable_CheckSize( p->value );

		absolute = p->clock;
	}

	s32 size    = sizeof(s32) + relatived_size;
	s32 eve_num = pxtnEvelist_Count_TotalEvent();
	if( fwrite( &size   , sizeof(s32), 1, fp ) != 1 ) return _false;
	if( fwrite( &eve_num, sizeof(s32), 1, fp ) != 1 ) return _false;

	absolute  = 0;
	s32 value = 0;
	for( const EVERECORD *p = pxtnEvelist_Get_Records(); p; p = p->next )
	{
		clock = p->clock - absolute;

		if( pxtnEvelist_Kind_IsTail( p->kind ) ) value = p->value / rough;
		else                                     value = p->value        ;

		if( !ddv_Variable_Write( clock / rough, fp,  NULL ) ) return _false;
		if( fwrite( &p->unit_no, sizeof(u8), 1, fp ) != 1 )   return _false;
		if( fwrite( &p->kind   , sizeof(u8), 1, fp ) != 1 )   return _false;
		if( !ddv_Variable_Write( value        , fp,  NULL ) ) return _false;

		absolute = p->clock;
	}

	return _true;
}

b32 pxtnIO_MasterV5_Write( FILE *fp, s32 rough )
{
	s32 beat_num; f32 beat_tempo; s32 beat_clock;
	pxtnMaster_Get( &beat_num, &beat_tempo, &beat_clock );

	u32 size         =         15;
	s16 bclock       = beat_clock / rough;
	s32 clock_repeat = bclock * beat_num * pxtnMaster_Get_RepeatMeas();
	s32 clock_last   = bclock * beat_num * pxtnMaster_Get_LastMeas  ();
	s8  bnum         = beat_num  ;
	f32 btempo       = beat_tempo;

	if( fwrite( &size        , sizeof(u32), 1, fp ) != 1 ) return _false;
	if( fwrite( &bclock      , sizeof(s16), 1, fp ) != 1 ) return _false;
	if( fwrite( &bnum        , sizeof(s8 ), 1, fp ) != 1 ) return _false;
	if( fwrite( &btempo      , sizeof(f32), 1, fp ) != 1 ) return _false;
	if( fwrite( &clock_repeat, sizeof(s32), 1, fp ) != 1 ) return _false;
	if( fwrite( &clock_last  , sizeof(s32), 1, fp ) != 1 ) return _false;
	return _true;
}



////////////////////////////////////////
// Read               //////////////////
////////////////////////////////////////

b32 pxtnIO_assiUNIT_Read( FILE *fp, b32 *pbNew )
{
	_ASSIST_UNIT assi = {0};
	TUNEUNITTONESTRUCT *units;

	u32 size;
	if( fread( &size, sizeof(u32          ), 1, fp       ) != 1           ) return _false;
	if( size != sizeof(_ASSIST_UNIT )                    ){ *pbNew = _true; return _false; }
	if( fread( &assi, sizeof(_ASSIST_UNIT ), 1, fp       ) != 1           ) return _false;
	if( assi.rrr != 0                                    ){ *pbNew = _true; return _false; }
	if( assi.unit_index >= pxtnUnit_Get_NumMax()                          ) return _false;
	if( !pxtnUnit_Set_Name( assi.name, assi.unit_index )                  ) return _false;

	return _true;
}

b32 pxtnIO_num_UNIT_Read( FILE *fp, b32 *pbNew )
{
	_NUM_UNIT data = {0};

	u32 size = 0;
	if( fread( &size, sizeof(u32      ), 1, fp         ) != 1           ) return _false;
	if( size != sizeof(_NUM_UNIT)                      ){ *pbNew = _true; return _false; }
	if( fread( &data, sizeof(_NUM_UNIT), 1, fp         ) != 1           ) return _false;
	if( data.rrr != 0                                  ){ *pbNew = _true; return _false; }
	if( data.num > pxtnUnit_Get_NumMax()               ){ *pbNew = _true; return _false; }
	for( s32 i = 0; i < data.num; i++ ){ if( !pxtnUnit_AddNew()         ) return _false; }

	return _true;
}

b32 pxtnIO_assiWOIC_Read( FILE *fp, b32 *pbNew )
{
	_ASSIST_WOICE assi = {0};
	WOICE_STRUCT *woices;

	u32 size;
	if( fread( &size, sizeof(u32          ), 1, fp         ) != 1           ) return _false;
	if( size != sizeof(_ASSIST_WOICE)                      ){ *pbNew = _true; return _false; }
	if( fread( &assi, sizeof(_ASSIST_WOICE), 1, fp         ) != 1           ) return _false;
	if( assi.rrr != 0                                      ){ *pbNew = _true; return _false; }
	if( !(woices = pxtnWoice_GetVariable( assi.woice_index ))               ) return _false;
	
	memset( woices->_name,         0, _MAX_TUNEUNITNAME );
	memcpy( woices->_name, assi.name, _MAX_TUNEUNITNAME );
	return _true;
}

b32 pxtnIO_effeOVER_Read( FILE *fp, b32 *pbNew )
{
	_EFFECT_OVERDRIVE ovdrv = {0};

	u32 size;
	if( fread( &size , sizeof(u32              ), 1, fp ) != 1 ) return _false;
	if( fread( &ovdrv, sizeof(_EFFECT_OVERDRIVE), 1, fp ) != 1 ) return _false;
	if( ovdrv.xxx != 0 || ovdrv.yyy != 0                       ) return _false;

	if( ovdrv.cut > TUNEOVERDRIVE_CUT_MAX || ovdrv.cut < TUNEOVERDRIVE_CUT_MIN ) return _false;
	if( ovdrv.amp > TUNEOVERDRIVE_AMP_MAX || ovdrv.amp < TUNEOVERDRIVE_AMP_MIN ) return _false;

	s32 slot = pxtnOverDrive_Add( ovdrv.cut, ovdrv.amp, ovdrv.group );
	if( slot < 0 || slot > pxtnOverDrive_Get_NumMax() ){ *pbNew = _true; return _false; }
	return _true;
}

b32 pxtnIO_effeDELA_Read( FILE *fp, b32 *pbNew )
{
	_EFFECT_DELAY dela = {0};

	u32 size;
	if( fread( &size, sizeof(u32          ), 1, fp ) != 1           ) return _false;
	if( fread( &dela, sizeof(_EFFECT_DELAY), 1, fp ) != 1           ) return _false;
	if( dela.unit >= 3                             ){ *pbNew = _true; return _false; }
	



	s32 slot = pxtnDelay_Add( dela.unit, dela.freq, dela.rate, dela.group );
	if( slot < 0 || slot > pxtnDelay_Get_NumMax() ){ *pbNew = _true; return _false; }
	return _true;
}

static b32 _Text_Read( char **pp, FILE *fp )
{
	u32 buf_size = 0;
	if( fread( &buf_size, sizeof(u32), 1, fp ) != 1 ) return _false;
	if( buf_size < 0                                ) return _false;

	if( !(*pp = (char *)malloc( buf_size + 1 )) ) return _false;
	memset( *pp, 0, buf_size + 1 );

	b32 b_ret = _false;
	if( buf_size ){ if( fread( *pp, sizeof(char), buf_size, fp ) != buf_size ) goto End; }

	b_ret = _true;
End:
	if( !b_ret ){ free( *pp ); *pp = NULL; }

	return b_ret;
}
b32 pxtnIO_textCOMM_Read( FILE *fp )
{
	char *p_comment_buf = NULL;
	if( !_Text_Read( &p_comment_buf, fp ) ) return _false;
	pxtnText_Set_Comment( p_comment_buf );
	return _true;
}
b32 pxtnIO_textNAME_Read( FILE *fp )
{
	char *p_name_buf = NULL;
	if( !_Text_Read( &p_name_buf, fp ) ) return _false;
	pxtnText_Set_Name( p_name_buf );
	return _true;
}

b32 pxtnIO_Event_V5_Read( FILE *fp )
{
	s32 size, eve_num;
	if( fread( &size   , sizeof(s32), 1, fp ) != 1 ) return _false;
	if( fread( &eve_num, sizeof(s32), 1, fp ) != 1 ) return _false;

	s32 clock  ;
	u8  unit_no;
	u8  kind   ;
	s32 value  ;

	s32 absolute = 0;
	for( s32 e = 0; e < eve_num; e++ )
	{
		if( !ddv_Variable_Read( &clock    , fp )      ) return _false;
		if( fread( &unit_no, sizeof(s8), 1, fp ) != 1 ) return _false;
		if( fread( &kind   , sizeof(s8), 1, fp ) != 1 ) return _false;
		if( !ddv_Variable_Read( &value    , fp )      ) return _false;
		absolute += clock;
		clock     = absolute;
		pxtnEvelist_Linear_Add( clock, unit_no, kind, value );
	}

	return _true;
}

b32 pxtnIO_MasterV5_Read( FILE *fp, b32 *pbNew )
{
	u32 size;
	if( fread( &size, sizeof(u32), 1, fp ) != 1           ) return _false;
	if( size != 15                       ){ *pbNew = _true; return _false; }
	
	s16 beat_clock  ;
	s8  beat_num    ;
	f32 beat_tempo  ;
	s32 clock_repeat;
	s32 clock_last  ;
	if( fread( &beat_clock  , sizeof(s16), 1, fp ) != 1 ) return _false;
	if( fread( &beat_num    , sizeof(s8 ), 1, fp ) != 1 ) return _false;
	if( fread( &beat_tempo  , sizeof(f32), 1, fp ) != 1 ) return _false;
	if( fread( &clock_repeat, sizeof(s32), 1, fp ) != 1 ) return _false;
	if( fread( &clock_last  , sizeof(s32), 1, fp ) != 1 ) return _false;

	pxtnMaster_Set           ( beat_num, beat_tempo, beat_clock );
	pxtnMaster_Set_RepeatMeas( clock_repeat / ( beat_num * beat_clock ) );
	pxtnMaster_Set_LastMeas  ( clock_last   / ( beat_num * beat_clock ) );
	return _true;
}

s32 pxtnIO_v5_EventNum_Read( FILE *fp )
{
	s32 size, eve_num;
	if( fread( &size   , sizeof(s32), 1, fp ) != 1 ) return 0;
	if( fread( &eve_num, sizeof(s32), 1, fp ) != 1 ) return 0;

	s32 clock  ;
	u8  unit_no;
	u8  kind   ;
	s32 value  ;

	s32 count = 0;
	for( s32 e = 0; e < eve_num; e++ )
	{
		if( !ddv_Variable_Read( &clock    , fp )      ) return 0;
		if( fread( &unit_no, sizeof(s8), 1, fp ) != 1 ) return 0;
		if( fread( &kind   , sizeof(s8), 1, fp ) != 1 ) return 0;
		if( !ddv_Variable_Read( &value    , fp )      ) return 0;
		count++;
	}
	if( count != eve_num ) return 0;

	return eve_num;
}

s32 pxtnIO_Master_v5_EventNum_Read( FILE *fp )
{
	u32 size;
	s8  buf[ 15 ];
	if( fread( &size, sizeof(u32),  1, fp ) !=  1 ) return 0;
	if( size != 15                                ) return 0;
	if( fread( buf  , sizeof(s8 ), 15, fp ) != 15 ) return 0;
	return 5;
}

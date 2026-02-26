#include "pxtnData.h"
#include "pxtnEvelist.h"
#include "pxtnMisc.h"
#include "pxtnIO.h"

#define _MAX_PROJECTNAME_x1x          16
#define TUNESTRAIN_GATE_NUM            2


////////////////////////////////////////
// Structs            //////////////////
////////////////////////////////////////

typedef struct
{
	u16  type ;
	u16  group;
}
_x3x_UNIT;

// v1x (20byte) ================= 
typedef struct
{
	char name[ _MAX_PROJECTNAME_x1x ];
	u16  type ;
	u16  group;
}
_x1x_UNIT;

// (16byte) ================
typedef struct
{
	u16 group;
	u16 xxx  ;
	f32 gates[ TUNESTRAIN_GATE_NUM ];
	f32 amp;
}
_EFFECT_STRAIN;

// (8byte) =================
typedef struct
{
	u16 group;
	u16 xxx  ;
	f32 rate ;
}
_EFFECT_OVERDRIVE_OLD;

// event struct(12byte) =================
typedef struct
{
	u16  unit_index;
	u16  event_kind;
	u16  data_num  ; // １イベントのデータ数。現在は 2 ( clock / volume ）
	u16  rrr       ;
	u32  event_num ;
}
_x4x_EVENTSTRUCT;

// master info(8byte) ================
typedef struct
{
	u16  data_num ; // data-num is 3 ( clock / status / volume ）
	u16  rrr      ;
	u32  event_num;
}
_x4x_MASTER;

// プロジェクト情報(36byte) ================
typedef struct
{
	char x1x_name[ _MAX_PROJECTNAME_x1x ];

	f32  x1x_beat_tempo   ;
	u16  x1x_quarter_clock;
	u16  x1x_beat_num     ;
	u16  x1x_beat_note    ;
	u16  x1x_meas_num     ;

	u16  x1x_channel_num;
	u16  x1x_bps;
	u32  x1x_sps;
}
_x1x_PROJECT;



////////////////////////////////////////
// Write              //////////////////
////////////////////////////////////////

b32 pxtnIO_pxtnUNIT_Write( FILE *fp, s32 type )
{
	_x3x_UNIT unit = {0};
	unit.type  = ( type == WOICE_OGGV ? WOICE_PCM : type );
	unit.group = 0;

	s32 size = sizeof(_x3x_UNIT);
	if( fwrite( &size, sizeof(s32), 1, fp ) != 1 ) return _false;
	if( fwrite( &unit, size       , 1, fp ) != 1 ) return _false;
	return _true;
}

b32 pxtnIO_UnitOld_Write( FILE *fp, TUNEUNITTONESTRUCT *p_u )
{
	_x1x_UNIT unit = {0};
	if( p_u->_name_size ) memcpy( unit.name, p_u->_name_buf, _MAX_PROJECTNAME_x1x );
	unit.type  = WOICE_PCM;
	unit.group = 0;

	s32 size = sizeof(_x1x_UNIT);
	if( fwrite( &size, sizeof(u32      ), 1, fp ) != 1 ) return _false;
	if( fwrite( &unit, sizeof(_x1x_UNIT), 1, fp ) != 1 ) return _false;
	return _true;
}

b32 pxtnIO_effeSTRA_Write( FILE *fp, OVERDRIVE_STRUCT *p_ovdrv )
{
	_EFFECT_STRAIN strn = {0};
	strn.group = (u16)p_ovdrv->_group;
	strn.amp   =      p_ovdrv->_amp  ;
	for( s32 g = 0; g < TUNESTRAIN_GATE_NUM; g++ ) strn.gates[ g ] = p_ovdrv->_cut;

	// strn -----------
	s32 size = sizeof(_EFFECT_STRAIN);
	if( fwrite( &size, sizeof(s32), 1, fp ) != 1 ) return _false;
	if( fwrite( &strn, size,        1, fp ) != 1 ) return _false;
	return _true;
}

b32 pxtnIO_effeOVER_old_Write( FILE *fp, OVERDRIVE_STRUCT *p_ovdrv )
{
	_EFFECT_OVERDRIVE_OLD ovdrv = {0};
	ovdrv.group = (u16)p_ovdrv->_group;
	ovdrv.rate  = 100.0f + ( 100.0f * p_ovdrv->_cut );


	// strn -----------
	s32 size = sizeof(_EFFECT_OVERDRIVE_OLD);
	if( fwrite( &size , sizeof(s32), 1, fp ) != 1 ) return _false;
	if( fwrite( &ovdrv, size,        1, fp ) != 1 ) return _false;
	return _true;
}

b32 pxtnIO_Event_x4x_Write( FILE *fp, s32 unit_no, s32 kind, b32 bTailAbsolute, s32 rough )
{
	s32 clock, value;
	s32 absolute = 0;

	s32 relatived_size = 0, count = 0;
	for( const EVERECORD *p = pxtnEvelist_Get_Records(); p; p = p->next )
	{
		if( p->unit_no == unit_no && p->kind == kind )
		{
			clock = p->clock - absolute;
			value = p->value;
			
			absolute = p->clock;
			if( bTailAbsolute && pxtnEvelist_Kind_IsTail( kind ) ) absolute += value;

			if( rough > 1 )
			{
				clock /= rough;
				if( pxtnEvelist_Kind_IsTail( kind ) ) value /= rough;
			}
			
			relatived_size += ddv_Variable_CheckSize( clock );
			relatived_size += ddv_Variable_CheckSize( value );

			count++;
		}
	}
	if( !count ) return _true;


	_x4x_EVENTSTRUCT evnt = {0};
	evnt.unit_index = unit_no;
	evnt.event_kind = kind;
	evnt.data_num   = 2;
	evnt.rrr        = 0;
	evnt.event_num  = count;

	u32 size = sizeof(_x4x_EVENTSTRUCT) + relatived_size;
	if( fwrite( &size, sizeof(u32             ), 1, fp ) != 1 ) return _false;
	if( fwrite( &evnt, sizeof(_x4x_EVENTSTRUCT), 1, fp ) != 1 ) return _false;

	absolute = 0;
	for( const EVERECORD *p = pxtnEvelist_Get_Records(); p; p = p->next )
	{
		if( p->unit_no == unit_no && p->kind == kind )
		{
			clock = p->clock - absolute;
			value = p->value;
			
			absolute = p->clock;
			if( bTailAbsolute && pxtnEvelist_Kind_IsTail( kind ) ) absolute += value;

			if( rough > 1 )
			{
				clock /= rough;
				if( pxtnEvelist_Kind_IsTail( kind ) ) value /= rough;
			}

			if( !ddv_Variable_Write( clock, fp, NULL ) ) return _false;
			if( !ddv_Variable_Write( value, fp, NULL ) ) return _false;
		}
	}

	return _true;
}

b32 pxtnIO_Master_x4x_Write( FILE *fp, s32 rough )
{
	s32 beat_num; f32 beat_tempo; s32 beat_clock;
	pxtnMaster_Get( &beat_num, &beat_tempo, &beat_clock );

	s32 btempo;
	memcpy( &btempo, &beat_tempo, sizeof(f32) ); // Value need to be stored as 5 bytes
	s32 repeat_clock = beat_clock * beat_num * pxtnMaster_Get_RepeatMeas();
	s32 last_clock   = beat_clock * beat_num * pxtnMaster_Get_LastMeas  ();

	_x4x_MASTER mast = {0};
	mast.data_num    = 3;
	mast.rrr         = 0;
	mast.event_num   = 3;

	s32 size = 0;
	size += ddv_Variable_CheckSize( EVENTKIND_BEATCLOCK );
	size += ddv_Variable_CheckSize( EVENTKIND_NULL      );
	size += ddv_Variable_CheckSize( beat_clock / rough  );
	size += ddv_Variable_CheckSize( EVENTKIND_BEATTEMPO );
	size += ddv_Variable_CheckSize( EVENTKIND_NULL      );
	size += ddv_Variable_CheckSize( btempo              );
	size += ddv_Variable_CheckSize( EVENTKIND_BEATNUM   );
	size += ddv_Variable_CheckSize( EVENTKIND_NULL      );
	size += ddv_Variable_CheckSize( beat_num            );

	if( repeat_clock )
	{
		mast.event_num++;
		size += ddv_Variable_CheckSize( EVENTKIND_REPEAT     );
		size += ddv_Variable_CheckSize( repeat_clock / rough );
		size += ddv_Variable_CheckSize( EVENTKIND_NULL       );
	}
	if( last_clock )
	{
		mast.event_num++;
		size += ddv_Variable_CheckSize( EVENTKIND_LAST     );
		size += ddv_Variable_CheckSize( last_clock / rough );
		size += ddv_Variable_CheckSize( EVENTKIND_NULL     );
	}

	size += sizeof(_x4x_MASTER);
	if( fwrite( &size, sizeof(u32        ), 1, fp ) != 1 ) return _false;
	if( fwrite( &mast, sizeof(_x4x_MASTER), 1, fp ) != 1 ) return _false;

	if( !ddv_Variable_Write( EVENTKIND_BEATCLOCK, fp, NULL ) ) return _false;
	if( !ddv_Variable_Write( EVENTKIND_NULL     , fp, NULL ) ) return _false;
	if( !ddv_Variable_Write( beat_clock / rough , fp, NULL ) ) return _false;
	if( !ddv_Variable_Write( EVENTKIND_BEATTEMPO, fp, NULL ) ) return _false;
	if( !ddv_Variable_Write( EVENTKIND_NULL     , fp, NULL ) ) return _false;
	if( !ddv_Variable_Write( btempo             , fp, NULL ) ) return _false;
	if( !ddv_Variable_Write( EVENTKIND_BEATNUM  , fp, NULL ) ) return _false;
	if( !ddv_Variable_Write( EVENTKIND_NULL     , fp, NULL ) ) return _false;
	if( !ddv_Variable_Write( beat_num           , fp, NULL ) ) return _false;

	if( repeat_clock )
	{
		if( !ddv_Variable_Write( EVENTKIND_REPEAT    , fp, NULL ) ) return _false;
		if( !ddv_Variable_Write( repeat_clock / rough, fp, NULL ) ) return _false;
		if( !ddv_Variable_Write( EVENTKIND_NULL      , fp, NULL ) ) return _false;
	}
	if( last_clock )
	{
		if( repeat_clock > 0 ) last_clock -= repeat_clock;
		if( !ddv_Variable_Write( EVENTKIND_LAST    , fp, NULL ) ) return _false;
		if( !ddv_Variable_Write( last_clock / rough, fp, NULL ) ) return _false;
		if( !ddv_Variable_Write( EVENTKIND_NULL    , fp, NULL ) ) return _false;
	}

	return _true;
}

// 書き込み(プロジェクト)
b32 pxtnIO_x1x_Project_Write( FILE *fp, s32 rough )
{
	s32 beat_note, beat_num, quarter_clock, meas_num; f32 beat_tempo;
	pxtnMaster_Get( &beat_num, &beat_tempo, &quarter_clock );
	meas_num  = pxtnMaster_Get_LastMeas();
	beat_note = 8;

	_x1x_PROJECT prjc = {0};
	const char *name = pxtnText_Get_Name();
	if( name ) memcpy( prjc.x1x_name, name, strlen( name ) );
	else       strcpy( prjc.x1x_name, "no name" );
	prjc.x1x_meas_num      = meas_num;
	prjc.x1x_quarter_clock = quarter_clock / rough;
	prjc.x1x_beat_num      = beat_num;
	prjc.x1x_beat_note     = beat_note;
	prjc.x1x_beat_tempo    = beat_tempo;
	prjc.x1x_bps           = _DEFAULT_BPS;
	prjc.x1x_sps           = _DEFAULT_SPS;
	prjc.x1x_channel_num   = _DEFAULT_CH_NUM;

	// prjc ----------
	s32 size = sizeof(_x1x_PROJECT);
	fwrite( &size, sizeof(s32), 1, fp );
	fwrite( &prjc, size,        1, fp );

	return _true;
}



////////////////////////////////////////
// Read               //////////////////
////////////////////////////////////////

b32 pxtnIO_Unit_Read( FILE *fp, b32 *pbNew )
{
	_x3x_UNIT unit = {0};
	s32       size =  0 ;
	TUNEUNITTONESTRUCT *p_u;

	if( fread( &size, sizeof(u32      ), 1, fp ) != 1 ) return _false;
	if( fread( &unit, sizeof(_x3x_UNIT), 1, fp ) != 1 ) return _false;
	if( unit.type != WOICE_PCM && unit.type != WOICE_PTV && unit.type != WOICE_PTN ){ *pbNew = _true; return _false; }
	if( !pxtnUnit_AddNew()                               ) return _false;

	s32 unit_num = pxtnUnit_Count() - 1;
	if( !(p_u = pxtnUnit_GetVariable( unit_num )) ) return _false;



	s32 group_num = pxtnGroup_Get();
	if( unit.group >= group_num ) unit.group = group_num - 1;
	pxtnEvelist_x4x_Read_Add( 0, (u8)unit_num, EVENTKIND_GROUPNO, unit.group );
	pxtnEvelist_x4x_Read_NewKind();
	pxtnEvelist_x4x_Read_Add( 0, (u8)unit_num, EVENTKIND_VOICENO, unit_num   );
	pxtnEvelist_x4x_Read_NewKind();
	return _true;
}

b32 pxtnIO_UnitOld_Read( FILE *fp )
{
	_x1x_UNIT unit = {0};
	s32       size =  0 ;
	TUNEUNITTONESTRUCT *p_u;

	if( fread( &size, sizeof(u32      ), 1, fp ) != 1 ) return _false;
	if( fread( &unit, sizeof(_x1x_UNIT), 1, fp ) != 1 ) return _false;
	if( unit.type != WOICE_PCM                        ) return _false;
	if( !pxtnUnit_AddNew()                            ) return _false;
	
	s32 unit_num = pxtnUnit_Count() - 1;
	if( !(p_u = pxtnUnit_GetVariable( unit_num )) ) return _false;
	
	pxtnUnit_Set_Name( unit.name, unit_num );

	s32 group_num = pxtnGroup_Get();
	if( unit.group >= group_num ) unit.group = group_num - 1;
	pxtnEvelist_x4x_Read_Add( 0, (u8)unit_num, EVENTKIND_GROUPNO, unit.group );
	pxtnEvelist_x4x_Read_NewKind();
	pxtnEvelist_x4x_Read_Add( 0, (u8)unit_num, EVENTKIND_VOICENO, unit_num   );
	pxtnEvelist_x4x_Read_NewKind();
	return _true;
}

b32 pxtnIO_effeSTRA_Read( FILE *fp, b32 *pbNew )
{
	_EFFECT_STRAIN strn = {0};


	u32 size;
	if( fread( &size, sizeof(u32           ), 1, fp ) != 1           ) return _false;
	if( fread( &strn, sizeof(_EFFECT_STRAIN), 1, fp ) != 1           ) return _false;
	if( strn.xxx != 0                               ){ *pbNew = _true; return _false; }

	f32 cut = ( strn.gates[ 0 ] + strn.gates[ 1 ] ) / 2;
	if( pxtnOverDrive_Add( cut, strn.amp, strn.group ) < 0 ){ *pbNew = _true; return _false; }
	return _true;
}

b32 pxtnIO_effeOVER_old_Read( FILE *fp )
{
	_EFFECT_OVERDRIVE_OLD ovdrv = {0};

	u32 size;
	if( fread( &size , sizeof(u32                  ), 1, fp ) != 1 ) return _false;
	if( fread( &ovdrv, sizeof(_EFFECT_OVERDRIVE_OLD), 1, fp ) != 1 ) return _false;
	if( ovdrv.xxx != 0                                             ) return _false;

	f32 cut = 100.0f - ( 100.0f / ovdrv.rate ); // converts to modern overdrive value
	if( pxtnOverDrive_Add( cut, 1.0f, ovdrv.group ) < 0 ) return _false;
	return _true;
}

b32 pxtnIO_Event_x4x_Read( FILE *fp, b32 bTailAbsolute, b32 bCheckRRR, b32 *pbNew )
{
	_x4x_EVENTSTRUCT evnt = {0};
//	TUNEUNITTONESTRUCT *p_u;

	u32 size;
	if( fread( &size, sizeof(u32             ), 1, fp ) != 1           ) return _false;
	if( fread( &evnt, sizeof(_x4x_EVENTSTRUCT), 1, fp ) != 1           ) return _false;
	if( evnt.data_num != 2                            ){ *pbNew = _true; return _false; }
	if( evnt.event_kind >= EVENTKIND_NUM              ){ *pbNew = _true; return _false; }
	if( bCheckRRR && evnt.rrr != 0                    ){ *pbNew = _true; return _false; }
//	if( !(p_u = pxtnUnit_GetVariable( evnt.unit_index ))               ) return _false;

	s32 clock;
	s32 value;
	s32 e    ;

	s32 absolute = 0;
	for( e = 0; e < evnt.event_num; e++ )
	{
		if( !ddv_Variable_Read( &clock, fp ) ) break;
		if( !ddv_Variable_Read( &value, fp ) ) break;
		absolute += clock;
		clock     = absolute;
		pxtnEvelist_x4x_Read_Add( clock, (u8)evnt.unit_index, (u8)evnt.event_kind, value );
		if( bTailAbsolute && pxtnEvelist_Kind_IsTail( evnt.event_kind ) ) absolute += value;
	}
	if( e != evnt.event_num ) return _false;

	pxtnEvelist_x4x_Read_NewKind();

	return _true;
}

b32 pxtnIO_Master_x4x_Read( FILE *fp, b32 *pbNew )
{
	_x4x_MASTER mast = {0};

	u32 size;
	if( fread( &size, sizeof(u32        ), 1, fp ) != 1           ) return _false;
	if( fread( &mast, sizeof(_x4x_MASTER), 1, fp ) != 1           ) return _false;

	// unknown format
	if( mast.data_num != 3 || mast.rrr != 0      ){ *pbNew = _true; return _false; }

	s32 beat_clock = EVENTDEFAULT_BEATCLOCK;
	s32 beat_num   = EVENTDEFAULT_BEATNUM  ;
	f32 beat_tempo = EVENTDEFAULT_BEATTEMPO;
	s32 repeat_clock = 0;
	s32 last_clock   = 0;

	s32 status, clock, volume;

	s32 absolute = 0, e;
	for( e = 0; e < (s32)mast.event_num; e++ )
	{
		if( !ddv_Variable_Read( &status, fp ) ) break;
		if( !ddv_Variable_Read( &clock , fp ) ) break;
		if( !ddv_Variable_Read( &volume, fp ) ) break;
		absolute += clock;
		clock     = absolute;

		switch( status )
		{
		case EVENTKIND_BEATCLOCK: beat_clock   =  volume;                      if( clock  ) return _false; break;
		case EVENTKIND_BEATTEMPO: memcpy( &beat_tempo, &volume, sizeof(f32) ); if( clock  ) return _false; break;
		case EVENTKIND_BEATNUM  : beat_num     =  volume;                      if( clock  ) return _false; break;
		case EVENTKIND_REPEAT   : repeat_clock =  clock ;                      if( volume ) return _false; break;
		case EVENTKIND_LAST     : last_clock   =  clock ;                      if( volume ) return _false; break;
		default: *pbNew = _true; return _false;
		}
	}
	if( e != mast.event_num ) return _false;

	pxtnMaster_Set           ( beat_num, beat_tempo, beat_clock );
	pxtnMaster_Set_RepeatMeas( repeat_clock / ( beat_num * beat_clock ) );
	pxtnMaster_Set_LastMeas  ( last_clock   / ( beat_num * beat_clock ) );

	return _true;
}

// 読み込み(プロジェクト)
b32 pxtnIO_x1x_Project_Read( FILE *fp )
{
	_x1x_PROJECT prjc;
	char  name[ _MAX_PROJECTNAME_x1x ];
	long  beat_note, beat_num, quarter_clock, meas_num;
	long  size;
	float beat_tempo;
	
	if( !fp ) return _false;
	
	memset( &prjc,   0, sizeof( _x1x_PROJECT ) );
	if( fread( &size, 4,                     1, fp ) != 1 ) return _false;
	if( fread( &prjc, sizeof(_x1x_PROJECT ), 1, fp ) != 1 ) return _false;
	
	memset( name, 0, _MAX_PROJECTNAME_x1x );
	memcpy( name, prjc.x1x_name, _MAX_PROJECTNAME_x1x );
	meas_num      = prjc.x1x_meas_num;
	beat_note     = prjc.x1x_beat_note;
	beat_num      = prjc.x1x_beat_num;
	beat_tempo    = prjc.x1x_beat_tempo;
	quarter_clock = prjc.x1x_quarter_clock;

	pxtnText_Set_Name( name );
	pxtnMaster_Set( beat_num, beat_tempo, quarter_clock );

	return _true;
}

s32 pxtnIO_x4x_EventNum_Read( FILE *fp )
{
	_x4x_EVENTSTRUCT evnt = {0};

	u32 size;
	if( fread( &size, sizeof(u32             ), 1, fp ) != 1 ) return 0;
	if( fread( &evnt, sizeof(_x4x_EVENTSTRUCT), 1, fp ) != 1 ) return 0;

	// support only 2
	if( evnt.data_num != 2 ) return 0;

	s32 work, e;
	for( e = 0; e < evnt.event_num; e++ )
	{
		if( !ddv_Variable_Read( &work, fp ) ) break;
		if( !ddv_Variable_Read( &work, fp ) ) break;
	}
	if( e != evnt.event_num ) return 0;

	return evnt.event_num;
}

s32 pxtnIO_Master_x4x_EventNum_Read( FILE *fp )
{
	_x4x_MASTER mast = {0};

	u32 size;
	if( fread( &size, sizeof(u32        ), 1, fp ) != 1 ) return 0;
	if( fread( &mast, sizeof(_x4x_MASTER), 1, fp ) != 1 ) return 0;
	if( mast.data_num != 3 ) return 0;

	s32 work;
	for( s32 e = 0; e < (s32)mast.event_num; e++ )
	{
		if( !ddv_Variable_Read( &work, fp ) ) return 0;
		if( !ddv_Variable_Read( &work, fp ) ) return 0;
		if( !ddv_Variable_Read( &work, fp ) ) return 0;
	}

	return mast.event_num;
}

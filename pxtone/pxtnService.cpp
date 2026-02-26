//
// x1x : v.0.1.2.8 (-2005/06/03) project-info has quality, tempo, clock.
// x2x : v.0.6.N.N (-2006/01/15) no exe version.
// x3x : v.0.7.N.N (-2006/09/30) unit includes voice / basic-key use for only view
//                               no-support event: voice_no, group_no, tuning.
// x4x : v.0.8.3.4 (-2007/10/20) unit has event-list.

#include "pxtnEffects.h"
#include "pxtnEvelist.h"
#include "pxtnIO.h"
#include "pxtnMisc.h"
#include "pxtnUnit.h"
#include "pxtnWoice.h"
#include "pxtnService.h"
#include <shlwapi.h>


#define _VERSIONSIZE                16
#define _CODESIZE                    8
#define _MAX_FMTVER_x1x_EVENTNUM 10000

//                                       0123456789012345
static const char *_code_tune_x2x     = "PTTUNE--20050608";
static const char *_code_tune_x3x     = "PTTUNE--20060115";
static const char *_code_tune_x4x     = "PTTUNE--20060930";
static const char *_code_tune_v5      = "PTTUNE--20071119";

static const char *_code_proj_x1x     = "PTCOLLAGE-050227";
static const char *_code_proj_x2x     = "PTCOLLAGE-050608";
static const char *_code_proj_x3x     = "PTCOLLAGE-060115";
static const char *_code_proj_x4x     = "PTCOLLAGE-060930";
static const char *_code_proj_v5      = "PTCOLLAGE-071119";


static const char *_code_x1x_PROJ     = "PROJECT="; // プロジェクトヘッダ
static const char *_code_x1x_EVEN     = "EVENT==="; // イベント情報
static const char *_code_x1x_UNIT     = "UNIT===="; // ユニット情報
static const char *_code_x1x_END      = "END====="; // End Of Project File
static const char *_code_x1x_PCM      = "matePCM="; // 音源情報
static const char *_code_x1x_mateENVE = "mateENVE"; // 音源情報
static const char *_code_x1x_mateHEAD = "mateHEAD"; // 音源情報
static const char *_code_x1x_mateLFO  = "mateLFO="; // 音源情報

static const char *_code_x3x_pxtnUNIT = "pxtnUNIT";
static const char *_code_x4x_evenMAST = "evenMAST";
static const char *_code_x4x_evenUNIT = "evenUNIT";

static const char *_code_antiOPER     = "antiOPER"; // anti operation (edit)

static const char *_code_num_UNIT     = "num UNIT";
static const char *_code_MasterV5     = "MasterV5";
static const char *_code_Event_V5     = "Event V5";
static const char *_code_matePCM      = "matePCM ";
static const char *_code_matePTV      = "matePTV ";
static const char *_code_matePTN      = "matePTN ";
static const char *_code_mateOGGV     = "mateOGGV";
static const char *_code_effeDELA     = "effeDELA"; // 効果情報
static const char *_code_effeOVER     = "effeOVER";
static const char *_code_effeSTRA     = "effeSTRA";
static const char *_code_textNAME     = "textNAME"; // 名前
static const char *_code_textCOMM     = "textCOMM"; // コメント
static const char *_code_assiUNIT     = "assiUNIT";
static const char *_code_assiWOIC     = "assiWOIC";
static const char *_code_pxtoneND     = "pxtoneND";

static       char  _version [ _VERSIONSIZE  ] = {};
static       char  _err_msg [ 32            ] = {}; // receives all error messages from 'pxtnService'
static       b32   _eveCheck[ EVENTKIND_NUM ] = {};


enum enum_TagCode
{
	enum_TagCode_Unknown  = 0,
	enum_TagCode_antiOPER    ,

	enum_TagCode_x1x_PROJ    ,
	enum_TagCode_x1x_UNIT    ,
	enum_TagCode_x1x_PCM     ,
	enum_TagCode_x1x_EVEN    ,
	enum_TagCode_x1x_END     ,
	enum_TagCode_x3x_pxtnUNIT,
	enum_TagCode_x4x_evenMAST,
	enum_TagCode_x4x_evenUNIT,

	enum_TagCode_num_UNIT    ,
	enum_TagCode_MasterV5    ,
	enum_TagCode_Event_V5    ,
	enum_TagCode_matePCM     ,
	enum_TagCode_matePTV     ,
	enum_TagCode_matePTN     ,
	enum_TagCode_mateOGGV    ,
	enum_TagCode_effeDELA    ,
	enum_TagCode_effeOVER    ,
	enum_TagCode_effeSTRA    ,
	enum_TagCode_textNAME    ,
	enum_TagCode_textCOMM    ,
	enum_TagCode_assiUNIT    ,
	enum_TagCode_assiWOIC    ,
	enum_TagCode_pxtoneND    ,
};

enum enum_FMTVER
{
	enum_FMTVER_unknown = 0,
	enum_FMTVER_x1x, // fix event num = 10000
	enum_FMTVER_x2x, // no version of exe
	enum_FMTVER_x3x, // unit has voice / basic-key for only view
	enum_FMTVER_x4x, // unit has event
	enum_FMTVER_v5 ,
};

enum _FMTMODE
{
	_FMTMODE_x1x_only_PCM = 1,
	_FMTMODE_x1x_old_PTV,
	_FMTMODE_x2x_mid_PTV,
	_FMTMODE_x2x_new_PTV,
	_FMTMODE_x3x,
	_FMTMODE_x4x,
	_FMTMODE_x5x_no_OGGv,
	_FMTMODE_x5x_old_PTN,
	_FMTMODE_x5x_new_PTN,
	_FMTMODE_pti,
	_FMTMODE_pti_txt,
};

enum VER_NUM
{
	FMT_VER_x3x         = 719,
	FMT_VER_x4x         = 834,
	FMT_VER_x5x_NO_OGG  = 891,
	FMT_VER_x5x_OLD_PTN = 923,
	FMT_VER_x5x_NEW_PTN = 925,
};



////////////////////////////
// ローカル関数 ////////////
////////////////////////////

static void pxtnError_Set( const char *fmt, ... )
{
	char str[ 64 ];
	memset( str, 0, sizeof(str) );

	va_list ap; va_start( ap, fmt ); vsprintf( str, fmt, ap ); va_end( ap );

	memset( _err_msg,   0, sizeof(_err_msg)     );
	memcpy( _err_msg, str, sizeof(_err_msg) - 1 );
}

// コードの識別
static enum_TagCode _CheckTagCode( const char *p_code )
{
	if(      !memcmp( p_code, _code_antiOPER    , _CODESIZE ) ) return enum_TagCode_antiOPER;
	else if( !memcmp( p_code, _code_x1x_PROJ    , _CODESIZE ) ) return enum_TagCode_x1x_PROJ;
	else if( !memcmp( p_code, _code_x1x_UNIT    , _CODESIZE ) ) return enum_TagCode_x1x_UNIT;
	else if( !memcmp( p_code, _code_x1x_PCM     , _CODESIZE ) ) return enum_TagCode_x1x_PCM ;
	else if( !memcmp( p_code, _code_x1x_EVEN    , _CODESIZE ) ) return enum_TagCode_x1x_EVEN;
	else if( !memcmp( p_code, _code_x1x_END     , _CODESIZE ) ) return enum_TagCode_x1x_END ;
	else if( !memcmp( p_code, _code_x3x_pxtnUNIT, _CODESIZE ) ) return enum_TagCode_x3x_pxtnUNIT;
	else if( !memcmp( p_code, _code_x4x_evenMAST, _CODESIZE ) ) return enum_TagCode_x4x_evenMAST;
	else if( !memcmp( p_code, _code_x4x_evenUNIT, _CODESIZE ) ) return enum_TagCode_x4x_evenUNIT;
	else if( !memcmp( p_code, _code_num_UNIT    , _CODESIZE ) ) return enum_TagCode_num_UNIT;
	else if( !memcmp( p_code, _code_Event_V5    , _CODESIZE ) ) return enum_TagCode_Event_V5;
	else if( !memcmp( p_code, _code_MasterV5    , _CODESIZE ) ) return enum_TagCode_MasterV5;
	else if( !memcmp( p_code, _code_matePCM     , _CODESIZE ) ) return enum_TagCode_matePCM ;
	else if( !memcmp( p_code, _code_matePTV     , _CODESIZE ) ) return enum_TagCode_matePTV ;
	else if( !memcmp( p_code, _code_matePTN     , _CODESIZE ) ) return enum_TagCode_matePTN ;
	else if( !memcmp( p_code, _code_mateOGGV    , _CODESIZE ) ) return enum_TagCode_mateOGGV;
	else if( !memcmp( p_code, _code_effeDELA    , _CODESIZE ) ) return enum_TagCode_effeDELA;
	else if( !memcmp( p_code, _code_effeOVER    , _CODESIZE ) ) return enum_TagCode_effeOVER;
	else if( !memcmp( p_code, _code_effeSTRA    , _CODESIZE ) ) return enum_TagCode_effeSTRA;
	else if( !memcmp( p_code, _code_textNAME    , _CODESIZE ) ) return enum_TagCode_textNAME;
	else if( !memcmp( p_code, _code_textCOMM    , _CODESIZE ) ) return enum_TagCode_textCOMM;
	else if( !memcmp( p_code, _code_assiUNIT    , _CODESIZE ) ) return enum_TagCode_assiUNIT;
	else if( !memcmp( p_code, _code_assiWOIC    , _CODESIZE ) ) return enum_TagCode_assiWOIC;
	else if( !memcmp( p_code, _code_pxtoneND    , _CODESIZE ) ) return enum_TagCode_pxtoneND;
	return enum_TagCode_Unknown;
}

static b32 _ReadVersion( FILE *fp, enum_FMTVER *p_fmt_ver, u16 *p_exe_ver )
{
	u16 dummy;

	if( fread( _version, 1, _VERSIONSIZE, fp ) != _VERSIONSIZE ){ pxtnError_Set( "read." ); return _false; }

	// fmt version
	if(      !memcmp( _version, _code_proj_x1x , _VERSIONSIZE ) ){ *p_fmt_ver = enum_FMTVER_x1x; *p_exe_ver = 0; return _true; }
	else if( !memcmp( _version, _code_proj_x2x , _VERSIONSIZE ) ){ *p_fmt_ver = enum_FMTVER_x2x; *p_exe_ver = 0; return _true; }
	else if( !memcmp( _version, _code_proj_x3x , _VERSIONSIZE ) ){ *p_fmt_ver = enum_FMTVER_x3x;								  }
	else if( !memcmp( _version, _code_proj_x4x , _VERSIONSIZE ) ){ *p_fmt_ver = enum_FMTVER_x4x;								  }
	else if( !memcmp( _version, _code_proj_v5  , _VERSIONSIZE ) ){ *p_fmt_ver = enum_FMTVER_v5 ;								  }
	else if( !memcmp( _version, _code_tune_x2x , _VERSIONSIZE ) ){ *p_fmt_ver = enum_FMTVER_x2x; *p_exe_ver = 0; return _true; }
	else if( !memcmp( _version, _code_tune_x3x , _VERSIONSIZE ) ){ *p_fmt_ver = enum_FMTVER_x3x;								  }
	else if( !memcmp( _version, _code_tune_x4x , _VERSIONSIZE ) ){ *p_fmt_ver = enum_FMTVER_x4x;								  }
	else if( !memcmp( _version, _code_tune_v5  , _VERSIONSIZE ) ){ *p_fmt_ver = enum_FMTVER_v5 ;								  }
	else {  pxtnError_Set( "unknown version." ); return _false; }

	// exe version
	if( fread( p_exe_ver, sizeof(u16), 1, fp ) != 1 ){ pxtnError_Set( "read." ); return _false; }
	if( fread( &dummy   , sizeof(u16), 1, fp ) != 1 ){ pxtnError_Set( "read." ); return _false; }

	return _true;
}

// プロジェクトの読み込み(失敗したら自動的に初期化)
static b32 _ReadTuneItems( FILE *fp )
{
	b32 b_ret = _false;
	b32 b_end = _false;
	char code[ _CODESIZE + 1 ] = {0};
	b32 pbNew = _false;


	/// 音源より先にそれに対応するユニットがなければならない ///
	while( !b_end )
	{
		if( fread( code, 1, _CODESIZE, fp ) != _CODESIZE ){ pxtnError_Set( "read file." ); goto term; }

		enum_TagCode tag = _CheckTagCode( code );
		switch( tag )
		{
		case enum_TagCode_antiOPER    : pxtnError_Set( "anti operation." ); goto term;

		// new -------
		case enum_TagCode_num_UNIT    : if( !pxtnIO_num_UNIT_Read( fp, &pbNew ) ){ pxtnError_Set( "unit num."    ); goto term; } break;
		case enum_TagCode_MasterV5    : if( !pxtnIO_MasterV5_Read( fp, &pbNew ) ){ pxtnError_Set( "read master." ); goto term; } break;
		case enum_TagCode_Event_V5    : if( !pxtnIO_Event_V5_Read( fp         ) ){ pxtnError_Set( "read event."  ); goto term; } break;

		case enum_TagCode_matePCM     : if( !pxtnIO_matePCM_Read ( fp, &pbNew ) ){ pxtnError_Set( "read pcm."    ); goto term; } break;
		case enum_TagCode_matePTV     : if( !pxtnIO_matePTV_Read ( fp, &pbNew ) ){ pxtnError_Set( "read ptv."    ); goto term; } break;
		case enum_TagCode_matePTN     : if( !pxtnIO_matePTN_Read ( fp, &pbNew ) ){ pxtnError_Set( "read ptn."    ); goto term; } break;

		case enum_TagCode_mateOGGV    :

#ifdef pxINCLUDE_OGGVORBIS
			if( !pxtnIO_mateOGGV_Read( fp, &pbNew ) ){ pxtnError_Set( "read oggv." ); goto term; }
#else
			pxtnError_Set( "ogg no supported" ); goto term;
#endif
			break;

		case enum_TagCode_effeDELA    : if( !pxtnIO_effeDELA_Read   ( fp,                &pbNew ) ){ pxtnError_Set( "read delay."         ); goto term; } break;
		case enum_TagCode_effeSTRA    : if( !pxtnIO_effeSTRA_Read   ( fp,                &pbNew ) ){ pxtnError_Set( "read strain."        ); goto term; } break;
		case enum_TagCode_effeOVER    : if( !pxtnIO_effeOVER_Read   ( fp,                &pbNew ) )//{ pxtnError_Set( "read overdrive."     ); goto term; } break;
										if( !pxtnIO_effeOVER_old_Read( fp                       ) ){ pxtnError_Set( "read overdrive."     ); goto term; } break;
		case enum_TagCode_textNAME    : if( !pxtnIO_textNAME_Read   ( fp                        ) ){ pxtnError_Set( "read name."          ); goto term; } break;
		case enum_TagCode_textCOMM    : if( !pxtnIO_textCOMM_Read   ( fp                        ) ){ pxtnError_Set( "read comment."       ); goto term; } break;
		case enum_TagCode_assiWOIC    : if( !pxtnIO_assiWOIC_Read   ( fp,                &pbNew ) ){ pxtnError_Set( "read assist(voice)." ); goto term; } break;
		case enum_TagCode_assiUNIT    : if( !pxtnIO_assiUNIT_Read   ( fp,                &pbNew ) ){ pxtnError_Set( "read assist(unit)."  ); goto term; } break;
		case enum_TagCode_pxtoneND    : b_end = _true; break;

		// old -------
		case enum_TagCode_x4x_evenMAST: if( !pxtnIO_Master_x4x_Read ( fp, &pbNew                ) ){ pxtnError_Set( "read master."        ); goto term; } break;
		case enum_TagCode_x4x_evenUNIT: if( !pxtnIO_Event_x4x_Read  ( fp, _false, _true, &pbNew ) ){ pxtnError_Set( "read event."         ); goto term; } break;
		case enum_TagCode_x3x_pxtnUNIT: if( !pxtnIO_Unit_Read       ( fp, &pbNew                ) ){ pxtnError_Set( "read unit."          ); goto term; } break;
		case enum_TagCode_x1x_PROJ    : if( !pxtnIO_x1x_Project_Read( fp                        ) ){ pxtnError_Set( "read project(old)."  ); goto term; } break;
		case enum_TagCode_x1x_UNIT    : if( !pxtnIO_UnitOld_Read    ( fp                        ) ){ pxtnError_Set( "read unit(old)."     ); goto term; } break;
		case enum_TagCode_x1x_PCM     : if( !pxtnIO_matePCM_Read    ( fp, &pbNew                ) ){ pxtnError_Set( "read pcm(old)."      ); goto term; } break;
		case enum_TagCode_x1x_EVEN    : if( !pxtnIO_Event_x4x_Read  ( fp, _true, _false, &pbNew ) ){ pxtnError_Set( "read event(old)."    ); goto term; } break;
		case enum_TagCode_x1x_END     : b_end = _true; break;

		default: pxtnError_Set( "unknown [%s]", code ); goto term;
		}
	}

	b_ret = _true;
term:
	if( pbNew ) pxtnError_Set( "it\'s new format [%s]", code );
	
	return b_ret;
}

#ifdef pxINCLUDE_PT4i
static b32 _ReadPTI( FILE *fp, const char *path, s8 mode )
{
	b32 b_ret = _false;
	s32 eve_num = 0;

	char name[ 16 ] = {};
	memcpy( name, PathFindFileName( path ), sizeof(name) );
	PathRemoveExtension( name );

	if( !(eve_num = pxtnIO_PTI_Event_Count( fp, mode )) ){ pxtnError_Set( "Initialize events" ); goto term; }

		 pxtnUnit_Release      (          );
		 pxtnEvelist_Release   (          );
		 pxtnEvelist_Initialize( eve_num  );
	if( !pxtnIO_PTI_Master_Read( fp       ) ){ pxtnError_Set( "read master."      ); goto term; }
	if( !pxtnIO_PTI_Event_Read ( fp, mode ) ){ pxtnError_Set( "read events."      ); goto term; }
	if( !pxtnPT4i_LoadWoices   (          ) ){ pxtnError_Set( "load pti woices."  ); goto term; }
		 pxtnText_Set_Name     ( name     );
	
	for( s32 w = 0; w < pxtnWoice_Count(); w++ )
	{
		if( !pxtnUnit_AddNew() ){ pxtnError_Set( "Initialize units" ); goto term; }
		char unit_name[ 17 ] = {};
		sprintf( unit_name, "unit_%02d", w );
		pxtnUnit_Set_Name( unit_name, w );
	}

	b_ret = _true;
term:
	return b_ret;
}
#endif

// fix old key event
static b32 _x3x_TuningKeyEvent()
{
	s32 unit_num  = pxtnUnit_Count ();
	s32 woice_num = pxtnWoice_Count();
	if( unit_num > woice_num ) return _false;

	for( s32 u = 0; u < unit_num; u++ )
	{
		if( u >= woice_num ) return _false;

		s32 change_value = pxtnWoice_GetVariable( u )->_x3x_basic_key - EVENTDEFAULT_BASICKEY;

		if( !pxtnEvelist_Count_Unit_Kind( u, EVENTKIND_KEY ) )
		{
			pxtnEvelist_Record_Add( 0, u, EVENTKIND_KEY, EVENTDEFAULT_KEY );
		}
		pxtnEvelist_Record_Value_Change( 0, -1, u, EVENTKIND_KEY, change_value );
	}
	return _true;
}

// fix old tuning (1.0)
static b32 _x3x_AddTuningEvent()
{
	s32 unit_num = pxtnUnit_Count();
	if( unit_num > pxtnWoice_Count() ) return _false;

	for( s32 u = 0; u < unit_num; u++ )
	{
		float tuning = pxtnWoice_GetVariable( u )->_x3x_tuning;
		if( tuning ) pxtnEvelist_Record_Add_f( 0, u, EVENTKIND_TUNING, tuning );
	}
	return _true;
}



////////////////////////////
// グローバル関数 //////////
////////////////////////////

char *pxtnError_Get(){ return _err_msg; }

void pxtnService_Clear()
{
	pxtnText_Set_Name      ( NULL );
	pxtnText_Set_Comment   ( NULL );
	pxtnUnit_RemoveAll     (      );
	pxtnEvelist_Reset      (      );
	pxtnWoice_RemoveAll    (      );
	pxtnDelay_RemoveAll    (      );
	pxtnOverDrive_RemoveAll(      );
	pxtnMaster_Reset       (      );
}


////////////////////////////////////////
// プロジェクトを保存 //////////////////
////////////////////////////////////////

static b32 _Write_Texts( FILE *fp )
{
	if( pxtnText_Get_Name() )
	{
		if( fwrite( _code_textNAME, 1, _CODESIZE, fp ) != _CODESIZE ){ pxtnError_Set( "write code" ); return _false; }
		if( !pxtnIO_textNAME_Write( fp )                            ){ pxtnError_Set( "write name" ); return _false; }
	}

	if( pxtnText_Get_Comment() )
	{
		if( fwrite( _code_textCOMM, 1, _CODESIZE, fp ) != _CODESIZE ){ pxtnError_Set( "write code"    ); return _false; }
		if( !pxtnIO_textCOMM_Write( fp )                            ){ pxtnError_Set( "write comment" ); return _false; }
	}

	return _true;
}

static b32 _Write_Effects( FILE *fp, s8 ovdrv_ver )
{
	for( s32 i = 0; i < pxtnDelay_Count    (); i++ )
	{
		if( fwrite( _code_effeDELA, 1, _CODESIZE, fp ) != _CODESIZE  ){ pxtnError_Set( "write code"  ); return _false; }
		if( !pxtnIO_effeDELA_Write( fp, pxtnDelay_GetVariable( i ) ) ){ pxtnError_Set( "write delay" ); return _false; }
	}

	for( s32 o = 0; o < pxtnOverDrive_Count(); o++ )
	{
		// overdrive (old)
		if( ovdrv_ver == 1 )
		{
			if( fwrite( _code_effeOVER, 1, _CODESIZE, fp ) != _CODESIZE          ){ pxtnError_Set( "write code"           ); return _false; }
			if( !pxtnIO_effeOVER_old_Write( fp, pxtnOverDrive_GetVariable( o ) ) ){ pxtnError_Set( "write overdrive(old)" ); return _false; }
			printf( "\n* converted overdrive[%d] to OLD format -", o );
		}

		// strain
		else if( ovdrv_ver == 2 )
		{
			if( fwrite( _code_effeSTRA, 1, _CODESIZE, fp ) != _CODESIZE          ){ pxtnError_Set( "write code"   ); return _false; }
			if( !pxtnIO_effeSTRA_Write( fp, pxtnOverDrive_GetVariable( o ) )     ){ pxtnError_Set( "write strain" ); return _false; }
			printf( "\n* converted overdrive[%d] to STRAIN format -", o );
		}

		// overdrive (new)
		else if( ovdrv_ver == 3 )
		{
			if( fwrite( _code_effeOVER, 1, _CODESIZE, fp ) != _CODESIZE          ){ pxtnError_Set( "write code"      ); return _false; }
			if( !pxtnIO_effeOVER_Write( fp, pxtnOverDrive_GetVariable( o ) )     ){ pxtnError_Set( "write overdrive" ); return _false; }
		}

		else return _false;
	}

	return _true;
}

static b32 _Create_Units( FILE *fp )
{
	for( s32 w = 0; w < pxtnWoice_Count(); w++ )
	{
		WOICE_STRUCT *p_w = pxtnWoice_GetVariable( w );
		if( p_w && !pxtnUnit_GetVariable( w ) )
		{
			if( !pxtnUnit_AddNew() ){ pxtnError_Set( "unit limit reached" ); return _false; }
			char name[ 17 ] = "u-";
			memcpy( &name[ 2 ], p_w->_name, p_w->_name_size - 2 );
			pxtnUnit_Set_Name( name, w );
			printf( "\n* created unit \'%s\' for woice [%s]", name, p_w->_name );
		}
	}
	return _true;
}

static b32 _Write_Woice( FILE *fp, WOICE_STRUCT *p_w, b32 b_old_ptn, s32 ver, s32 unit_no )
{
	switch( p_w->_type )
	{
		case WOICE_PCM:
			if( fwrite( _code_matePCM , 1, _CODESIZE, fp ) != _CODESIZE ){ pxtnError_Set( "write code" ); return _false; }
			if( !pxtnIO_matePCM_Write( fp, p_w, unit_no )               ){ pxtnError_Set( "write pcm"  ); return _false; }
			break;
		case WOICE_PTV:
			if( ver == _FMTMODE_x1x_only_PCM )
			{
				if( fwrite( _code_x1x_PCM, 1, _CODESIZE, fp ) != _CODESIZE ){ pxtnError_Set( "write code" ); return _false; }
				if( !pxtnIO_matePTV_Convert_and_Write( fp, p_w, unit_no )  ){ pxtnError_Set( "convert ptv"); return _false; }
			}
			else
			{
				if( fwrite( _code_matePTV, 1, _CODESIZE, fp ) != _CODESIZE ){ pxtnError_Set( "write code" ); return _false; }
				if( !pxtnIO_matePTV_Write( fp, p_w, ver, unit_no )         ){ pxtnError_Set( "write ptv"  ); return _false; }
			}
			break;
		case WOICE_PTN:
			if( ver < _FMTMODE_x2x_mid_PTV )
			{
				if( fwrite( _code_x1x_PCM, 1, _CODESIZE, fp ) != _CODESIZE ){ pxtnError_Set( "write code" ); return _false; }
				if( !pxtnIO_matePTN_Convert_and_Write( fp, p_w, unit_no )  ){ pxtnError_Set( "convert ptn"); return _false; }
			}
			else
			{
				if( fwrite( _code_matePTN , 1, _CODESIZE, fp ) != _CODESIZE ){ pxtnError_Set( "write code" ); return _false; }
				if( !pxtnIO_matePTN_Write( fp, p_w, b_old_ptn, unit_no )    ){ pxtnError_Set( "write ptv"  ); return _false; }
			}
			break;
		case WOICE_OGGV:

#ifdef pxINCLUDE_OGGVORBIS
		if( ver < _FMTMODE_x5x_old_PTN )
		{
			if( fwrite( _code_matePCM , 1, _CODESIZE, fp ) != _CODESIZE ){ pxtnError_Set( "write code" ); return _false; }
			if( !pxtnIO_mateOGGV_Convert_and_Write( fp, p_w, unit_no )  ){ pxtnError_Set( "convert ogg"); return _false; }
		}
		else
		{
			if( fwrite( _code_mateOGGV, 1, _CODESIZE, fp ) != _CODESIZE ){ pxtnError_Set( "write code" ); return _false; }
			if( !pxtnIO_mateOGGV_Write( fp, p_w, unit_no )              ){ pxtnError_Set( "write ogg"  ); return _false; }
		}
#else
			pxtnError_Set( "ogg no supported" ); return _false;
#endif
			break;
		default: pxtnError_Set( "unknown woice" ); return _false;
	}

	return _true;
}

static b32 _Write_assiWOIC( FILE *fp, b32 b_tune, WOICE_STRUCT       *p_w, s32 idx )
{
	if( !b_tune && p_w->_name_size > 0 )
	{
		if( fwrite( _code_assiWOIC, 1, _CODESIZE, fp ) != _CODESIZE ){ pxtnError_Set( "write code"       ); return _false; }
		if( !pxtnIO_assiWOIC_Write( fp, p_w, idx )                  ){ pxtnError_Set( "write voice name" ); return _false; }
	}
	return _true;
}
static b32 _Write_assiUNIT( FILE *fp, b32 b_tune, TUNEUNITTONESTRUCT *p_u, s32 idx )
{
	if( !b_tune && p_u->_name_size > 0 )
	{
		if( fwrite( _code_assiUNIT, 1, _CODESIZE, fp ) != _CODESIZE ){ pxtnError_Set( "write code"      ); return _false; }
		if( !pxtnIO_assiUNIT_Write( fp, p_u, idx )                  ){ pxtnError_Set( "write unit name" ); return _false; }
	}
	return _true;
}

static void _Check_Cut_Events( s32 unit_no, s32 kind_num )
{
	for( s32 kind = 1; kind < EVENTKIND_NUM; kind++ )
	{
		if( kind >= kind_num && pxtnEvelist_Count_Unit_Kind( unit_no, kind ) && !_eveCheck[ kind ] )
		{
			_eveCheck[ kind ] = _true;
			printf( "\n- WARNING: this format doesn\'t support \'%s\' event. The output file will discard it to avoid issues! -", _eve_kind[ kind ] );
		}
	}
}

static b32 _Write_Old_Events( FILE *fp, s32 unit_no, s32 kind_num, b32 b_old, s32 rough )
{
	for( s32 kind = 1; kind < kind_num; kind++ )
	{
		if( pxtnEvelist_Count_Unit_Kind( unit_no, kind ) )
		{
			if( fwrite( ( b_old ? _code_x1x_EVEN : _code_x4x_evenUNIT ), 1, _CODESIZE, fp ) != _CODESIZE ){ pxtnError_Set( "write code"  ); return _false; }
			if( !pxtnIO_Event_x4x_Write( fp, unit_no, kind, b_old, rough )                               ){ pxtnError_Set( "write event" ); return _false; }
		}
	}

	return _true;
}

static b32 _Write_End( FILE *fp, b32 b_old )
{
	s32 dummy = 0;
	if( fwrite( ( b_old ? _code_x1x_END : _code_pxtoneND ), 1, _CODESIZE, fp ) != _CODESIZE ){ pxtnError_Set( "write end"      ); return _false; }
	if( fwrite( &dummy, sizeof(s32),                                   1, fp ) !=         1 ){ pxtnError_Set( "write end size" ); return _false; }
	return _true;
}

#ifdef pxINCLUDE_PT4i
static void _Check_PTI_Limits( s32 unit_no )
{
	TUNEUNITTONESTRUCT *p_u = pxtnUnit_GetVariable( unit_no );
	if( p_u )
	{
		if( unit_no > 5 ) printf( "\n- WARNING: unit [%02d] \'%s\' located beyond PTI unit num (max: 05). The output will discard it! -", unit_no, p_u->_name_buf );

		s32 kind = EVENTKIND_PAN_VOLUME; // PTI does not support pan
		if( pxtnEvelist_Count_Unit_Kind( unit_no, kind ) && !_eveCheck[ kind ] )
		{
			_eveCheck[ kind ] = _true;
			printf( "\n- WARNING: this format doesn\'t support \'%s\' event. The output file will discard it to avoid issues! -", _eve_kind[ kind ] );
		}
		_Check_Cut_Events( unit_no, EVENTKIND_PORTAMENT );
	}
}
#endif


b32 pxtnService_Write( const char *path, s8 mode )
{
	b32   b_ret  = _false;
	FILE *fp     = NULL;
	FILE *fp_txt = NULL;

	// open file -------
	if( !(fp = fopen( path, "wb" )) ){ pxtnError_Set( "open file" ); goto End; }
	const char *name = PathFindFileName( path );

	b32 b_tune  = ( !memcmp( _version, _code_tune_x2x, _VERSIONSIZE ) ||
					!memcmp( _version, _code_tune_x3x, _VERSIONSIZE ) ||
					!memcmp( _version, _code_tune_x4x, _VERSIONSIZE ) ||
					!memcmp( _version, _code_tune_v5 , _VERSIONSIZE ) );
	u16 exe_ver = 0;
	s32 dummy   = 0;
	s32 rough   = b_tune ? 10 : 1;
	s32 i;

	if( b_tune && mode >= _FMTMODE_x5x_new_PTN ){ pxtnError_Set( "deny beatclock" ); goto End; }
	else if( b_tune && mode < _FMTMODE_x2x_mid_PTV )
	{
		printf( "\n* x1x format doesn\'t support PTTUNE. Converting to x2x format instead.\n" );
		mode = _FMTMODE_x2x_mid_PTV;
	}

	switch( mode )
	{
		// x1x
		case _FMTMODE_x1x_only_PCM:
		case _FMTMODE_x1x_old_PTV :

			// version -------
			if( fwrite( _code_proj_x1x, 1, _VERSIONSIZE, fp ) != _VERSIONSIZE ){ pxtnError_Set( "write fmt ver" ); goto End; }

			// project
			if( fwrite( _code_x1x_PROJ, 1, _CODESIZE   , fp ) != _CODESIZE    ){ pxtnError_Set( "write code"    ); goto End; }
			if( !pxtnIO_x1x_Project_Write( fp, rough )                        ){ pxtnError_Set( "write project" ); goto End; }

			// comment - Can't say if this format supported comments or not...
			if( pxtnText_Get_Comment() )
			{
//				if( fwrite( _code_textCOMM, 1, _CODESIZE, fp ) != _CODESIZE ){ pxtnError_Set( "write code"    ); goto End; }
//				if( !pxtnIO_textCOMM_Write( fp )                            ){ pxtnError_Set( "write comment" ); goto End; }
			}

			// delay / overdrive(old)
			if( !_Write_Effects( fp, 1 ) ) goto End;

			// Create units if there're unused woices
			if( !_Create_Units ( fp    ) ) goto End;

			// unit
			for( i = 0; i < pxtnUnit_Count (); i++ )
			{
				TUNEUNITTONESTRUCT *p_u = pxtnUnit_GetVariable( i );
				if( p_u )
				{
					if( fwrite( _code_x1x_UNIT, 1, _CODESIZE, fp ) != _CODESIZE ){ pxtnError_Set( "write code" ); goto End; }
					if( !pxtnIO_UnitOld_Write( fp, p_u )                        ){ pxtnError_Set( "write unit" ); goto End; }
				}
			}
			
			// woice
			for( i = 0; i < pxtnWoice_Count(); i++ )
			{
				if( !_Write_Woice( fp, pxtnWoice_GetVariable( i ), _true, mode, i ) ) goto End;
			}

			// event
			for( i = 0; i < pxtnUnit_Count (); i++ )
			{
					 _Check_Cut_Events( i, EVENTKIND_LAST );
				if( !_Write_Old_Events( fp, i, EVENTKIND_LAST, _true, rough ) ) goto End; // supports up to 10 kinds (?)
			}

			// end
			if( !_Write_End( fp, _true ) ) goto End;
			break;

		// x2x / x3x
		case _FMTMODE_x2x_mid_PTV:
		case _FMTMODE_x2x_new_PTV:
		case _FMTMODE_x3x:

			// x2x has no exe version
			if( mode != _FMTMODE_x3x )
			{
				if( fwrite( ( b_tune ? _code_tune_x2x : _code_proj_x2x ), 1, _VERSIONSIZE, fp ) != _VERSIONSIZE ){ pxtnError_Set( "write fmt ver" ); goto End; }
			}
			else
			{
				exe_ver = FMT_VER_x3x;
				if( fwrite( ( b_tune ? _code_tune_x3x : _code_proj_x3x ), 1, _VERSIONSIZE, fp ) != _VERSIONSIZE ){ pxtnError_Set( "write fmt ver" ); goto End; }
				if( fwrite( &exe_ver          , 2,         1, fp ) !=     1 ){ pxtnError_Set( "write exe ver" ); goto End; }
				if( fwrite( &dummy            , 2,         1, fp ) !=     1 ){ pxtnError_Set( "write dummy"   ); goto End; }
			}

			// master
			if( fwrite( _code_x4x_evenMAST, 1, _CODESIZE, fp ) != _CODESIZE ){ pxtnError_Set( "write code"    ); goto End; }
			if( !pxtnIO_Master_x4x_Write( fp, rough )                       ){ pxtnError_Set( "write master"  ); goto End; }

			if( !_Write_Texts  ( fp    ) ) goto End; // name / comment
			if( !_Write_Effects( fp, 2 ) ) goto End; // delay / strain
			if( !_Create_Units ( fp    ) ) goto End; // Create units if there are unused woices

			// unit / woice / event
			for( i = 0; i < pxtnUnit_Count     (); i++ )
			{
				// unit
				TUNEUNITTONESTRUCT *p_u = pxtnUnit_GetVariable( i );
				if( p_u )
				{
					if( fwrite( _code_x3x_pxtnUNIT, 1, _CODESIZE, fp ) != _CODESIZE     ){ pxtnError_Set( "write code" ); goto End; }
					if( !pxtnIO_pxtnUNIT_Write( fp, pxtnWoice_GetVariable( i )->_type ) ){ pxtnError_Set( "write unit" ); goto End; }
					if( !_Write_assiUNIT      ( fp, b_tune, p_u, i ) ) goto End;
				}

				// woice
				if( !_Write_Woice( fp, pxtnWoice_GetVariable( i ), _true, mode, i ) ) goto End;

				// event
					 _Check_Cut_Events( i, EVENTKIND_VOICENO );
				if( !_Write_Old_Events( fp, i, EVENTKIND_VOICENO, _false, rough ) ) goto End; // x3x supports up to 11 kinds
			}

			// end
			if( !_Write_End( fp, _false ) ) goto End;
			break;

		// x4x
		case _FMTMODE_x4x:

			// format version
			if( fwrite( ( b_tune ? _code_tune_x4x : _code_proj_x4x ),     1, _VERSIONSIZE, fp ) != _VERSIONSIZE ){ pxtnError_Set( "write fmt ver" ); goto End; }

			// exe version
			exe_ver = FMT_VER_x4x;
			if( fwrite( &exe_ver          , 2,         1, fp ) !=         1 ){ pxtnError_Set( "write exe ver" ); goto End; }
			if( fwrite( &dummy            , 2,         1, fp ) !=         1 ){ pxtnError_Set( "write dummy"   ); goto End; }

			// master
			if( fwrite( _code_x4x_evenMAST, 1, _CODESIZE, fp ) != _CODESIZE ){ pxtnError_Set( "write code"    ); goto End; }
			if( !pxtnIO_Master_x4x_Write( fp, rough )                       ){ pxtnError_Set( "write master"  ); goto End; }

			if( !_Write_Texts  ( fp    ) ) goto End; // name / comment
			if( !_Write_Effects( fp, 2 ) ) goto End; // delay / strain

			// woice
			for( i = 0; i < pxtnWoice_Count    (); i++ )
			{
				WOICE_STRUCT *p_w = pxtnWoice_GetVariable( i );
				if( !_Write_Woice   ( fp, p_w, _true, mode, 0 ) ) goto End;
				if( !_Write_assiWOIC( fp, b_tune, p_w, i ) ) goto End;
			}

			// unit
			if( fwrite( _code_num_UNIT,         1, _CODESIZE, fp ) != _CODESIZE ){ pxtnError_Set( "write unit num code" ); goto End; }
			if( !pxtnIO_num_UNIT_Write( fp, pxtnUnit_Count() )                  ){ pxtnError_Set( "write unit num"      ); goto End; }

			// event
			for( i = 0; i < pxtnUnit_Count(); i++ )
			{
				if( !_Write_assiUNIT  ( fp, b_tune, pxtnUnit_GetVariable( i ), i ) ) goto End;
					 _Check_Cut_Events( i, EVENTKIND_PAN_TIME );
				if( !_Write_Old_Events( fp, i, EVENTKIND_PAN_TIME, _false, rough ) ) goto End; // x4x format doesn't have pan-time
			}

			// end
			if( !_Write_End( fp, _false ) ) goto End;
			break;

		// x5x
		case _FMTMODE_x5x_no_OGGv:
		case _FMTMODE_x5x_old_PTN:
		case _FMTMODE_x5x_new_PTN:

			// format version
			if( fwrite( ( b_tune ? _code_tune_v5 : _code_proj_v5 ),    1, _VERSIONSIZE, fp ) != _VERSIONSIZE ){ pxtnError_Set( "write fmt ver" ); goto End; }

			// exe version
			if(      mode == _FMTMODE_x5x_new_PTN ) exe_ver = FMT_VER_x5x_NEW_PTN;
			else if( mode == _FMTMODE_x5x_old_PTN ) exe_ver = FMT_VER_x5x_OLD_PTN;
			else                                    exe_ver = FMT_VER_x5x_NO_OGG ;
			if( fwrite( &exe_ver      ,  2,         1, fp ) !=         1 ){ pxtnError_Set( "write exe ver" ); goto End; }
			if( fwrite( &dummy        ,  2,         1, fp ) !=         1 ){ pxtnError_Set( "write dummy"   ); goto End; }

			// master
			if( fwrite( _code_MasterV5,  1, _CODESIZE, fp ) != _CODESIZE ){ pxtnError_Set( "write code"    ); goto End; }
			if( !pxtnIO_MasterV5_Write( fp, rough )                      ){ pxtnError_Set( "write master"  ); goto End; }

			// event
			if( fwrite( _code_Event_V5,  1, _CODESIZE, fp ) != _CODESIZE ){ pxtnError_Set( "write code"    ); goto End; }
			if( !pxtnIO_Event_V5_Write( fp, rough )                      ){ pxtnError_Set( "write master"  ); goto End; }

			if( !_Write_Texts  ( fp    ) ) goto End; // name / comment
			if( !_Write_Effects( fp, 3 ) ) goto End; // delay / overdrive

			// woice
			for( i = 0; i < pxtnWoice_Count    (); i++ )
			{
				WOICE_STRUCT *p_w = pxtnWoice_GetVariable( i );
				if( !_Write_Woice   ( fp, p_w, (mode == _FMTMODE_x5x_old_PTN), mode, 0 ) ) goto End;
				if( !_Write_assiWOIC( fp, b_tune, p_w, i ) ) goto End;
			}

			// unit
			if( fwrite( _code_num_UNIT,         1, _CODESIZE, fp ) != _CODESIZE ){ pxtnError_Set( "write unit num code" ); goto End; }
			if( !pxtnIO_num_UNIT_Write( fp, pxtnUnit_Count() )                  ){ pxtnError_Set( "write unit num"      ); goto End; }
			for( i = 0; i < pxtnUnit_Count(); i++ ){ if( !_Write_assiUNIT( fp, b_tune, pxtnUnit_GetVariable( i ), i )   )  goto End; }

			// end
			if( !_Write_End( fp, _false ) ) goto End;
			break;

#ifdef pxINCLUDE_PT4i
		case _FMTMODE_pti_txt:
			{
				char path_txt[ MAX_PATH ] = {};
				strcpy( path_txt, path );
				PathRemoveExtension( path_txt );
				strcat( path_txt, ".txt" );

				// open txt output
				if( !(fp_txt = fopen( path_txt, "wt" )) ){ pxtnError_Set( "open txt" ); goto End; }
			}
		case _FMTMODE_pti    :

			// pti
			for( s32 u = 0; u < pxtnUnit_Count(); u++ ) _Check_PTI_Limits( u );
			if( !pxtnIO_PTI_Write( fp, fp_txt, 8 ) ){ pxtnError_Set( "write pti" ); goto End; }
			break;
#else
		case _FMTMODE_pti_txt:
		case _FMTMODE_pti    :
			pxtnError_Set( "pti no supported" ); goto End;
#endif
		default: pxtnError_Set( "Invalid format!" ); goto End;
	}

	b_ret = _true;
End:
	if( fp     ) fclose( fp     );
	if( fp_txt ) fclose( fp_txt );
	if( !b_ret ) DeleteFile( path );

	return b_ret;
}

////////////////////////////////////////
// プロジェクトを読み込み //////////////
////////////////////////////////////////

s32 pxtnService_Pre_Count_Event( FILE *fp, s32 p_count )
{
	b32  b_ret = _false;
	b32  b_end = _false;

	s32  count = 0;
	s32  size  = 0;
	char code[ _CODESIZE + 1 ] = {0};

	u16  exe_ver = 0;
	enum_FMTVER fmt_ver = enum_FMTVER_unknown;

	if( !_ReadVersion( fp, &fmt_ver, &exe_ver ) ) goto End;

	if( fmt_ver == enum_FMTVER_x1x ){ count = _MAX_FMTVER_x1x_EVENTNUM; b_ret = _true; goto End; }

	while( !b_end )
	{
		if( fread( code, 1, _CODESIZE, fp ) != _CODESIZE ){ pxtnError_Set( "read." ); goto End; }

		switch( _CheckTagCode( code ) )
		{
		case enum_TagCode_Event_V5    : count += pxtnIO_v5_EventNum_Read        ( fp ); break;
		case enum_TagCode_MasterV5    : count += pxtnIO_Master_v5_EventNum_Read ( fp ); break;
		case enum_TagCode_x4x_evenMAST: count += pxtnIO_Master_x4x_EventNum_Read( fp ); break;
		case enum_TagCode_x4x_evenUNIT: count += pxtnIO_x4x_EventNum_Read       ( fp ); break;
		case enum_TagCode_pxtoneND    : b_end = _true; break;

		// skip
		case enum_TagCode_antiOPER    :
		case enum_TagCode_num_UNIT    :
		case enum_TagCode_x3x_pxtnUNIT:
		case enum_TagCode_matePCM     :
		case enum_TagCode_matePTV     :
		case enum_TagCode_matePTN     :
		case enum_TagCode_mateOGGV    :
		case enum_TagCode_effeDELA    :
		case enum_TagCode_effeOVER    :
		case enum_TagCode_effeSTRA    :
		case enum_TagCode_textNAME    :
		case enum_TagCode_textCOMM    :
		case enum_TagCode_assiUNIT    :
		case enum_TagCode_assiWOIC    :

			if( fread( &size, sizeof(s32), 1,    fp ) != 1 ){ pxtnError_Set( "read." ); goto End; }
			if( fseek(    fp,        size, SEEK_CUR ) != 0 ){ pxtnError_Set( "seek." ); goto End; }
			break;

		// ignore
		case enum_TagCode_x1x_PROJ:
		case enum_TagCode_x1x_UNIT:
		case enum_TagCode_x1x_PCM :
		case enum_TagCode_x1x_EVEN:
		case enum_TagCode_x1x_END :
		default                   : goto End;
		}
	}

	if( fmt_ver <= enum_FMTVER_x3x ) count += p_count * 4; // voice_no, group_no, key tuning, key event x3x

	b_ret = _true;
End:
	if( !b_ret ) count = 0;
	
	return count;
}

b32 pxtnService_Read( FILE *fp, b32 *b_tune )
{
	b32 b_ret = _false;
	u16 exe_ver = 0;
	enum_FMTVER fmt_ver = enum_FMTVER_unknown;

	pxtnService_Clear();

	if( !_ReadVersion( fp, &fmt_ver, &exe_ver ) ) goto term;

	if( fmt_ver >= enum_FMTVER_v5 ) pxtnEvelist_Linear_Start  ();
	else                            pxtnEvelist_x4x_Read_Start();

	if( !_ReadTuneItems( fp ) ) goto term;

	if( fmt_ver >= enum_FMTVER_v5  ) pxtnEvelist_Linear_End( _true );

	if( fmt_ver <= enum_FMTVER_x3x )
	{
		if( !_x3x_TuningKeyEvent() ) goto term;
		if( !_x3x_AddTuningEvent() ) goto term;
//		_x3x_SetVoiceNames();
	}

	if( pxtnMaster_Get_BeatClock() != EVENTDEFAULT_BEATCLOCK ) *b_tune = _true;

	s32 clock1 = pxtnEvelist_Get_MaxClock();
	s32 clock2 = pxtnMaster_Get_LastClock();
	pxtnMaster_Adjust_MeasNum( (clock1 > clock2) ? clock1 : clock2 );
	
	b_ret = _true;
term:
	if( !b_ret ) pxtnService_Clear();

	return b_ret;
}

#ifdef pxINCLUDE_PT4i
b32 pxtnService_ReadPTI( FILE *fp, const char *path, s8 mode )
{
	b32 b_ret = _false;

	pxtnService_Clear();

	pxtnEvelist_Linear_Start();
	if( !_ReadPTI( fp, path, mode ) ) goto term;
	pxtnEvelist_Linear_End( _true );

	s32 clock1 = pxtnEvelist_Get_MaxClock();
	s32 clock2 = pxtnMaster_Get_LastClock();
	pxtnMaster_Adjust_MeasNum( clock1 > clock2 ? clock1 : clock2 );

	b_ret = _true;
term:
	if( !b_ret ) pxtnService_Clear();

	return b_ret;
}

b32 pxtnService_CheckPTIFormat( FILE *fp, b32 *b_pti )
{
	// Header check - returns TRUE if file is 'ptcop' or 'pttune'
	enum_FMTVER dummy1; u16 dummy2;
	if( _ReadVersion( fp, &dummy1, &dummy2 ) ){ fseek( fp, 0, SEEK_SET ); return _true; }
	fseek( fp, 0, SEEK_SET );

	// PTI info check
	u8 beat_tempo, beat_divide;
	if( fread( &beat_tempo , sizeof(u8), 1, fp )  !=  1 ){ pxtnError_Set( "read."         ); return _false; }
	if( fread( &beat_divide, sizeof(u8), 1, fp )  !=  1 ){ pxtnError_Set( "read."         ); return _false; }
	if( !beat_tempo || !beat_divide || beat_divide > 48 ){ pxtnError_Set( "Invalid file!" ); return _false; }
	fseek( fp, 0, SEEK_SET );

	// PTI beat tempo check
	s32 result_wait  =       60  / ( (f32)  beat_tempo  * (s32)beat_divide ) * 60;
	f32 result_tempo = (60 * 60) /   (f32)( result_wait *      beat_divide );
	if( isinf( result_tempo ) || isnan( result_tempo ) ){ pxtnError_Set( "inv-beat tempo" ); return _false; }

	*b_pti = _true;
	return _true;
}
#endif

#include "pxtnIO.h"

#ifdef pxINCLUDE_PT4i

#include "pxtnEvelist.h"
#include "pxtnMisc.h"

#define MAX_PTI_EVENT               2048
#define MAX_PTI_CH                     6

static u8 _beat_divide = 0;


////////////////////////////////////////
// Structs            //////////////////
////////////////////////////////////////

static enum EVETYPE_PTI
{
	EVETYPE_PTI_NONE  = 0,
	EVETYPE_PTI_WAIT     ,
	EVETYPE_PTI_ON       ,
	EVETYPE_PTI_VOL      ,
	EVETYPE_PTI_KEY      ,
	EVETYPE_PTI_REPEAT   ,
	EVETYPE_PTI_LAST     ,

	EVETYPE_PTI_NUM,
};



////////////////////////////////////////
// Write              //////////////////
////////////////////////////////////////

static b32 _Write_Events( u8 unit_no, u8 kind, u8 value, FILE *fp )
{
	if( fwrite( &unit_no, sizeof(u8), 1, fp ) != 1 ) return _false;
	if( fwrite( &kind   , sizeof(u8), 1, fp ) != 1 ) return _false;
	if( fwrite( &value  , sizeof(u8), 1, fp ) != 1 ) return _false;
	return _true;
}

b32 pxtnIO_PTI_Write( FILE *fp_pti, FILE *fp_txt, s32 beat_divide )
{
	if( !fp_pti ) return _false;

	b32 b_ret        = _false;
	b32 repeat_clock = _false;
	s32 absolute     = 0;
	s32 eve_num      = 0;
	s32 clock;

	TUNEUNITTONESTRUCT p_u[ MAX_PTI_CH ] = {0};
	for( s32 u = 0; u < MAX_PTI_CH; u++ )
	{
		p_u[ u ]._key_now    = EVENTDEFAULT_KEY + 0xA00;
		p_u[ u ]._v_VOLUME   = EVENTDEFAULT_VOLUME;
		p_u[ u ]._v_VELOCITY = EVENTDEFAULT_VELOCITY;
	}

	s32 beat_num; f32 beat_tempo; s32 beat_clock;
	pxtnMaster_Get( &beat_num, &beat_tempo, &beat_clock );

	s32 clock_repeat = beat_clock * beat_num * pxtnMaster_Get_RepeatMeas();
	s32 clock_last   = beat_clock * beat_num * pxtnMaster_Get_LastMeas  ();
	s32 div_clock    = beat_clock / beat_divide;
	u8 btempo        = (u8)beat_tempo;
	u8 bdivide       = beat_divide;

	if( fwrite( &btempo , sizeof(u8), 1, fp_pti ) != 1 ) goto End;
	if( fwrite( &bdivide, sizeof(u8), 1, fp_pti ) != 1 ) goto End;

	if( fp_txt )
	{
		fprintf( fp_txt, "beat-tempo : %d\n", (s32)beat_tempo  );
		fprintf( fp_txt, "beat-divide: %d\n",      beat_divide );
		fprintf( fp_txt, "div-clock  : %d\n",      div_clock   );
	}


	for( const EVERECORD *p = pxtnEvelist_Get_Records(); p; p = p->next )
	{
		if( !repeat_clock && p->clock == clock_repeat )
		{
			repeat_clock = _true;
			clock = ( clock_repeat - absolute ) / div_clock;
			if( !_Write_Events( 0, EVETYPE_PTI_REPEAT, (u8)clock, fp_pti ) ) goto End;
			if( fp_txt ) fprintf( fp_txt, "%02d repeat\n", clock );
			absolute = clock_repeat;
			eve_num++;
		}
		clock = ( p->clock - absolute ) / div_clock;

		if( clock > 0 )
		{
			if( !_Write_Events( 0, EVETYPE_PTI_WAIT, (u8)clock, fp_pti ) ) goto End;
			if( fp_txt ) fprintf( fp_txt, "%02d\n", clock );
			absolute = p->clock;
			eve_num++;
		}

		TUNEUNITTONESTRUCT *unit = &p_u[ p->unit_no ];

		b32 b_eve    = _false;
		u8  pti_unit = p->unit_no;
		u8  pti_kind;
		u8  pti_value;

		switch( p->kind )
		{
			case EVENTKIND_ON:
				{
					pti_kind  = EVETYPE_PTI_ON;
					pti_value = (u8)( p->value / div_clock );
					b_eve     = _true;
				}
				break;

			case EVENTKIND_KEY:
				if( unit->_key_now != p->value )
				{
					unit->_key_now = p->value;

					pti_kind  = EVETYPE_PTI_KEY;
					pti_value = (u8)( p->value / 256 ) + 190;
					b_eve     = _true;
				}
				break;

			case EVENTKIND_VELOCITY:
				if( unit->_v_VELOCITY != p->value )
				{
					unit->_v_VELOCITY = p->value;

					pti_kind  = EVETYPE_PTI_VOL;
					pti_value = (u8)( (unit->_v_VELOCITY * unit->_v_VOLUME) / 127 );
					b_eve     = _true;
				}
				break;

			case EVENTKIND_VOLUME:
				if( unit->_v_VOLUME != p->value )
				{
					unit->_v_VOLUME = p->value;

					pti_kind  = EVETYPE_PTI_VOL;
					pti_value = (u8)( (unit->_v_VELOCITY * unit->_v_VOLUME) / 127 );
					b_eve     = _true;
				}
				break;
		}

		if( b_eve )
		{
			if( !_Write_Events( pti_unit, pti_kind, pti_value, fp_pti ) ) goto End;
			if( fp_txt ) fprintf( fp_txt, "\tunit: %02d, kind: %s v:%d\n", p->unit_no, _eve_kind[ p->kind ], pti_value );
			eve_num++;
		}
	}

	if( clock_last )
	{
		clock = ( clock_last - absolute ) / div_clock;
		if( !_Write_Events( 0, EVETYPE_PTI_LAST, (u8)clock, fp_pti ) ) goto End;
		if( fp_txt ) fprintf( fp_txt, "%02d last\n", clock );
		absolute = clock_repeat;
		eve_num++;
	}
	if( fp_txt ) fprintf( fp_txt, "event num: %d\n", eve_num );

	b_ret = _true;
End:
	return b_ret;
}



////////////////////////////////////////
// Read               //////////////////
////////////////////////////////////////

s32 pxtnIO_PTI_Event_Count( FILE *fp, s8 mode )
{
	fseek( fp, 2, SEEK_SET ); // Skips beat tempo / beat divide

	u8 kind, val, ch; s32 eve_num = 0;
	while( 1 )
	{
		if( fread( &ch  , sizeof(u8), 1, fp ) != 1 ) break;
		if( fread( &kind, sizeof(u8), 1, fp ) != 1 ) break;
		if( fread( &val , sizeof(u8), 1, fp ) != 1 ) break;
		
//		if( eve_num >= MAX_PTI_EVENT ) return 0;
		if( kind == EVETYPE_PTI_ON ) eve_num++; // Velocity
		eve_num++;
	}
	if( mode > 5 ) eve_num += MAX_PTI_CH; // VoiceNo
	fseek( fp, 0, SEEK_SET );

	return eve_num;
}

b32 pxtnIO_PTI_Master_Read( FILE *fp )
{
	u8 beat_tempo;
	if( fread( & beat_tempo , sizeof(u8), 1, fp ) != 1 ) return _false;
	if( fread( &_beat_divide, sizeof(u8), 1, fp ) != 1 ) return _false;

	// Converts wait time for BPM
//	f32 result_tempo = (f32)beat_tempo * ( 4.0f / (f32)_beat_divide );
	pxtnMaster_Set( EVENTDEFAULT_BEATNUM, beat_tempo, EVENTDEFAULT_BEATCLOCK );

	if( !pxtnUnit_Initialize( MAX_PTI_CH ) ) return _false;
	for( s32 u = 0; u < pxtnUnit_Count(); u++ ) if( !pxtnUnit_AddNew() ) return _false;

	return _true;
}

static s32  _Convert_Clock ( u8  pti_kind, u8 pti_value )
{
	if( pti_kind == EVETYPE_PTI_WAIT ) return (s32)pti_value * (pxtnMaster_Get_BeatClock() / _beat_divide);
	return 0;
}
static void _Convert_Params( u8 *kind, u8 val, s32 *ptc_val )
{
	switch( *kind )
	{
		case EVETYPE_PTI_ON : *ptc_val = _Convert_Clock( EVETYPE_PTI_WAIT, val );	  *kind = EVENTKIND_ON    ; break;
		case EVETYPE_PTI_VOL: *ptc_val = (s32)val * ( 127.0f / EVENTDEFAULT_VOLUME ); *kind = EVENTKIND_VOLUME; break;
		case EVETYPE_PTI_KEY: *ptc_val = (u8)(val - 190) * 256;						  *kind = EVENTKIND_KEY   ; break;
		default             :														  *kind = EVENTKIND_NULL  ; break;
	}
}
b32 pxtnIO_PTI_Event_Read( FILE *fp, s8 mode )
{
	if( mode > 5 ) for( s32 i = 0; i < MAX_PTI_CH; i++ ) pxtnEvelist_Linear_Add( 0, i, EVENTKIND_VOICENO, i );

	u8 kind, val, ch; s32 clock = 0, conv = 0;
	while( 1 )
	{
		if( fread( &ch  , sizeof(u8), 1, fp ) != 1 ) break;
		if( fread( &kind, sizeof(u8), 1, fp ) != 1 ) break;
		if( fread( &val , sizeof(u8), 1, fp ) != 1 ) break;
//		if( ch >= MAX_PTI_CH || kind >= EVETYPE_PTI_NUM ) return _false;

		clock += _Convert_Clock( kind, val );
		if( ch < MAX_PTI_CH )
		{
			switch( kind )
			{
				case EVETYPE_PTI_ON :
					pxtnEvelist_Linear_Add( clock, ch, EVENTKIND_VELOCITY, EVENTDEFAULT_VELOCITY );
				case EVETYPE_PTI_VOL:
				case EVETYPE_PTI_KEY:
					_Convert_Params( &kind, val, &conv );
					pxtnEvelist_Linear_Add( clock, ch, kind, conv );
					break;
				case EVETYPE_PTI_REPEAT:
				case EVETYPE_PTI_LAST  :
					conv = round( (f32)clock / ( pxtnMaster_Get_BeatClock() * pxtnMaster_Get_BeatNum() ) );
					if( kind == EVETYPE_PTI_REPEAT ) pxtnMaster_Set_RepeatMeas( conv );
					else                             pxtnMaster_Set_LastMeas  ( conv );
					break;
			}
		}
	}

	return _true;
}

#endif

#include "pxtnEvelist.h"


// (20byte) =================
typedef struct EVELIST_STRUCT
{
	s32       _event_num;
	EVERECORD *_eves     ;
	EVERECORD *_start    ;
	s32       _linear   ;
	EVERECORD *_p_x4x_rec;
};
static EVELIST_STRUCT _evelist_main;



////////////////////////////
// ローカル関数 ////////////
////////////////////////////

static void _Clear_All             ( EVELIST_STRUCT *evelist )
{
	if( evelist->_eves ){ free( evelist->_eves ); evelist->_eves = NULL; }
	evelist->_start     = NULL;
	evelist->_event_num =    0;
	evelist->_linear    =    0;
	evelist->_p_x4x_rec =    0;
}
static void _Clear                 ( EVELIST_STRUCT *evelist )
{
	if( evelist->_eves ) memset( evelist->_eves, 0, sizeof(EVERECORD) * evelist->_event_num );
	evelist->_start = NULL;
}
static void _Clear_w_Linear        ( EVELIST_STRUCT *evelist )
{
	if( evelist->_eves ){ _Clear( evelist ); evelist->_linear = 0; }
}
static void _Clear_w_Linear_x4xRec ( EVELIST_STRUCT *evelist )
{
	if( evelist->_eves ){ _Clear( evelist ); evelist->_linear = 0; evelist->_p_x4x_rec = NULL; }
}

static void _Rec_Set( EVERECORD *p_rec, EVERECORD *prev, EVERECORD *next, s32 clock, u8 unit_no, u8 kind, s32 value )
{
	if( !prev ) _evelist_main._start = p_rec;
	else        prev->next           = p_rec;

	if(  next ) next->prev           = p_rec;

	p_rec->next    = next   ;
	p_rec->prev    = prev   ;
	p_rec->clock   = clock  ;
	p_rec->unit_no = unit_no;
	p_rec->kind    = kind   ;
	p_rec->value   = value  ;
}

static s32 _ComparePriority( u8 kind1, u8 kind2 )
{
	static const s32 priority_table[ EVENTKIND_NUM ] =
	{
		  0, // EVENTKIND_NULL
		 50, // EVENTKIND_ON       
		 40, // EVENTKIND_KEY      
		 60, // EVENTKIND_PAN_VOLUME  
		 70, // EVENTKIND_VELOCITY 
		 80, // EVENTKIND_VOLUME   
		 30, // EVENTKIND_PORTAMENT
		  0, // EVENTKIND_BEATCLOCK
		  0, // EVENTKIND_BEATTEMPO
		  0, // EVENTKIND_BEATNUM  
		  0, // EVENTKIND_REPEAT   
		255, // EVENTKIND_LAST     
		 10, // EVENTKIND_VOICENO  
		 20, // EVENTKIND_GROUPNO  
		 90, // EVENTKIND_TUNING 
		100, // EVENTKIND_PAN_TIME  
	};

	return priority_table[ kind1 ] - priority_table[ kind2 ];
}

static void _Rec_Cut( EVELIST_STRUCT *evelist, EVERECORD *p_rec )
{
	if( !p_rec->prev ) evelist->_start   = p_rec->next;
	else               p_rec->prev->next = p_rec->next;

	if(  p_rec->next ) p_rec->next->prev = p_rec->prev;

	p_rec->kind = EVENTKIND_NULL;
}

static b32 _Record_Add_i( EVELIST_STRUCT *evelist, s32 clock, u8 unit_no, u8 kind, s32 value )
{
	if( !evelist->_eves ) return _false;

	EVERECORD *p_new  = NULL;
	EVERECORD *p_prev = NULL;
	EVERECORD *p_next = NULL;

	// 空き検索
	for( s32 r = 0; r < evelist->_event_num; r++ )
	{
		if( evelist->_eves[ r ].kind == EVENTKIND_NULL )
		{
			p_new = &evelist->_eves[ r ];
			r = clock;
			break;
		}
	}
	if( !p_new ) return _false;

	// first.
	if( evelist->_start )
	{
		// top.
		if( clock < evelist->_start->clock )
		{
			p_next = evelist->_start;
		}
		else
		{
			for( EVERECORD *p = evelist->_start; p; p = p->next )
			{
				if( p->clock == clock ) // 同時
				{
					for( ; 1; p = p->next )
					{
						if( p->clock != clock                        ){ p_prev = p->prev; p_next = p;                           break; }
						if( unit_no == p->unit_no && kind == p->kind ){ p_prev = p->prev; p_next = p; p->kind = EVENTKIND_NULL; break; } // 置き換え
						if( _ComparePriority( kind, p->kind ) < 0    ){ p_prev = p->prev; p_next = p;                           break; } // プライオリティを検査
						if( !p->next                                 ){ p_prev = p;                                             break; } // 末端
					}
					break;
				}
				else if(  p->clock > clock ){ p_prev = p->prev; p_next = p; break; } // 追い越した
				else if( !p->next          ){ p_prev = p;                   break; } // 末端
			}
		}
	}

	_Rec_Set( p_new, p_prev, p_next, clock, unit_no, kind, value );

	// cut prev tail
	if( pxtnEvelist_Kind_IsTail( kind ) )
	{
		for( EVERECORD *p = p_new->prev; p; p = p->prev )
		{
			if( p->unit_no == unit_no && p->kind == kind )
			{
				if( clock < p->clock + p->value ) p->value = clock - p->clock;
				break;
			}
		}
	}

	// delete next
	if( pxtnEvelist_Kind_IsTail( kind ) )
	{
		for( EVERECORD *p = p_new->next; p && p->clock < clock + value; p = p->next )
		{
			if( p->unit_no == unit_no && p->kind == kind ) _Rec_Cut( &_evelist_main, p );
		}
	}

	return _true;
}

static void _x4x_Read_Add( EVELIST_STRUCT *evelist, s32 clock, u8 unit_no, u8 kind, s32 value )
{
	EVERECORD *p_new  = NULL;
	EVERECORD *p_prev = NULL;
	EVERECORD *p_next = NULL;

	p_new = &evelist->_eves[ evelist->_linear ];
	evelist->_linear++;

	// first.
	if( evelist->_start )
	{
		// top
		if( clock < evelist->_start->clock )
		{
			p_next = evelist->_start;
		}
		else
		{
			EVERECORD *p;
			
			if( !evelist->_p_x4x_rec ) p = evelist->_start    ;
			else                       p = evelist->_p_x4x_rec;

			for( ; p; p = p->next )
			{
				if( p->clock == clock ) // 同時
				{
					for( ; 1; p = p->next )
					{
						if( p->clock != clock                        ){ p_prev = p->prev; p_next = p;                                 break; }
						if( unit_no == p->unit_no && kind == p->kind ){ p_prev = p->prev; p_next = p->next; p->kind = EVENTKIND_NULL; break; } // 置き換え
						if( _ComparePriority( kind, p->kind ) < 0    ){ p_prev = p->prev; p_next = p;                                 break; } // プライオリティを検査
						if( !p->next                                 ){ p_prev = p;                                                   break; } // 末端
					}
					break;
				}
				else if( p->clock > clock ){ p_prev = p->prev; p_next = p; break; } // 追い越した
				else if( !p->next         ){ p_prev = p;                   break; } // 末端
			}
		}
	}
	_Rec_Set( p_new, p_prev, p_next, clock, unit_no, kind, value );

	evelist->_p_x4x_rec = p_new;
}

static void _Linear_Add_i( EVELIST_STRUCT *evelist, s32 clock, u8 unit_no, u8 kind, s32 value )
{
	EVERECORD *p = &evelist->_eves[ evelist->_linear ];

	p->clock   = clock;
	p->unit_no = unit_no;
	p->kind    = kind;
	p->value   = value;

	evelist->_linear++;
}

static void _Linear_End( EVELIST_STRUCT *evelist, b32 b_connect )
{
	if( evelist->_eves[ 0 ].kind != EVENTKIND_NULL ) evelist->_start = &evelist->_eves[ 0 ];

	if( b_connect )
	{
		for( s32 r = 1; r < evelist->_event_num && evelist->_eves[ 0 ].kind != EVENTKIND_NULL; r++ )
		{
			evelist->_eves[ r     ].prev = &evelist->_eves[ r - 1 ];
			evelist->_eves[ r - 1 ].next = &evelist->_eves[ r     ];
		}
	}
}

static void _x4x_Read_NewKind( EVELIST_STRUCT *evelist ){ evelist->_p_x4x_rec = NULL; }

// counters ----------------------
static s32 _Get_Count( EVELIST_STRUCT *evelist )
{
	if( !evelist->_eves || !evelist->_start ) return 0;

	s32 count = 0;
	for( EVERECORD *p = evelist->_start; p; p = p->next ) count++;
	return count;
}
static s32 _Get_Count( EVELIST_STRUCT *evelist, u8 unit_no, u8 kind )
{
	if( !evelist->_eves ) return 0;

	s32 count = 0;
	for( EVERECORD *p = evelist->_start; p; p = p->next ){ if( p->unit_no == unit_no && p->kind == kind ) count++; }
	return count;
}

static s32 _Get_Max_Clock( EVELIST_STRUCT *evelist )
{
	s32 max_clock = 0;
	s32 clock;

	for( EVERECORD *p = evelist->_start; p; p = p->next )
	{
		if( !pxtnEvelist_Kind_IsTail( p->kind ) ) clock = p->clock;
		else                                      clock = p->clock + p->value;

		if( max_clock < clock ) max_clock = clock;
	}

	return max_clock;
}

static s32 _Record_Value_Change( EVELIST_STRUCT *evelist, s32 clock_start, s32 clock_end, u8 unit_no, u8 kind, s32 value )
{
	if( !evelist->_eves ) return 0;

	s32 max, min;
	switch( kind )
	{
		case EVENTKIND_NULL      : max =      0; min =   0; break;
		case EVENTKIND_ON        : max =    120; min = 120; break;
		case EVENTKIND_KEY       : max = 0xbfff; min =   0; break;
		case EVENTKIND_PAN_VOLUME: max =   0x80; min =   0; break;
		case EVENTKIND_PAN_TIME  : max =   0x80; min =   0; break;
		case EVENTKIND_VELOCITY  : max =   0x80; min =   0; break;
		case EVENTKIND_VOLUME    : max =   0x80; min =   0; break;
		default: max = 0; min = 0; break;
	}

	s32 count = 0;
	for( EVERECORD *p = evelist->_start; p; p = p->next )
	{
		if( p->unit_no == unit_no && p->kind == kind && p->clock >= clock_start && (clock_end == -1 || p->clock < clock_end) )
		{
			p->value += value;
			if( p->value < min ) p->value = min;
			if( p->value > max ) p->value = max;
			count++;
		}
	}

	return count;
}



////////////////////////////
// グローバル関数 //////////
////////////////////////////

b32  pxtnEvelist_Initialize( s32 event_num )
{
	if( event_num )
	{
		_Clear_All( &_evelist_main );
		if( !(_evelist_main._eves = (EVERECORD*)malloc( sizeof(EVERECORD) * event_num )) ) return _false;
		memset( _evelist_main._eves, 0, sizeof(EVERECORD) * event_num );
		_evelist_main._event_num = event_num;
	}
	return _true;
}
void pxtnEvelist_Release            (                                                                  ){        _Clear_All            ( &_evelist_main ); }
void pxtnEvelist_Reset              (                                                                  ){        _Clear                ( &_evelist_main ); }
void pxtnEvelist_Linear_Start       (                                                                  ){        _Clear_w_Linear       ( &_evelist_main ); }
void pxtnEvelist_x4x_Read_Start     (                                                                  ){        _Clear_w_Linear_x4xRec( &_evelist_main ); }
void pxtnEvelist_x4x_Read_NewKind   (                                                                  ){        _x4x_Read_NewKind     ( &_evelist_main ); }
void pxtnEvelist_Linear_End         ( b32 b_connect                                                    ){        _Linear_End           ( &_evelist_main, b_connect ); }
void pxtnEvelist_Record_Add         ( s32 clock,                      u8 unit_no, u8 kind, s32 value   ){        _Record_Add_i         ( &_evelist_main, clock,                  unit_no, kind, value ); }
void pxtnEvelist_Record_Add_f       ( s32 clock,                      u8 unit_no, u8 kind, f32 value_f ){        _Record_Add_i         ( &_evelist_main, clock,                  unit_no, kind, *( (s32*)(&value_f) ) ); }
void pxtnEvelist_Linear_Add         ( s32 clock,                      u8 unit_no, u8 kind, s32 value   ){        _Linear_Add_i         ( &_evelist_main, clock,                  unit_no, kind, value ); }
void pxtnEvelist_x4x_Read_Add       ( s32 clock,                      u8 unit_no, u8 kind, s32 value   ){        _x4x_Read_Add         ( &_evelist_main, clock,                  unit_no, kind, value ); }
s32  pxtnEvelist_Count_TotalEvent   (                                                                  ){ return _Get_Count            ( &_evelist_main                                               ); }
s32  pxtnEvelist_Count_Unit_Kind    (                                 u8 unit_no, u8 kind              ){ return _Get_Count            ( &_evelist_main,                         unit_no, kind        ); }
s32  pxtnEvelist_Get_MaxClock       (                                                                  ){ return _Get_Max_Clock        ( &_evelist_main                                               ); }
s32  pxtnEvelist_Record_Value_Change( s32 clock_start, s32 clock_end, u8 unit_no, u8 kind, s32 value   ){ return _Record_Value_Change  ( &_evelist_main, clock_start, clock_end, unit_no, kind, value ); }
b32  pxtnEvelist_Kind_IsTail        (                                             u8 kind              ){ return ( kind == EVENTKIND_ON || kind == EVENTKIND_PORTAMENT ); }
const EVERECORD *pxtnEvelist_Get_Records(){ return (_evelist_main._eves) ? _evelist_main._start : NULL; }

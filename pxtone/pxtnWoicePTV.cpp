#include "pxtnWoice.h"
#include "pxtnData.h"

//                           01234567
static const char *_code  = "PTVOICE-";
static u32         _ver_0 =  20050826 ; // -v.0.2.3.x (?)
static u32         _ver_1 =  20051101 ; // support coodinate
static u32         _ver_2 =  20060111 ; // support no-envelope


////////////////////////
// privates..
////////////////////////

static b32 _Write_Wave( FILE *fp, const ptvUNIT *p_vc, s32 *p_total )
{
	b32 b_ret = _false;
	s32 num, i, size;
	s8  sc = 0;
	u8  uc = 0;

	if( !ddv_Variable_Write( p_vc->type, fp, p_total ) ) goto term;

	switch( p_vc->type )
	{
	// Coodinate (3)
	case VOICETYPE_Coodinate:

		if( !ddv_Variable_Write( p_vc->wave.num , fp, p_total ) ) goto term;
		if( !ddv_Variable_Write( p_vc->wave.reso, fp, p_total ) ) goto term;
		num = p_vc->wave.num;
		for( i = 0; i < num; i++ )
		{
			uc = (u8)p_vc->wave.points[ i ].x; if( fwrite( &uc, 1, 1, fp ) != 1 ) goto term; (*p_total)++;
			sc = (s8)p_vc->wave.points[ i ].y; if( fwrite( &sc, 1, 1, fp ) != 1 ) goto term; (*p_total)++;
		}
		break;

	// Overtone (2)
	case VOICETYPE_Overtone:

		if( !ddv_Variable_Write( p_vc->wave.num, fp, p_total ) ) goto term;
		num = p_vc->wave.num;
		for( i = 0; i < num; i++ )
		{
			if( !ddv_Variable_Write( p_vc->wave.points[ i ].x, fp, p_total ) ) goto term;
			if( !ddv_Variable_Write( p_vc->wave.points[ i ].y, fp, p_total ) ) goto term;
		}
		break;

	// sampling (7)
	case VOICETYPE_Sampling:
		if( !ddv_Variable_Write( p_vc->p_pcm->_ch      , fp, p_total ) ) goto term;
		if( !ddv_Variable_Write( p_vc->p_pcm->_bps     , fp, p_total ) ) goto term;
		if( !ddv_Variable_Write( p_vc->p_pcm->_sps     , fp, p_total ) ) goto term;
		if( !ddv_Variable_Write( p_vc->p_pcm->_smp_head, fp, p_total ) ) goto term;
		if( !ddv_Variable_Write( p_vc->p_pcm->_smp_body, fp, p_total ) ) goto term;
		if( !ddv_Variable_Write( p_vc->p_pcm->_smp_tail, fp, p_total ) ) goto term;

		size = ( p_vc->p_pcm->_smp_head + p_vc->p_pcm->_smp_body + p_vc->p_pcm->_smp_tail ) *
				 p_vc->p_pcm->_ch       * p_vc->p_pcm->_bps      / 8;

		if( fwrite( p_vc->p_pcm->_p_smp, 1, size, fp ) != size ) goto term;
		*p_total += size;
		break;
			
		case VOICETYPE_OggVorbis: goto term; // not support.
	}

	b_ret = _true;
term:

	return b_ret;
}

static b32 _Write_Envelope( FILE *fp, const ptvUNIT *p_vc, s32 *p_total )
{
	b32 b_ret = _false;

	// envelope. (5)
	if( !ddv_Variable_Write( p_vc->envelope.fps     , fp, p_total ) ) goto term;
	if( !ddv_Variable_Write( p_vc->envelope.head_num, fp, p_total ) ) goto term;
	if( !ddv_Variable_Write( p_vc->envelope.body_num, fp, p_total ) ) goto term;
	if( !ddv_Variable_Write( p_vc->envelope.tail_num, fp, p_total ) ) goto term;

	s32 num = p_vc->envelope.head_num + p_vc->envelope.body_num + p_vc->envelope.tail_num;
	for( s32 i = 0; i < num; i++ )
	{
		if( !ddv_Variable_Write( p_vc->envelope.points[ i ].x, fp, p_total ) ) goto term;
		if( !ddv_Variable_Write( p_vc->envelope.points[ i ].y, fp, p_total ) ) goto term;
	}

	b_ret = _true;
term:

	return b_ret;
}



static b32 _Read_Wave( FILE *fp, ptvUNIT *p_vc )
{
	s32 num;
	s8  sc;
	u8  uc;

	if( !ddv_Variable_Read( (s32*)&p_vc->type, fp ) ) return _false;

	switch( p_vc->type )
	{
	// coodinate (3)
	case VOICETYPE_Coodinate:
		if( !ddv_Variable_Read( &p_vc->wave.num , fp ) ) return _false;
		if( !ddv_Variable_Read( &p_vc->wave.reso, fp ) ) return _false;
		num = p_vc->wave.num;

		if( !(p_vc->wave.points = (pxPOINT*)malloc( sizeof(pxPOINT) * num )) ) return _false;
		memset( p_vc->wave.points, 0, sizeof(pxPOINT) * num );
		for( s32 i = 0; i < num; i++ )
		{
			if( !ddv_Read( &uc, 1, 1, fp ) ) return _false; p_vc->wave.points[ i ].x = uc;
			if( !ddv_Read( &sc, 1, 1, fp ) ) return _false; p_vc->wave.points[ i ].y = sc;
		}
		num = p_vc->wave.num;
		break;
	// overtone (2)
	case VOICETYPE_Overtone:

		if( !ddv_Variable_Read( &p_vc->wave.num, fp ) ) return _false;
		num = p_vc->wave.num;

		if( !(p_vc->wave.points = (pxPOINT*)malloc( sizeof(pxPOINT) * num )) ) return _false;
		memset( p_vc->wave.points, 0, sizeof(pxPOINT) * num );
		for( s32 i = 0; i < num; i++ )
		{
			if( !ddv_Variable_Read( &p_vc->wave.points[ i ].x, fp ) ) return _false;
			if( !ddv_Variable_Read( &p_vc->wave.points[ i ].y, fp ) ) return _false;
		}
		break;

	// p_vc->sampring. (7)
	case VOICETYPE_Sampling: return _false; // un-support

		//if( !ddv_Variable_Read( &p_vc->p_pcm->_ch      , fp ) ) goto term;
		//if( !ddv_Variable_Read( &p_vc->p_pcm->_bps     , fp ) ) goto term;
		//if( !ddv_Variable_Read( &p_vc->p_pcm->_sps     , fp ) ) goto term;
		//if( !ddv_Variable_Read( &p_vc->p_pcm->_smp_head, fp ) ) goto term;
		//if( !ddv_Variable_Read( &p_vc->p_pcm->_smp_body, fp ) ) goto term;
		//if( !ddv_Variable_Read( &p_vc->p_pcm->_smp_tail, fp ) ) goto term;
		//size = ( p_vc->p_pcm->_smp_head + p_vc->p_pcm->_smp_body + p_vc->p_pcm->_smp_tail ) * p_vc->p_pcm->_ch * p_vc->p_pcm->_bps / 8;
		//if( !pxMem_zero_alloc( (void**)&p_vc->p_pcm->_p_smp,    size )     ) goto term;
		//if( !ddv_Read_File(             p_vc->p_pcm->_p_smp, 1, size, fp ) ) goto term;
		//break;

	default: return _false; // un-support
	}

	return _true;
}

static b32 _Read_Envelope( FILE *fp, ptvUNIT *p_vc )
{
	b32 b_ret = _false;
	s32 num, i;

	//p_vc->envelope. (5)
	if( !ddv_Variable_Read( &p_vc->envelope.fps     , fp ) ) goto term;
	if( !ddv_Variable_Read( &p_vc->envelope.head_num, fp ) ) goto term;
	if( !ddv_Variable_Read( &p_vc->envelope.body_num, fp ) ) goto term;
	if( !ddv_Variable_Read( &p_vc->envelope.tail_num, fp ) ) goto term;
	if( p_vc->envelope.body_num                            ) goto term;
	if( p_vc->envelope.tail_num != 1                       ) goto term;

	num = p_vc->envelope.head_num + p_vc->envelope.body_num + p_vc->envelope.tail_num;
	if( !(p_vc->envelope.points = (pxPOINT*)malloc( sizeof(pxPOINT) * num )) ) goto term;
	memset( p_vc->envelope.points, 0, sizeof(pxPOINT) * num );
	for( i = 0; i < num; i++ )
	{
		if( !ddv_Variable_Read( &p_vc->envelope.points[ i ].x, fp ) ) goto term;
		if( !ddv_Variable_Read( &p_vc->envelope.points[ i ].y, fp ) ) goto term;
	}

	b_ret = _true;
term:
	if( !b_ret && p_vc->envelope.points ){ free( p_vc->envelope.points ); p_vc->envelope.points = NULL; }

	return b_ret;
}

static u32 _Wave_Size( const ptvUNIT *p_vc )
{
	s32 buf_size;
	u32 size = 0;
	size += ddv_Variable_CheckSize( p_vc->type );
	size += ddv_Variable_CheckSize( p_vc->wave.num );

	switch( p_vc->type )
	{
		case VOICETYPE_Coodinate:
			size += ddv_Variable_CheckSize( p_vc->wave.reso );
			for( s32 i = 0; i < p_vc->wave.num; i++ )
			{
				size += sizeof(u8);
				size += sizeof(s8);
			}
			break;

		case VOICETYPE_Overtone:

			for( s32 i = 0; i < p_vc->wave.num; i++ )
			{
				size += sizeof(u8);
				size += sizeof(s8);
			}
			break;

		case VOICETYPE_Sampling:
			size += ddv_Variable_CheckSize( p_vc->p_pcm->_ch       );
			size += ddv_Variable_CheckSize( p_vc->p_pcm->_bps      );
			size += ddv_Variable_CheckSize( p_vc->p_pcm->_sps      );
			size += ddv_Variable_CheckSize( p_vc->p_pcm->_smp_head );
			size += ddv_Variable_CheckSize( p_vc->p_pcm->_smp_body );
			size += ddv_Variable_CheckSize( p_vc->p_pcm->_smp_tail );
			buf_size = ( p_vc->p_pcm->_smp_head + p_vc->p_pcm->_smp_body + p_vc->p_pcm->_smp_tail ) *
						 p_vc->p_pcm->_ch       * p_vc->p_pcm->_bps      / 8;
			size += ddv_Variable_CheckSize( buf_size );
			break;

		case VOICETYPE_OggVorbis: break; // not support.
	}

	return size;
}
static u32 _Envelope_Size( const ptvUNIT *p_vc )
{
	u32 size = 0;

	size += ddv_Variable_CheckSize( p_vc->envelope.fps      );
	size += ddv_Variable_CheckSize( p_vc->envelope.head_num );
	size += ddv_Variable_CheckSize( p_vc->envelope.body_num );
	size += ddv_Variable_CheckSize( p_vc->envelope.tail_num );

	s32 num = p_vc->envelope.head_num + p_vc->envelope.body_num + p_vc->envelope.tail_num;
	for( s32 i = 0; i < num; i++ )
	{
		size += ddv_Variable_CheckSize( p_vc->envelope.points[ i ].x );
		size += ddv_Variable_CheckSize( p_vc->envelope.points[ i ].y );
	}

	return size;
}
static void _Create_Envelope( ptvUNIT *p_vc )
{
	p_vc->data_flags |= PTV_DATAFLAG_ENVELOPE;
	p_vc->envelope.fps      = 100;
	p_vc->envelope.head_num = 1;
	p_vc->envelope.body_num = 0;
	p_vc->envelope.tail_num = 1;

	s32 num = p_vc->envelope.head_num + p_vc->envelope.body_num + p_vc->envelope.tail_num;
	if( !(p_vc->envelope.points = (pxPOINT*)malloc( sizeof(pxPOINT) * num )) ) return;
	memset( p_vc->envelope.points, 0, sizeof(pxPOINT) * num );

	p_vc->envelope.points[ 0 ].y = 128;
	p_vc->envelope.points[ 1 ].x = 1;
	p_vc->envelope.points[ 1 ].y = 1;
}
static b32 _Convert_Coordinate_to_Overtone( ptvUNIT *p_vc, const char *name, s32 v )
{
	const s32 AMP_NUM = p_vc->wave.reso, TONE_NUM = 31;
	const f32 PI = 3.14159265358979323846f;
	f32 *samples = new f32[ AMP_NUM ];
	s32 p = 0;

	// Samples the Coordinate points
    for( s32 i = 0; i < AMP_NUM; i++ )
    {
		pxPOINT a, b;
		f32 t = 0;
        while( p + 1 < p_vc->wave.num && p_vc->wave.points[ p + 1 ].x <= i ) p++;

        a = p_vc->wave.points[ p ];
        b = p_vc->wave.points[ (p + 1) % p_vc->wave.num ];

		// wraps around
        if( b.x <= a.x ) b.x += AMP_NUM; t  = (f32)( i   - a.x );
        if( i   <  a.x ) t   += AMP_NUM; t /= (f32)( b.x - a.x );

        samples[ i ] = ( a.y + t * (b.y - a.y) ) / 128.0f;
    }

	pxPOINT *newPoints = NULL;
	if( !(newPoints = (pxPOINT*)malloc( sizeof(pxPOINT) * TONE_NUM )) ){ delete[] samples; return _false; }
	memset( newPoints, 0, sizeof(pxPOINT) * TONE_NUM );

	// Fourier conversion
	for( s32 k = 1; k <= TONE_NUM; k++ )
	{
		f32 re = 0, im = 0;

		for( s32 i = 0; i < AMP_NUM; i++ )
		{
			f32 angle = 2 * PI * k * i / AMP_NUM;

			re += samples[ i ] * cos( angle );
			im -= samples[ i ] * sin( angle );
		}
		re *= 2.0 / AMP_NUM;
		im *= 2.0 / AMP_NUM;

		newPoints[ k - 1 ].x = k;
		newPoints[ k - 1 ].y = (s32)round( sqrt( re * re + im * im ) * k * 127.0 );

		// Caps the hamonics
		if( newPoints[ k - 1 ].y < -128 ) newPoints[ k - 1 ].y = -128;
		if( newPoints[ k - 1 ].y >  128 ) newPoints[ k - 1 ].y =  128;
	}

	delete[] samples;
	if( p_vc->wave.points ) free( p_vc->wave.points );
	p_vc->wave.points = newPoints;
	p_vc->wave.num    = TONE_NUM;
	p_vc->type        = VOICETYPE_Overtone;
	printf( "\n* converted ptVoice [%s-%s] wave from \'Coordinate\' to \'Oscillator\'", name, v ? "B" : "A" );

	return _true;
}



////////////////////////
// publics..
////////////////////////

b32 pxtnWoicePTV_Write( FILE *fp, s32 *p_total, WOICE_STRUCT *p_voice, s32 ver )
{
	if( !fp || !p_voice ) return _false;

	b32      b_ret = _false;
	ptvUNIT *p_vc  = NULL;
	u32      work  =    0;
	s32      v     =    0;
	s32      total =    0;

	if( fwrite( _code  ,     1, 8, fp    ) != 8 ) goto term;
	if( fwrite( ( ver == 2 ? &_ver_0 : ver == 3 ? &_ver_1 : &_ver_2 ), 4, 1, fp ) != 1 ) goto term;
	if( fwrite( &total ,     4, 1, fp    ) != 1 ) goto term;

	// p_ptv-> (5)
	if( ver < 6 ) // _FMTMODE_x3x
	{
		s32 basic_key = 0x4500;
		memcpy( &work, &basic_key, sizeof(s32) );
	}
	
	if( !ddv_Variable_Write( work, fp, &total ) ) goto term; // basic_key (no use)
	work = 0;
	if( !ddv_Variable_Write( work, fp, &total ) ) goto term;
	if( !ddv_Variable_Write( work, fp, &total ) ) goto term;
	if( !ddv_Variable_Write( p_voice->_voice_num, fp, &total ) ) goto term;

	for( v = 0; v < p_voice->_voice_num; v++ )
	{
		// p_ptvv-> (9)
		if( !(          p_vc = &p_voice->_voices[ v ]          ) ) goto term;
		if( !ddv_Variable_Write( p_vc->basic_key  , fp, &total ) ) goto term;
		if( !ddv_Variable_Write( p_vc->volume     , fp, &total ) ) goto term;
		if( !ddv_Variable_Write( p_vc->pan        , fp, &total ) ) goto term;
		memcpy( &work, &p_vc->tuning, 4                          );
		if( !ddv_Variable_Write( work             , fp, &total ) ) goto term;
		if( !ddv_Variable_Write( p_vc->voice_flags, fp, &total ) ) goto term;

		if( ver < 4 && // _FMTMODE_x2x_mid_PTV
			!(p_vc->data_flags & PTV_DATAFLAG_ENVELOPE) ) _Create_Envelope( p_vc );
		if( ver == 2 && p_vc->type == VOICETYPE_Coodinate ) // _FMTMODE_x1x_old_PTV
		{
			if( !_Convert_Coordinate_to_Overtone( p_vc, p_voice->_name, v ) ) goto term;
		}

		if( !ddv_Variable_Write( p_vc->data_flags , fp, &total ) ) goto term;

		if( p_vc->data_flags & PTV_DATAFLAG_WAVE     && !_Write_Wave    ( fp, p_vc, &total ) ) goto term;
		if( p_vc->data_flags & PTV_DATAFLAG_ENVELOPE && !_Write_Envelope( fp, p_vc, &total ) ) goto term;
		if( p_vc->envelope.points ) free( p_vc->envelope.points );
	}

	// total size
	if( fseek ( fp, -(total + 4), SEEK_CUR ) != 0 ) goto term;
	if( fwrite( &total, sizeof(s32), 1, fp ) != 1 ) goto term;
	if( fseek ( fp,  (total    ), SEEK_CUR ) != 0 ) goto term;

	if( p_total ) *p_total = 16 + total;
	b_ret  = _true;
term:
	
	return b_ret;
}

b32 pxtnWoicePTV_OpenWrite( const char *file_name, WOICE_STRUCT *p_voice )
{
	FILE *fp = NULL;
	if( !(fp = fopen( file_name, "wb" )) ) return _false;
	b32 b_ret = pxtnWoicePTV_Write( fp, NULL, p_voice, 8 ); // _FMTMODE_x5x_no_OGGv
	fclose( fp );

	return b_ret;
}

u32 pxtnWoicePTV_Size( const WOICE_STRUCT *p_voice )
{
	u32 size = 0;

	size += strlen( _code ); // 8
	size += ddv_Variable_CheckSize( _ver_2 ); // 4
	size += 4; // total
	size += ddv_Variable_CheckSize( p_voice->_x3x_basic_key ? p_voice->_x3x_basic_key : 0 );
	size += 2; // work1 + work2
	size += ddv_Variable_CheckSize( p_voice->_voice_num );

	u32 work = 0;
	for( s32 v = 0; v < p_voice->_voice_num; v++ )
	{
		ptvUNIT *p_vc = &p_voice->_voices[ v ];

		if( !p_vc ) break;
		size += ddv_Variable_CheckSize( p_vc->basic_key   );
		size += ddv_Variable_CheckSize( p_vc->volume      );
		size += ddv_Variable_CheckSize( p_vc->pan         );
		memcpy( &work, &p_vc->tuning, 4                   );
		size += ddv_Variable_CheckSize( work              );
		size += ddv_Variable_CheckSize( p_vc->voice_flags );
		size += ddv_Variable_CheckSize( p_vc->data_flags  );

		if( p_vc->data_flags & PTV_DATAFLAG_WAVE     ) size += _Wave_Size    ( p_vc );
		if( p_vc->data_flags & PTV_DATAFLAG_ENVELOPE ) size += _Envelope_Size( p_vc );
	}

	return size;
}

b32 pxtnWoicePTV_Read( FILE *fp, WOICE_STRUCT *p_voice, b32 *pbNew )
{
	if( !fp || !p_voice ) return _false;

	b32 b_ret = _false;
	s32 work1, work2;
	s32 unit_num    ;
	s32 total       ;
	u32 ver         ;
	ptvUNIT *p_vc   ;
	char code[ 8 ];

	if( !ddv_Read(  code ,     1, 8,       fp            ) ) goto term;
	if( !ddv_Read( &ver  ,     4, 1,       fp            ) ) goto term;
	if(  memcmp  (  code , _code, 8                      ) ) goto term;
	if( !ddv_Read( &total,     4, 1,       fp            ) ) goto term;
	if( ver > _ver_0 && ver > _ver_1 && ver > _ver_2 ){ *pbNew = _true; goto term; }

	// p_ptv-> (5)
	if( !ddv_Variable_Read( &p_voice->_x3x_basic_key, fp ) ) goto term;
	if( !ddv_Variable_Read( &work1                  , fp ) ) goto term;
	if( !ddv_Variable_Read( &work2                  , fp ) ) goto term;
	if(  work1 != 0 || work2 != 0         ){ *pbNew = _true; goto term; }
	if( !ddv_Variable_Read( &unit_num               , fp ) ) goto term;
	if( !pxtnWoice_Voice_Allocate( p_voice,     unit_num ) ) goto term;

	for( s32 v = 0; v < p_voice->_voice_num; v++ )
	{
		// p_ptvv-> (8)
		if( !(   p_vc = &p_voice->_voices[ v ]               ) ) goto term;
		if( !ddv_Variable_Read(       &p_vc->basic_key  , fp ) ) goto term;
		if( !ddv_Variable_Read(       &p_vc->volume     , fp ) ) goto term;
		if( !ddv_Variable_Read(       &p_vc->pan        , fp ) ) goto term;
		if( !ddv_Variable_Read(       &work1            , fp ) ) goto term;
		memcpy( &p_vc->tuning, &work1, 4                       );
		if( !ddv_Variable_Read( (s32*)&p_vc->voice_flags, fp ) ) goto term;
		if( !ddv_Variable_Read( (s32*)&p_vc->data_flags , fp ) ) goto term;

		// no support.
		if( p_vc->voice_flags & PTV_VOICEFLAG_UNCOVERED ){ *pbNew = _true; goto term; }
		if( p_vc->data_flags  & PTV_DATAFLAG_UNCOVERED  ){ *pbNew = _true; goto term; }
		if( p_vc->data_flags  & PTV_DATAFLAG_WAVE       ){ if( !_Read_Wave    ( fp, p_vc ) ) goto term; }
		if( p_vc->data_flags  & PTV_DATAFLAG_ENVELOPE   ){ if( !_Read_Envelope( fp, p_vc ) ) goto term; }
	}
	p_voice->_type = WOICE_PTV;

	b_ret = _true;
term:

	return b_ret;
}

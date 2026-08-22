#include "pxtnPulse_Noise.h"
#include "pxtnIO.h"


#define PTV_SMPSIZE              200 // adjusts sample size to tune voices correctly

#define PTV_DEFAULTBASICKEY   0x4500 // for 100 samples
#define PTV_SIZEPER_OCT        0xC00 // for each octave
#define PTV_TARGETKEY         ( PTV_SIZEPER_OCT * (PTV_SMPSIZE/100) - PTV_SIZEPER_OCT )
#define PTV_FINALKEY          ( PTV_DEFAULTBASICKEY - PTV_TARGETKEY )

////////////////////////////////////////
// Structs            //////////////////
////////////////////////////////////////

// 24byte =================
typedef struct
{
	u16  x3x_unit_no;
	u16  basic_key  ;
	u32  voice_flags;
	u16  ch         ;
	u16  bps        ;
	u32  sps        ;
	f32  tuning     ;
	u32  data_size  ;
}
_MATERIALSTRUCT_PCM;

// 24byte =================
typedef struct
{
	u16  x3x_unit_no;
	u16  rrr        ;
	f32  x3x_tuning ;
	s32  size       ;
}
_MATERIALSTRUCT_PTV;

// 16byte =================
typedef struct
{
	u16  x3x_unit_no;
	u16  basic_key  ;
	u32  voice_flags;
	f32  tuning     ;
	s32  rrr        ; // 0: -v.0.9.2.3
	                  // 1:  v.0.9.2.4-
}
_MATERIALSTRUCT_PTN;

#ifdef pxINCLUDE_OGGVORBIS
// 16byte =================
typedef struct
{
	u16  xxx        ; //ch;
	u16  basic_key  ;
	u32  voice_flags;
	f32  tuning     ;
}
_MATERIALSTRUCT_OGGV;
#endif



////////////////////////////////////////
// Write              //////////////////
////////////////////////////////////////

b32 pxtnIO_matePCM_Write( FILE *fp, WOICE_STRUCT *p_voice, s32 x3x_unit_no )
{
	const pcmFORMAT *p_pcm =  p_voice->_voices[ 0 ].p_pcm;
	ptvUNIT         *p_vc  = &p_voice->_voices[ 0 ];
	u32 buf_size = ( p_pcm->_smp_head + p_pcm->_smp_body + p_pcm->_smp_tail ) * p_pcm->_ch * p_pcm->_bps / 8;

	_MATERIALSTRUCT_PCM pcm = {0};
	pcm.x3x_unit_no = (u16)x3x_unit_no      ;
	pcm.basic_key   = (u16)p_vc->basic_key  ;
	pcm.voice_flags =      p_vc->voice_flags;
	pcm.ch          = (u16)p_pcm->_ch       ;
	pcm.bps         = (u16)p_pcm->_bps      ;
	pcm.sps         = (u32)p_pcm->_sps      ;
	pcm.tuning      =      p_vc->tuning     ;
	pcm.data_size   =      buf_size         ;

	u32 size = sizeof(_MATERIALSTRUCT_PCM) + buf_size;
	if( fwrite( &size        , sizeof(u32                ),        1, fp ) !=        1 ) return _false;
	if( fwrite( &pcm         , sizeof(_MATERIALSTRUCT_PCM),        1, fp ) !=        1 ) return _false;
	if( fwrite( p_pcm->_p_smp, sizeof(u8                 ), buf_size, fp ) != buf_size ) return _false;
	return _true;
}

b32 pxtnIO_matePTV_Write( FILE *fp, WOICE_STRUCT *p_voice, s32 ver, s32 x3x_unit_no )
{
	_MATERIALSTRUCT_PTV ptv = {0};

	// ptv -------------------------
	ptv.x3x_unit_no = (u16)x3x_unit_no;
	ptv.x3x_tuning  =                0;//1.0f;//p_w->tuning;
	ptv.size        =                0;
	if( ver < 6 ) ptv.x3x_tuning = ( p_voice->_x3x_tuning != 0 ? p_voice->_x3x_tuning : 1.0f );

	// pre write
	s32 size = 0;
	s32 head_size =    sizeof(_MATERIALSTRUCT_PTV) + sizeof(s32);
	if( fwrite( &size, sizeof(s32                ),    1, fp ) != 1 ) return _false;
	if( fwrite( &ptv , sizeof(_MATERIALSTRUCT_PTV),    1, fp ) != 1 ) return _false;
	if( !pxtnWoicePTV_Write( fp, &ptv.size, p_voice, ver )          ) return _false;
	if( fseek ( fp   , -( ptv.size + head_size )  , SEEK_CUR ) != 0 ) return _false;

	size = ptv.size +  sizeof(_MATERIALSTRUCT_PTV);
	if( fwrite( &size, sizeof(s32                ),    1, fp ) != 1 ) return _false;
	if( fwrite( &ptv , sizeof(_MATERIALSTRUCT_PTV),    1, fp ) != 1 ) return _false;
	if( fseek ( fp   ,    ptv.size                , SEEK_CUR ) != 0 ) return _false;
	return _true;
}

b32 pxtnIO_matePTN_Write( FILE *fp, WOICE_STRUCT *p_voice, b32 b_old, s32 x3x_unit_no )
{
	_MATERIALSTRUCT_PTN ptn = {0};

	// ptn -------------------------
	ptvUNIT *p_vc   = &p_voice->_voices[ 0 ];
	ptn.x3x_unit_no = (u16)x3x_unit_no      ;
	ptn.basic_key   = (u16)p_vc->basic_key  ;
	ptn.voice_flags =      p_vc->voice_flags;
	ptn.tuning      =      p_vc->tuning     ;
	ptn.rrr         =      ( b_old ? 0 : 1 );

	// pre write
	s32 size = 0;
	if( fwrite( &size, sizeof(s32                ), 1, fp ) != 1 ) return _false;
	if( fwrite( &ptn , sizeof(_MATERIALSTRUCT_PTN), 1, fp ) != 1 ) return _false;

	size += sizeof(_MATERIALSTRUCT_PTN);
	if( !pxtnNoise_Design_Write( fp, &size, p_vc->p_ptn, b_old, p_voice->_name ) ) return _false;
	if( fseek ( fp, -size -sizeof(s32), SEEK_CUR ) !=   0        ) return _false;
	if( fwrite(     &size, sizeof(s32),    1, fp ) !=   1        ) return _false;
	if( fseek ( fp,  size             , SEEK_CUR ) !=   0        ) return _false;
	return _true;
}

b32 pxtnIO_mateOGGV_Write( FILE *fp, WOICE_STRUCT *p_voice, s32 x3x_unit_no )
{
#ifdef pxINCLUDE_OGGVORBIS
	extern s32 (* ogg_size  )( oggvUNIT *p_pcm          );
	extern b32 (* ogg_write )( oggvUNIT *p_pcm, FILE *fp);
	if( !ogg_size || !ogg_write ) return _false;

	_MATERIALSTRUCT_OGGV mate = {0};

	// oggv ------------------------
	ptvUNIT *p_vc    = &p_voice->_voices[ 0 ];
	mate.basic_key   = (u16)p_vc->basic_key  ;
	mate.voice_flags =      p_vc->voice_flags;
	mate.tuning      =      p_vc->tuning     ;

	s32 size = sizeof(_MATERIALSTRUCT_OGGV) + ogg_size( p_vc->p_oggv );
	if( fwrite( &size, sizeof(s32                 ), 1, fp ) != 1 ) return _false;
	if( fwrite( &mate, sizeof(_MATERIALSTRUCT_OGGV), 1, fp ) != 1 ) return _false;
	if( !ogg_write( p_vc->p_oggv, fp )                            ) return _false;
	return _true;
#else
	return _false;
#endif
}



////////////////////////////////////////
// Convert            //////////////////
////////////////////////////////////////

b32 pxtnIO_matePTV_Convert_and_Write( FILE *fp, WOICE_STRUCT *p_voice, s32 x3x_unit_no )
{
	b32 b_ret = _false;
	ptvINSTANCE *p_vi = &p_voice->_voinsts[ 0 ];

	pxtnWoice_BuildPTV( p_voice, PTV_SMPSIZE, _DEFAULT_CH_NUM, _DEFAULT_SPS, _DEFAULT_BPS );
	u32 buf_size = ( p_vi->smp_head_w + p_vi->smp_body_w + p_vi->smp_tail_w ) * _DEFAULT_CH_NUM * _DEFAULT_BPS / 8;
	
	ptvUNIT   *p_vc = &p_voice->_voices[ 0 ];
	_MATERIALSTRUCT_PCM pcm = {0};
	pcm.x3x_unit_no = (u16)x3x_unit_no      ;
	pcm.basic_key   = (u16)PTV_FINALKEY     ;//p_vc->basic_key;//EVENTDEFAULT_BASICKEY;
	pcm.voice_flags =      p_vc->voice_flags;
	pcm.ch          =     _DEFAULT_CH_NUM   ;
	pcm.bps         =     _DEFAULT_BPS      ;
	pcm.sps         =     _DEFAULT_SPS      ;
	pcm.tuning      =      p_vc->tuning     ;
	pcm.data_size   =      buf_size         ;

	u32 size = sizeof(_MATERIALSTRUCT_PCM) + buf_size;
	if( fwrite( &size         , sizeof(u32                ),        1, fp ) !=        1 ) goto End;
	if( fwrite( &pcm          , sizeof(_MATERIALSTRUCT_PCM),        1, fp ) !=        1 ) goto End;
	if( fwrite(  p_vi->p_smp_w, sizeof(u8                 ), buf_size, fp ) != buf_size ) goto End;
	printf( "\n* converted ptVoice [%s] to PCM (%d -> %d bytes)",
		p_voice->_name, pxtnWoicePTV_Size( p_voice ), buf_size );

	b_ret = _true;
End:
	if( p_vi->p_smp_w ){ free( p_vi->p_smp_w ); p_vi->p_smp_w = NULL; }
	return b_ret;
}

b32 pxtnIO_matePTN_Convert_and_Write( FILE *fp, WOICE_STRUCT *p_voice, s32 x3x_unit_no )
{
	b32      b_ret = _false;
	u8      *p_smp =  NULL ;
	ptvUNIT *p_vc  = &p_voice->_voices[ 0 ];

	if( !pxtnNoise_Build(          &p_smp, p_vc->p_ptn, _DEFAULT_CH_NUM, _DEFAULT_SPS, _DEFAULT_BPS ) ) goto End;
	u32 buf_size = pxtnNoise_SamplingSize( p_vc->p_ptn, _DEFAULT_CH_NUM, _DEFAULT_SPS, _DEFAULT_BPS );

	_MATERIALSTRUCT_PCM pcm = {0};
	pcm.x3x_unit_no = (u16)x3x_unit_no      ;
	pcm.basic_key   = (u16)p_vc->basic_key  ;
	pcm.voice_flags =      p_vc->voice_flags;
	pcm.ch          =     _DEFAULT_CH_NUM   ;
	pcm.bps         =     _DEFAULT_BPS      ;
	pcm.sps         =     _DEFAULT_SPS      ;
	pcm.tuning      =      p_vc->tuning     ;
	pcm.data_size   =      buf_size         ;

	u32 size = sizeof(_MATERIALSTRUCT_PCM) + buf_size;
	if( fwrite( &size , sizeof(u32                ),        1, fp ) !=        1 ) goto End;
	if( fwrite( &pcm  , sizeof(_MATERIALSTRUCT_PCM),        1, fp ) !=        1 ) goto End;
	if( fwrite(  p_smp, sizeof(u8                 ), buf_size, fp ) != buf_size ) goto End;
	printf( "\n* converted ptNoise [%s] to PCM (%d -> %d bytes)",
		p_voice->_name, pxtnNoise_DesignSize( p_vc->p_ptn ), buf_size );

	b_ret = _true;
End:
	if( p_smp ){ free( p_smp ); p_smp = NULL; }
	return b_ret;
}

b32 pxtnIO_mateOGGV_Convert_and_Write( FILE *fp, WOICE_STRUCT *p_voice, s32 x3x_unit_no )
{
#ifdef pxINCLUDE_OGGVORBIS
	b32                 b_ret    = _false;
	pcmFORMAT           pcm_work =  { 0 };
	ptvUNIT            *p_vc     = &p_voice->_voices[ 0 ];

	extern b32 (* ogg_decode )( oggvUNIT *p_ogg, pcmFORMAT *p_pcm );
	if( !ogg_decode ) return _false;
	if( !ogg_decode( p_vc->p_oggv, &pcm_work ) ) goto End;
	u32 buf_size = ( pcm_work._smp_head + pcm_work._smp_body + pcm_work._smp_tail ) * pcm_work._ch * pcm_work._bps / 8;

	_MATERIALSTRUCT_PCM pcm = {0};
	pcm.x3x_unit_no = (u16)x3x_unit_no      ;
	pcm.basic_key   = (u16)p_vc->basic_key  ;
	pcm.voice_flags =      p_vc->voice_flags;
	pcm.ch          = (u16)pcm_work._ch     ;
	pcm.bps         = (u16)pcm_work._bps    ;
	pcm.sps         = (u32)pcm_work._sps    ;
	pcm.tuning      =      p_vc->tuning     ;
	pcm.data_size   =      buf_size         ;

	u32 size = sizeof(_MATERIALSTRUCT_PCM) + buf_size;
	if( fwrite( &size           , sizeof(u32                ),        1, fp ) !=        1 ) goto End;
	if( fwrite( &pcm            , sizeof(_MATERIALSTRUCT_PCM),        1, fp ) !=        1 ) goto End;
	if( fwrite(  pcm_work._p_smp, sizeof(u8                 ), buf_size, fp ) != buf_size ) goto End;
	printf( "\n* converted OGG [%s] to PCM (%d -> %d bytes)", p_voice->_name, p_vc->p_oggv->_size, buf_size );

	b_ret = _true;
End:
	if( pcm_work._p_smp ){ free( pcm_work._p_smp ); pcm_work._p_smp = NULL; }
	return b_ret;
#else
	return _false;
#endif
}



////////////////////////////////////////
// Read               //////////////////
////////////////////////////////////////

b32 pxtnIO_matePCM_Read( FILE *fp, b32 *pbNew )
{
	b32 b_ret = _false;
	_MATERIALSTRUCT_PCM  pcm = {0};
	WOICE_STRUCT        *p_w;

	u32 size;
	if( fread( &size, sizeof(u32                ), 1, fp ) != 1           ) return _false;
	if( fread( &pcm , sizeof(_MATERIALSTRUCT_PCM), 1, fp ) != 1           ) return _false;
	if( pcm.voice_flags & PTV_VOICEFLAG_UNCOVERED        ){ *pbNew = _true; return _false; }

	if( !(p_w = pxtnWoice_Create()) ) return _false;
	if( !pxtnWoice_Voice_Allocate( p_w, 1 ) ) goto End;
	
	ptvUNIT *p_vc = &p_w->_voices[ 0 ];
	pxtnWoice_Voice_Init( p_vc, VOICETYPE_Sampling );

	if( !pxtnPCM_Create( p_vc->p_pcm, pcm.ch, pcm.sps, pcm.bps, pcm.data_size / ( pcm.bps / 8 * pcm.ch ) ) ) goto End;
	if( fread( p_vc->p_pcm->_p_smp, sizeof(u8), pcm.data_size, fp ) != pcm.data_size ) goto End;
	
	p_w->_type          = WOICE_PCM      ;
	p_vc->voice_flags   = pcm.voice_flags;
	p_vc->basic_key     = pcm.basic_key  ;
	p_vc->tuning        = pcm.tuning     ;
	p_w->_x3x_basic_key = pcm.basic_key  ;
	p_w->_x3x_tuning    =               0;

	b_ret = _true;
End:
	if( !b_ret ) pxtnWoice_Remove( p_w->_voice_num );

	return b_ret;
}

b32 pxtnIO_matePTV_Read( FILE *fp, b32 *pbNew )
{
	b32 b_ret = _false;
	_MATERIALSTRUCT_PTV  ptv = {0};
	WOICE_STRUCT        *p_w;

	u32 size;
	if( fread( &size, sizeof(u32                ), 1, fp ) != 1           ) return _false;
	if( fread( &ptv , sizeof(_MATERIALSTRUCT_PTV), 1, fp ) != 1           ) return _false;
	if( ptv.rrr != 0                                     ){ *pbNew = _true; return _false; }
	
	if( !(p_w = pxtnWoice_Create()) ) return _false;






	if( !pxtnWoicePTV_Read( fp, p_w, pbNew ) ) goto End;






	p_w->_x3x_tuning    = (ptv.x3x_tuning != 1.0) ? ptv.x3x_tuning : 0;

	b_ret = _true;
End:
	if( !b_ret ) pxtnWoice_Remove( p_w->_voice_num );

	return b_ret;
}

b32 pxtnIO_matePTN_Read( FILE *fp, b32 *pbNew )
{
	b32 b_ret = _false;
	_MATERIALSTRUCT_PTN  ptn = {0};
	WOICE_STRUCT        *p_w;

	u32 size;
	if( fread( &size, sizeof(u32                ), 1, fp ) != 1           ) return _false;
	if( fread( &ptn , sizeof(_MATERIALSTRUCT_PTN), 1, fp ) != 1           ) return _false;
	if( ptn.rrr != 1 && ptn.rrr != 0                     ){ *pbNew = _true; return _false; }
	
	if( !(p_w = pxtnWoice_Create()) ) return _false;
	if( !pxtnWoice_Voice_Allocate( p_w, 1 ) ) goto End;
	
	ptvUNIT *p_vc = &p_w->_voices[ 0 ];
	pxtnWoice_Voice_Init( p_vc, VOICETYPE_Noise );


	if( !pxtnNoise_Design_Read( fp, p_vc->p_ptn, pbNew ) ) goto End;

	p_w->_type          = WOICE_PTN      ;
	p_vc->voice_flags   = ptn.voice_flags;
	p_vc->basic_key     = ptn.basic_key  ;
	p_vc->tuning        = ptn.tuning     ;
	p_w->_x3x_basic_key = ptn.basic_key  ;
	p_w->_x3x_tuning    =               0;

	b_ret = _true;
End:
	if( !b_ret ) pxtnWoice_Remove( p_w->_voice_num );

	return b_ret;
}

b32 pxtnIO_mateOGGV_Read( FILE *fp, b32 *pbNew )
{
#ifdef pxINCLUDE_OGGVORBIS
	b32 b_ret = _false;
	_MATERIALSTRUCT_OGGV mate = {0};
	WOICE_STRUCT        *p_w;

	u32 size;
	if( fread( &size, sizeof(u32                 ), 1, fp ) != 1           ) return _false;
	if( fread( &mate, sizeof(_MATERIALSTRUCT_OGGV), 1, fp ) != 1           ) return _false;
	if( mate.voice_flags & PTV_VOICEFLAG_UNCOVERED        ){ *pbNew = _true; return _false; }
	
	if( !(p_w = pxtnWoice_Create()) ) return _false;
	if( !pxtnWoice_Voice_Allocate( p_w, 1 ) ) goto End;
	
	ptvUNIT *p_vc = &p_w->_voices[ 0 ];
	pxtnWoice_Voice_Init( p_vc, VOICETYPE_OggVorbis );

	extern oggvUNIT *(* ogg_read)(FILE *fp, oggvUNIT *p);
	if( !ogg_read || !ogg_read( fp, p_vc->p_oggv ) ) goto End;
	
	p_w->_type          = WOICE_OGGV      ;
	p_vc->voice_flags   = mate.voice_flags;
	p_vc->basic_key     = mate.basic_key  ;
	p_vc->tuning        = mate.tuning     ;
	p_w->_x3x_basic_key = mate.basic_key  ;
	p_w->_x3x_tuning    =                0;

	b_ret = _true;
End:
	if( !b_ret ) pxtnWoice_Remove( p_w->_voice_num );

	return b_ret;
#else
	return _false;
#endif
}

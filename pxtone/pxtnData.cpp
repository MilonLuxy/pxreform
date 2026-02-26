#include "pxtnData.h"
#include <shlwapi.h>


typedef struct
{
	b32   bFile;
	FILE *fp;
	u8   *p;
	s32   offset;
	s32   size;
}
DDV;

#ifdef pxINCLUDE_PT4i
#include "pxtnWoice.h"

static b32 _Read_Resource( const char *name, const char *type, DDV *p_read )
{
	HRSRC   hResource;
	HGLOBAL hGlobal;
	if( !(hResource    = FindResource  ( NULL, name, type )) ) return _false;
	if( !(p_read->size = SizeofResource( NULL, hResource  )) ) return _false;
	if( !(hGlobal      = LoadResource  ( NULL, hResource  )) ) return _false;
	if( !(p_read->p    = (u8*)LockResource(    hGlobal    )) ) return _false;
	return _true;
}
static b32 _Voice_Load_PTV( const char *name, const char *type )
{
	b32 b_ret = _false;
	WOICE_STRUCT *p_w = NULL;

	DDV read = {};
	if( !_Read_Resource( name, type, &read ) ) goto End;
	if( !( p_w = pxtnWoice_Create()        ) ) goto End;



	if( !pxtnWoicePTV_Read( (FILE*)&read, p_w, NULL ) ) goto End;

	b_ret = _true;
End:
	if( !b_ret && p_w ) pxtnWoice_Remove( p_w->_voice_num );
	if( read.p ) read.p = NULL;

	return b_ret;
}
static b32 _Voice_Load_PTN( const char *name, const char *type )
{
	b32 b_ret = _false;
	WOICE_STRUCT *p_w = NULL;

	DDV read = {};
	if( !_Read_Resource( name, type, &read ) ) goto End;
	if( !( p_w = pxtnWoice_Create()        ) ) goto End;
	if( !pxtnWoice_Voice_Allocate( p_w,  1 ) ) goto End;

	pxtnWoice_Voice_Init( &p_w->_voices[ 0 ], VOICETYPE_Noise ); p_w->_type = WOICE_PTN;
	if( !pxtnNoise_Design_Read( (FILE*)&read, p_w->_voices[ 0 ].p_ptn, NULL ) ) goto End;

	b_ret = _true;
End:
	if( !b_ret && p_w ) pxtnWoice_Remove( p_w->_voice_num );
	if( read.p ) read.p = NULL;

	return b_ret;
}

b32 pxtnPT4i_LoadWoices()
{
	const char *type = "PTI";
	if( !_Voice_Load_PTV( "PTV_TRIA784", type ) ) return _false;
	if( !_Voice_Load_PTV( "PTV_TRIA784", type ) ) return _false;
	if( !_Voice_Load_PTV( "PTV_SAW784" , type ) ) return _false;
	if( !_Voice_Load_PTV( "PTV_RECT784", type ) ) return _false;
	if( !_Voice_Load_PTN( "PTN_HATC"   , type ) ) return _false;
	if( !_Voice_Load_PTN( "PTN_BD6"    , type ) ) return _false;
	return _true;
}
#endif

// fread();
static b32 ddv_Read( void *p, s32 size, s32 num, FILE *fp ){ return ( fread( p, size, num, fp ) == num ); }
b32 ddv_Read( void *p, s32 size, s32 num, void *p_read )
{
	DDV *read = (DDV*)p_read;
	if( read->bFile ) return ddv_Read( p, size, num, (FILE*)p_read );

	for( s32 i = 0; i < num; i++ )
	{
		if( read->offset + size > read->size ) return _false;
		memcpy( &((s8*)p)[ i ], &read->p[ read->offset ], size );
		read->offset += size;
	}
	return _true;
}


// 可変長の長さを取得する
s32 ddv_Variable_CheckSize( s32 value )
{
	u32 us;

	us = (u32)value;
	// 1byte(7bit)
	if( us <        0x80 ) return 1;
	// 2byte(14bit)
	if( us <      0x4000 ) return 2;
	// 3byte(21bit)
	if( us <    0x200000 ) return 3;
	// 4byte(28bit)
	if( us <  0x10000000 ) return 4;
	// 5byte(35bit)
//	if( value < 0x800000000 ) return 5;
	if( us <= 0xffffffff ) return 5;

	return 6;
}



// 可変長書き込み（unsigned long までを保証）
s32 ddv_Variable_Write( s32 value, FILE *fp, s32 *p_add )
{
	u8 a[5];
	u8 b[5];
	u32 us;

	us = (u32)value;
	
	a[ 0 ] = *( (u8 *)(&us) + 0 );
	a[ 1 ] = *( (u8 *)(&us) + 1 );
	a[ 2 ] = *( (u8 *)(&us) + 2 );
	a[ 3 ] = *( (u8 *)(&us) + 3 );
	a[ 4 ] = 0;

	// 1byte(7bit)
	if( us < 0x80 ){
		if( fwrite( &a[0], 1, 1, fp ) != 1 ) return _false;
		if( p_add ) *p_add += 1;
		return _true;
	}

	// 2byte(14bit)
	if( us < 0x4000 ){
		b[0] =             ((a[0]<<0)&0x7F) | 0x80;
		b[1] = (a[0]>>7) | ((a[1]<<1)&0x7F);
		if( fwrite( b, 1, 2, fp )     != 2 ) return _false;
		if( p_add ) *p_add += 2;
		return _true;
	}

	// 3byte(21bit)
	if( us < 0x200000 ){
		b[0] =             ((a[0]<<0)&0x7F) | 0x80;
		b[1] = (a[0]>>7) | ((a[1]<<1)&0x7F) | 0x80;
		b[2] = (a[1]>>6) | ((a[2]<<2)&0x7F);
		if( fwrite( b, 1, 3, fp )     != 3 ) return _false;
		if( p_add ) *p_add += 3;
		return _true;
	}

	// 4byte(28bit)
	if( us < 0x10000000 ){
		b[0] =             ((a[0]<<0)&0x7F) | 0x80;
		b[1] = (a[0]>>7) | ((a[1]<<1)&0x7F) | 0x80;
		b[2] = (a[1]>>6) | ((a[2]<<2)&0x7F) | 0x80;
		b[3] = (a[2]>>5) | ((a[3]<<3)&0x7F);
		if( fwrite( b, 1, 4, fp )     != 4 ) return _false;
		if( p_add ) *p_add += 4;
		return _true;
	}

	// 5byte(35bit)
//	if( value < 0x800000000 ){
	if( us <= 0xffffffff ){

		b[0] =             ((a[0]<<0)&0x7F) | 0x80;
		b[1] = (a[0]>>7) | ((a[1]<<1)&0x7F) | 0x80;
		b[2] = (a[1]>>6) | ((a[2]<<2)&0x7F) | 0x80;
		b[3] = (a[2]>>5) | ((a[3]<<3)&0x7F) | 0x80;
		b[4] = (a[3]>>4) | ((a[4]<<4)&0x7F);
		if( fwrite( b, 1, 5, fp )     != 5 ) return _false;
		if( p_add ) *p_add += 5;
		return _true;
	}

	return _false;
}


// 可変長読み込み（unsigned long までを保証）
b32 ddv_Variable_Read( s32 *pValue, void *p_read )
{
	s32 i;
	u8 a[5];
	u8 b[5];

	b[0] = b[1] = b[2] = b[3] = b[4] = 0;

	for( i = 0; i < 5; i++ ){
		if( ddv_Read( &a[i], 1, 1, (DDV*)p_read ) != 1 ) return _false;
		if( !(a[i] & 0x80) ) break;
	}
	switch( i ){
	case 0:
		b[0]    =  (a[0]&0x7F)>>0;
		break;
	case 1:
		b[0]    = ((a[0]&0x7F)>>0) | (a[1]<<7);
		b[1]    =  (a[1]&0x7F)>>1;
		break;
	case 2:
		b[0]    = ((a[0]&0x7F)>>0) | (a[1]<<7);
		b[1]    = ((a[1]&0x7F)>>1) | (a[2]<<6);
		b[2]    =  (a[2]&0x7F)>>2;
		break;
	case 3:
		b[0]    = ((a[0]&0x7F)>>0) | (a[1]<<7);
		b[1]    = ((a[1]&0x7F)>>1) | (a[2]<<6);
		b[2]    = ((a[2]&0x7F)>>2) | (a[3]<<5);
		b[3]    =  (a[3]&0x7F)>>3;
		break;
	case 4:
		b[0]    = ((a[0]&0x7F)>>0) | (a[1]<<7);
		b[1]    = ((a[1]&0x7F)>>1) | (a[2]<<6);
		b[2]    = ((a[2]&0x7F)>>2) | (a[3]<<5);
		b[3]    = ((a[3]&0x7F)>>3) | (a[4]<<4);
		b[4]    =  (a[4]&0x7F)>>4;
		break;
	case 5:
		return _false;
	}

	*pValue = *((s32 *)b);

	return _true;
	
}

b32 ddv_Variable_Read( u16 *p, FILE *fp )
{
	s32 l;
	if( !ddv_Variable_Read( &l, fp ) ) return _false;
	if( l >= 0x10000 ) return _false;
	*p = (u16)l;
	return _true;
}

b32 ddv_Variable_Read( s16 *p, FILE *fp )
{
	s32 l;
	if( !ddv_Variable_Read( &l, fp ) ) return _false;
	if( l >= 0x8000 ) return _false;
	*p = (s16)l;
	return _true;
}

b32 ddv_Variable_Read( s8  *p, FILE *fp )
{
	s32 l;
	if( !ddv_Variable_Read( &l, fp ) ) return _false;
	if( l >= 0x80 ) return _false;
	*p = (s8)l;
	return _true;
}

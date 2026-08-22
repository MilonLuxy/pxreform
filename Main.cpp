//
// Created by Milon Luxy 26/02/17.
// Mew~
//
#include "pxtone/pxtone.h"

#include <stdio.h>
#include <shlwapi.h>
#pragma comment( lib,"shlwapi" )

char g_dir_res[ MAX_PATH ];

static void _Backspace( HANDLE hOut )
{
	CONSOLE_SCREEN_BUFFER_INFO csbi;
	GetConsoleScreenBufferInfo( hOut, &csbi );

	COORD pos = { csbi.dwCursorPosition.X, csbi.dwCursorPosition.Y };
	if( pos.X == 0 ){ pos.Y--; pos.X = csbi.dwSize.X - 1; }
	else              pos.X--;

	SetConsoleCursorPosition( hOut, pos );
	DWORD dummy; WriteConsole( hOut, " ", 1, &dummy, NULL );
	SetConsoleCursorPosition( hOut, pos );
}

static void _Procedure( char *pCmd )
{
	// Main variables
	HANDLE hInput  = GetStdHandle( STD_INPUT_HANDLE );
	HANDLE hOutput = GetStdHandle( STD_OUTPUT_HANDLE );
	INPUT_RECORD rec;
	DWORD read;
	char path[ MAX_PATH ], mode, input[ MAX_PATH ] = {0}, str[ 64 ];
	int  char_num = sizeof( input ) - 1; // controls amount of characters in a prompt
	BOOL bNext    = FALSE; // false: file path | true: mode selection


	// Intro message
	printf( "*** PxReform - by Milon Luxy ***\n\n"
			"Type a path, or drag & drop a PTCOP, PTTUNE or PTI file, then press Enter:\n>" );

	if( strlen( pCmd ) )
	{
		strcpy( input, &pCmd[ 1 ] );
		input[ strlen( input ) - 1 ] = '\0';
		printf( input );
		goto Next;
	}


	// Main Loop
ReadInput:
	while( 1 )
	{
		if( WaitForSingleObject( hInput, 50 ) == WAIT_OBJECT_0 )
		{
			ReadConsoleInput( hInput, &rec, 1, &read );
			if( rec.EventType == KEY_EVENT && rec.Event.KeyEvent.bKeyDown )
			{
				char c = rec.Event.KeyEvent.uChar.AsciiChar;

				// Proceeds to next part
				if( c == VK_ESCAPE ){ printf( "\n\nOperation cancelled!" ); goto End; }
				if( strlen( input ) && c == VK_RETURN ) break;

				// Skip control keys and quotes from drag & drop
				if( rec.Event.KeyEvent.wVirtualKeyCode == VK_SHIFT   ||
					rec.Event.KeyEvent.wVirtualKeyCode == VK_CONTROL ||
					rec.Event.KeyEvent.wVirtualKeyCode == VK_MENU    ||
					c == '\"' )
					continue;

				// Allows user to erase typos
				if( rec.Event.KeyEvent.wVirtualKeyCode == VK_BACK )
				{
					if( strlen( input ) > 0 )
					{
						input[ strlen( input ) - 1 ] = '\0';
						_Backspace( hOutput );
					}
					continue;
				}

				// Skips certain keys depending of the input mode
				if( bNext )
				{
					if(      rec.Event.KeyEvent.wVirtualKeyCode >= '0' && rec.Event.KeyEvent.wVirtualKeyCode <= '9' );
					else if( rec.Event.KeyEvent.wVirtualKeyCode >= VK_NUMPAD0 && rec.Event.KeyEvent.wVirtualKeyCode <= VK_NUMPAD9 );
					else     continue;
				}

				// Shows typed character
				if( isprint( c ) && strlen( input ) < char_num )
				{
					sprintf( input, "%s%c", input, c );
					printf( "%c", c );
				}
			}
		}
	}
	
Next:
	if( !bNext )
	{
		bNext = TRUE;
		if( PathIsFileSpec( input ) )
		{
			GetModuleFileName( NULL, path, sizeof(path) );
			PathRemoveFileSpec( path );
			strcat( path, "\\"  );
			strcat( path, input );
		}
		else strcpy( path, input );
		memset( input, 0, sizeof( input ) );
		char_num = 2;
		printf( "\n\nChoose what format to convert:\n"
		"[ 1]: x1x, only PCM ver -> v01NN (06/03/2005) | [ 7]: x5x, no OGGv ver -> v0891 (04/07/2008)\n"
		"[ 2]: x1x, OLD ptVoice  -> v0128 (08/26/2005) | [ 8]: x5x, OLD ptNoise -> v0923 (04/23/2012)\n"
		"[ 3]: x2x, MID ptVoice  -> v05NN (11/01/2005) | [ 9]: x5x, NEW ptNoise -> v09NN (present)   \n"
		"[ 4]: x2x, NEW ptVoice  -> v06NN (01/15/2006) | [10]: pti              -> v0915 (06/12/2011)\n"
		"[ 5]: x3x               -> v071N (09/30/2006) | [11]: pti, txt output  -> v0915             \n"
		"[ 6]: x4x               -> v0834 (10/20/2007)\n"
		"\n>" );
		goto ReadInput;
	}
	mode = atoi( input );

	// File-reading procedure
	BOOL b_tune = FALSE;
	if( !pxtone_Read( path, mode, &b_tune ) )
	{
		sprintf( str, "\n\n<< Error reading file: %s >>", pxtone_GetLastError() );
		printf( str );
		goto End;
	}

	// Sets a path for the converted file
	char file_name[ MAX_PATH ];
	strcpy( file_name, PathFindFileName( path ) );
	PathRemoveExtension( file_name );
	sprintf( path, "%s\\%s", g_dir_res, file_name );
	strcat( path, ( mode == 10 || mode == 11 ? ".pti" : b_tune ? ".pttune" : ".ptcop" ) );

	// Avoids overwriting input file
	if( PathFileExists( path ) )
	{
		char check[ MAX_PATH ];
		strcpy( check, path );

		int i = 0;
		while( PathFileExists( check ) )
		{
			sprintf( check, "%s\\%s_%02d%s", g_dir_res, file_name, i, PathFindExtension( path ) );
			
			if( i > 99 )
			{
				sprintf( str, "\n\n<< Error: failure creating file in path: %s >>", path );
				printf( str );
				goto End;
			}
			i++;
		}
		strcpy( path, check );
	}

	// File-writing procedure
	if( !pxtone_Write( path, mode ) ) sprintf( str, "\n\n<< Error converting file: %s >>", pxtone_GetLastError() );
	else							  strcpy ( str, "\n\n<< File converted successfully! >>" );
	printf( str );

End:
	// Waits for any key press
	printf( "\n\nPress any key to exit..." );
	while( 1 )
	{
		if( WaitForSingleObject( hInput, INFINITE ) == WAIT_OBJECT_0 )
		{
			ReadConsoleInput( hInput, &rec, 1, &read );
			if( rec.EventType == KEY_EVENT && rec.Event.KeyEvent.bKeyDown ) break;
		}
	}
}

int WINAPI WinMain( HINSTANCE hInst, HINSTANCE hPrev, LPSTR pCmd, int nCmd )
{
	// Sets the path for reading external files
	GetModuleFileName   ( NULL, g_dir_res, MAX_PATH );
	PathRemoveFileSpec  (       g_dir_res           );
	if( !PathIsDirectory(       g_dir_res ) ){ MessageBox( NULL, "Get module path", "Error", 0x30 ); return 1; }

	// Creates a console window
	AllocConsole();
	FILE *fp;
	if( freopen_s( &fp, "CONOUT$", "w", stdout ) != 0 || !fp ){ MessageBox( NULL, "Open CONOUT", "Error", 0x30 ); return 1; }
	SetConsoleTitle( "PxReform" );

	// Task procedure
	_Procedure( pCmd );

	// Closes console
	fclose( fp );
	FreeConsole();

    return 0;
}

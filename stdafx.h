// stdafx.h : include file for standard system include files,
//  or project specific include files that are used frequently, but
//      are changed infrequently
//

#pragma once

// Annex K を有効化（ヘッダーを読む前が重要）[1](https://www.atechtown.com/cannot-load-64-bit-plugin/)[5](https://www.youtube.com/watch?v=ZBF4y-jh3AA)
#define __STDC_WANT_LIB_EXT1__   1
#define __STDC_WANT_SECURE_LIB



#include <stddef.h>

// ついでに従来の要件ヘッダーも（あって損なし）
#include <wchar.h>
#include <string.h>
#include <memory.h>

// Change these values to use different versions
#define WINVER			0x0A00
#define _WIN32_WINNT	0x0A00
#define _WIN32_IE		0x0A00

#define DOCKABLE_LIGHTEXPLORER 0

#define SCINTILLA_USER					(WM_USER + 2000)
#define WM_DOOPEN						(SCINTILLA_USER + 8)
#define WM_PG_LAUNCH_SEARCHINFILESDLG	(SCINTILLA_USER + 1000)

#include <atlbase.h>
#include <atlapp.h>
#include <atlwin.h>

#include "utils.h"

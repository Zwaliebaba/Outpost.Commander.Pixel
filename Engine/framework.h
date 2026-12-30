#pragma once

// The one owner of the Windows macro family (AGENTS.md §4). Whoever needs <windows.h> includes this file.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#define NOMCX
#define NOSERVICE
#define NOHELP

#include <windows.h>

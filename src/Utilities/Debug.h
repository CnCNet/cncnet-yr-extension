#pragma once

class Debug
{
public:
	// Writes to the game's log with a [CnCNet-YR-Extension] prefix.
	static void __cdecl Log(const char* pFormat, ...);
};

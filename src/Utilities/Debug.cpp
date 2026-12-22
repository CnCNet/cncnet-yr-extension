#include "Debug.h"

#include <CnCNetYRExtension.version.h>

#include <cstdarg>
#include <cstdio>

void __cdecl Debug::Log(const char* pFormat, ...)
{
	char buffer[0x800];

	va_list args;
	va_start(args, pFormat);
	_vsnprintf_s(buffer, _TRUNCATE, pFormat, args);
	va_end(args);

	// The game's own logging function.
	const auto LogGame = reinterpret_cast<void(__cdecl*)(const char*, ...)>(0x4068E0);
	LogGame("[" PRODUCT_NAME "] %s", buffer);
}

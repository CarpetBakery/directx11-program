#include "content.h"

#include <windows.h>

bool Content::load_resource(int res, const void **data, unsigned long *size)
{
	HMODULE hmodule = GetModuleHandle(nullptr); // Load resource from this binary
	HRSRC hres = FindResource(hmodule, MAKEINTRESOURCE(res), RT_RCDATA);

	if (hres)
	{
		HGLOBAL hmem = LoadResource(hmodule, hres);
		*size = SizeofResource(hmodule, hres);
		*data = LockResource(hmem); // Points directly to resource memory
		return true;
	}

	return false;
}
#pragma once

#include "resource.h"

namespace Content
{
	// NOTE: ONLY loads RCDATA for now
	bool load_resource(int res, const void **data, unsigned long *size);
}
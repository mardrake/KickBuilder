// The Windows SDK header is spelled Windows.h in the VST3 moduleinfo tool,
// while mingw ships it as windows.h. This shim bridges the difference for the
// cross build.
#pragma once
#include <windows.h>
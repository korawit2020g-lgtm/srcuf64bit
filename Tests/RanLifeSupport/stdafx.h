#pragma once
// Only the standalone tests supply this include directory; production uses
// Lib_Client/stdafx.h and the existing project PCH, with identical planner code.
#if !defined(RAN_LIFE_STANDALONE)
#error RanLifeSupport is for standalone tests only.
#endif

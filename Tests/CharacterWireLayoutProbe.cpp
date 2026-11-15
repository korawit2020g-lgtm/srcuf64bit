// Compile-only probe. Uses native project headers; no live process or DB access.
#include "stdafx.h"
#include "GLCharData.h"
#include "GLContrlMsg.h"
int CharacterWireLayoutSize() { return sizeof(SDROP_CHAR); }
int CharacterDropPacketSize() { return sizeof(GLMSG::SNETDROP_PC); }
int CharacterViewPacketSize() { return sizeof(GLMSG::SNETPC_REQ_CHARINFO_FB); }

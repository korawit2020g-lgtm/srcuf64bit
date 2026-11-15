#pragma once
namespace AutoPotionRules
{
inline int QuickSlot( int tray, int localSlot )
{
	if ( tray < 0 || tray > 1 || localSlot < 0 || localSlot >= 3 ) return -1;
	return ( tray == 0 ? 0 : 6 ) + localSlot;
}
}

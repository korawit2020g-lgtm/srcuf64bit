#include "stdafx.h"
#include "GLSkillTiming.h"
#include "GLBotSystem/BotMacroLoop.h"
#include "AutoPotionRules.h"
#include "shlobj.h"
#include "SUBPATH.h"

#include "../Lib_Engine/GUInterface/Cursor.h"
//#include "DxCursor.h"
#include "DxInputDevice.h"
#include "editmeshs.h"
#include "DxMethods.h"
#include "DxViewPort.h"
#include "DxEffectMan.h"
#include "DxEnvironment.h"
#include "DxShadowMap.h"
#include "EditMeshs.h"
#include "GLogicData.h"
#include "GLItemMan.h"
#include "DxEffcharData.h"
#include "DxEffProj.h"
#include "GLGaeaServer.h"
#include "F6PotionRules.h"

#include "tlhelp32.h"
#include "winbase.h"

#include "Psapi.h"
#pragma comment( lib, "Psapi.lib" )

#include "../../Lib_ClientUI/Interface/GameTextControl.h"
#include "../../Lib_ClientUI/Interface/InnerInterface.h"
#include "../../Lib_ClientUI/Interface/UITextControl.h"
#include "../../Lib_ClientUI/Interface/QBoxButton.h"
#include "DxGlobalStage.h"
#include "GLGaeaClient.h"
#include "stl_Func.h"
#include "DxEffGroupPlayer.h"
#include "GLStrikeM.h"
#include "GLCrowData.h"
#include "GLPartyClient.h"
#include "GLMobSchedule.h"
#include "GLQUEST.h"
#include "GLQUESTMAN.h"
#include "GLFriendClient.h"
#include "GLFactEffect.h"

#include "RANPARAM.h"
#include "DxRenderStates.h"
#include "GLCharacter.h"
#include "DXInputString.h"
#include "../Lib_Engine/DxSound/BgmSound.h"
#include "GLTaxiStation.h"
#include "GLItemMixMan.h"


#include "../Lib_Engine/DxEffect/Single/DxEffExtra.h"

#include "../NpcTalk/NpcDialogue.h"
#include "../NpcTalk/NpcTalkControl.h"
#include "../NpcTalk/NpcTalk.h"

/*ABL system, Juver, 2017/06/02 */
#include "GLStrikeSelector.h"

/*game stats, Juver, 2017/06/21 */
#include "../../Lib_ClientUI/Interface/GameStats.h"

/*pvp tyranny, Juver, 2017/08/24 */
#include "GLPVPTyrannyClient.h" 

/*bike color , Juver, 2017/11/15 */
#include "GLBikeColorDef.h"

/*school wars, Juver, 2018/01/19 */
#include "GLPVPSchoolWarsClient.h" 

/*pvp capture the flag, Juver, 2018/01/31 */
#include "GLPVPCaptureTheFlagClient.h"
#include "GLPVPCaptureTheFlagDefine.h"

/*ufdev emperium 22-07-69*/
#include "./GLPVPEmperiumClient.h"

/*get process command, Juver, 2017/06/08 */
#include "GLProcessInfo.h"

// LG-7 AutoSystem
#include "../Lib_ClientUI/Interface/AutoSystemWindow/AutoSystemWindow.h"

#include <set>
#include "AutoQuestGateGeometry.h"
#include "AutoQuestDisplayNames.h"

namespace AUTOQUESTTEXT
{
// ออโต้เควส: ไม่พบแมพ %u/%u ในรายการแมพ
const char MAP_MISSING[] = "\xCD\xCD\xE2\xB5\xE9\xE0\xA4\xC7\xCA\x3A\x20\xE4\xC1\xE8\xBE\xBA\xE1\xC1\xBE\x20\x25\x73\x20\xE3\xB9\xC3\xD2\xC2\xA1\xD2\xC3\xE1\xC1\xBE";
	// ออโต้เควส: อ่านข้อมูลแมพ %u/%u ไม่สำเร็จ
	const char METADATA_FAILED[] = "\xCD\xCD\xE2\xB5\xE9\xE0\xA4\xC7\xCA\x3A\x20\xCD\xE8\xD2\xB9\xA2\xE9\xCD\xC1\xD9\xC5\xE1\xC1\xBE\x20\x25\x73\x20\xE4\xC1\xE8\xCA\xD3\xE0\xC3\xE7\xA8";
	// ออโต้เควส: แมพ %u/%u เป็นเขตที่ไม่อนุญาตให้ทำงาน
	const char MAP_RESTRICTED[] = "\xCD\xCD\xE2\xB5\xE9\xE0\xA4\xC7\xCA\x3A\x20\xE1\xC1\xBE\x20\x25\x73\x20\xE0\xBB\xE7\xB9\xE0\xA2\xB5\xB7\xD5\xE8\xE4\xC1\xE8\xCD\xB9\xD8\xAD\xD2\xB5\xE3\xCB\xE9\xB7\xD3\xA7\xD2\xB9";
	// ออโต้เควส: ไม่พบ Gate %u ปลายทางในแมพ %u/%u
	const char ARRIVAL_MISSING[] = "\xCD\xCD\xE2\xB5\xE9\xE0\xA4\xC7\xCA\x3A\x20\xE4\xC1\xE8\xBE\xBA\x20\x47\x61\x74\x65\x20\x25\x75\x20\xBB\xC5\xD2\xC2\xB7\xD2\xA7\xE3\xB9\xE1\xC1\xBE\x20\x25\x73";
	// ออโต้เควส: ไม่พบทางเดินเข้าประตู %u ในแมพ %u/%u
	const char GATE_UNREACHABLE[] = "\xCD\xCD\xE2\xB5\xE9\xE0\xA4\xC7\xCA\x3A\x20\xE4\xC1\xE8\xBE\xBA\xB7\xD2\xA7\xE0\xB4\xD4\xB9\xE0\xA2\xE9\xD2\xBB\xC3\xD0\xB5\xD9\x20\x25\x75\x20\xE3\xB9\xE1\xC1\xBE\x20\x25\x73";
	// ออโต้เควส: ไม่พบตำแหน่งของ %s ในข้อมูลแผนที่
	const char TARGET_MISSING[] = "\xCD\xCD\xE2\xB5\xE9\xE0\xA4\xC7\xCA\x3A\x20\xE4\xC1\xE8\xBE\xBA\xB5\xD3\xE1\xCB\xB9\xE8\xA7\xA2\xCD\xA7\x20\x25\x73\x20\xE3\xB9\xA2\xE9\xCD\xC1\xD9\xC5\xE1\xBC\xB9\xB7\xD5\xE8";
	// ไม่ทราบชื่อเป้าหมาย
	const char UNKNOWN_TARGET[] = "\xE4\xC1\xE8\xB7\xC3\xD2\xBA\xAA\xD7\xE8\xCD\xE0\xBB\xE9\xD2\xCB\xC1\xD2\xC2";
	// ออโต้เควส: ไม่พบการเชื่อมแมพจาก %u/%u ไปยังเป้าหมาย
	const char LINK_MISSING[] = "\xCD\xCD\xE2\xB5\xE9\xE0\xA4\xC7\xCA\x3A\x20\xE4\xC1\xE8\xBE\xBA\xA1\xD2\xC3\xE0\xAA\xD7\xE8\xCD\xC1\xE1\xC1\xBE\xA8\xD2\xA1\x20\x25\x73\x20\xE4\xBB\xC2\xD1\xA7\xE0\xBB\xE9\xD2\xCB\xC1\xD2\xC2";
	// ออโต้เควส: แมพ %u/%u ไม่อนุญาตให้ตีมอนสเตอร์อัตโนมัติ
	const char COMBAT_DISABLED[] = "\xCD\xCD\xE2\xB5\xE9\xE0\xA4\xC7\xCA\x3A\x20\xE1\xC1\xBE\x20\x25\x73\x20\xE4\xC1\xE8\xCD\xB9\xD8\xAD\xD2\xB5\xE3\xCB\xE9\xB5\xD5\xC1\xCD\xB9\xCA\xE0\xB5\xCD\xC3\xEC\xCD\xD1\xB5\xE2\xB9\xC1\xD1\xB5\xD4";
	// ออโต้เควส: ไม่ผ่านเงื่อนไขเข้าแมพ %u/%u (รหัส %u)
	const char ENTRY_DENIED[] = "\xCD\xCD\xE2\xB5\xE9\xE0\xA4\xC7\xCA\x3A\x20\xE4\xC1\xE8\xBC\xE8\xD2\xB9\xE0\xA7\xD7\xE8\xCD\xB9\xE4\xA2\xE0\xA2\xE9\xD2\xE1\xC1\xBE\x20\x25\x73";
	// เงื่อนไขเลเวล: %s %u
	const char REQUIRE_LEVEL[] = "\xE0\xA7\xD7\xE8\xCD\xB9\xE4\xA2\xE0\xC5\xE0\xC7\xC5\x3A\x20\x25\x73\x20\x25\x75";
	// ต้องมีเลเวล %u ถึง %u
	const char REQUIRE_LEVEL_RANGE[] = "\xB5\xE9\xCD\xA7\xC1\xD5\xE0\xC5\xE0\xC7\xC5\x20\x25\x75\x20\xB6\xD6\xA7\x20\x25\x75";
	// ต้องมีไอเท็ม %u/%u
	const char REQUIRE_ITEM[] = "\xB5\xE9\xCD\xA7\xC1\xD5\xE4\xCD\xE0\xB7\xE7\xC1\x20\x25\x75\x2F\x25\x75";
	// ต้องมีสกิล %u/%u
	const char REQUIRE_SKILL[] = "\xB5\xE9\xCD\xA7\xC1\xD5\xCA\xA1\xD4\xC5\x20\x25\x75\x2F\x25\x75";
	// ต้องสำเร็จเควส ID %u ก่อนเข้าแมพ
	const char REQUIRE_QUEST_COMPLETE[] = "\xB5\xE9\xCD\xA7\xCA\xD3\xE0\xC3\xE7\xA8\xE0\xA4\xC7\xCA\x20\x25\x73\x20\xA1\xE8\xCD\xB9\xE0\xA2\xE9\xD2\xE1\xC1\xBE";
	// ต้องรับเควส ID %u ก่อนเข้าแมพ
	const char REQUIRE_QUEST_ACTIVE[] = "\xB5\xE9\xCD\xA7\xC3\xD1\xBA\xE0\xA4\xC7\xCA\x20\x25\x73\x20\xA1\xE8\xCD\xB9\xE0\xA2\xE9\xD2\xE1\xC1\xBE";
	// เงื่อนไขค่าความดี: %s %d
	const char REQUIRE_LIVING[] = "\xE0\xA7\xD7\xE8\xCD\xB9\xE4\xA2\xA4\xE8\xD2\xA4\xC7\xD2\xC1\xB4\xD5\x3A\x20\x25\x73\x20\x25\x64";
	// เงื่อนไขค่าไบรท์: %s %d
	const char REQUIRE_BRIGHT[] = "\xE0\xA7\xD7\xE8\xCD\xB9\xE4\xA2\xA4\xE8\xD2\xE4\xBA\xC3\xB7\xEC\x3A\x20\x25\x73\x20\x25\x64";
	// เงื่อนไขคะแนนกิจกรรม: %s %u
	const char REQUIRE_ACTIVITY[] = "\xE0\xA7\xD7\xE8\xCD\xB9\xE4\xA2\xA4\xD0\xE1\xB9\xB9\xA1\xD4\xA8\xA1\xC3\xC3\xC1\x3A\x20\x25\x73\x20\x25\x75";
	// เงื่อนไขคะแนนสะสม: %s %u
	const char REQUIRE_CONTRIBUTION[] = "\xE0\xA7\xD7\xE8\xCD\xB9\xE4\xA2\xA4\xD0\xE1\xB9\xB9\xCA\xD0\xCA\xC1\x3A\x20\x25\x73\x20\x25\x75";
	/* Windows-874 bytes match the Thai game font and remain compiler-codepage independent. */
	// ออโต้เควส: กำลังอ่านตำแหน่ง NPC และประตูข้ามแผนที่ กรุณารอสักครู่...
	const char INDEXING[] = "\xCD\xCD\xE2\xB5\xE9\xE0\xA4\xC7\xCA\x3A\x20\xA1\xD3\xC5\xD1\xA7\xCD\xE8\xD2\xB9\xB5\xD3\xE1\xCB\xB9\xE8\xA7\x20\x4E\x50\x43\x20\xE1\xC5\xD0\xBB\xC3\xD0\xB5\xD9\xA2\xE9\xD2\xC1\xE1\xBC\xB9\xB7\xD5\xE8\x20\xA1\xC3\xD8\xB3\xD2\xC3\xCD\xCA\xD1\xA1\xA4\xC3\xD9\xE8\x2E\x2E\x2E";
	// ออโต้เควส: ยังไม่รองรับเป้าหมายของเควสขั้นตอนนี้
	const char UNSUPPORTED[] = "\xCD\xCD\xE2\xB5\xE9\xE0\xA4\xC7\xCA\x3A\x20\xC2\xD1\xA7\xE4\xC1\xE8\xC3\xCD\xA7\xC3\xD1\xBA\xE0\xBB\xE9\xD2\xCB\xC1\xD2\xC2\xA2\xCD\xA7\xE0\xA4\xC7\xCA\xA2\xD1\xE9\xB9\xB5\xCD\xB9\xB9\xD5\xE9";
	// ออโต้เควส: %s
	const char STARTED[] = "\xCD\xCD\xE2\xB5\xE9\xE0\xA4\xC7\xCA\x3A\x20\x25\x73";
	// หยุดออโต้เควสแล้ว
	const char STOPPED[] = "\xCB\xC2\xD8\xB4\xCD\xCD\xE2\xB5\xE9\xE0\xA4\xC7\xCA\xE1\xC5\xE9\xC7";
	// ออโต้เควส: เส้นทางติดขัด กรุณาตรวจทางเดินหรือประตูข้ามแผนที่
	const char BLOCKED[] = "\xCD\xCD\xE2\xB5\xE9\xE0\xA4\xC7\xCA\x3A\x20\xE0\xCA\xE9\xB9\xB7\xD2\xA7\xB5\xD4\xB4\xA2\xD1\xB4\x20\xA1\xC3\xD8\xB3\xD2\xB5\xC3\xC7\xA8\xB7\xD2\xA7\xE0\xB4\xD4\xB9\xCB\xC3\xD7\xCD\xBB\xC3\xD0\xB5\xD9\xA2\xE9\xD2\xC1\xE1\xBC\xB9\xB7\xD5\xE8";
	// ออโต้เควส: เซิร์ฟเวอร์ยังไม่ยืนยันการสำเร็จเควส
	const char COMPLETE_NOT_ACK[] = "\xCD\xCD\xE2\xB5\xE9\xE0\xA4\xC7\xCA\x3A\x20\xE0\xAB\xD4\xC3\xEC\xBF\xE0\xC7\xCD\xC3\xEC\xC2\xD1\xA7\xE4\xC1\xE8\xC2\xD7\xB9\xC2\xD1\xB9\xA1\xD2\xC3\xCA\xD3\xE0\xC3\xE7\xA8\xE0\xA4\xC7\xCA";
	// ออโต้เควส: รอผลข้ามแผนที่นานเกินไป กรุณาตรวจการเชื่อมต่อ
	const char GATE_TIMEOUT[] = "\xCD\xCD\xE2\xB5\xE9\xE0\xA4\xC7\xCA\x3A\x20\xC3\xCD\xBC\xC5\xA2\xE9\xD2\xC1\xE1\xBC\xB9\xB7\xD5\xE8\xB9\xD2\xB9\xE0\xA1\xD4\xB9\xE4\xBB\x20\xA1\xC3\xD8\xB3\xD2\xB5\xC3\xC7\xA8\xA1\xD2\xC3\xE0\xAA\xD7\xE8\xCD\xC1\xB5\xE8\xCD";
	// ออโต้เควส: กำลังเดินผ่านประตูไปแผนที่ %u/%u
	const char TRAVELLING[] = "\xCD\xCD\xE2\xB5\xE9\xE0\xA4\xC7\xCA\x3A\x20\xA1\xD3\xC5\xD1\xA7\xE0\xB4\xD4\xB9\xBC\xE8\xD2\xB9\xBB\xC3\xD0\xB5\xD9\xE4\xBB\xE1\xBC\xB9\xB7\xD5\xE8\x20\x25\x73";
	// ออโต้เควส: ไม่พบเส้นทางไปเป้าหมาย กรุณาตรวจข้อมูลประตูและเงื่อนไขเข้าแผนที่
	const char NO_ROUTE[] = "\xCD\xCD\xE2\xB5\xE9\xE0\xA4\xC7\xCA\x3A\x20\xE4\xC1\xE8\xBE\xBA\xE0\xCA\xE9\xB9\xB7\xD2\xA7\xE4\xBB\xE0\xBB\xE9\xD2\xCB\xC1\xD2\xC2\x20\xA1\xC3\xD8\xB3\xD2\xB5\xC3\xC7\xA8\xA2\xE9\xCD\xC1\xD9\xC5\xBB\xC3\xD0\xB5\xD9\xE1\xC5\xD0\xE0\xA7\xD7\xE8\xCD\xB9\xE4\xA2\xE0\xA2\xE9\xD2\xE1\xBC\xB9\xB7\xD5\xE8";
	// ออโต้เควส: ไม่พบประตูตามเส้นทางในแผนที่ปัจจุบัน
	const char MISSING_GATE[] = "\xCD\xCD\xE2\xB5\xE9\xE0\xA4\xC7\xCA\x3A\x20\xE4\xC1\xE8\xBE\xBA\xBB\xC3\xD0\xB5\xD9\xB5\xD2\xC1\xE0\xCA\xE9\xB9\xB7\xD2\xA7\xE3\xB9\xE1\xBC\xB9\xB7\xD5\xE8\xBB\xD1\xA8\xA8\xD8\xBA\xD1\xB9";
	// ออโต้เควส: ข้ามแผนที่ไม่สำเร็จหลังลอง 3 ครั้ง
	const char GATE_FAILED[] = "\xCD\xCD\xE2\xB5\xE9\xE0\xA4\xC7\xCA\x3A\x20\xA2\xE9\xD2\xC1\xE1\xBC\xB9\xB7\xD5\xE8\xE4\xC1\xE8\xCA\xD3\xE0\xC3\xE7\xA8\xCB\xC5\xD1\xA7\xC5\xCD\xA7\x20\x33\x20\xA4\xC3\xD1\xE9\xA7";
	// ออโต้เควส: เขตประตูซ้อนกันหรือข้อมูลประตูไม่ถูกต้อง
	const char INVALID_GATE[] = "\xCD\xCD\xE2\xB5\xE9\xE0\xA4\xC7\xCA\x3A\x20\xE0\xA2\xB5\xBB\xC3\xD0\xB5\xD9\xAB\xE9\xCD\xB9\xA1\xD1\xB9\xCB\xC3\xD7\xCD\xA2\xE9\xCD\xC1\xD9\xC5\xBB\xC3\xD0\xB5\xD9\xE4\xC1\xE8\xB6\xD9\xA1\xB5\xE9\xCD\xA7";
	// ออโต้เควส: ไม่พบเส้นทางเดินไปพื้นที่ภารกิจ
	const char NO_AREA[] = "\xCD\xCD\xE2\xB5\xE9\xE0\xA4\xC7\xCA\x3A\x20\xE4\xC1\xE8\xBE\xBA\xE0\xCA\xE9\xB9\xB7\xD2\xA7\xE0\xB4\xD4\xB9\xE4\xBB\xBE\xD7\xE9\xB9\xB7\xD5\xE8\xC0\xD2\xC3\xA1\xD4\xA8";
	// ออโต้เควส: เดินหา NPC หรือส่งเควสไม่สำเร็จหลังลอง 3 ครั้ง
	const char NPC_FAILED[] = "\xCD\xCD\xE2\xB5\xE9\xE0\xA4\xC7\xCA\x3A\x20\xE0\xB4\xD4\xB9\xCB\xD2\x20\x4E\x50\x43\x20\xCB\xC3\xD7\xCD\xCA\xE8\xA7\xE0\xA4\xC7\xCA\xE4\xC1\xE8\xCA\xD3\xE0\xC3\xE7\xA8\xCB\xC5\xD1\xA7\xC5\xCD\xA7\x20\x33\x20\xA4\xC3\xD1\xE9\xA7";
	// ออโต้เควส: โหลดข้อมูลบทสนทนา NPC ไม่สำเร็จ
	const char MISSING_DIALOGUE[] = "\xCD\xCD\xE2\xB5\xE9\xE0\xA4\xC7\xCA\x3A\x20\xE2\xCB\xC5\xB4\xA2\xE9\xCD\xC1\xD9\xC5\xBA\xB7\xCA\xB9\xB7\xB9\xD2\x20\x4E\x50\x43\x20\xE4\xC1\xE8\xCA\xD3\xE0\xC3\xE7\xA8";
	// ออโต้เควส: ไม่พบบทสนทนาที่ตรงกับเควสขั้นตอนนี้
	const char NO_DIALOGUE[] = "\xCD\xCD\xE2\xB5\xE9\xE0\xA4\xC7\xCA\x3A\x20\xE4\xC1\xE8\xBE\xBA\xBA\xB7\xCA\xB9\xB7\xB9\xD2\xB7\xD5\xE8\xB5\xC3\xA7\xA1\xD1\xBA\xE0\xA4\xC7\xCA\xA2\xD1\xE9\xB9\xB5\xCD\xB9\xB9\xD5\xE9";
}

namespace AUTOQUESTROUTE
{
	struct EDGE
	{
		DWORD gate, index, map, arrival;
	};
	struct MAP
	{
		bool loaded;
		SLEVEL_REQUIRE require;
		std::set<DWORD> crows, entrances;
		std::vector<EDGE> edges;
		MAP() : loaded(false) {}
	};
	struct FILE
	{
		DWORD map;
		std::string name;
	};
	/* Metadata only, no render resources. Load one level per frame when needed;
	   loading every level synchronously would freeze the client on first travel. */
	struct INDEX
	{
		std::map<DWORD,MAP> maps;
		std::vector<FILE> files;
		std::string path, list;
		size_t next;
		bool started;
		INDEX() : next(0), started(false) {}
		void Begin()
		{
			GLGaeaClient& client = GLGaeaClient::GetInstance();
			GLMapList::FIELDMAP& source = client.GetMapList();
			if ( started && path == GLLevelFile::GetLevelPath() && list == client.m_szFileName &&
				 files.size() == source.size() ) return;
			maps.clear(); files.clear(); next = 0; started = true;
			path = GLLevelFile::GetLevelPath(); list = client.m_szFileName;
			for ( GLMapList::FIELDMAP_ITER it = source.begin(); it != source.end(); ++it )
			{
				FILE file; file.map = it->first; file.name = it->second.strFile;
				files.push_back(file);
			}
			CInnerInterface::GetInstance().PrintMsgText(NS_UITEXTCOLOR::PALEGREEN,
				AUTOQUESTTEXT::INDEXING);
		}
		bool Ready() const { return started && next >= files.size(); }
		void BuildOne()
		{
			if ( !started || Ready() ) return;
			const FILE& file = files[next++];
			MAP& map = maps[file.map];
			if ( file.name.empty() )
				{ CDebugSet::ToLogFile("AutoQuest metadata: map=%u has no level filename",file.map); return; }
			/* Quietly skip missing/unsupported metadata instead of opening a modal
			   file-error dialog for every map during background indexing. */
			{
				const std::string fullPath = path + file.name;
				std::auto_ptr<basestream> stream(GLOGIC::openfile_basestream(GLOGIC::bGLOGIC_ZIPFILE,
					GLOGIC::strLEVEL_ZIPFILE.c_str(),fullPath.c_str(),file.name.c_str(),EMBYTECRYPT_NONE,GLOGIC::bGLOGIC_PACKFILE));
				if ( !stream.get() )
					{ CDebugSet::ToLogFile("AutoQuest metadata: cannot open map=%u level=%s",file.map,file.name.c_str()); return; }
				char type[FILETYPESIZE]; DWORD version = UINT_MAX;
				stream->GetFileType(type,FILETYPESIZE,version);
				if ( version != 0x000 && version != 0x101 && version != 0x102 && version != 0x103 &&
					 version != 0x104 && version != 0x105 && version != GLLevelFile::VERSION &&
					 version != GLLevelFile::VERSION_NEW_ENCODE && version != GLLevelFile::VERSION_NEW_ENCODE301 &&
					 version != GLLevelFile::VERSION_NEW_ENCODE401 )
					{ CDebugSet::ToLogFile("AutoQuest metadata: unsupported map=%u level=%s version=%u",file.map,file.name.c_str(),version); return; }
			}
			GLLevelFile level;
			if ( !level.LoadFile(file.name.c_str(),TRUE,NULL) )
				{ CDebugSet::ToLogFile("AutoQuest metadata: load failed map=%u level=%s",file.map,file.name.c_str()); return; }
			map.loaded = true; map.require = *level.GetLevelRequire();
			GLMobScheduleMan* schedules[2] = { level.GetMobSchMan(), level.GetMobSchManClient() };
			for ( int i = 0; i < 2; ++i )
			{
				MOBSCHEDULELIST* nodes = schedules[i]->GetMobSchList();
				for ( MOBSCHEDULENODE* node = nodes ? nodes->m_pHead : NULL; node; node = node->pNext )
					if ( node->Data ) map.crows.insert(node->Data->m_CrowID.dwID);
			}
			for ( PDXLANDGATE gate = level.GetLandGateMan().GetListLandGate(); gate; gate = gate->m_pNext )
			{
				/* EntryLand resolves the destination by ID, not by its IN flag. */
				map.entrances.insert(gate->GetGateID());
				if ( !(gate->GetFlags() & DxLandGate::GATE_OUT) ) continue;
				DWORD count = gate->GetNewSystem() ? gate->GetToMapNum() : 1;
				if ( count > DxLandGate::MAX_GATE_OUT ) count = DxLandGate::MAX_GATE_OUT;
				for ( DWORD index = 0; index < count; ++index )
				{
					EDGE edge; edge.gate = gate->GetGateID(); edge.index = index;
					edge.map = gate->GetToMapID(index).dwID; edge.arrival = gate->GetToGateID(index);
					if ( edge.map != UINT_MAX && edge.map != file.map ) map.edges.push_back(edge);
				}
			}
		}
	};
	INDEX& GetIndex() { static INDEX index; return index; }
	enum REASON
	{
		ROUTE_OK, MAP_MISSING, METADATA_FAILED, MAP_RESTRICTED, ENTRY_DENIED,
		ARRIVAL_MISSING, GATE_UNREACHABLE, TARGET_MISSING, LINK_MISSING, COMBAT_DISABLED,
		TARGET_UNREACHABLE
	};
	struct REJECT
	{
		REASON reason;
		DWORD from, map, gate, arrival;
		EMREQFAIL require;
		REJECT() : reason(ROUTE_OK), from(UINT_MAX), map(UINT_MAX), gate(UINT_MAX),
			arrival(UINT_MAX), require(EMREQUIRE_COMPLETE) {}
	};
	bool Restricted( const SMAPNODE* node )
	{
		return !node || node->bInstantMap || node->bBattleZone || node->bCDMZone ||
			node->bPVPTyrannyZone || node->bPVPSchoolWarsZone || node->bPVPCaptureTheFlagZone ||
			node->bPVPEmperiumZone;
	}
	bool Allowed( DWORD id, GLCharacter* character, REJECT& failure )
	{
		failure.map = id;
		SNATIVEID native; native.dwID = id;
		SMAPNODE* node = GLGaeaClient::GetInstance().FindMapNode(native);
		std::map<DWORD,MAP>::iterator it = GetIndex().maps.find(id);
		if ( !node ) { failure.reason = MAP_MISSING; return false; }
		if ( it == GetIndex().maps.end() || !it->second.loaded )
			{ failure.reason = METADATA_FAILED; return false; }
		if ( Restricted(node) ) { failure.reason = MAP_RESTRICTED; return false; }
		/* A combat-disabled map can still be a transit/NPC map. Never relax its
		   actual entry requirements or instance/PVP restrictions. */
		failure.require = it->second.require.ISCOMPLETE(character);
		if ( failure.require != EMREQUIRE_COMPLETE ) { failure.reason = ENTRY_DENIED; return false; }
		return true;
	}
	bool CanEnter( const EDGE& edge, GLCharacter* character, REJECT* rejected = NULL )
	{
		REJECT failure; failure.gate = edge.gate; failure.arrival = edge.arrival;
		bool allowed = Allowed(edge.map,character,failure);
		if ( allowed && GetIndex().maps[edge.map].entrances.find(edge.arrival) ==
			 GetIndex().maps[edge.map].entrances.end() )
			{ failure.reason = ARRIVAL_MISSING; allowed = false; }
		if ( rejected ) *rejected = failure;
		return allowed;
	}
	bool Matches( DWORD id, DWORD crow, DWORD destination )
	{
		if ( destination != UINT_MAX ) return id == destination;
		std::map<DWORD,MAP>::iterator it = GetIndex().maps.find(id);
		return it != GetIndex().maps.end() && it->second.crows.find(crow) != it->second.crows.end();
	}
	bool CombatAllowed( DWORD id )
	{
		SNATIVEID native; native.dwID = id;
		SMAPNODE* node = GLGaeaClient::GetInstance().FindMapNode(native);
		return node && node->bBotCardEnable && !Restricted(node);
	}
	struct PREVIOUS { DWORD from; EDGE edge; };
	REJECT Diagnose( DWORD current, DWORD crow, DWORD destination, BOOL combat,
		GLCharacter* character, const std::set<DWORD>& unreachable )
	{
		REJECT failure; failure.from = current;
		/* A counterfactual topology search explains only a chain to the requested
		   target, not an unrelated rejected branch encountered during BFS. */
		std::vector<DWORD> queue; queue.push_back(current);
		std::map<DWORD,PREVIOUS> previous;
		std::set<DWORD> visited; visited.insert(current);
		DWORD goal = UINT_MAX;
		for ( size_t next = 0; next < queue.size(); ++next )
		{
			const DWORD id = queue[next];
			if ( id != current && Matches(id,crow,destination) ) { goal = id; break; }
			std::map<DWORD,MAP>::iterator map = GetIndex().maps.find(id);
			if ( map == GetIndex().maps.end() ) continue;
			for ( size_t i = 0; i < map->second.edges.size(); ++i )
			{
				const EDGE& edge = map->second.edges[i];
				if ( !visited.insert(edge.map).second ) continue;
				PREVIOUS step; step.from = id; step.edge = edge;
				previous[edge.map] = step; queue.push_back(edge.map);
			}
		}
		if ( goal != UINT_MAX )
		{
			std::vector<PREVIOUS> chain;
			for ( DWORD id = goal; id != current; id = previous[id].from ) chain.push_back(previous[id]);
			for ( size_t i = chain.size(); i > 0; --i )
			{
				const PREVIOUS& step = chain[i-1];
				if ( !CanEnter(step.edge,character,&failure) ) { failure.from = step.from; return failure; }
				if ( i == chain.size() && unreachable.find(step.edge.gate) != unreachable.end() )
				{
					failure.reason = GATE_UNREACHABLE; failure.from = current;
					failure.map = current; failure.gate = step.edge.gate; return failure;
				}
			}
			if ( combat && !CombatAllowed(goal) )
				{ failure.reason = COMBAT_DISABLED; failure.map = goal; return failure; }
		}
		/* An explicit missing map/metadata can be diagnosed even without a chain. */
		if ( destination != UINT_MAX && !Allowed(destination,character,failure) ) return failure;
		std::map<DWORD,MAP>::iterator source = GetIndex().maps.find(current);
		if ( source == GetIndex().maps.end() || !source->second.loaded )
			{ failure.reason = METADATA_FAILED; failure.map = current; return failure; }
		if ( Matches(current,crow,destination) )
		{
			failure.reason = combat && !CombatAllowed(current) ? COMBAT_DISABLED : TARGET_UNREACHABLE;
			failure.map = current; return failure;
		}
		bool targetFound = destination != UINT_MAX;
		for ( std::map<DWORD,MAP>::iterator it = GetIndex().maps.begin(); it != GetIndex().maps.end(); ++it )
			if ( Matches(it->first,crow,destination) ) targetFound = true;
		failure.reason = targetFound ? LINK_MISSING : TARGET_MISSING;
		failure.map = current; return failure;
	}
	const char* Sign( EMCDT_SIGN sign )
	{
		static const char* signs[] = { "=", ">", "<", ">=", "<=", "*", "~" };
		return sign >= EMSIGN_SAME && sign < EMSIGN_SIZE ? signs[sign] : "?";
	}
	void Report( const REJECT& failure, DWORD crow, DWORD destination )
	{
		SNATIVEID map; map.dwID = failure.map;
		SNATIVEID target; target.dwID = crow;
		const CString mapName=AutoQuestDisplayNames::Map(map);
		CString message;
		switch ( failure.reason )
		{
		case MAP_MISSING: message.Format(AUTOQUESTTEXT::MAP_MISSING,mapName.GetString()); break;
		case METADATA_FAILED: message.Format(AUTOQUESTTEXT::METADATA_FAILED,mapName.GetString()); break;
		case MAP_RESTRICTED: message.Format(AUTOQUESTTEXT::MAP_RESTRICTED,mapName.GetString()); break;
		case ARRIVAL_MISSING: message.Format(AUTOQUESTTEXT::ARRIVAL_MISSING,failure.arrival,mapName.GetString()); break;
		case GATE_UNREACHABLE: message.Format(AUTOQUESTTEXT::GATE_UNREACHABLE,failure.gate,mapName.GetString()); break;
		case TARGET_MISSING:
			{
				PCROWDATA targetData=GLCrowDataMan::GetInstance().GetCrowData(target);
				const char* targetName=targetData ? targetData->GetName() : NULL;
				if ( !targetName || !targetName[0] ) targetName=AUTOQUESTTEXT::UNKNOWN_TARGET;
				message.Format(AUTOQUESTTEXT::TARGET_MISSING,targetName);
			}
			break;
		case COMBAT_DISABLED: message.Format(AUTOQUESTTEXT::COMBAT_DISABLED,mapName.GetString()); break;
		case ENTRY_DENIED: message.Format(AUTOQUESTTEXT::ENTRY_DENIED,mapName.GetString()); break;
		case TARGET_UNREACHABLE: message.Format(AUTOQUESTTEXT::NO_AREA); break;
		default: message.Format(AUTOQUESTTEXT::LINK_MISSING,mapName.GetString()); break;
		}
		CInnerInterface::GetInstance().PrintMsgText(NS_UITEXTCOLOR::DISABLE,message);
		CDebugSet::ToLogFile("AutoQuest route rejected: reason=%u from=%u map=%u gate=%u arrival=%u requirement=%u crow=%u destination=%u",
			failure.reason,failure.from,failure.map,failure.gate,failure.arrival,failure.require,crow,destination);
		if ( failure.reason == TARGET_MISSING || failure.reason == LINK_MISSING )
		{
			unsigned int failed = 0;
			for ( std::map<DWORD,MAP>::iterator it = GetIndex().maps.begin(); it != GetIndex().maps.end(); ++it )
				if ( !it->second.loaded ) ++failed;
			CDebugSet::ToLogFile("AutoQuest route metadata: failed=%u total=%u",failed,(unsigned int)GetIndex().maps.size());
		}
		if ( failure.reason != ENTRY_DENIED ) return;
		const SLEVEL_REQUIRE& require = GetIndex().maps[failure.map].require;
		switch ( failure.require )
		{
		case EMREQUIRE_LEVEL:
			if ( require.m_signLevel == EMSIGN_FROMTO ) message.Format(AUTOQUESTTEXT::REQUIRE_LEVEL_RANGE,require.m_wLevel,require.m_wLevel2);
			else message.Format(AUTOQUESTTEXT::REQUIRE_LEVEL,Sign(require.m_signLevel),require.m_wLevel);
			break;
		case EMREQUIRE_ITEM: message.Format(AUTOQUESTTEXT::REQUIRE_ITEM,require.m_sItemID.wMainID,require.m_sItemID.wSubID); break;
		case EMREQUIRE_SKILL: message.Format(AUTOQUESTTEXT::REQUIRE_SKILL,require.m_sSkillID.wMainID,require.m_sSkillID.wSubID); break;
		case EMREQUIRE_QUEST_COM:
			message.Format(AUTOQUESTTEXT::REQUIRE_QUEST_COMPLETE,AutoQuestDisplayNames::Quest(require.m_sComQuestID.dwID).GetString()); break;
		case EMREQUIRE_QUEST_ACT:
			message.Format(AUTOQUESTTEXT::REQUIRE_QUEST_ACTIVE,AutoQuestDisplayNames::Quest(require.m_sActQuestID.dwID).GetString()); break;
		case EMREQUIRE_LIVING: message.Format(AUTOQUESTTEXT::REQUIRE_LIVING,Sign(require.m_signLiving),require.m_nLiving); break;
		case EMREQUIRE_BRIGHT: message.Format(AUTOQUESTTEXT::REQUIRE_BRIGHT,Sign(require.m_signBright),require.m_nBright); break;
		case EMREQUIRE_ACTIVITY_POINT: message.Format(AUTOQUESTTEXT::REQUIRE_ACTIVITY,Sign(require.m_signActivityPoint),require.m_dwActivityPoint); break;
		case EMREQUIRE_CONTRIBUTION_POINT: message.Format(AUTOQUESTTEXT::REQUIRE_CONTRIBUTION,Sign(require.m_signContributionPoint),require.m_dwContributionPoint); break;
		default: return;
		}
		CInnerInterface::GetInstance().PrintMsgText(NS_UITEXTCOLOR::DISABLE,message);
	}
	struct WALK
	{
		DWORD map, gate, index;
		float distance;
	};
	struct WALKORDER
	{
		bool operator()(const WALK& a,const WALK& b) const { return a.distance < b.distance; }
	};
}

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

namespace COMMENT
{
	std::string szEMREACTION[REACT_SIZE+1] =
	{
		"REACT_MOB",
		"REACT_NPC",
		"REACT_P2P",
		"REACT_PVP",
		"REACT_ITEM",
		"REACT_SKILL",
		"REACT_GATHERING",
		"REACT_TOGGLE_VEHICLE",
		"REACT_SWAP_ARMS",
		"REACT_NULL",
	};
};

namespace
{
	class CFINDER
	{
	public:
		enum { BUFFER = 36, };
	protected:
		std::vector<STARGETID*>		m_vecTAR;

	public:
		CFINDER()
		{
			m_vecTAR.reserve(BUFFER);
		}

	public:
		void CLEAR ()
		{
			if ( !m_vecTAR.empty() )
			{
				m_vecTAR.erase ( m_vecTAR.begin(), m_vecTAR.end() );
			}
		}

	public:
		STARGETID& FindClosedCrow ( const DETECTMAP_RANGE &mapRange, const D3DXVECTOR3 vFromPt )
		{
			GASSERT(mapRange.first!=mapRange.second);

			CLEAR();
			std_afunc::CCompareTargetDist sCOMP(vFromPt);

			for ( DETECTMAP_ITER pos=mapRange.first; pos!=mapRange.second; ++pos )
			{
				m_vecTAR.push_back ( &(*pos) );
			}

			std::vector<STARGETID*>::iterator found = std::min_element ( m_vecTAR.begin(), m_vecTAR.end(), sCOMP );

			return *(*found);
		}

		static CFINDER& GetInstance()
		{
			static CFINDER Instance;
			return Instance;
		}
	};

	STARGETID* FindCrow ( const DETECTMAP_RANGE &mapRange, const STARGETID &_starid )
	{
		static STARGETID sTARID;

		GASSERT(mapRange.first!=mapRange.second);

		DETECTMAP_ITER iter = mapRange.first;
		for ( ; iter!=mapRange.second; iter++ )
		{
			sTARID = (*iter);

			/*skill summon, Juver, 2017/10/11 */
			if ( sTARID.emCrow == CROW_SUMMON )
			{
				PGLANYSUMMON psummon_any = GLGaeaClient::GetInstance().GetSummon ( sTARID.dwID );
				if ( psummon_any )
				{
					PGLCHARCLIENT pchar_client = GLGaeaClient::GetInstance().GetChar ( psummon_any->m_dwOwner );
					if ( pchar_client )
					{
						if ( pchar_client->GetCrow()==_starid.emCrow && pchar_client->GetCtrlID()==_starid.dwID )	
							return &sTARID;
					}
				}
			}
			else
			{
				if ( sTARID.emCrow==_starid.emCrow && sTARID.dwID==_starid.dwID )	return &sTARID;
			}
			
		}

		return NULL;
	}

	STARGETID* FindCrow ( const DETECTMAP_RANGE &mapRange, SCONFTING_CLT::CONFT_MEM &setconftMember )
	{
		static STARGETID sTARID;

		GASSERT(mapRange.first!=mapRange.second);

		DETECTMAP_ITER iter = mapRange.first;
		for ( ; iter!=mapRange.second; iter++ )
		{
			sTARID = (*iter);

			/*skill summon, Juver, 2017/10/11 */
			if ( sTARID.emCrow == CROW_SUMMON )
			{
				PGLANYSUMMON psummon_any = GLGaeaClient::GetInstance().GetSummon ( sTARID.dwID );
				if ( psummon_any )
				{
					PGLCHARCLIENT pchar_client = GLGaeaClient::GetInstance().GetChar ( psummon_any->m_dwOwner );
					if ( pchar_client )
					{
						SCONFTING_CLT::CONFT_MEM_ITER iter = setconftMember.find ( pchar_client->GetCtrlID() );
						if ( iter!=setconftMember.end() )	return &sTARID;
					}
				}
			}
			else if ( sTARID.emCrow==CROW_PC )
			{
				SCONFTING_CLT::CONFT_MEM_ITER iter = setconftMember.find ( sTARID.dwID );
				if ( iter!=setconftMember.end() )	return &sTARID;
			}
		}

		return NULL;
	}

	STARGETID* FindCrowCID ( const DETECTMAP_RANGE &mapRange, SCONFTING_CLT::CONFT_MEM &setconftMember )
	{
		static STARGETID sTARID;

		GASSERT(mapRange.first!=mapRange.second);

		DETECTMAP_ITER iter = mapRange.first;
		for ( ; iter!=mapRange.second; iter++ )
		{
			sTARID = (*iter);

			/*skill summon, Juver, 2017/10/11 */
			if ( sTARID.emCrow == CROW_SUMMON )
			{
				PGLANYSUMMON psummon_any = GLGaeaClient::GetInstance().GetSummon ( sTARID.dwID );
				if ( psummon_any )
				{
					PGLCHARCLIENT pchar_client = GLGaeaClient::GetInstance().GetChar ( psummon_any->m_dwOwner );
					if ( pchar_client )
					{
						SCONFTING_CLT::CONFT_MEM_ITER iter = setconftMember.find ( pchar_client->GetCharData().dwCharID );
						if ( iter!=setconftMember.end() )	return &sTARID;
					}
				}
			}
			else if ( sTARID.emCrow==CROW_PC )
			{
				PGLCHARCLIENT pCHAR = GLGaeaClient::GetInstance().GetChar ( sTARID.dwID );

				if ( pCHAR )
				{
					SCONFTING_CLT::CONFT_MEM_ITER iter = setconftMember.find ( pCHAR->GetCharData().dwCharID );
					if ( iter!=setconftMember.end() )	return &sTARID;
				}
			}
		}

		return NULL;
	}
};

const float GLCharacter::m_fELAPS_MOVE = 0.2f;

GLCharacter::GLCharacter () :
	m_pd3dDevice(NULL),
	m_pSkinChar(NULL),

	m_vDir(D3DXVECTOR3(0,0,-1)),
	m_vDirOrig(D3DXVECTOR3(0,0,-1)),
	m_vPos(D3DXVECTOR3(0,0,0)),

	/*ufdev gm camera*/
	m_vSAVEPOSGM(D3DXVECTOR3(0,0,0)),
	m_vSAVETARPOS(D3DXVECTOR3(0,0,0)),

	m_vServerPos(0,0,0),

//	m_bPASSIVITY_ACTION(FALSE),
//	m_fPASSIVITY_ACTION_ELAPS(0.0f),
//	m_fPASSIVITY_ACTION_TOTAL(0.0f),

//	m_bPASSIVITY_ACTION_CHECK(FALSE),
//	m_fPASSIVITY_ACTION_CHECK(0.0f),

//	m_fKeyDownCheckTime(0.0f),
//	m_bOneHourNotInputKey(FALSE),

	m_Action(GLAT_IDLE),
	m_dwActState(NULL),

	m_wTARNUM(0),
	m_vTARPOS(0,0,0),

	m_fLastMsgMoveSend(0.0f),

	m_fIdleTime(0.0f),
	m_fattTIMER(0.0f),
	m_nattSTEP(0),

	m_dwWAIT(0),

	m_sRunSkill(NATIVEID_NULL()),
	m_sActiveSkill(NATIVEID_NULL()),
	m_dwANISUBCOUNT(0),
	m_dwANISUBSELECT(0),
	m_dwANISUBGESTURE(0),

	m_emOldQuestionType(QUESTION_NONE),

	m_dwGaeaID(0),

	m_wInvenPosX1(0),
	m_wInvenPosY1(0),
	m_wInvenPosX2(0),
	m_wInvenPosY2(0),

	/*item wrapper, Juver, 2018/01/12 */
	m_wInvenPosX3(0),
	m_wInvenPosY3(0),

	m_bCLUB_CERTIFY(FALSE),
	m_fCLUB_CERTIFY_TIMER(0),

	m_wPMPosX(USHRT_MAX),
	m_wPMPosY(USHRT_MAX),

	m_vMaxOrg(6,20,6),
	m_vMinOrg(-6,0,-6),

	m_vMax(6,20,6),
	m_vMin(-6,0,-6),
	m_fHeight(20.f),
	m_dwNPCID(0),

	//m_dwSummonGUID(GAEAID_NULL),

	m_bEnableHairSytle(FALSE),
	m_bEnableHairColor(FALSE),
	m_bEnableFaceStyle(FALSE),

	m_bAttackable(TRUE),
	m_llPetCardGenNum(0),
	m_sPetCardNativeID(NATIVEID_NULL()),
	m_cPetCardGenType(-1),
	m_bRecievedPetCardInfo(FALSE),
	m_bIsPetActive(FALSE),
	m_bMiniGameOpen(FALSE),
//	m_bWeaponSwitching(FALSE),	
	m_hCheckStrDLL( NULL ),
	m_pCheckString( NULL ),
	m_bReqVehicle ( FALSE ),
	m_bReqDoneVehi( FALSE ),
	m_bIsVehicleActive ( FALSE ),
	m_bRecivedVehicleItemInfo ( FALSE ),
	m_bGarbageOpen ( false ),
	m_bItemShopOpen ( false ),
	m_bReqAttendList( false ),
	m_dwComboAttend(0),
	m_tAttendLogin(0),
	m_dwAttendTime(0),

	m_bRecordChat(FALSE),
	m_strRecordChat(""),

	m_wActionAnim(AN_SUB_00_SIZE), /*dash skill logic, Juver, 2017/06/17 */

	m_fHPCheckTimer( 0.0f ), //hpcheck
	m_wLastHPCheck( 0 ),//hpcheck
	m_wLastHPCounter( 0 ),//hpcheck
	m_dwMismatchCount( 0 ),

	/*game stats, Juver, 2017/06/21 */
	m_fPacketInterValTimer(0.0f), 
	m_fFPSInterValTimer(0.0f),
	m_uNumFramesSinceLastCalc(0),

	/*rightclick wear/unwear, Juver, 2017/06/23 */
	m_bRingSlotFirst(false), 
	m_fWearDelay(1.0f),

	/* pet fix add call delay Juver 2017/06/27 */
	m_fPetUseDelay(PET_USE_DELAY),

	/*npc shop, Juver, 2017/07/27 */
	m_sNPCShopCrow(NATIVEID_NULL()),
	m_sNPCShopItem(NATIVEID_NULL()),
	m_wNPCShopType(0),
	m_fNPCShopDelay(NPC_SHOP_DELAY),

	/*item exchange, Juver, 2017/10/13 */
	m_fNPCItemExchangeDelay(NPC_ITEM_EXCHANGE_DELAY),

	/*11-7-23, ItemShop Reworked w/ Gift & Discount - ufdev*/
	m_fItemShopDelay(ITEM_SHOP_DELAY_RN),

	/*product item, Juver, 2017/10/18 */
	m_dwProductID(UINT_MAX),
	m_nProductCount(1),
	m_bItemCompoundTask(FALSE),
	m_dwItemCompoundTaskID(UINT_MAX),
	m_fItemCompoundTaskTime(0.0f),
	m_fItemCompoundTaskTimer(0.0f),

	/*activity system, Juver, 2017/11/05 */
	m_fCharTitleDelay(0.0f),

	/*charinfoview , Juver, 2017/11/11 */
	m_fReqCharInfoTimer( 0.0f ),

	/*bike color , Juver, 2017/11/16 */
	m_bEnableBikeColor(FALSE),

	/*change scale card, Juver, 2018/01/03 */
	m_fActiveCharScale(1.0f),
	m_bChangeCharScale(FALSE),

	m_wItemColor1(ITEMCOLOR_WHITE),
	m_wItemColor2(ITEMCOLOR_WHITE),
	m_bEnableItemColor(FALSE),
	m_emSlotItemColor(SLOT_TSIZE),

	/*pvp capture the flag, Juver, 2018/02/07 */
	m_fCaptureTheFlagHoldFlagTimer(0.0f),
	m_bCaptureTheFlagLocatorOn(FALSE),

	/* car, cart color, Juver, 2018/02/14 */
	m_bEnableCarColor(FALSE),
	m_wCarColorA(ITEMCOLOR_WHITE),
	m_wCarColorB(ITEMCOLOR_WHITE),
	m_bDisTradeOLD (FALSE),
	m_bDisTrade (FALSE),
	m_bAutoPots( FALSE ), // 9/13/2016 - Anti  Auto Pots System - Eduj
	m_bUsePots( FALSE ), // 9/13/2016 - Anti  Auto Pots System - Eduj
	m_bDisablePots ( FALSE ), // 9/13/2016 - Anti  Auto Pots System - Eduj
	m_bDetectOnce ( FALSE ), // 9/13/2016 - Anti  Auto Pots System - Eduj
	m_fTickDelay (0),
	m_dwTickCount(0)

	/*dmk14 auto pilot*/
	, m_vBotPos(D3DXVECTOR3(0,0,0))
	, m_bRunBot( false )
	, m_bBotSupport( false )
	, m_bAutoLoot( false )
	, m_bBotPK( false )
	, m_bResuPtLeader( false )
	, m_bBotFLeader( false )
	, m_bBotLockSpot( true )
	, m_bLastBotStatusSent( false )
	, m_bBotStartPending( false )
	, m_fBotTimeRemaining( 0.0f )
	, m_bBotTimeQueryLoaded( false )
	, m_bBotTimeQueryOK( false )
	, m_bBotPremiumMode( false )
	, m_dwPremiumBotTimeRemaining( 0 )
	, m_dwPremiumBotSyncTick( 0 )
	, m_fAutoQuestDelay( 0.0f )
	, m_dwAutoQuestID( UINT_MAX )
	, m_dwAutoQuestStep( UINT_MAX )
	, m_dwAutoQuestObjectiveID( UINT_MAX )
	, m_bAutoQuestObjectiveNpc( false )
	, m_bAutoQuestOwnsSkill( false )
	, m_dwAutoQuestBlockedTargetID( GAEAID_NULL )
	, m_fAutoQuestBlockedTargetDelay( 0.0f )
	, m_fAutoQuestRetargetDelay( 0.0f )

	, m_bRunAutoPots( false )
	, m_fBotPotsDelay( 0.0f )
	, m_fBotSkillDelay( 0.0f )
	, m_fBotToggleCooldown( 0.0f )
	, m_vBotTargetPt(0,0,0)

	/*dmk14 super saiyan effect*/
	, m_bUseGenEffect( false )
	, m_fGenEffTime( 0.0f )
	/*dmk14 pk safetime*/
	, m_fMoveDelay( 0.0f)
	/*ufdev afk zone*/
	,m_bIsAFK(false)
	,m_fAFKTimer(0.0f)

	/*dmk14 pk notice f6 control*/
	, m_bPlayerKillDisplay(true)
{	
	ResetAutoQuestNavigation();
	D3DXMatrixIdentity ( &m_matTrans );
	for ( int i=0; i<EMSTORAGE_CHANNEL; ++i )		m_dwNumStorageItem[i] = UINT_MAX;

	for( int i = 0; i < 8; i++ )
	{
		m_bOldVisibleTracingUI[i] = FALSE;
		m_bNewVisibleTracingUI[i] = FALSE;
	}

	m_fPrintProcessInfoMsgGap = -10.0f;

	m_vecTAR_TEMP.reserve(220);

	SetSTATE(EM_ACT_RUN);

	m_mapPETCardInfo.clear();
	m_mapPETCardInfoTemp.clear();

	m_mapPETReviveInfo.clear();

	m_mapVEHICLEItemInfo.clear();
	m_mapVEHICLEItemInfoTemp.clear();

	m_vecAttend.clear();

	m_vecMarketClick.clear();

	m_fHPCheckTimer = 0.0f; //hpcheck
	m_wLastHPCheck = 0;//hpcheck
	m_wLastHPCounter = 0;//hpcheck


#ifdef TH_PARAM
	HMODULE m_hCheckStrDLL = LoadLibrary("ThaiCheck.dll");

	if ( m_hCheckStrDLL )
	{
		m_pCheckString = ( BOOL (_stdcall*)(CString)) GetProcAddress(m_hCheckStrDLL, "IsCompleteThaiChar");
	}
#endif 

	/*skill summon, Juver, 2017/10/08 */
	for ( int i=0; i<SKILL_SUMMON_MAX_CLIENT_NUM; ++i )
		m_dwSummonGUID[i] = GAEAID_NULL;

	/*bike color , Juver, 2017/11/13 */
	for( int i=0; i<BIKE_COLOR_SLOT_PART_SIZE; ++i )
		m_wBikeColor[i] = 0;

	// LG-7 AutoSystem
	m_pAutoSkill.RESET();
	m_pAutoPotion.RESET();
	m_pAutoFollow.RESET();

	/*ufdev new bot system2026*/
	m_BotSystem.RESET();
}

GLCharacter::~GLCharacter ()
{

	SAFE_DELETE(m_pSkinChar);

#ifdef TH_PARAM
	if( m_hCheckStrDLL ) FreeLibrary( m_hCheckStrDLL );
#endif
}

float GLCharacter::GetBuyRate ()
{
	float fBUY_RATE = GET_PK_SHOP2BUY();

	PLANDMANCLIENT pLand = GLGaeaClient::GetInstance().GetActiveMap();
	if ( pLand )
	{
		fBUY_RATE += pLand->m_fCommission;
	}

	return fBUY_RATE;
}

float GLCharacter::GetSaleRate ()
{
	float fSALE_RATE = GET_PK_SHOP2SALE ();
	
	PLANDMANCLIENT pLand = GLGaeaClient::GetInstance().GetActiveMap();
	if ( pLand )
	{
		fSALE_RATE -= pLand->m_fCommission;
	}

	return fSALE_RATE;
}

void GLCharacter::ResetData ()
{
    m_paidRebirth=UFRebirth::State();
    m_dwRebirthRound=m_dwRebirthExtraStats=m_dwRebirthExtraSkills=0;
    m_dwAccountRewardGeneration=0;
    m_shopClaim = SHOPCLAIMSTATE();
	int i = 0;

	m_bPassenger = FALSE;
	/*dmk14 wing animation*/
	m_bFlyAnimation = FALSE;

	GLCHARLOGIC::RESET_DATA();

	m_vDir = D3DXVECTOR3(0,0,-1);
	m_vDirOrig = D3DXVECTOR3(0,0,-1);
	m_vPos = D3DXVECTOR3(0,0,0);
	D3DXMatrixIdentity ( &m_matTrans );

	m_Action = GLAT_IDLE;
	m_dwActState = NULL;
	SetSTATE(EM_ACT_RUN);

	m_sTargetID = STARGETID(CROW_MOB,EMTARGET_NULL,D3DXVECTOR3( 0, 0, 0 ));

	m_wTARNUM = 0;
	m_vTARPOS = D3DXVECTOR3(0,0,0);
	for ( i=0; i<EMTARGET_NET; ++i )
		m_sTARIDS[i] = STARID(CROW_MOB,EMTARGET_NULL);

	m_sRunSkill = SNATIVEID(false);
	m_sActiveSkill = SNATIVEID(false);
	m_dwANISUBCOUNT = 0;
	m_dwANISUBSELECT = 0;
	m_dwANISUBGESTURE = 0;

	m_fLastMsgMoveSend = 0.0f;
	m_sLastMsgMove = GLMSG::SNETPC_GOTO();
	m_sLastMsgMoveSend = GLMSG::SNETPC_GOTO();

	m_sREACTION.RESET();

	m_fIdleTime = 0.0f;
	m_fattTIMER = 0.0f;
	m_nattSTEP = 0;
	m_dwWAIT = 0;

	m_bRecordChat = FALSE;

	m_strRecordChat = "";

	m_dwGaeaID = 0;

	for ( i=0; i<EMSTORAGE_CHANNEL; ++i )		m_dwNumStorageItem[i] = UINT_MAX;
	m_sCONFTING.RESET();

	m_sPMarket.DoMarketClose();

	m_bCLUB_CERTIFY = FALSE;
	m_fCLUB_CERTIFY_TIMER = 0;

	m_sCLUB.RESET();

	m_vMaxOrg = D3DXVECTOR3(6,20,6);
	m_vMinOrg = D3DXVECTOR3(-6,0,-6);

	m_vMax = D3DXVECTOR3(6,20,6);
	m_vMin = D3DXVECTOR3(-6,0,-6);

	m_dwNPCID = 0;

	m_bAttackable = TRUE;

	m_mapPETCardInfo.clear();
	m_mapPETCardInfoTemp.clear();
	m_bRecievedPetCardInfo = FALSE;
	m_bIsPetActive		   = FALSE;

	m_mapPETReviveInfo.clear();

	m_mapVEHICLEItemInfo.clear();
	m_mapVEHICLEItemInfoTemp.clear();

	m_bReqVehicle			  = FALSE;
	m_bReqDoneVehi			  = FALSE;
	m_bIsVehicleActive		  = FALSE;
	m_bRecivedVehicleItemInfo = FALSE;

	for( i = 0; i < 8; i++ )
	{
		m_bOldVisibleTracingUI[i] = FALSE;
		m_bNewVisibleTracingUI[i] = FALSE;
	}

	m_fPrintProcessInfoMsgGap = -10.0f;

	m_sVehicle.RESET();

	m_bGarbageOpen = false;
	m_bItemShopOpen = false;
	m_bReqAttendList = false;
	m_vecAttend.clear();
	m_dwComboAttend = 0;
	m_tAttendLogin = 0;
	m_dwAttendTime = 0;

	m_dwTransfromSkill = SNATIVEID::ID_NULL;

	m_vecMarketClick.clear();

	/*charinfoview , Juver, 2017/11/11 */
	m_fReqCharInfoTimer = 0.0f;

	/*bike color , Juver, 2017/11/13 */
	for( int i=0; i<BIKE_COLOR_SLOT_PART_SIZE; ++i )
		m_wBikeColor[i] = 0;

	m_bEnableBikeColor = FALSE;

	/*change scale card, Juver, 2018/01/03 */
	m_fActiveCharScale = 1.0f;
	m_bChangeCharScale = FALSE;

	/*item color, Juver, 2018/01/10 */
	m_wItemColor1 = ITEMCOLOR_WHITE;
	m_wItemColor2 = ITEMCOLOR_WHITE;
	m_bEnableItemColor = FALSE;
	m_emSlotItemColor = SLOT_TSIZE;

	/*pvp capture the flag, Juver, 2018/02/07 */
	m_fCaptureTheFlagHoldFlagTimer = 0.0f;
	m_bCaptureTheFlagLocatorOn = FALSE;

	/* car, cart color, Juver, 2018/02/14 */
	m_bEnableCarColor = FALSE;
	m_wCarColorA = ITEMCOLOR_WHITE;
	m_wCarColorB = ITEMCOLOR_WHITE;

	m_bAutoPots = FALSE;
	m_bUsePots = FALSE;
	m_bDisablePots = FALSE;
	m_bDetectOnce = FALSE; 
	m_fTickDelay = 0;
	m_dwTickCount = 0;

	/*dmk14 auto pilot*/
	m_vBotPos = (D3DXVECTOR3(0,0,0));
	m_bRunBot = false;
	m_bLastBotStatusSent = false;
	m_bBotStartPending = false;
	m_fBotTimeRemaining = 0.0f;
	m_bBotTimeQueryLoaded = false;
	m_bBotTimeQueryOK = false;
	m_bBotPremiumMode = false;
	m_dwPremiumBotTimeRemaining = 0;
	m_dwPremiumBotSyncTick = GetTickCount();
	m_fAutoQuestDelay = 0.0f;
	m_dwAutoQuestID = UINT_MAX;
	m_dwAutoQuestStep = UINT_MAX;
	m_dwAutoQuestObjectiveID = UINT_MAX;
	m_bAutoQuestObjectiveNpc = false;
	m_bAutoQuestOwnsSkill = false;
	m_dwAutoQuestBlockedTargetID = GAEAID_NULL;
	m_fAutoQuestBlockedTargetDelay = 0.0f;
	m_BotSystem.RESET();
	m_fAutoQuestRetargetDelay = 0.0f;
	ResetAutoQuestNavigation();
	m_bBotSupport = false;
	m_bBotPK = false;
	m_bResuPtLeader = false;
	m_bBotFLeader = false;
	m_bBotLockSpot = true;

	m_bAutoLoot = false;
	m_bRunAutoPots = false;
	m_fBotPotsDelay = 0.0f;
	m_fBotSkillDelay = 0.0f;
	m_fBotToggleCooldown = 0.0f;
	m_vBotTargetPt = D3DXVECTOR3(0,0,0);

	/*dmk14 super saiyan effect*/
	m_bUseGenEffect = false;
	m_fGenEffTime = 0.0f;

	/*dmk14 pk safetime*/
	m_fMoveDelay = 0.0f;
	/*ufdev afk zone*/
	m_bIsAFK = false;
	m_dwNameStatus = 0;
	m_fAFKTimer = 0.0f;

	/*dmk14 pk notice f6 control*/
	m_bPlayerKillDisplay = true;

	m_fHPRatio = 1;
	m_fMPRatio = 1;
	m_fSPRatio = 1;
}

HRESULT GLCharacter::SkinLoad ( LPDIRECT3DDEVICEQ pd3dDevice )
{
	EMCHARINDEX emIndex = CharClassToIndex(m_emClass);
	DxSkinCharData* pSkinChar = DxSkinCharDataContainer::GetInstance().LoadData( GLCONST_CHAR::szCharSkin[emIndex], pd3dDevice, TRUE );
	if ( !pSkinChar )	return E_FAIL;


	SAFE_DELETE(m_pSkinChar);
	m_pSkinChar = new DxSkinChar;

	m_pSkinChar->SetCharData ( pSkinChar, pd3dDevice, TRUE );

	
	UpdateSuit( TRUE );





	// Note : 1.AABB Box�� �����´�. 2.���̸� ����� ���´�.
	m_pSkinChar->GetAABBBox( m_vMaxOrg, m_vMinOrg );
	m_fHeight = m_vMaxOrg.y - m_vMinOrg.y;

	//	Note : ���ϸ��̼� �ʱ�ȭ.
	//
	if ( m_pSkinChar )
	{
		m_pSkinChar->SELECTANI ( AN_GUARD_N, GLCHARLOGIC::m_emANISUBTYPE );

		if ( !m_pSkinChar->GETCURANIMNODE() )
		{
			CDebugSet::ToLogFile ( "ERORR : current animation node null point error [ %s ] [ M %d S %d ]", m_pSkinChar->m_szFileName, AN_GUARD_N, GLCHARLOGIC::m_emANISUBTYPE );
			m_pSkinChar->DEFAULTANI ();
		}
	}

	//	Note : ��ų ����, �����̻� ȿ�� ����.
	FACTEFF::ReNewEffect ( STARGETID(CROW_PC,m_dwGaeaID,m_vPos), m_pSkinChar, m_sSKILLFACT, m_sSTATEBLOWS, m_matTrans, m_vDir );

	if( GLCONST_CHAR::cCONSTCLASS[emIndex].strCLASS_EFFECT.size() != 0 )
	{
		DxEffcharDataMan::GetInstance().PutPassiveEffect ( m_pSkinChar, GLCONST_CHAR::cCONSTCLASS[emIndex].strCLASS_EFFECT.c_str(), &m_vDir );
	}

	return S_OK;
}

HRESULT GLCharacter::SkinLoadForTool( LPDIRECT3DDEVICEQ pd3dDevice, const char* szFile )
{
	EMCHARINDEX emIndex = CharClassToIndex(m_emClass);
	DxSkinCharData* pSkinChar = DxSkinCharDataContainer::GetInstance().LoadData( szFile, pd3dDevice, TRUE );
	if ( !pSkinChar )	return E_FAIL;


	SAFE_DELETE(m_pSkinChar);
	m_pSkinChar = new DxSkinChar;

	m_pSkinChar->SetCharData ( pSkinChar, pd3dDevice, TRUE );


//	UpdateSuit( TRUE );





	// Note : 1.AABB Box�� �����´�. 2.���̸� ����� ���´�.
	m_pSkinChar->GetAABBBox( m_vMaxOrg, m_vMinOrg );
	m_fHeight = m_vMaxOrg.y - m_vMinOrg.y;

	//	Note : ���ϸ��̼� �ʱ�ȭ.
	//
	if ( m_pSkinChar )
	{
		m_pSkinChar->SELECTANI ( AN_GUARD_N, GLCHARLOGIC::m_emANISUBTYPE );

		if ( !m_pSkinChar->GETCURANIMNODE() )
		{
			CDebugSet::ToLogFile ( "ERORR : current animation node null point error [ %s ] [ M %d S %d ]", m_pSkinChar->m_szFileName, AN_GUARD_N, GLCHARLOGIC::m_emANISUBTYPE );
			m_pSkinChar->DEFAULTANI ();
		}
	}

	//	Note : ��ų ����, �����̻� ȿ�� ����.
	FACTEFF::ReNewEffect ( STARGETID(CROW_PC,m_dwGaeaID,m_vPos), m_pSkinChar, m_sSKILLFACT, m_sSTATEBLOWS, m_matTrans, m_vDir );

	if( GLCONST_CHAR::cCONSTCLASS[emIndex].strCLASS_EFFECT.size() != 0 )
	{
		DxEffcharDataMan::GetInstance().PutPassiveEffect ( m_pSkinChar, GLCONST_CHAR::cCONSTCLASS[emIndex].strCLASS_EFFECT.c_str(), &m_vDir );
	}

	return S_OK;
}


HRESULT GLCharacter::Create ( NavigationMesh* pNavi, SCHARDATA2 *pCharData2, D3DXVECTOR3* pvPos, DWORD dwGaeaID, LPDIRECT3DDEVICEQ pd3dDevice )
{
	GASSERT(pd3dDevice);
	HRESULT hr;

	m_pd3dDevice = pd3dDevice;
	m_dwGaeaID = dwGaeaID;

	m_dwTransfromSkill = SNATIVEID::ID_NULL;

	//	Note : �ɸ����� ������ ����.
	if ( pCharData2 )										SCHARDATA2::Assign ( *pCharData2 );
	else if ( GLCONST_CHAR::VAID_CHAR_DATA2(0,GLCI_SWORDSMAN_M) )	SCHARDATA2::Assign ( GLCONST_CHAR::GET_CHAR_DATA2(0,GLCI_SWORDSMAN_M) );

    m_cInventory.SetAddLine ( GetOnINVENLINE(), true );
	CInnerInterface::GetInstance().SetInventorySlotViewSize ( EM_INVEN_DEF_SIZE_Y + GetOnINVENLINE() );

	// ��Ʈ�� �κ��丮�� ���ΰ� 10ĭ�̹Ƿ� 6ĭ�� �� �߰��Ѵ�.
#if defined(VN_PARAM) //vietnamtest%%%
	m_cVietnamInventory.SetAddLine ( 6, true );
#endif	

	GLCHARLOGIC::INIT_DATA ( FALSE, TRUE );
	m_sCONFTING.RESET();

	//	�ʱ� �� ��ų ����.
	if ( m_wSKILLQUICK_ACT < EMSKILLQUICK_SIZE )
	{
		m_sRunSkill = m_sSKILLQUICK[m_wSKILLQUICK_ACT];
	}

	hr = SkinLoad ( pd3dDevice );
	if ( FAILED(hr) )	return hr;


	//	Note : �̵� ���� �ʱ�ȭ.
	if ( pvPos )	m_vPos = *pvPos;
	else			m_vPos = m_vStartPos;
	
	//	Note : ���� ��ġ �ʱ�ȭ.
	D3DXMatrixTranslation ( &m_matTrans, m_vPos.x, m_vPos.y, m_vPos.z );

	m_actorMove.SetMaxSpeed ( GLCONST_CHAR::cCONSTCLASS[m_CHARINDEX].fWALKVELO );
	if ( pNavi )
	{
		m_actorMove.Create ( pNavi, m_vPos, -1 );
	}

	DoActWait ();

	GLQuestPlay::MAPQUEST& mapQuest = m_cQuestPlay.GetQuestProc ();
	{
		bool bKNOCK(false);

		GLQuestPlay::MAPQUEST_ITER iter = mapQuest.begin();
		GLQuestPlay::MAPQUEST_ITER iter_end = mapQuest.end();
		for ( ; iter!=iter_end; ++iter )
		{
			GLQUESTPROG *pPROG = (*iter).second;
			if ( !pPROG->IsReqREADING () )	continue;

			bKNOCK = true;

			GLQUEST *pQUEST = GLQuestMan::GetInstance().Find ( pPROG->m_sNID.dwID );
			if ( pQUEST )
				CInnerInterface::GetInstance().PrintConsoleText ( ID2GAMEINTEXT("QUEST_KNOCK"), pQUEST->GetTITLE() );
			else
				CInnerInterface::GetInstance().PrintConsoleText ( ID2GAMEINTEXT("QUEST_NOINFO"), pPROG->m_sNID.dwID );
		}

		if ( bKNOCK )
		{
			CInnerInterface::GetInstance().PrintConsoleText ( ID2GAMEINTEXT("QUEST_KNOCK_END") );
		}
	}

	GLFriendClient::GetInstance().Clear();


	GLMSG::SNET_GM_LIMIT_EVENT_TIME_REQ NetMsg;
	NetMsg.dwGaeaID	= m_dwGaeaID;
	NETSEND ( &NetMsg );

#if defined(VN_PARAM) //vietnamtest%%%
	// �̵� �� ������ ��Ʈ�� Ž�� �ý��� �ð��� ��û�Ѵ�.
	GLMSG::SNETPC_VIETNAM_TIME_REQ NetVietnamMsg;
	NetMsg.dwGaeaID	= m_dwGaeaID;	
	NETSENDTOFIELD ( &NetVietnamMsg );
#endif


	PLANDMANCLIENT pLandMClient = GLGaeaClient::GetInstance().GetActiveMap();
	if ( !pLandMClient )								return E_FAIL;

	SNATIVEID mapID = pLandMClient->GetMapID();
	if( pLandMClient->IsInstantMap() ) mapID.wSubID = 0;

	SMAPNODE *pMapNode = GLGaeaClient::GetInstance().FindMapNode ( mapID );
	if ( pMapNode )
	{
		GLLevelFile cLevelFile;
		if( cLevelFile.LoadFile ( pMapNode->strFile.c_str(), TRUE, NULL ) )
		{
			SLEVEL_ETC_FUNC* pEtcFunc = cLevelFile.GetLevelEtcFunc();
			if( !pEtcFunc )	return E_FAIL;
			if( pEtcFunc->m_bUseFunction[EMETCFUNC_CONTROLCAM] )
			{
				D3DXVECTOR3 vFromPt, vLookAtPt, vUpPt;
				DxViewPort::GetInstance().GetViewTrans( vFromPt, vLookAtPt, vUpPt );
				vFromPt = pEtcFunc->m_sControlCam.vCamPos + vLookAtPt;

				DxViewPort::GetInstance().SetViewTrans( vFromPt, vLookAtPt, vUpPt );
				DxViewPort::GetInstance().SetCameraControl( TRUE, pEtcFunc->m_sControlCam.vCamPos, pEtcFunc->m_sControlCam.fUp, 
																	pEtcFunc->m_sControlCam.fDown, pEtcFunc->m_sControlCam.fLeft, 
																	pEtcFunc->m_sControlCam.fRight, pEtcFunc->m_sControlCam.fFar, 
																	pEtcFunc->m_sControlCam.fNear );
			}else{
				DxViewPort::GetInstance().SetCameraControl( FALSE );
			}
		}

	}

	/*Codex System, Jhoniex 2/14/2024 */
	CODEX_STATS(1,1);

	return S_OK;
}

BOOL GLCharacter::IsVALID_STORAGE ( DWORD dwChannel )
{
	if ( dwChannel >= EMSTORAGE_CHANNEL )	return FALSE;
	return m_bStorage[dwChannel];
}

const SITEMCUSTOM& GLCharacter::GET_PRETRADE_ITEM ()
{
	static SITEMCUSTOM sItemCustom;
	sItemCustom.sNativeID = NATIVEID_NULL();

	SINVEN_POS sPreTradeItem = GLTradeClient::GetInstance().GetPreItem();

	if ( !sPreTradeItem.VALID() )		return sItemCustom;

	SINVENITEM* pResistItem = m_cInventory.GetItem ( sPreTradeItem.wPosX, sPreTradeItem.wPosY );
	if ( !pResistItem )					return sItemCustom;

	sItemCustom = pResistItem->sItemCustom;

	return sItemCustom;
}

void GLCharacter::ReSelectAnimation ()
{
	// ����ó���̸� �ִϸ��̼� ���� ����.
	if ( !IsACTION ( GLAT_TALK ) && !IsACTION( GLAT_GATHERING ) && !IsACTION( GLAT_SKILL ) )
	{
		//	Note : ���ϸ��̼� �ʱ�ȭ.
		//

		/*vehicle system, Juver, 2017/08/07 */
		if ( m_bVehicle )
		{
			int emType = m_sVehicle.m_emTYPE;
			if ( emType == VEHICLE_TYPE_BMX )
			{
				EMANI_MAINTYPE emAction = AN_PLACID;
				if ( IsACTION(GLAT_MOVE) ) emAction = IsSTATE(EM_ACT_RUN) ? AN_RUN : AN_WALK;
				else if ( IsACTION(GLAT_SHOCK) ) emAction = AN_SHOCK;
				else if ( IsACTION(GLAT_FALLING) || IsACTION(GLAT_DIE) ) emAction = AN_DIE;
				EMANI_MAINTYPE emMain;
				EMANI_SUBTYPE emSub;
				CHECK_BMX_ANIMATION( emAction, IsSTATE(EM_ACT_VEHICLE_BOOSTER), emMain, emSub );
				m_emANISUBTYPE = AN_SUB_NONE;
				if ( m_pSkinChar->GETCURMTYPE() != emMain || m_pSkinChar->GETCURSTYPE() != emSub )
					m_pSkinChar->SELECTANI( emMain, emSub );
			}
			else if ( emType == VEHICLE_TYPE_BOARD )
			{
				m_emANISUBTYPE = (EMANI_SUBTYPE) ( AN_SUB_HOVERBOARD );
				if ( m_pSkinChar->GETCURSTYPE() !=GLCHARLOGIC::m_emANISUBTYPE )
					m_pSkinChar->SELECTANI ( m_pSkinChar->GETCURMTYPE(), GLCHARLOGIC::m_emANISUBTYPE );
			}
			/* 6-15-23 skateboard by ufdev */
			else if ( emType == VEHICLE_TYPE_SKATE )
			{
				m_emANISUBTYPE = (EMANI_SUBTYPE) ( AN_SUB_SKATEBOARD );
				if ( m_pSkinChar->GETCURSTYPE() !=GLCHARLOGIC::m_emANISUBTYPE )
					m_pSkinChar->SELECTANI ( m_pSkinChar->GETCURMTYPE(), GLCHARLOGIC::m_emANISUBTYPE );
			}else{
				m_emANISUBTYPE = CHECK_VEHICLE_SUB( m_pSkinChar->GETCURMTYPE() );
				if ( m_pSkinChar->GETCURSTYPE() !=GLCHARLOGIC::m_emANISUBTYPE )
					m_pSkinChar->SELECTANI ( CHECK_VEHICLE_MAIN( m_sVehicle.m_sVehicleID ), GLCHARLOGIC::m_emANISUBTYPE );
			}
		}
		else if ( m_bPassenger )
		{	
			PLANDMANCLIENT pLand = GLGaeaClient::GetInstance().GetActiveMap();
			PGLCHARCLIENT pChar = pLand->GetChar ( GLPassengerClient::GetInstance().GetMyPassengerDriver().GetDriver() );
			if ( pChar )
			{
				int emType = pChar->m_sVehicle.m_emTYPE;
				if ( emType != VEHICLE_TYPE_BOARD || emType != VEHICLE_TYPE_SKATE )
				{
					m_emANISUBTYPE = CHECK_VEHICLE_SUB( m_pSkinChar->GETCURMTYPE() , m_bPassenger );
					if ( m_pSkinChar->GETCURSTYPE() !=GLCHARLOGIC::m_emANISUBTYPE )
						m_pSkinChar->SELECTANI ( CHECK_VEHICLE_MAIN( pChar->m_sVehicle.m_sVehicleID ), GLCHARLOGIC::m_emANISUBTYPE );
				}
			}
		}else{
			if ( m_pSkinChar->GETCURSTYPE() !=GLCHARLOGIC::m_emANISUBTYPE )
				m_pSkinChar->SELECTANI ( m_pSkinChar->GETCURMTYPE(), GLCHARLOGIC::m_emANISUBTYPE );			
		}
	}
}

HRESULT GLCharacter::DoActWait ()
{
	m_dwWAIT = 0;
	SetSTATE(EM_ACT_WAITING);

	return S_OK;
}

HRESULT GLCharacter::ReBirth ( WORD wHP, WORD wMP, WORD wSP, D3DXVECTOR3 vPos, bool bWait )
{
	FACTEFF::DeleteEffect ( STARGETID(CROW_PC,m_dwGaeaID,m_vPos), m_pSkinChar, m_sSKILLFACT, m_sSTATEBLOWS );

	//	��Ȱ�� ä��ġ ȸ����.
	INIT_RECOVER ();

	m_sHP.wNow = wHP;
	m_sMP.wNow = wMP;
	m_sSP.wNow = wSP;

	//	�̵��� �㿡 ����.
	MoveActiveMap ( GLGaeaClient::GetInstance().GetActiveMap()->GetNaviMesh(), vPos, bWait );

	TurnAction ( GLAT_IDLE );

	D3DXMATRIX matEffect;
	D3DXMatrixTranslation ( &matEffect, m_vPos.x, m_vPos.y, m_vPos.z );

	STARGETID sTargetID(CROW_PC,m_dwGaeaID,m_vPos);
	DxEffGroupPlayer::GetInstance().NewEffGroup
	(
		GLCONST_CHAR::strREBIRTH_EFFECT.c_str(),
		matEffect,
		&sTargetID
	);

	ReSetSTATE(EM_ACT_DIE);

	return S_OK;
}

HRESULT GLCharacter::MoveActiveMap ( NavigationMesh* pNavi, const D3DXVECTOR3 &vPos, bool bWait )
{
	if ( bWait ) DoActWait ();

	//	Note : �̵� ���� �ʱ�ȭ.
	m_vPos = vPos;

	m_actorMove.Stop ();
	if ( pNavi )
	{
		m_actorMove.Create ( pNavi, m_vPos, -1 );
		SetPosition ( m_vPos );
	}

	ReSetSTATE(EM_REQ_GATEOUT);

	// �̵� �� ������ �̺�Ʈ �ð��� ��û�Ѵ�.
	GLMSG::SNET_GM_LIMIT_EVENT_TIME_REQ NetMsg;
	NetMsg.dwGaeaID	= m_dwGaeaID;
	NETSEND ( &NetMsg );

#if defined(VN_PARAM) //vietnamtest%%%
	// �̵� �� ������ ��Ʈ�� Ž�� �ý��� �ð��� ��û�Ѵ�.
	GLMSG::SNETPC_VIETNAM_TIME_REQ NetVietnamMsg;
	NetMsg.dwGaeaID	= m_dwGaeaID;	
	NETSENDTOFIELD ( &NetVietnamMsg );
#endif

	PLANDMANCLIENT pLandMClient = GLGaeaClient::GetInstance().GetActiveMap();
	if ( !pLandMClient )								return E_FAIL;

	SNATIVEID mapID = pLandMClient->GetMapID();
	if( pLandMClient->IsInstantMap() ) mapID.wSubID = 0;

	SMAPNODE *pMapNode = GLGaeaClient::GetInstance().FindMapNode ( mapID );
	if ( pMapNode )
	{
		GLLevelFile cLevelFile;
		if( cLevelFile.LoadFile ( pMapNode->strFile.c_str(), TRUE, NULL ) )

		{
			SLEVEL_ETC_FUNC* pEtcFunc = cLevelFile.GetLevelEtcFunc();
			if( !pEtcFunc )	return E_FAIL;
			if( pEtcFunc->m_bUseFunction[EMETCFUNC_CONTROLCAM] )
			{
				D3DXVECTOR3 vFromPt, vLookAtPt, vUpPt;
				DxViewPort::GetInstance().GetViewTrans( vFromPt, vLookAtPt, vUpPt );
				vFromPt = pEtcFunc->m_sControlCam.vCamPos + vLookAtPt;

				DxViewPort::GetInstance().SetViewTrans( vFromPt, vLookAtPt, vUpPt );
				DxViewPort::GetInstance().SetCameraControl( TRUE, pEtcFunc->m_sControlCam.vCamPos, pEtcFunc->m_sControlCam.fUp, 
																	pEtcFunc->m_sControlCam.fDown, pEtcFunc->m_sControlCam.fLeft, 
																	pEtcFunc->m_sControlCam.fRight, pEtcFunc->m_sControlCam.fFar, 
																	pEtcFunc->m_sControlCam.fNear );
			}else{
				DxViewPort::GetInstance().SetCameraControl( FALSE );
			}
		}

	}


	return S_OK;
}

// *****************************************************
// Desc: ������ ������ ������Ʈ
// *****************************************************
HRESULT GLCharacter::UpdateSuit( BOOL bChangeHair, BOOL bChangeFace )
{
	GASSERT(m_pd3dDevice);

	EMCHARINDEX emIndex = CharClassToIndex(m_emClass);
	DxSkinCharData* pSkinChar = DxSkinCharDataContainer::GetInstance().FindData ( GLCONST_CHAR::szCharSkin[emIndex] );
	if ( !pSkinChar )	return E_FAIL;

	const GLCONST_CHARCLASS &sCONST = GLCONST_CHAR::cCONSTCLASS[emIndex];

	/*dmk14 character simple*/
	const SCHARDATA2& sCHARDATA = GLCONST_CHAR::GET_CHAR_DATA2(m_wSchool,emIndex);

	if ( bChangeFace )
	{
		// ��
		if ( sCONST.dwHEADNUM > m_wFace )
		{
			std::string strHEAD_CPS = sCONST.strHEAD_CPS[m_wFace];
		
			PDXCHARPART pCharPart = NULL;
			pCharPart = m_pSkinChar->GetPiece(PIECE_HEAD);		//	���� ���� ��Ų.

			if ( pCharPart && strcmp(strHEAD_CPS.c_str(),pCharPart->m_szFileName) )
			{
				m_pSkinChar->SetPiece ( strHEAD_CPS.c_str(), m_pd3dDevice, 0x0, 0, TRUE );
			}
		}
	}
	// ��Ÿ��
	if( bChangeHair )
	{
		if ( sCONST.dwHAIRNUM > m_wHair )
		{
			std::string strHAIR_CPS = sCONST.strHAIR_CPS[m_wHair];
		
			PDXCHARPART pCharPart = NULL;
			pCharPart = m_pSkinChar->GetPiece(PIECE_HAIR);		//	���� ���� ��Ų.

			if ( pCharPart && strcmp(strHAIR_CPS.c_str(),pCharPart->m_szFileName) )
			{
				m_pSkinChar->SetPiece ( strHAIR_CPS.c_str(), m_pd3dDevice, 0x0, 0, TRUE );
			}
		}
	}

	m_pSkinChar->SetHairColor( m_wHairColor );

	// ������ ������ ������Ʈ
	for ( int i=0; i<SLOT_NSIZE_S_2; i++ )
	{	
		// ���� �������� ���Ⱑ �ƴϸ� �Ѿ��.
		if( !IsCurUseArm( EMSLOT(i) ) ) continue;

		SITEMCUSTOM ItemCustom = m_PutOnItems[i];

		/*ABL system, Juver, 2017/06/02 */
		if ( i == SLOT_LHAND  )	ItemCustom = m_PutOnItems[SLOT_RHAND];
		if ( i == SLOT_LHAND_S  )	ItemCustom = m_PutOnItems[SLOT_RHAND_S];

		// ���� ������
		SNATIVEID nidITEM = ItemCustom.nidDISGUISE;
		if ( nidITEM==SNATIVEID(false) )	nidITEM = ItemCustom.sNativeID;
		
		if ( !m_bVehicle && i == SLOT_VEHICLE  ) nidITEM = SNATIVEID(false);
		else if (  m_bVehicle && i == SLOT_VEHICLE )
		{
			nidITEM = m_sVehicle.GetSkinID();
			if ( nidITEM == SNATIVEID(false) )
			{
				m_sVehicle.m_sVehicleID = ItemCustom.sNativeID;
				nidITEM = ItemCustom.sNativeID;
			}
		}

		// ��ȿ���� ������
		if ( nidITEM == SNATIVEID(false) )
		{
			//	Note : �⺻ ��Ų�� ���� ������ ��Ų�� Ʋ�� ���.
			//	SLOT->PIECE.
			PDXSKINPIECE pSkinPiece = NULL;	//	�⺻ ��Ų.
			PDXCHARPART pCharPart = NULL;	//	���� ���� ��Ų.

			/*ABL system, Juver, 2017/06/02 */
			DxAttBoneLink* pBoneLink = NULL;
			DxAttBone* pAttBone = NULL;

			EMPIECECHAR emPiece = SLOT_2_PIECE(EMSLOT(i));
			if ( emPiece!=PIECE_SIZE )
			{
				pSkinPiece = pSkinChar->GetPiece(emPiece);	//	�⺻ ��Ų.
				pCharPart = m_pSkinChar->GetPiece(emPiece);	//	���� ���� ��Ų.

				/*ABL system, Juver, 2017/06/02 */
				pBoneLink = pSkinChar->GetAttBone(emPiece);
				pAttBone = m_pSkinChar->GetAttBone(emPiece);
			}

			/*ABL system, Juver, 2017/06/02 */
			if ( pBoneLink )
			{
				if ( pAttBone && strcmp( pBoneLink->GetFileName(), pAttBone->GetFileName() ) )
				{
					m_pSkinChar->SetAttBone( pBoneLink, m_pd3dDevice, 0X0, 0, TRUE );
				}
				else if ( !pAttBone )
				{
					m_pSkinChar->SetAttBone( pBoneLink, m_pd3dDevice, 0X0, 0, TRUE );
				}
			}
			else if ( pSkinPiece )
			{
				if ( pCharPart && strcmp(pSkinPiece->m_szFileName,pCharPart->m_szFileName) )
					m_pSkinChar->SetPiece ( pSkinPiece->m_szFileName, m_pd3dDevice, 0X0, 0, TRUE );
			}
			else
			{
				if ( pCharPart )	m_pSkinChar->ResetPiece(emPiece);
			}

			/*upgrade effect, Juver, 2017/09/01 */
			EMPIECECHAR piece_reset = SLOT_2_UPGRADEPIECE( EMSLOT(i) );
			if ( piece_reset != PIECE_SIZE )	
				m_pSkinChar->ResetPiece( piece_reset );
		}
		// ��ȿ�ϸ�
		else
		{
			SITEM* pItem = GLItemMan::GetInstance().GetItem ( nidITEM );
			if ( pItem ) 
			{
				/*character simple, Juver, 2017/10/01 */
				BOOL bCharacterSimple = RANPARAM::bCharacterSimple;
				bCharacterSimple = FALSE;

				/*Item Self Effect, Juver, 2017/06/09 */
				std::string strSelfEffect = pItem->GetSelfBodyEffect();

				/*ABL system, Juver, 2017/06/02 */
				if ( pItem->sBasicOp.emItemType != ITEM_VEHICLE )
				{
					std::string strFileName = pItem->GetWearingFileR( emIndex );
					if ( i == SLOT_LHAND || i == SLOT_LHAND_S )	strFileName = pItem->GetWearingFileL( emIndex );

					if ( i >= PIECE_NECK && i <= PIECE_ACCESSORY)	m_pSkinChar->ResetPiece( i );

					/*character simple, Juver, 2017/10/01 */
					if ( bCharacterSimple  )
					{
						if ( i < SLOT_WEAR_SIMPLE )
						{
							EMCHARGENDER char_gender = CharIndexToGender( emIndex );
							/*dmk14 character simple*/
							//strFileName = sCHARDATA.strSimpleWear[i];
							switch ( sCHARDATA.m_wSchool )
							{
							case 0:
								{
									if ( char_gender == GLGENDER_W )
										strFileName = GLCONST_CHAR::SGstrSimpleWearF[i];
									else if ( char_gender == GLGENDER_M )
										strFileName = GLCONST_CHAR::SGstrSimpleWearM[i];
								}
								break;
							case 1:
								{
									if ( char_gender == GLGENDER_W )
										strFileName = GLCONST_CHAR::MPstrSimpleWearF[i];
									else if ( char_gender == GLGENDER_M )
										strFileName = GLCONST_CHAR::MPstrSimpleWearM[i];
								}
								break;
							case 2:
								{
									if ( char_gender == GLGENDER_W )
										strFileName = GLCONST_CHAR::PHstrSimpleWearF[i];
									else if ( char_gender == GLGENDER_M )
										strFileName = GLCONST_CHAR::PHstrSimpleWearM[i];
								}
								break;
							}
						}
						else if ( i == SLOT_LHAND || i == SLOT_LHAND_S )	
						{
							strFileName = sCHARDATA.strSimpleWear[5];
						}
						else strFileName = " ";
					}

					DxAttBoneLink* pBoneLink = DxAttBoneLinkContainer::GetInstance().LoadData( strFileName.c_str(), m_pd3dDevice, TRUE );
					if ( pBoneLink )	m_pSkinChar->SetAttBone( pBoneLink, m_pd3dDevice, NULL, ItemCustom.GETGRADE_EFFECT(), TRUE, strSelfEffect.c_str() );
					else	m_pSkinChar->SetPiece ( strFileName.c_str(), m_pd3dDevice, NULL, ItemCustom.GETGRADE_EFFECT(), TRUE, strSelfEffect.c_str() );
				
					/*item color, Juver, 2018/01/10 */
					EMPIECECHAR piece_color = SLOT_2_PIECE(EMSLOT(i));
					if ( piece_color != PIECE_SIZE )
					{
						m_pSkinChar->SetColor1( piece_color, ItemCustom.wColor1 );
						m_pSkinChar->SetColor2( piece_color, ItemCustom.wColor2 );
					}
					
					/*upgrade effect, Juver, 2017/09/01 */
					BOOL bResetUpgradeEffect = TRUE;
					if( ItemCustom.GETGRADE_EFFECT() >= 6 && ( i == SLOT_UPPER || i == SLOT_LOWER || i == SLOT_HAND || i == SLOT_FOOT ) )
					{
						EMCHARGENDER emGender = CharClassToGender( m_emClass );
						std::string strPartName[4] = { "body", "leg", "hand", "foot" };
						std::string strGender[2] = { "w", "m" };

						CString strUpgradeFileName;
						strUpgradeFileName.Format("%s_bs_%s_enchent+%d.cps", strGender[emGender].c_str(), strPartName[i-1].c_str(), ItemCustom.GETGRADE_EFFECT() );
						HRESULT hrSetUpgrade = m_pSkinChar->SetPiece ( strUpgradeFileName.GetString(), m_pd3dDevice, NULL, ItemCustom.GETGRADE_EFFECT(), TRUE );
						if ( hrSetUpgrade == S_OK )	bResetUpgradeEffect = FALSE;
					}

					if ( bResetUpgradeEffect )
					{
						EMPIECECHAR piece_reset = SLOT_2_UPGRADEPIECE( EMSLOT(i) );
						if ( piece_reset != PIECE_SIZE )	
							m_pSkinChar->ResetPiece( piece_reset );
					}
				}
				else
				{
					/*vehicle system, Juver, 2017/08/06 */
					DxVehicleData*	pVehicleData = DxVehicleDataContainer::GetInstance().LoadData( pItem->GetWearingFileR(emIndex), m_pd3dDevice, TRUE  );
					if ( pVehicleData )
					{
						m_pSkinChar->SetVehicle ( pVehicleData, m_pd3dDevice, NULL, ItemCustom.GETGRADE_EFFECT(), TRUE, strSelfEffect.c_str() );

						if ( m_pSkinChar->m_pVehicle )
						{
							/* vehicle no accessory, Juver, 2018/02/14 */
							if ( !pItem->sVehicle.bNoAcc )
							{	
								for( int j=0; j<VEHICLE_ACCETYPE_SIZE; j++ )
								{
									SITEM* pVehicleItem = GLItemMan::GetInstance().GetItem ( m_sVehicle.m_PutOnItems[j].sNativeID );
									if ( pVehicleItem )
										m_pSkinChar->m_pVehicle->SetPiece( pVehicleItem->GetVehicleWearingFile( pItem->sVehicle.emVehicleSubType ), m_pd3dDevice, NULL, ItemCustom.GETGRADE_EFFECT(), TRUE );
								}
							}
							
							/*bike color , Juver, 2017/11/15 */
							if ( pItem->sVehicle.emVehicleType == VEHICLE_TYPE_BIKE )
							{
								for ( int ncolor=0; ncolor<BIKE_COLOR_SLOT_PART_SIZE; ++ncolor )
								{
									EMPIECECHAR piece_color = BIKE_COLOR_SLOT_TO_PIECE( (BIKE_COLOR_SLOT_PART) ncolor );
									BOOL bColor1 = IS_BIKECOLOR_1( (BIKE_COLOR_SLOT_PART) ncolor );
									if ( bColor1 )
										m_pSkinChar->m_pVehicle->SetColor1( piece_color, m_sVehicle.m_wColor[ncolor] );
									else
										m_pSkinChar->m_pVehicle->SetColor2( piece_color, m_sVehicle.m_wColor[ncolor] );
								}
							}

							/* car, cart color, Juver, 2018/02/14 */
							if ( pItem->sVehicle.emVehicleType == VEHICLE_TYPE_CAR || pItem->sVehicle.emVehicleType == VEHICLE_TYPE_CART )
							{
								m_pSkinChar->m_pVehicle->SetColor1( PIECE_SIZE, m_sVehicle.m_wColor[BIKE_COLOR_SLOT_PART_A1] );
								m_pSkinChar->m_pVehicle->SetColor2( PIECE_SIZE, m_sVehicle.m_wColor[BIKE_COLOR_SLOT_PART_A2] );
							}
						}	
					}
					else
						m_pSkinChar->SetPiece ( pItem->GetWearingFileR(emIndex), m_pd3dDevice, NULL, ItemCustom.GETGRADE_EFFECT(), TRUE, strSelfEffect.c_str() );
				}
			}
		}
	}

	/*dmk14 general effect*/
	UpdateGeneralEffect();

	//	Note : ��ų ����, �����̻� ȿ�� ����.
	FACTEFF::ReNewEffect ( STARGETID(CROW_PC,m_dwGaeaID,m_vPos), m_pSkinChar, m_sSKILLFACT, m_sSTATEBLOWS, m_matTrans, m_vDir );

	if( GLCONST_CHAR::cCONSTCLASS[emIndex].strCLASS_EFFECT.size() != 0 )
	{
		DxEffcharDataMan::GetInstance().PutPassiveEffect ( m_pSkinChar, GLCONST_CHAR::cCONSTCLASS[emIndex].strCLASS_EFFECT.c_str(), &m_vDir );
	}

	if( m_dwTransfromSkill != SNATIVEID::ID_NULL )
	{
		PGLSKILL pSkill = GLSkillMan::GetInstance().GetData ( m_sSKILLFACT[m_dwTransfromSkill].sNATIVEID.wMainID, m_sSKILLFACT[m_dwTransfromSkill].sNATIVEID.wSubID );
		if( pSkill ) 
		{
			for( BYTE i = 0; i < SKILL::EMTRANSFORM_NSIZE; i++ )
			{
				if( m_wSex == 1 )
				{				
					m_pSkinChar->SetPiece ( pSkill->m_sSPECIAL_SKILL.strTransform_Man[i].c_str(), m_pd3dDevice, 0X0, 0, TRUE );
				}else{
					m_pSkinChar->SetPiece ( pSkill->m_sSPECIAL_SKILL.strTransform_Woman[i].c_str(), m_pd3dDevice, 0X0, 0, TRUE );
				}
			}
		}
	}

	return S_OK;
}

WORD GLCharacter::GetBodyRadius ()
{
	return GETBODYRADIUS();
}

HRESULT GLCharacter::SetPosition ( D3DXVECTOR3 vPos )
{
	m_vPos = vPos;
	m_actorMove.SetPosition ( m_vPos, -1 );
	if ( m_actorMove.PathIsActive() )		m_actorMove.Stop();

	return S_OK;
}

EMCONFT_TYPE GLCharacter::GetConftType ( DWORD dwID )
{
	PGLCHARCLIENT pChar = GLGaeaClient::GetInstance().GetChar ( dwID );
	if ( !pChar )		return EMCONFT_NONE;

	if ( IsClubMaster() && pChar->IsClubMaster() )			return EMCONFT_GUILD;
	else if ( IsPartyMaster() && pChar->IsPartyMaster() )	return EMCONFT_PARTY;
	else													return EMCONFT_ONE;

	return EMCONFT_NONE;
}

//void GLCharacter::DoPASSIVITY ( BOOL bPASSIVITY )
//{
//	if ( m_bPASSIVITY_ACTION_CHECK )	return;

//	m_bPASSIVITY_ACTION = bPASSIVITY;
//	m_fPASSIVITY_ACTION_ELAPS = 0.0f;

//	if ( !bPASSIVITY )
//	{
//		ResetPASSIVITY ();
//	}
//}

enum
{
	EMPASSIVITY_ACTION_TOTAL		= 3600,
	EMPASSIVITY_ACTION_ELAPS		= 60,
	EMPASSIVITY_ACTION_CHECK		= 120,
	EMPASSIVITY_ACTION_CHECK_RESET	= 180,
};

//bool GLCharacter::CheckPASSIVITY ( float fElaps )
//{
//	if ( m_bPASSIVITY_ACTION_CHECK )
//	{
//		m_fPASSIVITY_ACTION_CHECK += fElaps;
//		return true;
//	}

//	m_fPASSIVITY_ACTION_ELAPS += fElaps;
//	m_fPASSIVITY_ACTION_TOTAL += fElaps;

	//if ( m_fPASSIVITY_ACTION_ELAPS > EMPASSIVITY_ACTION_CHECK_RESET )
	//{
	//	ResetPASSIVITY ();
	//}

//	if ( m_fPASSIVITY_ACTION_TOTAL > EMPASSIVITY_ACTION_TOTAL )
//	{
//		m_bPASSIVITY_ACTION_CHECK = TRUE;
//		CDebugSet::ToListView ( "[___CheckPASSIVITY___]" );
//		return true;
//	}

//	return false;
//}

//bool GLCharacter::IsBlockPASSIVITY ()
//{
//	return ( m_bPASSIVITY_ACTION_CHECK && m_fPASSIVITY_ACTION_CHECK>EMPASSIVITY_ACTION_CHECK );
//}

//void GLCharacter::ResetPASSIVITY ()
//{
//	m_bPASSIVITY_ACTION = FALSE;
//	m_fPASSIVITY_ACTION_ELAPS = 0.0f;
//	m_fPASSIVITY_ACTION_TOTAL = 0.0f;
//	m_bPASSIVITY_ACTION_CHECK = FALSE;
//	m_fPASSIVITY_ACTION_CHECK = 0.0f;
//}

BOOL GLCharacter::ActionMoveTo ( float fTime, D3DXVECTOR3 vFromPt, D3DXVECTOR3 vTargetPt, BOOL bContinue, BOOL bREACT )
{
	if ( m_sPMarket.IsOpen() ) return FALSE;
	if ( m_bPassenger ) return FALSE;

	if ( m_bSTATE_STUN )	   return FALSE;

	BOOL bColl=FALSE;
	DWORD dwCollID;
	D3DXVECTOR3 vCollPos;
	if ( m_actorMove.GetParentMesh() )
	{
		m_actorMove.GetParentMesh()->IsCollision ( vFromPt, vTargetPt, vCollPos, dwCollID, bColl );
	}
	if ( !bColl )	return FALSE;
	
	//	�̵��ϰ��� �ϴ� ������ ���� �ִ� ������ ��ĥ ��� �̵� �Ұ�.
	bColl = GLGaeaClient::GetInstance().IsCollisionMobToPoint ( vCollPos, GETBODYRADIUS() );
	if ( bColl )	return FALSE;

	BOOL bGoto = m_actorMove.GotoLocation
	(
		vCollPos+D3DXVECTOR3(0,+10,0),
		vCollPos+D3DXVECTOR3(0,-10,0)
	);

	if ( bGoto )
	{
		TurnAction ( GLAT_MOVE );
		m_sTargetID.vPos = vCollPos;

		//	Note : �̵� �޽��� ����.
		GLMSG::SNETPC_GOTO NetMsg;
		NetMsg.dwActState = m_dwActState;
		NetMsg.vCurPos = m_vPos;
		NetMsg.vTarPos = m_sTargetID.vPos;

		m_sLastMsgMove = NetMsg;

		if ( RANPARAM::bClickEffect )
		{
			STARGETID sTargetID( CROW_PC, m_dwGaeaID, vCollPos );
			D3DXMATRIX matTrans;
			D3DXMatrixTranslation ( &matTrans, vCollPos.x, vCollPos.y, vCollPos.z );
			DxEffExtra::GetInstance().NewClickEff ( GLCONST_CHAR::strCLICK_EFFECT.c_str(), matTrans, &sTargetID );
		}

		//	Note : �޼��� �߻�. ( ���������� �߻��ϴ� �̵� ��Ʈ���� �Ϻθ� �޽��� �߻�. )
		//
		/* 8-10-22, visual bug on movement - ufdev */
		if ( bContinue && DxGlobalStage::GetInstance().IsEmulator() &&
			(m_fLastMsgMoveSend+m_fELAPS_MOVE) > fTime )		
			return TRUE;

		//DoPASSIVITY ( bREACT );

		if ( m_actorMove.PathIsActive() )
		{
			m_fLastMsgMoveSend = fTime;
			m_sLastMsgMoveSend = NetMsg;
			NETSENDTOFIELD ( &NetMsg );
		}
	}

	return TRUE;
}

BOOL GLCharacter::LargeMapMoveTo( D3DXVECTOR3* pPos )
{

	if ( UserPrivilegeRank(m_dwUserLvl) >= USER_MASTER )
	{
		int nPosX(0), nPosY(0);
		PLANDMANCLIENT pLandClient = GLGaeaClient::GetInstance().GetActiveMap();
		if ( pLandClient )
		{
			const GLMapAxisInfo &sMapAxisInfo = pLandClient->GetMapAxisInfo();
			sMapAxisInfo.Convert2MapPos ( pPos->x, pPos->z, nPosX, nPosY );

			if (DxGlobalStage::GetInstance().IsEmulator())
			{
				GLMSG::SNET_GM_MOVE2MAPPOS_FLD NetMsgFld;
				NetMsgFld.nidMAP = pLandClient->GetMapID();
				NetMsgFld.dwPOSX = nPosX;
				NetMsgFld.dwPOSY = nPosY;
				NetMsgFld.dwGaeaID = 0;
				NETSENDTOFIELD(&NetMsgFld);
			}
			else
			{
				GLMSG::SNET_GM_MOVE2MAPPOS NetMsg;
				NetMsg.nidMAP = pLandClient->GetMapID();
				NetMsg.dwPOSX = nPosX;
				NetMsg.dwPOSY = nPosY;
				NETSEND(&NetMsg);
			}
		}
		return FALSE;
	}

	D3DXVECTOR3 vFrom = *pPos;
	vFrom.y += 1000.0f;

	D3DXVECTOR3 vTarget = *pPos;
	vTarget.y -= 1000.0f;

	return ActionMoveTo( 0.0f, vFrom, vTarget, FALSE, TRUE );
}

void GLCharacter::TurnAction ( EMACTIONTYPE toAction )
{
	//	Note : �� �׼� ����.
	//
	switch ( m_Action )
	{
	case GLAT_ATTACK:
		if ( toAction<=GLAT_TALK )
		{
			//	Note : ���� ���� �޼��� �߻�.
			GLMSG::SNETPC_ATTACK_CANCEL NetMsg;
			NETSENDTOFIELD ( &NetMsg );
		}
		break;

	case GLAT_SKILL:
		if ( toAction == GLAT_MOVE || toAction == GLAT_ATTACK || toAction == GLAT_SHOCK )
		{
			GLMSG::SNETPC_SKILL_CANCEL NetMsg;
			NETSENDTOFIELD ( &NetMsg );
		}

		m_idACTIVESKILL = NATIVEID_NULL();
		SetDefenseSkill( false );
		m_wTARNUM = 0;
		break;

	case GLAT_FALLING:
		if ( toAction==GLAT_FALLING )	return;
		break;
		
	case GLAT_DIE:
		if ( toAction==GLAT_FALLING || toAction==GLAT_DIE )	return;
		break;

	case GLAT_CONFT_END:
		ReSetSTATE(EM_ACT_CONFT_WIN);
		break;
	case GLAT_GATHERING:
		ReqCancelGathering();
		break;
	};

	//	Note : �׼� �ʱ�ȭ.
	//

	m_Action = toAction;



	//	Note : �׼� �ٲ�.
	//
	switch ( m_Action )
	{
	case GLAT_IDLE:
		{
			m_fIdleTime = 0.0f;

			/*dash skill logic, Juver, 2017/06/17 */
			m_wActionAnim = AN_SUB_00_SIZE;

			/*dmk14 visual bug fix*/
			if ( m_actorMove.PathIsActive() )	m_actorMove.Stop();
		}
		break;

	case GLAT_ATTACK:
		{
			StartAttackProc ();

			/*dmk14 visual bug fix*/
			if ( m_actorMove.PathIsActive() )	m_actorMove.Stop();
		}
		break;

	case GLAT_SKILL:
		{
			m_pSkinChar->m_bResetSkillAni = TRUE;
			StartSkillProc ();

			/*dmk14 visual bug fix*/
			if ( m_actorMove.PathIsActive() )	m_actorMove.Stop();
		}
		break;

	case GLAT_TALK:
		{
		}
		break;

	case GLAT_FALLING:
		m_sHP.wNow = 0;
	
		FACTEFF::DeleteEffect ( STARGETID(CROW_PC,m_dwGaeaID,m_vPos), m_pSkinChar, m_sSKILLFACT, m_sSTATEBLOWS );
		break;

	case GLAT_DIE:
		//	ä���� 0�� �ʱ�ȭ.
		//	( Ŭ���̾�Ʈ���� ȸ���� �������� �������� ä���� 0 �϶� 0�� �ƴҼ� ���� )
		m_sHP.wNow = 0;

		/*dmk14 super saiyan effect*/
		m_bUseGenEffect = false;
		UpdateGenEffect();

		FACTEFF::DeleteEffect ( STARGETID(CROW_PC,m_dwGaeaID,m_vPos), m_pSkinChar, m_sSKILLFACT, m_sSTATEBLOWS );
		break;

	case GLAT_CONFT_END:
		break;

	case GLAT_GATHERING:		
		break;

	default:
		GASSERT("GLCharacter::TurnAction() �غ���� ���� ACTION �� ���Խ��ϴ�.");
		break;
	};

	if ( m_actorMove.PathIsActive() )
	{
		/*push pull skill logic, Juver, 2017/06/05 */
		/*dash skill logic, Juver, 2017/06/17 */
		if ( !IsACTION(GLAT_MOVE) && !IsACTION(GLAT_PUSHPULL) && !IsACTION(GLAT_SKILLMOVE) && !IsACTION(GLAT_SKILLDASH) ) m_actorMove.Stop();
	}
}

BOOL GLCharacter::IsCtrlBlockBody ()
{
	if ( IsACTION(GLAT_SHOCK) )		return TRUE;
	if ( IsACTION(GLAT_PUSHPULL) )	return TRUE;
	if ( IsACTION(GLAT_SKILLMOVE) )	return TRUE; /*push pull skill logic, Juver, 2017/06/05 */
	if ( IsACTION(GLAT_SKILLDASH) )	return TRUE; /*dash skill logic, Juver, 2017/06/17 */
	if ( IsACTION(GLAT_CONFT_END) )	return TRUE;
	if ( IsACTION(GLAT_GATHERING) && ( m_dwANISUBGESTURE == 0 ||  m_dwANISUBGESTURE == 1 ) ) 
		return TRUE;

	return FALSE;
}

BOOL GLCharacter::IsValidBody ()
{
	if ( IsSTATE(EM_ACT_WAITING) )		return FALSE;
	if ( IsSTATE(EM_REQ_GATEOUT) )		return FALSE;
	if ( IsSTATE(EM_ACT_DIE) )			return FALSE;

	return ( m_Action < GLAT_FALLING );
}

BOOL GLCharacter::IsDie ()
{
	if ( !IsSTATE(EM_ACT_DIE) )
	{
		if ( IsACTION(GLAT_DIE) )		return TRUE;
	}

	return FALSE;
}

BOOL GLCharacter::IsPartyMaster ()
{
	GLPARTY_CLIENT* pParty = GLPartyClient::GetInstance().GetMaster();
	if ( pParty==NULL )		return FALSE;
	
	return ( pParty->m_dwGaeaID==m_dwGaeaID );
}

BOOL GLCharacter::IsPartyMem ()
{
	return GLPartyClient::GetInstance().GetMaster()!=NULL;
}

BOOL GLCharacter::IsClubMaster ()
{
	return m_sCLUB.m_dwMasterID==m_dwCharID;
}

BOOL GLCharacter::IsCDCertify ()
{
	return m_sCLUB.IsMemberFlgCDCertify(m_dwCharID);
}

void GLCharacter::P2PReaction ( const STARGETID &sTargetID, const DWORD dwML, const bool bcontinue, BOOL &bMove, D3DXVECTOR3 &vMoveTo )
{
	if ( m_bSTATE_STUN )				return;
	if ( m_bPassenger ) return;
	
	if ( dwML & (DXKEY_UP|DXKEY_DUP) )
	{
		//	Note : ������ ���.
		SREACTION sREC_TEMP = ( m_sREACTION.sTARID == sTargetID ) ? m_sREACTION : SREACTION();
		m_sREACTION.RESET();

		PLANDMANCLIENT pLandMan = GLGaeaClient::GetInstance().GetActiveMap();
		
		PGLCHARCLIENT pCharClient = pLandMan->GetChar ( sTargetID.dwID );
		if ( !pCharClient )		return;


		const D3DXVECTOR3 &vTarPos = pCharClient->GetPosition();

		float fMoveDist = FLT_MAX;
		float fDist = D3DXVec3Length ( &D3DXVECTOR3(m_vPos-vTarPos) );
		if ( IsACTION(GLAT_MOVE) )	fMoveDist = D3DXVec3Length ( &D3DXVECTOR3(m_sTargetID.vPos-vTarPos) );

		WORD wP2PRange = pCharClient->GetBodyRadius() + GETBODYRADIUS() + 25;
		WORD wP2PAbleDis = wP2PRange + 2;

		if ( fDist>wP2PAbleDis )
		{
			if ( fMoveDist > wP2PAbleDis )
			{
				//	Note : �̵����� ����.
				//
				D3DXVECTOR3 vDir = vTarPos - m_vPos;
				D3DXVec3Normalize ( &vDir, &vDir );

				bMove = TRUE;
				vMoveTo = m_vPos + vDir*wP2PRange;
				vMoveTo.y = vTarPos.y;

				//	Note : ������ ���.
				//
				m_sREACTION.emREACTION = REACT_P2P;
				m_sREACTION.sTARID = sTargetID;
				m_sREACTION.vMARK_POS = vMoveTo;
			}
			else
			{
				m_sREACTION = sREC_TEMP;
			}

			return;
		}

		//	Note : PtoP �޴�.
		//
		//bool bVALID_CLUB = m_sCLUB.m_dwID!=CLUB_NULL;
		//bool bMASTER = m_sCLUB.m_dwMasterID==m_dwCharID;

		if( !GLCONST_CHAR::bBATTLEROYAL )
		{
			CInnerInterface::GetInstance().SetPtoPWindowOpen( pCharClient, sTargetID.dwID, m_sCLUB );
		}
	}
}

void GLCharacter::PvPReaction ( const STARGETID &sTargetID, const DWORD dwML, const bool bcontinue, BOOL &bMove, D3DXVECTOR3 &vMoveTo )
{

	if ( m_bSTATE_STUN )	return;	
	if ( m_bReqVehicle ) return;
	if ( m_bVehicle ) return;
	if ( m_bPassenger ) return;

	// ���ݾִϸ��̼��� ��������
	if ( !m_bAttackable ) return;

	PLANDMANCLIENT pLand = GLGaeaClient::GetInstance().GetActiveMap();
	if ( pLand && pLand->IsPeaceZone() )	return;

	//	Note : ������ ���.
	SREACTION sREC_TEMP = ( m_sREACTION.sTARID == sTargetID ) ? m_sREACTION : SREACTION();
	m_sREACTION.RESET();

	const D3DXVECTOR3 &vTarPos = sTargetID.vPos;

	float fMoveDist = FLT_MAX;
	float fDist = D3DXVec3Length ( &D3DXVECTOR3(m_vPos-vTarPos) );
	if ( IsACTION(GLAT_MOVE) )	fMoveDist = D3DXVec3Length ( &D3DXVECTOR3(m_sTargetID.vPos-vTarPos) );

	GLCOPY* pTarget = GLGaeaClient::GetInstance().GetCopyActor ( sTargetID );
	if ( !pTarget )		return;

	//	Note : ��Ÿ� ������ ��츸 ���ݰ��ɰŸ��� �����Ÿ� �ɼ� ���� ������.
	//
	WORD wAttackRange = pTarget->GetBodyRadius() + GETBODYRADIUS() + GETATTACKRANGE() + 2;
	if ( ISLONGRANGE_ARMS() )	 wAttackRange += (WORD) GETSUM_TARRANGE();
	WORD wAttackAbleDis = wAttackRange + 2;

	if ( fDist>wAttackAbleDis )
	{
		if ( fMoveDist > wAttackAbleDis )
		{
			//	Note : �̵����� ����.
			//
			D3DXVECTOR3 vPos = vTarPos - m_vPos;
			D3DXVec3Normalize ( &vPos, &vPos );

			bMove = TRUE;
			vMoveTo = vTarPos - vPos*wAttackRange;
			vMoveTo.y = vTarPos.y;

			//	Note : ������ ���.
			//
			m_sREACTION.emREACTION = REACT_PVP;
			m_sREACTION.bCONTINUE = bcontinue;
			m_sREACTION.sTARID = sTargetID;
			m_sREACTION.vMARK_POS = vMoveTo;
		}
		else
		{
			m_sREACTION = sREC_TEMP;
		}

		return;
	}

	//	������ �浹�ϴ��� �˻�.
	//	
	D3DXVECTOR3 vPos1 = GetPosition(); vPos1.y += 15.0f;
	D3DXVECTOR3 vPos2 = vTarPos; vPos2.y += 15.0f;
	
	BOOL bCollision;
	D3DXVECTOR3 vCollision;
	LPDXFRAME pDxFrame;

	DxLandMan *pLandMan = GLGaeaClient::GetInstance().GetActiveMap()->GetLandMan();
	pLandMan->IsCollision ( vPos1, vPos2, vCollision, bCollision, pDxFrame, FALSE );
	if ( bCollision )	return;

	PANIMCONTNODE pAnicont = m_pSkinChar->GETANI ( AN_ATTACK, GLCHARLOGIC::m_emANISUBTYPE );
	if ( !pAnicont )	return;

	WORD wStrikeNum = pAnicont->pAnimCont->m_wStrikeCount;

	//	Note : ���ݼ��� ���� �˻�.
	//    
	EMBEGINATTACK_FB emBeginFB = BEGIN_ATTACK(wStrikeNum);
	if ( emBeginFB==EMBEGINA_OK || emBeginFB==EMBEGINA_SP )
	{
		m_sTargetID.emCrow = sTargetID.emCrow;
		m_sTargetID.dwID = sTargetID.dwID;
		TurnAction ( GLAT_ATTACK );
	}

	if ( bcontinue )
	{
		m_sREACTION.emREACTION = REACT_PVP;
		m_sREACTION.bCONTINUE = true;
		m_sREACTION.sTARID = sTargetID;
		m_sREACTION.vMARK_POS = m_vPos;
	}

	return;
}

void GLCharacter::MobReaction ( const STARGETID &sTargetID, const DWORD dwML, const bool bcontinue, BOOL &bMove, D3DXVECTOR3 &vMoveTo )
{
	if ( m_bRunBot ) return; // Automated combat never requests a normal attack.
	if ( m_bSTATE_STUN )	return;
	if ( m_bReqVehicle ) return;
	if ( m_bVehicle ) return;
	if ( m_bPassenger ) return;

	// ���ݾִϸ��̼��� ��������
	if ( !m_bAttackable ) return;

	m_sOLD_TARMOB = sTargetID;

	//	Note : ������ ���.
	SREACTION sREC_TEMP = ( m_sREACTION.sTARID == sTargetID ) ? m_sREACTION : SREACTION();
	m_sREACTION.RESET();

	const D3DXVECTOR3 &vTarPos = sTargetID.vPos;

	float fMoveDist = FLT_MAX;
	float fDist = D3DXVec3Length ( &D3DXVECTOR3(m_vPos-vTarPos) );
	if ( IsACTION(GLAT_MOVE) )	fMoveDist = D3DXVec3Length ( &D3DXVECTOR3(m_sTargetID.vPos-vTarPos) );

	GLCOPY* pTarget = GLGaeaClient::GetInstance().GetCopyActor ( sTargetID );
	if ( !pTarget )		return;

	//	Note : ��Ÿ� ������ ��츸 ���ݰ��ɰŸ��� �����Ÿ� �ɼ� ���� ������.
	//
	WORD wAttackRange = pTarget->GetBodyRadius() + GETBODYRADIUS() + GETATTACKRANGE() + 2;
	if ( ISLONGRANGE_ARMS() )	 wAttackRange += (WORD) GETSUM_TARRANGE();
	WORD wAttackAbleDis = wAttackRange + 2;

	if ( fDist>wAttackAbleDis )
	{
		if ( fMoveDist > wAttackAbleDis )
		{
			//	Note : �̵����� ����.
			//
			D3DXVECTOR3 vPos = vTarPos - m_vPos;
			D3DXVec3Normalize ( &vPos, &vPos );

			bMove = TRUE;
			vMoveTo = vTarPos - vPos*wAttackRange;
			vMoveTo.y = vTarPos.y;

			//	Note : ������ ���.
			//
			m_sREACTION.emREACTION = REACT_MOB;
			m_sREACTION.bCONTINUE = bcontinue;
			m_sREACTION.sTARID = sTargetID;
			m_sREACTION.vMARK_POS = vMoveTo;
		}
		else
		{
			m_sREACTION = sREC_TEMP;
		}

		return;
	}

	//	������ �浹�ϴ��� �˻�.
	//	
	D3DXVECTOR3 vPos1 = GetPosition(); vPos1.y += 15.0f;
	D3DXVECTOR3 vPos2 = vTarPos; vPos2.y += 15.0f;
	
	BOOL bCollision;
	D3DXVECTOR3 vCollision;
	LPDXFRAME pDxFrame;

	DxLandMan *pLandMan = GLGaeaClient::GetInstance().GetActiveMap()->GetLandMan();
	pLandMan->IsCollision ( vPos1, vPos2, vCollision, bCollision, pDxFrame, FALSE );
	if ( bCollision )	return;

	PANIMCONTNODE pAnicont = m_pSkinChar->GETANI ( AN_ATTACK, GLCHARLOGIC::m_emANISUBTYPE );
	if ( !pAnicont )	return;

	WORD wStrikeNum = pAnicont->pAnimCont->m_wStrikeCount;

	//	Note : ���ݼ��� ���� �˻�.
	//
	EMBEGINATTACK_FB emBeginFB = BEGIN_ATTACK(wStrikeNum);
	if ( emBeginFB==EMBEGINA_OK || emBeginFB==EMBEGINA_SP )
	{
		m_sTargetID.emCrow = sTargetID.emCrow;
		m_sTargetID.dwID = sTargetID.dwID;
		TurnAction ( GLAT_ATTACK );
	}

	if ( bcontinue )
	{
		m_sREACTION.bCONTINUE = true;
		m_sREACTION.emREACTION = REACT_MOB;
		m_sREACTION.sTARID = sTargetID;
		m_sREACTION.vMARK_POS = m_vPos;
	}

	return;
}

// *****************************************************
// Desc: NPC�� ���õ� ����� �׼��� ó���Ѵ�.
// *****************************************************
void GLCharacter::NpcReaction ( const STARGETID &sTargetID, const DWORD dwML, const bool bcontinue, BOOL &bMove, D3DXVECTOR3 &vMoveTo )
{
	if ( m_bSTATE_STUN )	return;
	if ( m_bReqVehicle ) return;
	if ( m_bVehicle ) return;
	if ( m_bPassenger ) return;

	//	Note : ������ ���.
	SREACTION sREC_TEMP = ( m_sREACTION.sTARID == sTargetID ) ? m_sREACTION : SREACTION();
	m_sREACTION.RESET();

	// ���õ� NPC �ʱ�ȭ
	m_dwNPCID = 0;

	const D3DXVECTOR3 &vTarPos = sTargetID.vPos;
	// �ʿ���� �ڵ�
	D3DXVECTOR3 vDistance = m_vPos - vTarPos;
	float fDistance = D3DXVec3Length ( &vDistance );

	// NPC���� �Ÿ�
	float fMoveDist = FLT_MAX;
	float fDist = D3DXVec3Length ( &D3DXVECTOR3(m_vPos-vTarPos) );
	if ( IsACTION(GLAT_MOVE) )	fMoveDist = D3DXVec3Length ( &D3DXVECTOR3(m_sTargetID.vPos-vTarPos) );

	GLCOPY* pTarget = GLGaeaClient::GetInstance().GetCopyActor ( sTargetID );
	if ( !pTarget )	return;

	// ��ȭ�� ������ ����
	WORD wTakeRange = pTarget->GetBodyRadius() + GETBODYRADIUS() + 30;
	WORD wTakeAbleDis = wTakeRange + 2;

	// ���� ��ġ�� ��ȭ�� �Ұ��� �ϸ�
	if ( fDist>wTakeAbleDis )
	{
		// �̵��� �������� ��ȭ�� �Ұ��� �ϸ� ������ ��ġ�� �̵��ϴ� ����� �׼��� ���
		if ( fMoveDist > wTakeAbleDis )
		{
			//	Note : �̵����� ����.
			//
			D3DXVECTOR3 vPos = vTarPos - m_vPos;
			D3DXVec3Normalize ( &vPos, &vPos );

			bMove = TRUE; 
			vMoveTo = vTarPos - vPos*wTakeRange;
			vMoveTo.y = vTarPos.y;

			//	Note : ������ ���.
			//
			m_sREACTION.emREACTION = REACT_NPC;
			m_sREACTION.sTARID = sTargetID;
			m_sREACTION.vMARK_POS = vMoveTo;
		}
		// �̵��� �������� ��ȭ�� �����ϸ� �׳� ���� ����׼��� �׷��� ���
		else
		{
			m_sREACTION = sREC_TEMP;
		}

		return;
	}

	// ���� ����� NPC�� ������� NPC�� ��ġ Ȯ��
	if ( dwML&(DXKEY_UP|DXKEY_DUP) )
	{
		PGLCROWCLIENT pCrow = GLGaeaClient::GetInstance().GetActiveMap()->GetCrow ( sTargetID.dwID );
		if ( !pCrow )		return;
		PCROWDATA pCrowData = GLCrowDataMan::GetInstance().GetCrowData ( pCrow->m_sNativeID );
		if ( !pCrowData )	return;

		m_dwNPCID   = sTargetID.dwID;

		/*pvp capture the flag, Juver, 2018/02/03 */
		if ( pCrowData->m_emCTFType != EMNPC_CTF_FLAG_TYPE_NONE )
			GLPVPCaptureTheFlagClient::GetInstance().FlagActionCapture( m_dwCharID, pCrowData->m_emCTFType, pCrow->m_dwGlobID );
		else
			CInnerInterface::GetInstance().SetDialogueWindowOpen ( sTargetID, this );
	}
}

// *****************************************************
// Desc: ä��NPC�� ���õ� ����� �׼��� ó���Ѵ�.
// *****************************************************
void GLCharacter::GatheringReaction ( const STARGETID &sTargetID, const DWORD dwML, const bool bcontinue, BOOL &bMove, D3DXVECTOR3 &vMoveTo )
{
	if ( m_bSTATE_STUN )	return;
	if ( m_bReqVehicle ) return;
	if ( m_bVehicle ) return;
	if ( m_bPassenger ) return;

	//	Note : ������ ���.
	SREACTION sREC_TEMP = ( m_sREACTION.sTARID == sTargetID ) ? m_sREACTION : SREACTION();
	m_sREACTION.RESET();

	// ���õ� NPC �ʱ�ȭ
	m_dwNPCID = 0;

	const D3DXVECTOR3 &vTarPos = sTargetID.vPos;
	// �ʿ���� �ڵ�
	D3DXVECTOR3 vDistance = m_vPos - vTarPos;
	float fDistance = D3DXVec3Length ( &vDistance );

	// NPC���� �Ÿ�
	float fMoveDist = FLT_MAX;
	float fDist = D3DXVec3Length ( &D3DXVECTOR3(m_vPos-vTarPos) );
	if ( IsACTION(GLAT_MOVE) )	fMoveDist = D3DXVec3Length ( &D3DXVECTOR3(m_sTargetID.vPos-vTarPos) );

	GLCOPY* pTarget = GLGaeaClient::GetInstance().GetCopyActor ( sTargetID );
	if ( !pTarget )	return;

	// ��ȭ�� ������ ����
	WORD wCollectionRange = pTarget->GetBodyRadius() + GETBODYRADIUS() + 2;
	WORD wCollectionAbleDis = wCollectionRange + 10;

	// ���� ��ġ�� ��ȭ�� �Ұ��� �ϸ�
	if ( fDist>wCollectionAbleDis )
	{
		// �̵��� �������� ��ȭ�� �Ұ��� �ϸ� ������ ��ġ�� �̵��ϴ� ����� �׼��� ���
		if ( fMoveDist > wCollectionAbleDis )
		{
			//	Note : �̵����� ����.
			//
			D3DXVECTOR3 vPos = vTarPos - m_vPos;
			D3DXVec3Normalize ( &vPos, &vPos );

			bMove = TRUE; 
			vMoveTo = vTarPos - vPos*wCollectionRange;
			vMoveTo.y = vTarPos.y;

			//	Note : ������ ���.
			//
			m_sREACTION.emREACTION = REACT_GATHERING;
			m_sREACTION.sTARID = sTargetID;
			m_sREACTION.vMARK_POS = vMoveTo;
		}
		// �̵��� �������� ��ȭ�� �����ϸ� �׳� ���� ����׼��� �׷��� ���
		else
		{
			m_sREACTION = sREC_TEMP;
		}

		return;
	}

	// ���� ����� NPC�� ������� NPC�� ��ġ Ȯ��
	if ( dwML&(DXKEY_UP|DXKEY_DUP) )
	{
		PGLMATERIALCLIENT pMaterial = GLGaeaClient::GetInstance().GetActiveMap()->GetMaterial ( sTargetID.dwID );
		if ( !pMaterial )		return;
		PCROWDATA pCrowData = GLCrowDataMan::GetInstance().GetCrowData ( pMaterial->m_sNativeID );
		if ( !pCrowData )	return;
		if ( pCrowData->m_emCrow != CROW_MATERIAL ) return;

		// ä�� ����
		ReqGathering( sTargetID );
	}
}

void GLCharacter::ItemReaction ( const STARGETID &sTargetID, const DWORD dwML, const bool bcontinue, BOOL &bMove, D3DXVECTOR3 &vMoveTo )
{
	if ( m_bSTATE_STUN )	return;
	if ( m_bReqVehicle ) return;
	if ( m_bVehicle ) return;
	if ( m_bPassenger ) return;

	//	Note : ������ ���.
	SREACTION sREC_TEMP = ( m_sREACTION.sTARID == sTargetID ) ? m_sREACTION : SREACTION();
	m_sREACTION.RESET();

	const D3DXVECTOR3 &vTarPos = sTargetID.vPos;

	D3DXVECTOR3 vDistance = m_vPos - vTarPos;
	float fDistance = D3DXVec3Length ( &vDistance );

	WORD wTarBodyRadius = 4;
	WORD wTakeRange = wTarBodyRadius + GETBODYRADIUS() + 2;
	WORD wTakeAbleDis = wTakeRange + 12;

	if ( fDistance>wTakeAbleDis )
	{
		//	Note : �̵����� ����.
		//
		D3DXVECTOR3 vPos = vTarPos - m_vPos;
		D3DXVec3Normalize ( &vPos, &vPos );

		bMove = TRUE; 
		vMoveTo = vTarPos - vPos*wTakeRange;

		//	Note : ������ ���.
		//
		m_sREACTION.emREACTION = REACT_ITEM;
		m_sREACTION.sTARID = sTargetID;
		m_sREACTION.vMARK_POS = vMoveTo;

		return;
	}
	
	if ( dwML&(DXKEY_UP|DXKEY_DUP) )
	{
		//	�ݱ� �õ�.
		ReqFieldTo ( sTargetID );
	}
}

void GLCharacter::ReservedAction ( float fTime )
{
    if ( !m_sREACTION.ISVALID() )									return;
	if ( m_actorMove.PathIsActive() || !IsACTION(GLAT_IDLE) )		return;
	if ( m_bRunBot && IsAutoQuestActive() &&
		 (m_sREACTION.emREACTION == REACT_SKILL || m_sREACTION.emREACTION == REACT_MOB) )
	{
		/* Auto Quest re-evaluates range, floor and LoS in FrameMoveBot. The manual
		   reserved reaction would otherwise recreate the invalid straight endpoint. */
		m_sREACTION.RESET();
		return;
	}
	if ( !GLGaeaClient::GetInstance().GetActiveMap() )				return;
	if ( m_bVehicle )												return;
	if ( m_bPassenger ) return;
	
	if ( m_bSTATE_STUN )
	{
		/*dmk14 visual bug fix*/
		m_actorMove.Stop ();

		m_sREACTION.RESET();
		return;
	}


	PLANDMANCLIENT pLand = GLGaeaClient::GetInstance().GetActiveMap();

	//	Note : ��ǥ ��ġ�� ��Ȯ���� �˻�.
	//
	D3DXVECTOR3 vCURPOS = m_actorMove.Position();
	D3DXVECTOR3 vDIR =  m_sREACTION.vMARK_POS - vCURPOS;
	float fLength = D3DXVec3Length ( &vDIR );
	if ( fLength > 10.0f )
	{
		m_sREACTION.RESET();
		return;
	}

	//	Note : �������ڰ� ��Ȯ���� �˻�.
	//
	BOOL bTARID(TRUE);
	STARGETID sTARID = m_sREACTION.sTARID;
	switch ( m_sREACTION.emREACTION )
	{
	case REACT_MOB:
	case REACT_NPC:
	case REACT_P2P:
	case REACT_PVP:
	case REACT_GATHERING:
		{
			GLCOPY* pTarget = GLGaeaClient::GetInstance().GetCopyActor ( sTARID );
 			if ( !pTarget || pTarget->IsACTION(GLAT_FALLING) || pTarget->IsACTION(GLAT_DIE) )	bTARID = FALSE;
		}
		break;

	case REACT_ITEM:
		switch ( sTARID.emCrow )
		{
		case CROW_ITEM:
			if ( !pLand->GetItem(sTARID.dwID) )										bTARID = FALSE;
			break;
		case CROW_MONEY:
			if ( !pLand->GetMoney(sTARID.dwID) )									bTARID = FALSE;
			break;
		//case CROW_PET:	break;	// PetData
		default:
			bTARID = FALSE;
			break;
		};
		break;
	};

	if ( !bTARID )
	{
		m_sREACTION.RESET();
		return;
	}

	//	���������� ���� ��ġ.
	m_sREACTION.sTARID.vPos = GLGaeaClient::GetInstance().GetTargetPos ( sTARID );

	BOOL bMove(FALSE);
	D3DXVECTOR3 vMoveTo(0,0,0);
	bool bcontinue = m_sREACTION.bCONTINUE;
	switch ( m_sREACTION.emREACTION )
	{
	case REACT_P2P:			P2PReaction(m_sREACTION.sTARID,DXKEY_UP,bcontinue,bMove,vMoveTo);		break;
	case REACT_PVP:			PvPReaction(m_sREACTION.sTARID,DXKEY_UP,bcontinue,bMove,vMoveTo);		break;

	case REACT_MOB:			MobReaction(m_sREACTION.sTARID,DXKEY_UP,bcontinue,bMove,vMoveTo);		break;
	case REACT_NPC:			NpcReaction(m_sREACTION.sTARID,DXKEY_UP,bcontinue,bMove,vMoveTo);		break;
	case REACT_ITEM:		ItemReaction(m_sREACTION.sTARID,DXKEY_UP,bcontinue,bMove,vMoveTo);		break;
	case REACT_SKILL:		SkillReaction(m_sREACTION.sTARID,DXKEY_UP,bcontinue,bMove,vMoveTo);		break;
	case REACT_GATHERING:	GatheringReaction(m_sREACTION.sTARID,DXKEY_UP,bcontinue,bMove,vMoveTo);	break;
	};

	//	Note : Reaction ���� �̵��� ��û�� ���.
	//
	if ( bMove )
	{
		ActionMoveTo ( fTime, vMoveTo+D3DXVECTOR3(0,+5,0), vMoveTo+D3DXVECTOR3(0,-5,0), FALSE, TRUE );
	}
}

STARGETID* GLCharacter::GetCONFT_TAR ( DETECTMAP_RANGE &pair )
{
	if ( !m_sCONFTING.IsFIGHTING() )	return NULL;

	switch ( m_sCONFTING.emTYPE )
	{
	case EMCONFT_ONE:
		{
			//	Note : ����ڰ� �ɷ��� ��� �̸� �켱��.
			STARGETID sCONFT_TARID(CROW_PC,m_sCONFTING.dwTAR_ID);
			STARGETID *pTARID = FindCrow ( pair, sCONFT_TARID );
			if ( pTARID )	return pTARID;
		}
		break;

	case EMCONFT_PARTY:
		{
			STARGETID *pTARID = FindCrow ( pair, m_sCONFTING.setConftMember );
			if ( pTARID )	return pTARID;
		}
		break;

	case EMCONFT_GUILD:
		{
			STARGETID *pTARID = FindCrowCID ( pair, m_sCONFTING.setConftMember );
			if ( pTARID )	return pTARID;
		}
		break;
	};

	return NULL;
}

bool GLCharacter::IsPK_TAR ( PGLCHARCLIENT pCHAR, bool bFORCED )
{
	//	Note : PK �� ���.
	PLANDMANCLIENT pLAND = GLGaeaClient::GetInstance().GetActiveMap ();
	if ( !pLAND )				return false;
	if ( !pLAND->IsPKZone() )	return false;

	/*dmk14 pk safetime*/
	if ( IsSafeTime() )			return false;
	if ( pCHAR->IsSafeTime() )	return false;
	if ( UserPrivilegeRank(m_dwUserLvl) >= USER_GM3 ) return false;

	SDROP_CHAR &sCHARDATA_TAR = pCHAR->GetCharData();

	//	��Ƽ�� ���� � ���� ���������� ���� ����.
	GLPARTY_CLIENT* pPARTY_CLT = GLPartyClient::GetInstance().FindMember(sCHARDATA_TAR.dwGaeaID);
	if ( pPARTY_CLT )			return false;

	//	����������.
	bool bHOSTILE = IS_PLAYHOSTILE ( sCHARDATA_TAR.dwCharID );
	if ( bHOSTILE )																		return true;

	//	����Ŭ���� Ÿ��.
	if ( pLAND->m_bClubBattle )
	{
		if ( m_sCLUB.IsAllianceGuild(sCHARDATA_TAR.dwGuild) ) return false;
		else												  return true;
	}

	if ( pLAND->m_bClubDeathMatch && GLGaeaClient::GetInstance().IsClubDeathMatch() )
	{
		if ( m_sCLUB.m_dwID != sCHARDATA_TAR.dwGuild ) 
			return true;
	}

	/*pvp tyranny, Juver, 2017/08/24 */
	/*pvp tyranny, GVG*/
	if ( pLAND->m_bPVPTyrannyMap && GLPVPTyrannyClient::GetInstance().IsBattle() )
	{
		if( m_dwGuild == CLUB_NULL )				return true;
		if( sCHARDATA_TAR.dwGuild == CLUB_NULL )	return true;
		if ( m_dwGuild!=sCHARDATA_TAR.dwGuild )		return true;
		else return false;
	}

	/*school wars, Juver, 2018/01/19 */
	if ( pLAND->m_bPVPSchoolWarsMap && GLPVPSchoolWarsClient::GetInstance().IsBattle() )
	{
		if ( m_wSchool!=sCHARDATA_TAR.wSchool )	return true;
		else return false;
	}

	/*pvp capture the flag, Juver, 2018/01/31 */
	if ( pLAND->m_bPVPCaptureTheFlagMap && GLPVPCaptureTheFlagClient::GetInstance().IsBattle() )
	{
		if ( m_wCaptureTheFlagTeam!=sCHARDATA_TAR.m_wCaptureTheFlagTeam )	return true;
		else return false;
	}

	/*ufdev emperium 22-07-69*/
	if ( pLAND->m_bPVPEmperiumMap && GLPVPEmperiumClient::GetInstance().IsBattle() )
	{
		if ( m_sCLUB.m_dwID!=sCHARDATA_TAR.dwGuild )	
			return true;
		else 
			return false;
	}

	//	���� PK.
	if ( bFORCED )																	
	{
		if ( sCHARDATA_TAR.wLevel <= GLCONST_CHAR::nPK_LIMIT_LEVEL )
			return false;
		else
			return true;
	}

	//	�б��� ���� PK.
	if ( !GLCONST_CHAR::bSCHOOL_FREE_PK_Z_FORCED ) 
	{
		bool bSCHOOL_FREEPK = GLGaeaClient::GetInstance().IsSchoolFreePk ();
		if ( bSCHOOL_FREEPK && m_wSchool!=sCHARDATA_TAR.wSchool )					return true;
	}

	// ���� �̺�Ʈ�ϰ��.
	if ( GLGaeaClient::GetInstance().IsBRIGHTEVENT() )								return true;

	// Ŭ�� ��Ʋ���ϰ��
	if ( ( m_sCLUB.IsBattle(pCHAR->GETCLUBID()) || m_sCLUB.IsBattleAlliance(pCHAR->GETALLIANCEID()) ) 
		&& pLAND->IsClubBattleZone() )		
		return true;

	return false;
}

bool GLCharacter::IsClubBattle_TAR ( GLCharClient* pCHAR )
{
	//	Note : PK �� ���.
	PLANDMANCLIENT pLAND = GLGaeaClient::GetInstance().GetActiveMap ();
	if ( !pLAND )				return false;

	// Ŭ�� ��Ʋ���ϰ��
	if ( ( m_sCLUB.IsBattle(pCHAR->GETCLUBID()) || m_sCLUB.IsBattleAlliance( pCHAR->GETALLIANCEID()) )
		&& pLAND->IsClubBattleZone() )
		return true;

	return false;
}

int GLCharacter::GetClubColorIndex( GLCharClient* pCHAR )
{
	int nIndex = 0;
	
	if ( !pCHAR ) return nIndex;

	CLUB_BATTLE_ITER pos = m_sCLUB.m_mapBattle.begin();
	CLUB_BATTLE_ITER pos_end = m_sCLUB.m_mapBattle.end();

	for ( ; pos != pos_end; ++pos )
	{
		if ( pCHAR->GETCLUBID() == (*pos).first ) break;
		if ( pCHAR->GETALLIANCEID() == (*pos).first ) break;
		nIndex++;
	}

	nIndex = nIndex % NS_UITEXTCOLOR::MAX_CLUB_BATTLE_COLOR;

	return nIndex;
}

SACTIONTAR GLCharacter::FindActionTarget ( const D3DXVECTOR3 &vTargetPt, const D3DXVECTOR3 &vFromPt, const EMFIND_TAR emFINDTAR )
{
	SACTIONTAR sACTAR;
	if ( IsSTATE(EM_ACT_CONTINUEMOVE) )		return sACTAR;

	//	Note : ����� �Է°�.
	//
	DxInputDevice &dxInputDev = DxInputDevice::GetInstance();
	
	DWORD dwKeyR = dxInputDev.GetKeyState ( RANPARAM::MenuShotcut[SHOTCUT_RUN] );
	DWORD dwKeyLAlt = dxInputDev.GetKeyState ( DIK_LMENU );
	DWORD dwKeyLCtrl = dxInputDev.GetKeyState ( DIK_LCONTROL );
	DWORD dwKeyLShift = dxInputDev.GetKeyState ( DIK_LSHIFT );
	DWORD dwKeySPACE = dxInputDev.GetKeyState ( DIK_SPACE );

	DWORD dwKeyZ = dxInputDev.GetKeyState ( RANPARAM::MenuShotcut[SHOTCUT_PKMODE] ) | dxInputDev.GetKeyState ( DIK_Z );

	bool bONLY_ITEM = (dwKeyLAlt&DXKEY_DOWNED)!=NULL;
	bool bODER_P2P = (dwKeyLShift&DXKEY_DOWNED)!=NULL;

	bool bANY(false), bENEMY(false), bOUR(false), bDIE(false);
	switch ( emFINDTAR )
	{
	case ENFIND_TAR_NULL:
		bANY = true;
		bENEMY = true;
		bOUR = true;
		break;
	case EMFIND_TAR_ENEMY:
		bENEMY = true;
		break;
	case EMFIND_TAR_ANY:
		bANY = true;
		break;
	case EMFIND_TAR_OUR:
		bOUR = true;
		break;

	case EMFIND_TAR_ANY_DIE:
		bANY = true;
		bDIE = true;
		break;
	case EMFIND_TAR_OUR_DIE:
		bOUR = true;
		bDIE = true;
		break;
	};

	STARGETID sTID_FOUND;
	DETECTMAP_RANGE pairRange;

	//	Crow �˻� ( ��, ���� �̵��� ���� �˻����� �ʴ´�. )
	DETECTMAP *pDetectMap = NULL;

	if ( bDIE )
	{
		pDetectMap = GLGaeaClient::GetInstance().DetectCrowDie ( vFromPt, vTargetPt );
		if ( pDetectMap )
		{
			//	Note : ALT Ű�� ���� ���¿����� ���� ���� ==> ������, ���� �켱���� ��.
			//
			if ( !bONLY_ITEM )
			{
				if ( bENEMY )
				{
					//	MOB.
					pairRange = std::equal_range ( pDetectMap->begin(), pDetectMap->end(), CROW_MOB, STAR_ORDER() );
					if ( pairRange.first != pairRange.second )
					{
						sACTAR.emACTAR = EMACTAR_MOB;
						sACTAR.sTARID = CFINDER::GetInstance().FindClosedCrow ( pairRange, vFromPt );
						return sACTAR;
					}
				}
				else
				{
					//	PC ANY.
					pairRange = std::equal_range ( pDetectMap->begin(), pDetectMap->end(), CROW_PC, STAR_ORDER() );
					if ( pairRange.first != pairRange.second )
					{
						sTID_FOUND = CFINDER::GetInstance().FindClosedCrow ( pairRange, vFromPt );

						sACTAR.emACTAR = EMACTAR_PC_ANY;
						sACTAR.sTARID = sTID_FOUND;
						return sACTAR;
					}
				}
			}
		}

		return sACTAR;
	}

	DWORD emCrow = ( CROW_EX_PC | CROW_EX_NPC | CROW_EX_MOB | CROW_EX_ITEM | 
					 CROW_EX_MONEY | CROW_EX_SUMMON | CROW_EX_MATERIAL );
	pDetectMap = GLGaeaClient::GetInstance().DetectCrow ( emCrow, vFromPt, vTargetPt );

	if ( !pDetectMap )
	{
		//	Note : ��ų�� '��ο���' Ȥ�� '�츮������' �Ӽ��� ��� ���õ� �ɸ��� ������,
		//			�ڽ��� ���õǴ��� ����.
		if ( emFINDTAR==EMFIND_TAR_ANY || emFINDTAR==EMFIND_TAR_ENEMY )
		{
			BOOL bCol = COLLISION::IsCollisionLineToAABB ( vFromPt, vTargetPt, m_vMax, m_vMin );
			if ( bCol )
			{
				//	�츮���̸� OUR �ƴϸ� ANY
				EMACTIONTAR		emACTAR = EMACTAR_PC_ANY;
				if ( bOUR )		emACTAR = EMACTAR_PC_OUR;

				sACTAR.emACTAR = emACTAR;
				sACTAR.sTARID = STARGETID(CROW_PC,m_dwGaeaID,m_vPos);
				return sACTAR;
			}
		}

		return sACTAR;
	}

	//	Note : ALT Ű�� ���� ���¿����� ���� ���� ==> ������, ���� �켱���� ��.
	//
	if ( !bONLY_ITEM )
	{
		//	PVP.
		pairRange = std::equal_range ( pDetectMap->begin(), pDetectMap->end(), CROW_PC, STAR_ORDER() );
		if ( pairRange.first != pairRange.second )
		{
			//	Note : P2P �뵵.
			//
			sTID_FOUND = CFINDER::GetInstance().FindClosedCrow ( pairRange, vFromPt );
			if ( bODER_P2P )
			{
				sACTAR.emACTAR = EMACTAR_PC_P2P;
				sACTAR.sTARID = sTID_FOUND;
				return sACTAR;
			}
			else if ( bENEMY )
			{
				STARGETID *pPVP(NULL);

				//	Note : ����ڰ� �ִ��� �˻�.	( ����� �켱 )
				//
				pPVP = GetCONFT_TAR(pairRange);
				if ( pPVP )
				{
					sACTAR.emACTAR = EMACTAR_PC_PVP;
					sACTAR.sTARID = *pPVP;
					return sACTAR;
				}

				STARGETID &sTID_FOUND = CFINDER::GetInstance().FindClosedCrow ( pairRange, vFromPt );
				PGLCHARCLIENT pCHAR = GLGaeaClient::GetInstance().GetChar ( sTID_FOUND.dwID );
				if ( pCHAR )
				{
					// ���� ����Ű�� ������ �ʾƵ� �Ǵ� ���( ���� �̺�Ʈ ���ϰ�� )
					bool bFORCED_PK = (dwKeyZ&DXKEY_DOWNED)!=NULL;
					bFORCED_PK = bFORCED_PK && !CInnerInterface::GetInstance().IsCHAT_BEGIN();
					bool bBRIGHTEVENT = GLGaeaClient::GetInstance().IsBRIGHTEVENT();

					bFORCED_PK = bFORCED_PK || bBRIGHTEVENT;
					if ( IsPK_TAR(pCHAR,bFORCED_PK) )
					{
						sACTAR.emACTAR = EMACTAR_PC_PVP;
						sACTAR.sTARID = sTID_FOUND;
						return sACTAR;
					}
				}
				
			}
		}

		

		if ( bENEMY )
		{
			//	MOB.
			pairRange = std::equal_range ( pDetectMap->begin(), pDetectMap->end(), CROW_MOB, STAR_ORDER() );
			if ( pairRange.first != pairRange.second )
			{
				STARGETID *pTARID = FindCrow ( pairRange, m_sOLD_TARMOB );
				if ( pTARID )
				{
					sACTAR.emACTAR = EMACTAR_MOB;
					sACTAR.sTARID = *pTARID;
					return sACTAR;
				}

				sACTAR.emACTAR = EMACTAR_MOB;
				sACTAR.sTARID = CFINDER::GetInstance().FindClosedCrow ( pairRange, vFromPt );
				return sACTAR;
			}
		}

		/*skill summon, Juver, 2017/10/08 */
		if ( bENEMY )
		{
			pairRange = std::equal_range ( pDetectMap->begin(), pDetectMap->end(), CROW_SUMMON, STAR_ORDER() );
			if ( pairRange.first != pairRange.second )
			{
				STARGETID *pPVP(NULL);
				pPVP = GetCONFT_TAR(pairRange);
				if ( pPVP )
				{
					sACTAR.emACTAR = EMACTAR_SUMMON_ATTACK;
					sACTAR.sTARID = *pPVP;
					return sACTAR;
				}

				sTID_FOUND = CFINDER::GetInstance().FindClosedCrow ( pairRange, vFromPt );

				PGLANYSUMMON pSummon = GLGaeaClient::GetInstance().GetSummon ( sTID_FOUND.dwID );
				if ( pSummon && pSummon->IsTargetReady() )
				{
					PGLCHARCLIENT pCHAR = GLGaeaClient::GetInstance().GetChar ( pSummon->m_dwOwner );
					if ( pCHAR )
					{
						// ���� ����Ű�� ������ �ʾƵ� �Ǵ� ���( ���� �̺�Ʈ ���ϰ�� )
						bool bFORCED_PK = (dwKeyZ&DXKEY_DOWNED)!=NULL;
						bFORCED_PK = bFORCED_PK && !CInnerInterface::GetInstance().IsCHAT_BEGIN();
						bool bBRIGHTEVENT = GLGaeaClient::GetInstance().IsBRIGHTEVENT();

						bFORCED_PK = bFORCED_PK || bBRIGHTEVENT;
						if ( IsPK_TAR(pCHAR,bFORCED_PK) )
						{
							sACTAR.emACTAR = EMACTAR_SUMMON_ATTACK;
							sACTAR.sTARID = sTID_FOUND;
							return sACTAR;
						}
					}
				}
			}
		}

		/*skill summon, Juver, 2017/10/08 */
		if ( bOUR || bANY )
		{
			pairRange = std::equal_range ( pDetectMap->begin(), pDetectMap->end(), CROW_SUMMON, STAR_ORDER() );
			if ( pairRange.first != pairRange.second )
			{
				sTID_FOUND = CFINDER::GetInstance().FindClosedCrow ( pairRange, vFromPt );

				PGLANYSUMMON pSummon = GLGaeaClient::GetInstance().GetSummon ( sTID_FOUND.dwID );
				if ( pSummon && pSummon->IsTargetReady() )
				{
					GLPARTY_CLIENT* pPARTY_CLT = GLPartyClient::GetInstance().FindMember(pSummon->m_dwOwner);

					if ( pPARTY_CLT && bOUR )
					{
						sACTAR.emACTAR = EMACTAR_PC_OUR;
						sACTAR.sTARID = sTID_FOUND;
						return sACTAR;
					}
					else
					{
						sACTAR.emACTAR = EMACTAR_PC_ANY;
						sACTAR.sTARID = sTID_FOUND;
						return sACTAR;
					}
				}	
			}
		}

		//	NPC.
		pairRange = std::equal_range ( pDetectMap->begin(), pDetectMap->end(), CROW_NPC, STAR_ORDER() );
		if ( pairRange.first != pairRange.second )
		{
			sACTAR.emACTAR = EMACTAR_NPC;
			sACTAR.sTARID = CFINDER::GetInstance().FindClosedCrow ( pairRange, vFromPt );
			return sACTAR;
		}

		//	METERIAL
		pairRange = std::equal_range ( pDetectMap->begin(), pDetectMap->end(), CROW_MATERIAL, STAR_ORDER() );
		if ( pairRange.first != pairRange.second )
		{
			sACTAR.emACTAR = EMACTAR_MATERIAL;
			sACTAR.sTARID = CFINDER::GetInstance().FindClosedCrow ( pairRange, vFromPt );
			return sACTAR;
		}

		//	PC, OUR, ANY.
		pairRange = std::equal_range ( pDetectMap->begin(), pDetectMap->end(), CROW_PC, STAR_ORDER() );
		if ( pairRange.first != pairRange.second )
		{
			sTID_FOUND = CFINDER::GetInstance().FindClosedCrow ( pairRange, vFromPt );
			GLPARTY_CLIENT* pPARTY_CLT = GLPartyClient::GetInstance().FindMember(sTID_FOUND.dwID);

			//	�츮���̸� OUR �ƴϸ� ANY
			if ( pPARTY_CLT && bOUR )
			{
				sACTAR.emACTAR = EMACTAR_PC_OUR;
				sACTAR.sTARID = sTID_FOUND;
				return sACTAR;
			}
			else
			{
				sACTAR.emACTAR = EMACTAR_PC_ANY;
				sACTAR.sTARID = sTID_FOUND;
				return sACTAR;
			}
		}

		//	Note : ��ų�� '��ο���' Ȥ�� '�츮������' �Ӽ��� ��� ���õ� �ɸ��� ������,
		//			�ڽ��� ���õǴ��� ����.
		if ( emFINDTAR==EMFIND_TAR_ANY || emFINDTAR==EMFIND_TAR_ENEMY )
		{
			BOOL bCol = COLLISION::IsCollisionLineToAABB ( vFromPt, vTargetPt, m_vMax, m_vMin );
			if ( bCol )
			{
				//	�츮���̸� OUR �ƴϸ� ANY
				EMACTIONTAR		emACTAR = EMACTAR_PC_ANY;
				if ( bOUR )		emACTAR = EMACTAR_PC_OUR;

				sACTAR.emACTAR = emACTAR;
				sACTAR.sTARID = STARGETID(CROW_PC,m_dwGaeaID,m_vPos);
				return sACTAR;
			}
		}
	}

	// SUMMON ATTACK
	bool bFORCED_PK = (dwKeyZ&DXKEY_DOWNED)!=NULL;
	if ( bFORCED_PK )
	{
		pairRange = std::equal_range ( pDetectMap->begin(), pDetectMap->end(), CROW_SUMMON, STAR_ORDER() );
		if ( pairRange.first != pairRange.second )
		{
			sTID_FOUND = CFINDER::GetInstance().FindClosedCrow ( pairRange, vFromPt );
			if ( bENEMY )
			{
				PGLANYSUMMON pSummon = GLGaeaClient::GetInstance().GetSummon ( sTID_FOUND.dwID );
				if ( pSummon && pSummon->IsTargetReady() )
				{
					// ���� ����Ű�� ������ �ʾƵ� �Ǵ� ���( ���� �̺�Ʈ ���ϰ�� )
					bool bFORCED_PK = (dwKeyZ&DXKEY_DOWNED)!=NULL;
					if ( bFORCED_PK )
					{
						GLPARTY_CLIENT* pPARTY_CLT = GLPartyClient::GetInstance().FindMember(pSummon->m_dwOwner);
						if ( !pPARTY_CLT || !bOUR ) 
						{
							sACTAR.emACTAR = EMACTAR_SUMMON_ATTACK;
							sACTAR.sTARID = sTID_FOUND;
						}
						return sACTAR;
					}
				}
			}
		}
	}

	//	ITEM.
	pairRange = std::equal_range ( pDetectMap->begin(), pDetectMap->end(), CROW_ITEM, STAR_ORDER() );
	if ( pairRange.first != pairRange.second )
	{
		sACTAR.emACTAR = EMACTAR_ITEM;
		sACTAR.sTARID = CFINDER::GetInstance().FindClosedCrow ( pairRange, vFromPt );
		return sACTAR;
	}

	//	MONEY.
	pairRange = std::equal_range ( pDetectMap->begin(), pDetectMap->end(), CROW_MONEY, STAR_ORDER() );
	if ( pairRange.first != pairRange.second )
	{
		sACTAR.emACTAR = EMACTAR_ITEM;
		sACTAR.sTARID = CFINDER::GetInstance().FindClosedCrow ( pairRange, vFromPt );
		return sACTAR;
	}

	return sACTAR;
}

SACTIONTAR GLCharacter::FindNearItem ()
{
	SACTIONTAR sACTAR_ITEM;
	SACTIONTAR sACTAR_MONEY;

	//	Crow �˻� ( ��, ���� �̵��� ���� �˻����� �ʴ´�. )
	DETECTMAP *pDetectMap = NULL;
	DETECTMAP_RANGE pairRange;
	STARGETID sTID_FOUND;

	DWORD emCrow = ( CROW_EX_ITEM | CROW_EX_MONEY );
	pDetectMap = GLGaeaClient::GetInstance().DetectCrow ( emCrow, m_vPos, MAX_VIEWRANGE/3.0f );
	if ( pDetectMap )
	{
		//	Item.
		pairRange = std::equal_range ( pDetectMap->begin(), pDetectMap->end(), CROW_ITEM, STAR_ORDER() );
		if ( pairRange.first != pairRange.second )
		{
			sTID_FOUND = CFINDER::GetInstance().FindClosedCrow ( pairRange, m_vPos );

			sACTAR_ITEM.emACTAR = EMACTAR_ITEM;
			sACTAR_ITEM.sTARID = sTID_FOUND;
		}

		//	Money.
		pairRange = std::equal_range ( pDetectMap->begin(), pDetectMap->end(), CROW_MONEY, STAR_ORDER() );
		if ( pairRange.first != pairRange.second )
		{
			sTID_FOUND = CFINDER::GetInstance().FindClosedCrow ( pairRange, m_vPos );

			sACTAR_MONEY.emACTAR = EMACTAR_ITEM;
			sACTAR_MONEY.sTARID = sTID_FOUND;
		}
	}

	if ( sACTAR_MONEY.emACTAR!=EMACTAR_NULL && sACTAR_ITEM.emACTAR!=EMACTAR_NULL )
	{
		std_afunc::CCompareTargetDist sDist(m_vPos);

		bool bMore = sDist.operator () ( sACTAR_MONEY.sTARID, sACTAR_ITEM.sTARID );

		if ( bMore )	return sACTAR_MONEY;
		else			return sACTAR_ITEM;
	}
	else if ( sACTAR_MONEY.emACTAR!=EMACTAR_NULL )
	{
		return sACTAR_MONEY;
	}
	else if ( sACTAR_ITEM.emACTAR!=EMACTAR_NULL )
	{
		return sACTAR_ITEM;
	}

	SACTIONTAR sACTAR;
	return sACTAR;
}

/*dmk14 auto pilot*/
SACTIONTAR GLCharacter::FindNearTarget ( D3DXVECTOR3 &vTargetPt, const EMFIND_TAR emFINDTAR, SNATIVEID sSKILLID )
{
	SACTIONTAR sACTAR;
	if ( IsSTATE(EM_ACT_CONTINUEMOVE) )		return sACTAR;

	PGLSKILL pRunSkill = GLSkillMan::GetInstance().GetData ( sSKILLID.wMainID , sSKILLID.wSubID );
	if( !pRunSkill )						return sACTAR;

	bool bONLY_ITEM = false;
	bool bODER_P2P = false;

	bool bANY(false), bENEMY(false), bOUR(false), bDIE(false);
	switch ( emFINDTAR )
	{
	case ENFIND_TAR_NULL:
		bANY = true;
		bENEMY = true;
		bOUR = true;
		break;
	case EMFIND_TAR_ENEMY:
		bENEMY = true;
		break;
	case EMFIND_TAR_ANY:
		bANY = true;
		break;
	case EMFIND_TAR_OUR:
		bOUR = true;
		break;

	case EMFIND_TAR_ANY_DIE:
		bANY = true;
		bDIE = true;
		break;
	case EMFIND_TAR_OUR_DIE:
		bOUR = true;
		bDIE = true;
		break;
	};

	STARGETID sTID_FOUND;
	DETECTMAP_RANGE pairRange;

	DETECTMAP *pDetectMap = NULL;

	/*
	if ( bDIE )
	{
		pDetectMap = GLGaeaClient::GetInstance().DetectCrowDie ( m_vPos, MAX_VIEWRANGE/3.0f );
		if ( pDetectMap )
		{
			if ( !bONLY_ITEM )
			{
				if ( bENEMY )
				{
					//	MOB.
					pairRange = std::equal_range ( pDetectMap->begin(), pDetectMap->end(), CROW_MOB, STAR_ORDER() );
					if ( pairRange.first != pairRange.second )
					{
						sACTAR.emACTAR = EMACTAR_MOB;
						sACTAR.sTARID = CFINDER::GetInstance().FindClosedCrow ( pairRange, m_vPos );

						vTargetPt = GLGaeaClient::GetInstance().GetTargetPos( sACTAR.sTARID );

						return sACTAR;
					}
				}
				else
				{
					//	PC ANY.
					pairRange = std::equal_range ( pDetectMap->begin(), pDetectMap->end(), CROW_PC, STAR_ORDER() );
					if ( pairRange.first != pairRange.second )
					{
						sACTAR.emACTAR = EMACTAR_PC_ANY;
						sACTAR.sTARID = CFINDER::GetInstance().FindClosedCrow ( pairRange, m_vPos );

						vTargetPt = GLGaeaClient::GetInstance().GetTargetPos( sACTAR.sTARID );

						return sACTAR;
					}
				}
			}
		}

		vTargetPt = m_vBotPos;

		return sACTAR;
	}
	*/

	PLANDMANCLIENT pLAND = GLGaeaClient::GetInstance().GetActiveMap();
	if( !pLAND )										return sACTAR;

	DWORD emCrow = CROW_EX_PC;
	if( m_bBotLockSpot )	
		pDetectMap = GLGaeaClient::GetInstance().DetectCrowBot ( emCrow, m_vBotPos, MAX_VIEWRANGE/3.0f );
	else
		pDetectMap = GLGaeaClient::GetInstance().DetectCrowBot ( emCrow, m_vPos, MAX_VIEWRANGE/3.0f );

	if ( bOUR )
	{
		#if defined BOT_SPECIAL
		if( sSKILLID == SNATIVEID(14,0) || sSKILLID == SNATIVEID(14,20) )
		{
			float fHpPercent =  ( float(m_sHP.wNow) / float(m_sHP.wMax) ) * 100;

			if( fHpPercent < 60.0f )
			{
				sACTAR.emACTAR = EMACTAR_PC_OUR;
				sACTAR.sTARID = STARGETID(CROW_PC,m_dwGaeaID,m_vPos);
						
				vTargetPt = GLGaeaClient::GetInstance().GetTargetPos( sACTAR.sTARID );

				return sACTAR;
			}

			if ( pDetectMap && m_bBotSupport )
			{
				pairRange = std::equal_range ( pDetectMap->begin(), pDetectMap->end(), CROW_PC, STAR_ORDER() );
				if ( pairRange.first != pairRange.second )
				{
					STARGETID sTargetLowHP;
					float fHpPercent = 100.0f;

					pairRange = std::equal_range ( pDetectMap->begin(), pDetectMap->end(), CROW_PC, STAR_ORDER() );
					DETECTMAP_ITER iter = pairRange.first;
					for ( ; (iter!=pairRange.second); ++iter )
					{
						const STARGETID &sFindID = (*iter);
						GLPARTY_CLIENT* pPARTY_CLT = GLPartyClient::GetInstance().FindMember( sFindID.dwID );
						PGLCHARCLIENT pCHAR = GLGaeaClient::GetInstance().GetChar ( sFindID.dwID );
						if( !pCHAR )				continue;
						if( pCHAR->IsDie() )		continue;
						if( !pPARTY_CLT )			continue;
						
						GLPADATA sHP = pPARTY_CLT->m_sHP;
						float fPercent = ( float(sHP.wNow) / float(sHP.wMax) ) * 100.0f;
										 
						if( fHpPercent > fPercent )
						{
							sTargetLowHP = sFindID;
							fHpPercent = fPercent;
						}
					}
								
					if( fHpPercent != 100.0f )
					{
						sACTAR.emACTAR = EMACTAR_PC_OUR;
						sACTAR.sTARID = sTargetLowHP;

						vTargetPt = GLGaeaClient::GetInstance().GetTargetPos( sACTAR.sTARID );
						return sACTAR;
					}
				}
			}
		}
		else
		#endif
		{
			sACTAR.emACTAR = EMACTAR_PC_OUR;
			sACTAR.sTARID = STARGETID(CROW_PC,m_dwGaeaID,m_vPos);
					
			vTargetPt = GLGaeaClient::GetInstance().GetTargetPos( sACTAR.sTARID );

			return sACTAR;
		}
	}
	#if defined BOT_SPECIAL
	else if( bANY )
	{
		if( sSKILLID == SNATIVEID(14,2) )
		{
			float fHpPercent =  ( float(m_sHP.wNow) / float(m_sHP.wMax) ) * 100;

			if( fHpPercent < 70.0f )
			{
				sACTAR.emACTAR = EMACTAR_PC_ANY;
				sACTAR.sTARID = STARGETID(CROW_PC,m_dwGaeaID,m_vPos);
						
				vTargetPt = GLGaeaClient::GetInstance().GetTargetPos( sACTAR.sTARID );

				return sACTAR;
			}
			else
			{
				if ( pDetectMap && m_bBotSupport )
				{
					pairRange = std::equal_range ( pDetectMap->begin(), pDetectMap->end(), CROW_PC, STAR_ORDER() );
					if ( pairRange.first != pairRange.second )
					{
						STARGETID sTargetLowHP;
						float fHpPercent = 100.0f;

						pairRange = std::equal_range ( pDetectMap->begin(), pDetectMap->end(), CROW_PC, STAR_ORDER() );
						DETECTMAP_ITER iter = pairRange.first;
						for ( ; (iter!=pairRange.second); ++iter )
						{
							const STARGETID &sFindID = (*iter);
							GLPARTY_CLIENT* pPARTY_CLT = GLPartyClient::GetInstance().FindMember( sFindID.dwID );
							PGLCHARCLIENT pCHAR = GLGaeaClient::GetInstance().GetChar ( sFindID.dwID );
							if( !pCHAR )				continue;
							if( pCHAR->IsDie() )		continue;
							if( !pPARTY_CLT )			continue;
						
							GLPADATA sHP = pPARTY_CLT->m_sHP;
							float fPercent = ( float(sHP.wNow) / float(sHP.wMax) ) * 100.0f;
										 
							if( fHpPercent > fPercent )
							{
								sTargetLowHP = sFindID;
								fHpPercent = fPercent;
							}
						}
								
						if( fHpPercent != 100.0f )
						{
							sACTAR.emACTAR = EMACTAR_PC_ANY;
							sACTAR.sTARID = sTargetLowHP;

							vTargetPt = GLGaeaClient::GetInstance().GetTargetPos( sACTAR.sTARID );
							return sACTAR;
						}
					}
				}
			}
		}
		else
		{
			if ( pDetectMap )
			{
				//	PVP.
				pairRange = std::equal_range ( pDetectMap->begin(), pDetectMap->end(), CROW_PC, STAR_ORDER() );
				if ( pairRange.first != pairRange.second )
				{
					if( bDIE )
					{
						pairRange = std::equal_range ( pDetectMap->begin(), pDetectMap->end(), CROW_PC, STAR_ORDER() );
						DETECTMAP_ITER iter = pairRange.first;
						for ( ; (iter!=pairRange.second); ++iter )
						{
							const STARGETID &sFindID = (*iter);
							GLPARTY_CLIENT* pPARTY_CLT = GLPartyClient::GetInstance().FindMember( sFindID.dwID );
							if( !pPARTY_CLT )			continue;
							if( m_bResuPtLeader )
							{
								GLPARTY_CLIENT *pMaster = GLPartyClient::GetInstance().GetMaster();
								if( pPARTY_CLT->m_dwGaeaID != pMaster->m_dwGaeaID )		continue;
							}
								
							PGLCHARCLIENT pCHAR = GLGaeaClient::GetInstance().GetChar ( sFindID.dwID );
							if( !pCHAR )				continue;
							if( !pCHAR->IsDie() )		continue;
					
							sACTAR.emACTAR = EMACTAR_PC_ANY;
							sACTAR.sTARID = sFindID;

							vTargetPt = GLGaeaClient::GetInstance().GetTargetPos( sACTAR.sTARID );
							return sACTAR;
						}					
					}
					else
					{
						pairRange = std::equal_range ( pDetectMap->begin(), pDetectMap->end(), CROW_PC, STAR_ORDER() );
						DETECTMAP_ITER iter = pairRange.first;
						for ( ; (iter!=pairRange.second); ++iter )
						{
							const STARGETID &sFindID = (*iter);
							PGLCHARCLIENT pCHAR = GLGaeaClient::GetInstance().GetChar ( sFindID.dwID );
							if( !pCHAR )				continue;
							if( pCHAR->IsDie() )		continue;

							bool	bContinue = false;
							GLPARTY_CLIENT* pPARTY_CLT = GLPartyClient::GetInstance().FindMember( sFindID.dwID );
							if( pPARTY_CLT )
							{
								if( sSKILLID == SNATIVEID(14,14) && pLAND->m_bTowerWars && 
								  ( pCHAR->GetCharData().emClass == GLCC_ARCHER_W || pCHAR->GetCharData().emClass == GLCC_ARCHER_M ) )
									bContinue = true;
							}
							else
							{
								if( !pLAND->m_bTowerWars && 
									!pLAND->m_bClubBattle &&
									!pLAND->m_bClubBattleHall &&
									!pLAND->m_bClubDeathMatch &&
									!pLAND->m_bClubDeathMatchHall && 
									!m_bBotPK ) 
										bContinue = true;

								if( pLAND->m_bTowerWars || pLAND->m_bClubBattleHall || pLAND->m_bClubBattle || m_bBotPK )
								{
									if( sSKILLID == SNATIVEID(14,14) && 
										pCHAR->GetCharData().emClass != GLCC_ARCHER_W && 
										pCHAR->GetCharData().emClass != GLCC_ARCHER_M )				bContinue = true;
									if( pLAND->m_bTowerWars && pCHAR->GetSchool() == m_wSchool )	bContinue = true;
									if( pLAND->m_bClubBattleHall || pLAND->m_bClubBattle )
									{
										if( m_sCLUB.IsAllianceGuild ( pCHAR->GETCLUBID() ) )		bContinue = true;
									}

									if( !bContinue )
									{
										bool bFindChrono = false;
										for ( int i = 0; i < SKILLFACT_SIZE; i++ )
										{
											const SSKILLFACT* pSKILLFACT = pCHAR->GET_SKILLFACT(i);
											if( pSKILLFACT->sNATIVEID == NATIVEID_NULL() )	continue;

											if( pSKILLFACT->sNATIVEID == SNATIVEID(11,6) )
											{
												bFindChrono = true;
												break;
											}
										}
										if( bFindChrono )	bContinue = false;
										else				bContinue = true;
									}
								}
							}

							for ( int i = 0; i < SKILLFACT_SIZE; i++ )
							{
								const SSKILLFACT* pSKILLFACT = pCHAR->GET_SKILLFACT(i);
								if( pSKILLFACT->sNATIVEID == NATIVEID_NULL() )	continue;

								if( pSKILLFACT->sNATIVEID == sSKILLID )
								{
									bContinue = true;
									break;
								}
							}

							if( bContinue )		continue;
														
							sACTAR.emACTAR = EMACTAR_PC_ANY;
							sACTAR.sTARID = sFindID;

							vTargetPt = GLGaeaClient::GetInstance().GetTargetPos( sACTAR.sTARID );
							return sACTAR;
						}
					}
				}
			}
		}
	}
	#endif
	else if( bENEMY )
	{
		#if defined BOT_SPECIAL
		if( m_bBotLockSpot )	
			pDetectMap = GLGaeaClient::GetInstance().DetectCrowBot ( emCrow, m_vBotPos, MAX_VIEWRANGE/3.0f );
		else
			pDetectMap = GLGaeaClient::GetInstance().DetectCrowBot ( emCrow, m_vPos, MAX_VIEWRANGE/3.0f );
		
		if( pDetectMap )
		{
			if( pLAND->m_bTowerWars || pLAND->m_bClubBattle || pLAND->m_bClubBattleHall || m_bBotPK )
			{
				STARGETID *pPVP(NULL);

				pPVP = GetCONFT_TAR(pairRange);
				if ( pPVP )
				{
					sACTAR.emACTAR = EMACTAR_PC_PVP;
					sACTAR.sTARID = *pPVP;

					vTargetPt = GLGaeaClient::GetInstance().GetTargetPos( sACTAR.sTARID );

					return sACTAR;
				}

				pairRange = std::equal_range ( pDetectMap->begin(), pDetectMap->end(), CROW_PC, STAR_ORDER() );
				DETECTMAP_ITER iter = pairRange.first;
				for ( ; (iter!=pairRange.second); ++iter )
				{
					const STARGETID &sFindID = (*iter);
					PGLCHARCLIENT pCHAR = GLGaeaClient::GetInstance().GetChar ( sFindID.dwID );
					if( !pCHAR )			continue;
					if( pCHAR->IsDie() )	continue;

					bool bContinue = false;
					for ( int i = 0; i < SKILLFACT_SIZE; i++ )
					{
						const SSKILLFACT* pSKILLFACT = pCHAR->GET_SKILLFACT(i);
						if( pSKILLFACT->sNATIVEID == NATIVEID_NULL() )	continue;

						if( pSKILLFACT->sNATIVEID == sSKILLID )
						{
							bContinue = true;
							break;
						}
					}
					if( bContinue )		continue;

					bool bBRIGHTEVENT = GLGaeaClient::GetInstance().IsBRIGHTEVENT();

					if ( IsPK_TAR(pCHAR,bBRIGHTEVENT) )
					{
						sACTAR.emACTAR = EMACTAR_PC_PVP;
						sACTAR.sTARID = sFindID;

						vTargetPt = GLGaeaClient::GetInstance().GetTargetPos( sACTAR.sTARID );

						if( pRunSkill->m_sBASIC.emIMPACT_TAR == TAR_SELF )
						{
							vTargetPt.y -= 2.0f;
						}

						return sACTAR;
					}
				}
			}
		}
		#endif

		//	crow.
		emCrow = CROW_EX_MOB;
		float fBotRange = (float)MAX_VIEWRANGE / 2.0f;
		float fNearestTarget = 300.0f;
		const BOOL bAutoQuestFilter = m_bRunBot && m_BotSystem.m_bAutoQuest;
		const DWORD dwAutoQuestMobID = bAutoQuestFilter ? GetAutoQuestMobID() : UINT_MAX;
		/*ufdev new bot system2026*/
		if ( m_bRunBot && m_BotSystem.m_Skill.m_bActive )
		{
			fBotRange = bAutoQuestFilter ? (float)MAX_VIEWRANGE : (float)m_BotSystem.m_Skill.m_nRange;
			fNearestTarget = bAutoQuestFilter ? FLT_MAX : fBotRange;
			/* Bot range is an area leash around the position where the bot started,
			   not a moving search radius around the character. */
			pDetectMap = GLGaeaClient::GetInstance().DetectCrowBot (
				emCrow, bAutoQuestFilter ? m_vPos : m_vBotPos, fBotRange );
		}
		else if( m_bBotLockSpot )	
			pDetectMap = GLGaeaClient::GetInstance().DetectCrowBot ( emCrow, m_vBotPos, fBotRange );
		else
			pDetectMap = GLGaeaClient::GetInstance().DetectCrow ( emCrow, m_vPos, fBotRange );

		if ( pDetectMap )
		{
			pairRange = std::equal_range ( pDetectMap->begin(), pDetectMap->end(), CROW_MOB, STAR_ORDER() );
			if ( pairRange.first != pairRange.second )
			{
				DETECTMAP_ITER iter = pairRange.first;
				for ( ; (iter!=pairRange.second); ++iter )
				{
					const STARGETID &sFindID = (*iter);
					PGLCROWCLIENT pCROW = pLAND->GetCrow( sFindID.dwID );
					
					if( !pCROW )			continue;
					if( pCROW->IsDie() )	continue;
					if ( bAutoQuestFilter && m_mapAutoQuestBlockedTargets.find(sFindID.dwID) !=
						 m_mapAutoQuestBlockedTargets.end() ) continue;
					if ( bAutoQuestFilter && m_fAutoQuestBlockedTargetDelay > 0.0f &&
						 sFindID.dwID == m_dwAutoQuestBlockedTargetID )
						continue;
					if ( bAutoQuestFilter &&
						( dwAutoQuestMobID == UINT_MAX || pCROW->m_sNativeID.dwID != dwAutoQuestMobID ) )
						continue;

					D3DXVECTOR3 vPos1 = GetPosition();				vPos1.y += 15.0f;
					D3DXVECTOR3 vPos2 = pCROW->GetPosition();		vPos2.y += 15.0f;
					
					BOOL bCollision = TRUE;
					D3DXVECTOR3 vCollision;
					LPDXFRAME pDxFrame = NULL;

					DxLandMan *pLandMan = GLGaeaClient::GetInstance().GetActiveMap()->GetLandMan();
					/*ufdev new bot system2026 - skip LoS filter so nearby mobs are not ignored */
					if ( !( m_bRunBot && m_BotSystem.m_Skill.m_bActive ) )
					{
						pLandMan->IsCollision ( vPos1, vPos2, vCollision, bCollision, pDxFrame, FALSE );
						if ( bCollision )						
						{
							continue;
						}
					}

					float fDist = D3DXVec3Length ( &D3DXVECTOR3(vPos1-vPos2) );
					if ( bAutoQuestFilter )
					{
						/* Straight-line distance picks mobs through walls or on another floor.
						   Auto Quest only accepts a mob that the current NavMesh can reach,
						   and compares the real path distance instead. */
						if ( !BotGetPathDistance( pCROW->GetPosition(), fDist ) )
							continue;
					}
					if( fNearestTarget > fDist )
					{
						sACTAR.emACTAR = EMACTAR_MOB;
						sACTAR.sTARID = sFindID;
						vTargetPt = pCROW->GetPosition();
						fNearestTarget = fDist;
					}
				}

				/*sTID_FOUND = CFINDER::GetInstance().FindClosedCrow ( pairRange, m_vPos );

				sACTAR.emACTAR = EMACTAR_MOB;
				sACTAR.sTARID = sTID_FOUND;
				vTargetPt = GLGaeaClient::GetInstance().GetTargetPos( sTID_FOUND );

				if( pRunSkill->m_sBASIC.emIMPACT_TAR == TAR_SELF )
				{
					vTargetPt.y -= 2.0f;
				}

				return sACTAR;
				*/

				//sACTAR.emACTAR = EMACTAR_MOB;
				//sACTAR.sTARID = CFINDER::GetInstance().FindClosedCrow ( pairRange, m_vPos/*DxViewPort::GetInstance().GetFromPt ()*/ );
				//vTargetPt = GLGaeaClient::GetInstance().GetTargetPos( sACTAR.sTARID );

				if ( sACTAR.emACTAR != EMACTAR_NULL )
				{
					if( pRunSkill->m_sBASIC.emIMPACT_TAR == TAR_SELF )
					{
						vTargetPt.y -= 2.0f;
					}
					return sACTAR;
				}
			}
		}
	}   

	SACTIONTAR sACTAR_NULL;
	vTargetPt = ( m_bRunBot && m_BotSystem.m_Skill.m_bActive ) ? m_vPos : m_vBotPos;

	return sACTAR_NULL;
}

SACTIONTAR GLCharacter::FindNearTarget ( D3DXVECTOR3 &vTargetPt, const EMFIND_TAR emFINDTAR, bool bUseSkill )
{
	SACTIONTAR sACTAR;
	if ( IsSTATE(EM_ACT_CONTINUEMOVE) )		return sACTAR;

	bool bONLY_ITEM = false;
	bool bODER_P2P = false;

	bool bANY(false), bENEMY(false), bOUR(false), bDIE(false);
	switch ( emFINDTAR )
	{
	case ENFIND_TAR_NULL:
		bANY = true;
		bENEMY = true;
		bOUR = true;
		break;
	case EMFIND_TAR_ENEMY:
		bENEMY = true;
		break;
	case EMFIND_TAR_ANY:
		bANY = true;
		break;
	case EMFIND_TAR_OUR:
		bOUR = true;
		break;

	case EMFIND_TAR_ANY_DIE:
		bANY = true;
		bDIE = true;
		break;
	case EMFIND_TAR_OUR_DIE:
		bOUR = true;
		bDIE = true;
		break;
	};

	STARGETID sTID_FOUND;
	DETECTMAP_RANGE pairRange;

	DETECTMAP *pDetectMap = NULL;

	DWORD emCrow = CROW_EX_PC;
	pDetectMap = GLGaeaClient::GetInstance().DetectCrow ( emCrow, m_vPos, MAX_VIEWRANGE/2.0f );
	if ( bOUR && bUseSkill )
	{
		sACTAR.emACTAR = EMACTAR_PC_OUR;
		sACTAR.sTARID = STARGETID(CROW_PC,m_dwGaeaID,m_vPos);
				
		vTargetPt = GLGaeaClient::GetInstance().GetTargetPos( sACTAR.sTARID );

		return sACTAR;
	}

    emCrow = CROW_EX_MOB; 
	pDetectMap = GLGaeaClient::GetInstance().DetectCrow ( emCrow, m_vBotPos, MAX_VIEWRANGE/2.0f );
	if ( pDetectMap )
	{
		//	crow.
		pairRange = std::equal_range ( pDetectMap->begin(), pDetectMap->end(), CROW_MOB, STAR_ORDER() );
		if ( pairRange.first != pairRange.second )
		{
			sTID_FOUND = CFINDER::GetInstance().FindClosedCrow ( pairRange, m_vBotPos );

			sACTAR.emACTAR = EMACTAR_MOB;
			sACTAR.sTARID = sTID_FOUND;
			vTargetPt = GLGaeaClient::GetInstance().GetTargetPos( sTID_FOUND );

			return sACTAR;
		}
	}

	SACTIONTAR sACTAR_NULL;
	vTargetPt = m_vBotPos;

	return sACTAR_NULL;
}

SACTIONTAR GLCharacter::FindNearItem ( bool &bLoot )
{
	SACTIONTAR sACTAR_ITEM;
	bLoot = false;

	PLANDMANCLIENT pLAND = GLGaeaClient::GetInstance().GetActiveMap();
	if ( !pLAND )			return	sACTAR_ITEM;
	if ( !m_bAutoLoot )		return	sACTAR_ITEM;

	DETECTMAP *pDetectMap = NULL;
	DETECTMAP_RANGE pairRange;
	STARGETID sTID_FOUND;

	DWORD emCrow = ( CROW_EX_ITEM | CROW_EX_MONEY );
	pDetectMap = GLGaeaClient::GetInstance().DetectCrow ( emCrow, m_vPos, 60.0f );
	if ( pDetectMap )
	{
		/*ufdev new bot system2026*/
		if ( m_BotSystem.m_Box.m_bActive )
		{
			if ( !m_BotSystem.m_Skill.m_bActive )
				return sACTAR_ITEM;

			CQBoxButton* pQBoxButton = CInnerInterface::GetInstance().GetQBoxButton();
			if ( pQBoxButton && pQBoxButton->GetQBoxEnable() && !HasBotQBoxTargetEffect() )
			{
				pairRange = std::equal_range ( pDetectMap->begin(), pDetectMap->end(), CROW_ITEM, STAR_ORDER() );
				if ( pairRange.first != pairRange.second )
				{
					float fBestDist = FLT_MAX;
					DETECTMAP_ITER iter = pairRange.first;
					for ( ; iter != pairRange.second; ++iter )
					{
						const STARGETID &sTarID = (*iter);
						PITEMCLIENTDROP pDropItem = pLAND->GetItem ( sTarID.dwID );
						if ( !pDropItem ) continue;

						SITEM *pItem = GLItemMan::GetInstance().GetItem( pDropItem->sItemClient.sNativeID );
						if ( !pItem ) continue;
						if ( pItem->sBasicOp.emItemType != ITEM_QITEM ) continue;

						D3DXVECTOR3 vDelta = m_vPos - sTarID.vPos;
						const float fDist = D3DXVec3LengthSq ( &vDelta );
						if ( fDist < fBestDist )
						{
							fBestDist = fDist;
							sTID_FOUND = sTarID;
						}
					}

					if ( fBestDist < FLT_MAX )
					{
						sACTAR_ITEM.emACTAR = EMACTAR_ITEM;
						sACTAR_ITEM.sTARID = sTID_FOUND;
						bLoot = true;
						return sACTAR_ITEM;
					}
				}
			}

			return sACTAR_ITEM;
		}

		pairRange = std::equal_range ( pDetectMap->begin(), pDetectMap->end(), CROW_MONEY, STAR_ORDER() );
		if ( pairRange.first != pairRange.second )
		{
			sTID_FOUND = CFINDER::GetInstance().FindClosedCrow ( pairRange, m_vPos );

			sACTAR_ITEM.emACTAR = EMACTAR_ITEM;
			sACTAR_ITEM.sTARID = sTID_FOUND;

			bLoot = true;

			return sACTAR_ITEM;
		}
	
	}

	SACTIONTAR sACTAR;

	return sACTAR;
}

HRESULT GLCharacter::PlayerUpdate ( float fTime, float fElapsedTime )
{
	//	Note : ����� �Է°� ����.
	//
	/*dmk14 auto pilot*/
	/*ufdev new bot system2026 - bot drives character only; keep camera control active */
	if ( m_bRunBot )
	{
		DxViewPort::GetInstance().SetHandling( true );
		DxViewPort::GetInstance().SetKeyboard( !DXInputString::GetInstance().IsOn() );
		return S_FALSE;
	}

	DxInputDevice &dxInputDev = DxInputDevice::GetInstance();

	DWORD dwKeyR(NULL);
	DWORD dwKeyX(NULL);
	DWORD dwKeyLAlt(NULL);
	DWORD dwKeyLCtrl(NULL);
	DWORD dwKeyLShift(NULL);
	DWORD dwkeySPACE(NULL);

	DWORD dwML(NULL), dwMM(NULL), dwMR(NULL);


	//	Note : ä�������� Ȱ��ȭ�� Ű���� ���� ���� ����.
	//
	if ( !DXInputString::GetInstance().IsOn() )
	{
		dwKeyR = dxInputDev.GetKeyState ( RANPARAM::MenuShotcut[SHOTCUT_RUN] );
		dwKeyX = dxInputDev.GetKeyState ( RANPARAM::MenuShotcut[SHOTCUT_ATTACKMODE] );
		dwkeySPACE = dxInputDev.GetKeyState ( DIK_SPACE );
	}

/* Disable DC In Game */
/*#if defined( TW_PARAM ) || defined( HK_PARAM ) 
	if ( !m_sPMarket.IsOpen() ) 
	{
		if( m_bOneHourNotInputKey == FALSE )
		{
			if( dxInputDev.IsUpdatInputState() )
			{
				m_fKeyDownCheckTime = 0.0f;
			}else{
				m_fKeyDownCheckTime += fElapsedTime;

				if( m_fKeyDownCheckTime >= 3600 )
				{
					m_bOneHourNotInputKey = TRUE;
					CInnerInterface::GetInstance().SetBlockProgramFound(true);
				}
			}
		}
	}else{
		m_fKeyDownCheckTime = 0.0f;
	}

	CDebugSet::ToView ( 1, "KeyDownCheckTime %f", m_fKeyDownCheckTime );
#endif*/

	dwKeyLAlt = dxInputDev.GetKeyState ( DIK_LMENU );
	dwKeyLCtrl = dxInputDev.GetKeyState ( DIK_LCONTROL );
	dwKeyLShift = dxInputDev.GetKeyState ( DIK_LSHIFT );

	dwML = dxInputDev.GetMouseState ( DXMOUSE_LEFT );
	dwMM = dxInputDev.GetMouseState ( DXMOUSE_MIDDLE );
	dwMR = dxInputDev.GetMouseState ( DXMOUSE_RIGHT );

#ifdef _RELEASED
	// �޽��� ��ŷ �׽�Ʈ
	DWORD dwKeyA = dxInputDev.GetKeyState ( DIK_A );
	DWORD dwKeyQ = dxInputDev.GetKeyState ( DIK_Q );

	if ( (dwKeyA&DXKEY_DOWNED) && (dwKeyLShift&DXKEY_DOWNED) )
	{
        SendHackingMSG ();
	}

	if ( (dwKeyQ&DXKEY_DOWNED) && (dwKeyLShift&DXKEY_DOWNED) )
	{
		SendHackingMSG1 ();
	}
#endif

	//	Note : Ʈ���̵� ��� ���� ������ ����.
	//
	if ( dwMR & DXKEY_DOWN )
	{
		GLTradeClient::GetInstance().ReSetPreItem();
	}

	//	Note : �ͱ� �ٱ� ����.
	if ( dwKeyR&DXKEY_UP )
	{
		ReqToggleRun ();
	}

	//	Note : ��ȭ ��� ��� ����.
	if ( dwKeyX&DXKEY_UP )
	{
		ReqTogglePeaceMode ();
	}

	//	Note : ����, â��, �ŷ�â, ��޹ڽ��� Ȱ��ȭ�� �ɸ��� ���� ���.
	//
	BOOL bCharMoveBlock = CInnerInterface::GetInstance().IsCharMoveBlock ();
	/////////////////////////////////////////////////////////////////////////////
	// LG-7 AutoSystem
	const bool bAutoSkillActive = m_pAutoSkill.m_bActive ? true : false;
	const bool bAutoFollowActive = m_pAutoFollow.m_bActive ? true : false;
	const bool bAutomationActive = ( bAutoSkillActive || bAutoFollowActive );
	if ( !bCharMoveBlock ) bCharMoveBlock = bAutomationActive;
	if ( bCharMoveBlock )
	{
		CCursor::GetInstance().SetCursorType(CURSOR_NORMAL);
		if ( !bAutomationActive )
		{
			DxViewPort::GetInstance().SetHandling ( false );
			return S_FALSE;
		}
	}

	//	Note : ī�޶� Ű����� ���� on/off
	//
	{
		DxViewPort::GetInstance().SetHandling ( true );

		bool bKeyHandling(true);
		if ( DXInputString::GetInstance().IsOn() )	bKeyHandling = false;
		DxViewPort::GetInstance().SetKeyboard ( bKeyHandling );
	}

	D3DXVECTOR3 vTargetPt, vFromPt;
	vFromPt = DxViewPort::GetInstance().GetFromPt ();
	BOOL bOk = DxViewPort::GetInstance().GetMouseTargetPosWnd ( vTargetPt );
	if ( !bOk )	return S_FALSE;

	if (!m_pAutoSkill.m_bActive && !m_pAutoFollow.m_bActive)
	{
		if ( !bOk )	return S_FALSE;
	}
	/////////////////////////////////////////////////////////////////////////////

	//	�տ� �� �������� ������. �ٴ��� ��´ٸ�.
	bool bCLICK_LEFT = NULL != (dwML&(DXKEY_DOWNED|DXKEY_UP|DXKEY_DUP));
	bool bCLICK_RIGHT = NULL != (dwMR&(DXKEY_DOWNED|DXKEY_UP|DXKEY_DUP));

	bool bCLICK_LEFT_EFFECT = NULL != (dwML&(DXKEY_DOWN));
	if ( bCLICK_LEFT_EFFECT )
	{
		if ( RANPARAM::bClickEffect )
			DxEffExtra::GetInstance().RestartClickEffect();
	}

	if ( VALID_HOLD_ITEM() && (bCLICK_LEFT||bCLICK_RIGHT) )
	{
		if ( dwML&DXKEY_UP || dwMR&DXKEY_UP )
		{
			D3DXVECTOR3 vCollisionPos;
			DWORD dwCollisionID;
			BOOL bCollision;
			GLGaeaClient::GetInstance().GetActiveMap()->GetNaviMesh()->IsCollision
			(
				vFromPt,
				vTargetPt,
				vCollisionPos,
				dwCollisionID,
				bCollision
			);

			if ( bCollision )
			{
				D3DXVECTOR3 vDir = vCollisionPos - GetPosition();
				vDir.y = 0.0f;

				D3DXVec3Normalize ( &vDir, &vDir );
				D3DXVECTOR3 vDropPos = GetPosition() + vDir*float(GLCONST_CHAR::wBODYRADIUS+12);

				GLGaeaClient::GetInstance().GetActiveMap()->GetNaviMesh()->IsCollision
				(
					vDropPos + D3DXVECTOR3(0,+5,0),
					vDropPos + D3DXVECTOR3(0,-5,0),
					vCollisionPos,
					dwCollisionID,
					bCollision
				);

				vDropPos = GetPosition();
				if ( bCollision )		vDropPos = vCollisionPos;

				if ( bCLICK_LEFT )		ReqHoldToField ( vDropPos );
				else					ReqHoldToFieldFireCracker ( vDropPos );

				return S_FALSE;
			}
		}
		else	return S_FALSE;
	}

	//	Note : ��ų �ൿ �켱�� ��� ��ų ���� ������.
	//
	PGLSKILL pRunSkill(NULL);
	if ( dwMR&(DXKEY_DOWNED|DXKEY_UP|DXKEY_DUP) )
	{
		m_sActiveSkill = m_sRunSkill;

		SKILL_MAP_ITER learniter = m_ExpSkills.find ( m_sActiveSkill.dwID );
		if ( learniter!=m_ExpSkills.end() )
		{
			SCHARSKILL &sSkill = (*learniter).second;
			pRunSkill = GLSkillMan::GetInstance().GetData ( m_sActiveSkill.wMainID, m_sActiveSkill.wSubID );
		}
	}

	//	Note : �������� ã�� �Ӽ�.
	EMFIND_TAR emFINDTAR(ENFIND_TAR_NULL);
	if ( pRunSkill )
	{
		if ( pRunSkill->m_sAPPLY.IsSpec( EMSPECA_REBIRTH ) )
		{
			switch ( pRunSkill->m_sBASIC.emIMPACT_SIDE )
			{
			default:				break;
			case SIDE_ENEMY:		break;
			case SIDE_OUR:			emFINDTAR = EMFIND_TAR_OUR_DIE;		break;
			case SIDE_ANYBODY:		emFINDTAR = EMFIND_TAR_ANY_DIE;		break;
			};
		}
		else
		{
			switch ( pRunSkill->m_sBASIC.emIMPACT_SIDE )
			{
			default:				break;
			case SIDE_ENEMY:		emFINDTAR = EMFIND_TAR_ENEMY;	break;
			case SIDE_OUR:			emFINDTAR = EMFIND_TAR_OUR;		break;
			case SIDE_ANYBODY:		emFINDTAR = EMFIND_TAR_ANY;		break;
			};
		}
	}

	//	Note : �ൿ�� ���õ� �������� ã��.
	//
	GLCOPY* pACTTAR(NULL);
	m_sACTAR = FindActionTarget ( vTargetPt, vFromPt, emFINDTAR );

	EMCROW emCROW = m_sACTAR.sTARID.emCrow;

	//EMACTAR_PC_ANY;

	if( RANPARAM::bDIS_TRADE != m_bDisTradeOLD )
	{
		m_bDisTradeOLD = RANPARAM::bDIS_TRADE;
		ReqDisTrade();
	}

	if ( RANPARAM::bTargetEffect )
	{
		if ( bCLICK_LEFT || bCLICK_RIGHT )
		{
			if ( m_sACTARTarget.sTARID != m_sACTAR.sTARID ) 
			{
				if ( m_sACTAR.emACTAR != EMACTAR_NULL )
				{
					EMCROW emTargetCrowType = m_sACTAR.sTARID.emCrow;
					if ( emTargetCrowType == CROW_PC || 
						emTargetCrowType == CROW_NPC || 
						emTargetCrowType == CROW_MOB || 
						emTargetCrowType == CROW_SUMMON ||
						emTargetCrowType == CROW_MATERIAL )
					{
						m_sACTARTarget = SACTIONTAR();
						m_sACTARTarget = m_sACTAR;
					}
				}
			}
		}
	}

	bool bBRIGHTEVENT = GLGaeaClient::GetInstance().IsBRIGHTEVENT();

	if ( (emCROW==CROW_PC&&m_sACTAR.emACTAR==EMACTAR_PC_PVP) || m_sACTAR.emACTAR==EMACTAR_MOB || ( bBRIGHTEVENT&&m_sACTAR.emACTAR!=EMACTAR_NPC ) ||
		(emCROW==CROW_SUMMON&&m_sACTAR.emACTAR==EMACTAR_SUMMON_ATTACK) )
	{
		pACTTAR = GLGaeaClient::GetInstance().GetCopyActor ( m_sACTAR.sTARID );
	}

	if ( pACTTAR )
	{
		D3DXVECTOR3 vCenterTarget = m_sACTAR.sTARID.vPos;
		vCenterTarget.y += 10.f;

		D3DXVECTOR3 vFromTEMP = vFromPt;
		if( !GLGaeaClient::GetInstance().IsMapCollsion( vCenterTarget, vFromTEMP ) )
		{
			CInnerInterface::GetInstance().SetTargetInfo ( m_sACTAR.sTARID );
		}
	}
	else
	{
		GLCOPY* pCopyTarget = GLGaeaClient::GetInstance().GetCopyActor ( m_sACTAR.sTARID );
		if( pCopyTarget )
		{
			switch( pCopyTarget->GetCrow() )
			{
				case CROW_PC:	CInnerInterface::GetInstance().SetTargetInfoPlayer( m_sACTAR.sTARID );	break;
				case CROW_NPC:	CInnerInterface::GetInstance().SetTargetInfoCrowNpc( m_sACTAR.sTARID ); break;
			}
		}
		
//#ifdef CH_PARAM
		// �߱� : ������ ��ư���� Ÿ�� ������ ī�޶� ���� Ǯ��.
		// DxViewPort::GetInstance().SetHandling( true );
//#endif
	}

	if ( m_sCONFTING.bFIGHT && m_sCONFTING.sOption.bSCHOOL )
	{
		//	Note : �б��� ��� ��ũ ǥ�� Update.
		CInnerInterface::GetInstance().SetAcademyUpdateNumber
		(
			GLPartyClient::GetInstance().GetConfrontNum (),
			(int) m_sCONFTING.setConftMember.size()
		);
	}

	////	Note : ���콺 ��� ����.
	////
	//switch ( m_sACTAR.emACTAR )
	//{
	//case EMACTAR_NULL:		DxCursor::GetInstance().SetCursorType(EMCS_NORMAL);		break;
	//case EMACTAR_PC_PVP:	DxCursor::GetInstance().SetCursorType(EMCS_ATTACK);		break;
	//case EMACTAR_MOB:		DxCursor::GetInstance().SetCursorType(EMCS_ATTACK);		break;
	//case EMACTAR_NPC:
	//	{
	//		bool bTALK(false);
	//		PLANDMANCLIENT pLAND = GLGaeaClient::GetInstance().GetActiveMap();
	//		if ( pLAND )
	//		{
	//			PGLCROWCLIENT pCROW = pLAND->GetCrow(m_sACTAR.sTARID.dwID);
	//			if ( pCROW )
	//			{
	//				if ( strlen(pCROW->m_pCrowData->GetTalkFile()) )		bTALK = true;
	//			}
	//		}

	//		if ( bTALK )	DxCursor::GetInstance().SetCursorType(EMCS_TALK);
	//		else			DxCursor::GetInstance().SetCursorType(EMCS_NORMAL);
	//	}
	//	break;

	//case EMACTAR_PC_OUR:	DxCursor::GetInstance().SetCursorType(EMCS_NORMAL);		break;
	//case EMACTAR_PC_P2P:	DxCursor::GetInstance().SetCursorType(EMCS_NORMAL);		break;
	//case EMACTAR_PC_ANY:	DxCursor::GetInstance().SetCursorType(EMCS_NORMAL);		break;
	//case EMACTAR_ITEM:		DxCursor::GetInstance().SetCursorType(EMCS_SELECT);		break;
	//};
	//	Note : ���콺 ��� ����.
	//
	switch ( m_sACTAR.emACTAR )
	{
	case EMACTAR_NULL:			CCursor::GetInstance().SetCursorType(CURSOR_NORMAL);		break;
	case EMACTAR_SUMMON_ATTACK: CCursor::GetInstance().SetCursorType(CURSOR_ATTACK);		break;
	case EMACTAR_PC_PVP:		CCursor::GetInstance().SetCursorType(CURSOR_ATTACK);		break;
	case EMACTAR_MOB:			CCursor::GetInstance().SetCursorType(CURSOR_ATTACK);		break;
	case EMACTAR_NPC:
		{
			bool bTALK(false);
			PLANDMANCLIENT pLAND = GLGaeaClient::GetInstance().GetActiveMap();
			if ( pLAND )
			{
				PGLCROWCLIENT pCROW = pLAND->GetCrow(m_sACTAR.sTARID.dwID);
				if ( pCROW )
				{
					if ( _tcslen(pCROW->m_pCrowData->GetTalkFile()) )		bTALK = true;
				}
			}

			if ( bTALK )	CCursor::GetInstance().SetCursorType(CURSOR_TALK);
			else			CCursor::GetInstance().SetCursorType(CURSOR_NORMAL);
		}
		break;

	case EMACTAR_PC_OUR:	CCursor::GetInstance().SetCursorType(CURSOR_NORMAL);		break;
	case EMACTAR_PC_P2P:	CCursor::GetInstance().SetCursorType(CURSOR_NORMAL);		break;
	case EMACTAR_PC_ANY:	CCursor::GetInstance().SetCursorType(CURSOR_NORMAL);		break;
	case EMACTAR_ITEM:		CCursor::GetInstance().SetCursorType(CURSOR_HAND);			break;
	case EMACTAR_MATERIAL:	CCursor::GetInstance().SetCursorType(CURSOR_NORMAL);		break;
	};

	//	Note : ���� ���� �ൿ ��� ���� üũ.
	bool bcontinue = (dwKeyLCtrl&(DXKEY_DOWNED|DXKEY_UP|DXKEY_DUP)) != NULL;
	if ( !bcontinue ) bcontinue = RANPARAM::bFORCED_ATTACK!=FALSE;

	BOOL bMove(FALSE);
	D3DXVECTOR3	vMoveTo(0,0,0);
	if ( !IsACTION(GLAT_ATTACK) && !IsACTION(GLAT_SKILL) )
	{
		STARGETID sTARID = m_sACTAR.sTARID;

		if ( pRunSkill )
		{			
			SetDefenseSkill( false );

			//	Note : ��ų �ߵ� �õ�.
			//
			EMIMPACT_TAR emTAR = pRunSkill->m_sBASIC.emIMPACT_TAR;
			bool bSKILL_ACT = ( emTAR==TAR_SELF || emTAR==TAR_ZONE );

			//	Note : ��ų �Ӽ� �˻�.11
			bool bSK2ENERMY(false), bSK2OUR(false), bSK2ANYBODY(false);
			switch ( pRunSkill->m_sBASIC.emIMPACT_SIDE )
			{
			default:				break;
			case SIDE_ENEMY:
				bSK2ENERMY = true;
				bcontinue = false;	// ��ų �������� �ɼ� off
				break;
			
			case SIDE_OUR:
				bSK2OUR = true;
				bcontinue = false;	//	���� ���� �ൿ off ( ������ �����ϴ� �͸� �����ϰ�. )
				break;
			
			case SIDE_ANYBODY:
				bSK2ANYBODY = true;
				bcontinue = false;	//	���� ���� �ൿ off ( ������ �����ϴ� �͸� �����ϰ�. )
				break;
			};

			if ( bSKILL_ACT && m_sACTAR.emACTAR==EMACTAR_NULL )
			{
				D3DXVECTOR3 vCollisionPos;
				DWORD dwCollisionID;
				BOOL bCollision;
				GLGaeaClient::GetInstance().GetActiveMap()->GetNaviMesh()->IsCollision
				(
					vFromPt, vTargetPt,
					vCollisionPos, dwCollisionID, bCollision
				);

				if ( bCollision )
				{
					D3DXVECTOR3 vDir = vCollisionPos - GetPosition();
					sTARID.vPos = vCollisionPos;
				}
				else
				{
					if ( emTAR==TAR_ZONE )	bSKILL_ACT = false;
				}
			}

			switch ( m_sACTAR.emACTAR )
			{
			case EMACTAR_NULL:			if(bSKILL_ACT)	SkillReaction(sTARID,dwMR,bcontinue,bMove,vMoveTo);		break;
			case EMACTAR_SUMMON_ATTACK: if(bSK2ENERMY)	SkillReaction(sTARID,dwMR,bcontinue,bMove,vMoveTo);		break;
			case EMACTAR_PC_PVP:		if(bSK2ENERMY)	SkillReaction(sTARID,dwMR,bcontinue,bMove,vMoveTo);		break;
			case EMACTAR_MOB:			if(bSK2ENERMY)	SkillReaction(sTARID,dwMR,bcontinue,bMove,vMoveTo);		break;
			case EMACTAR_NPC:			break;
			case EMACTAR_PC_OUR:		if(bSK2OUR)		SkillReaction(sTARID,dwMR,bcontinue,bMove,vMoveTo);		break;
			case EMACTAR_PC_P2P:		break;
			case EMACTAR_PC_ANY:		if(bSK2ANYBODY)	SkillReaction(sTARID,dwMR,bcontinue,bMove,vMoveTo);		break;
			case EMACTAR_ITEM:			break;
			case EMACTAR_MATERIAL:		break;
			};
		}
		else if ( dwML&(DXKEY_DOWNED|DXKEY_UP|DXKEY_DUP) )
		{
			//	Note : ��뿡 ���� ����.
			//
			switch ( m_sACTAR.emACTAR )
			{
			case EMACTAR_NULL:			break;
			case EMACTAR_SUMMON_ATTACK: PvPReaction(sTARID,dwML,bcontinue,bMove,vMoveTo);	break;
			case EMACTAR_PC_PVP:		PvPReaction(sTARID,dwML,bcontinue,bMove,vMoveTo);	break;
			case EMACTAR_MOB:			MobReaction(sTARID,dwML,bcontinue,bMove,vMoveTo);	break;
			case EMACTAR_NPC:			NpcReaction(sTARID,dwML,bcontinue,bMove,vMoveTo);	break;
			case EMACTAR_PC_OUR:		break;
			case EMACTAR_PC_P2P:		P2PReaction(sTARID,dwML,bcontinue,bMove,vMoveTo);	break;
			case EMACTAR_PC_ANY:		break;
			case EMACTAR_ITEM:			ItemReaction(sTARID,dwML,bcontinue,bMove,vMoveTo);	break;
			case EMACTAR_MATERIAL:		GatheringReaction(sTARID,dwML,bcontinue,bMove,vMoveTo);	break;
			};
		}
		else if ( dwkeySPACE & DXKEY_DOWN )
		{
			m_sACTAR = FindNearItem ();
			STARGETID sTARID = m_sACTAR.sTARID;

			if ( m_sACTAR.emACTAR==EMACTAR_ITEM )
				ItemReaction(sTARID,DXKEY_DOWNED|DXKEY_UP,bcontinue,bMove,vMoveTo);
		}

		/////////////////////////////////////////////////////////////////////////////
		// LG-7 AutoSystem
		if (m_pAutoSkill.m_bActive)
		{
			BOOL bOK = AutoSkillReaction(bcontinue, bMove, vMoveTo);
			if (!bOK)	CInnerInterface::GetInstance().GetAutoSystemWindow()->SetAutoSKILL(FALSE);
		}

		if (m_pAutoFollow.m_bActive)
		{
			BOOL bOK	= AutoFollowReaction(bcontinue, bMove, vMoveTo);
			if (!bOK)	CInnerInterface::GetInstance().GetAutoSystemWindow()->SetAutoFOLLOW(FALSE);
		}
		/////////////////////////////////////////////////////////////////////////////
	}

	//	Note : Reaction ���� �̵��� ��û�� ���.
	//
	if ( bMove )
	{
		ActionMoveTo ( fTime, vMoveTo+D3DXVECTOR3(0,+5,0), vMoveTo+D3DXVECTOR3(0,-5,0), FALSE, TRUE );
		return S_OK;
	}

	//	Note : �Ϲ� �̵� ó��.
	//
	BOOL bMOVEABLE = (m_sACTAR.emACTAR==EMACTAR_NULL);
	//				&& !IsACTION(GLAT_ATTACK) && !IsACTION(GLAT_SKILL);
	//				������ ������ ���Ӱ��� ��Ҹ� ��Ȱ�ϰ� �ϱ� ���ؼ� �׼� �߰����� ��Ұ� �����ϰ� ��ħ.
	if ( bMOVEABLE )
	{
		if ( dwML&DXKEY_UP )
		{
			CInnerInterface::GetInstance().DisableMinimapTarget();

			m_sREACTION.RESET();

			ReSetSTATE(EM_ACT_CONTINUEMOVE);
			ActionMoveTo ( fTime, vFromPt, vTargetPt );
		}
		else if ( dwML&DXKEY_DOWNED )
		{
			CInnerInterface::GetInstance().DisableMinimapTarget();

 			m_sREACTION.RESET();

			SetSTATE(EM_ACT_CONTINUEMOVE);
			ActionMoveTo ( fTime, vFromPt, vTargetPt, IsSTATE(EM_ACT_CONTINUEMOVE) );
		}
	}

	if ( !(dwML&DXKEY_DOWNED) && IsSTATE(EM_ACT_CONTINUEMOVE) )		ReSetSTATE(EM_ACT_CONTINUEMOVE);

	return S_OK;
}

HRESULT GLCharacter::UpateAnimation ( float fTime, float fElapsedTime )
{
	HRESULT hr=S_OK;

	if( !m_pSkinChar )	return E_FAIL;
	
	BOOL bLowSP = ( float(m_sSP.wNow) / float(m_sSP.wMax) ) <= GLCONST_CHAR::fLOWSP_MOTION;
	PLANDMANCLIENT pLand = GLGaeaClient::GetInstance().GetActiveMap();

	BOOL bPeaceZone = pLand ? pLand->IsPeaceZone() : FALSE;
	if ( !bPeaceZone && IsSTATE(EM_ACT_PEACEMODE) )		bPeaceZone = TRUE;

	/*vehicle booster system, Juver, 2017/08/12 */
	BOOL bVehicleBooster = IsSTATE(EM_ACT_VEHICLE_BOOSTER);

	BOOL bFreeze = FALSE;

	EMANI_MAINTYPE emMType;
	EMANI_SUBTYPE emSType;

	switch ( m_Action )
	{
	case GLAT_IDLE:
		{
			m_fIdleTime += fElapsedTime;
			//override test
			//m_pSkinChar->SELECTANI ( AN_FLY, EMANI_SUBTYPE( 0 ) );break;

			if ( bPeaceZone && m_pSkinChar->GETANI ( AN_PLACID, AN_SUB_NONE ) )
			{
				emMType = AN_PLACID;
				emSType = AN_SUB_NONE;
				if ( m_bVehicle )
				{
					/*vehicle system, Juver, 2017/08/07 */
					int emType = m_sVehicle.m_emTYPE ;
					if ( emType == VEHICLE_TYPE_BOARD )
					{
						emSType = (EMANI_SUBTYPE) ( AN_SUB_HOVERBOARD );
					}
					/* 6-15-23 skateboard by ufdev */
					else if ( emType == VEHICLE_TYPE_SKATE )
					{
						emSType = (EMANI_SUBTYPE) ( AN_SUB_SKATEBOARD );
					}else{
						emMType = CHECK_VEHICLE_MAIN( m_sVehicle.m_sVehicleID );
						/*vehicle booster system, Juver, 2017/08/12 */
						emSType = CHECK_VEHICLE_SUB( bVehicleBooster? AN_ATTACK : AN_PLACID );
					}
				}
				else if ( m_bPassenger )
				{
					PLANDMANCLIENT pLand = GLGaeaClient::GetInstance().GetActiveMap();
					PGLCHARCLIENT pChar = pLand->GetChar ( GLPassengerClient::GetInstance().GetMyPassengerDriver().GetDriver() );
					if ( pChar )
					{
						int emType = pChar->m_sVehicle.m_emTYPE;
						if ( emType != VEHICLE_TYPE_BOARD || emType != VEHICLE_TYPE_SKATE )
						{
							emMType = CHECK_VEHICLE_MAIN( pChar->m_sVehicle.m_sVehicleID );
							emSType = CHECK_VEHICLE_SUB( AN_PLACID , m_bPassenger );
						}
					}
				}
				else  emSType = AN_SUB_NONE;
			}
			else
			{
				BOOL bPANT(FALSE); // �涱�Ÿ�.

				if ( m_pSkinChar->GETANI ( AN_GUARD_L, m_emANISUBTYPE ) )
				{
					bPANT = bLowSP || m_bSTATE_PANT;
					for ( int i=0; i<EMBLOW_MULTI; ++i )
					{
						if ( m_sSTATEBLOWS[i].emBLOW == EMBLOW_STUN || m_sSTATEBLOWS[i].emBLOW == EMBLOW_MAD )		bPANT = TRUE;
					}
				}

				if ( bPANT )
				{
					emMType = AN_GUARD_L;
					emSType = m_emANISUBTYPE;
				}
				else
				{
					emMType = AN_GUARD_N;
					emSType = m_emANISUBTYPE;
				}
			}

			// BMX must retain its seated pose in both peace and combat zones.
			if ( m_bVehicle && m_sVehicle.m_emTYPE == VEHICLE_TYPE_BMX )
				CHECK_BMX_ANIMATION( AN_PLACID, bVehicleBooster, emMType, emSType );

			m_pSkinChar->SELECTANI ( emMType, emSType );
			m_bAttackable = TRUE;

			/*ABL system, Juver, 2017/06/02 */
			for ( int i=0; i<PIECE_SIZE; ++i )
			{
				if ( m_pSkinChar->m_pAttBone[i] )	
					m_pSkinChar->m_pAttBone[i]->SELECTANI( AN_ABL_STAY, AN_SUB_NONE );
			}

			/*vehicle system, Juver, 2017/08/07 */
			/*vehicle booster system, Juver, 2017/08/12 */
			if ( m_pSkinChar->m_pVehicle )	
			{
				m_pSkinChar->m_pVehicle->SELECTANI( bVehicleBooster? AN_VEHICLE_BOOSTER : AN_VEHICLE_STAY, AN_SUB_NONE );

				if ( bVehicleBooster && ( m_pSkinChar->ISENDANIM () || m_pSkinChar->m_pVehicle->ISENDANIM () ) )
					VehicleBoosterStateOff();
			}

			

		}break;

	case GLAT_MOVE:
		{
			//override test
			//m_pSkinChar->SELECTANI ( AN_FLY, EMANI_SUBTYPE( 1 ) );break;

			emMType = IsSTATE(EM_ACT_RUN) ? AN_RUN : AN_WALK;
			emSType = bPeaceZone ? AN_SUB_NONE : m_emANISUBTYPE;
			if ( m_bVehicle )
			{
				/*vehicle system, Juver, 2017/08/07 */
				int emType = m_sVehicle.m_emTYPE;
				if ( emType == VEHICLE_TYPE_BOARD )
				{
					emSType = (EMANI_SUBTYPE) ( AN_SUB_HOVERBOARD );
				}
				/* 6-15-23 skateboard by ufdev */
				else if ( emType == VEHICLE_TYPE_SKATE )
				{
					emSType = (EMANI_SUBTYPE) ( AN_SUB_SKATEBOARD );
				}else{
					emMType = CHECK_VEHICLE_MAIN( m_sVehicle.m_sVehicleID );
					/*vehicle booster system, Juver, 2017/08/12 */
					emSType = CHECK_VEHICLE_SUB( bVehicleBooster? AN_ATTACK : IsSTATE(EM_ACT_RUN) ? AN_RUN : AN_WALK );
				}
			}
			else if ( m_bPassenger )
			{
				PGLCHARCLIENT pChar = pLand->GetChar ( GLPassengerClient::GetInstance().GetMyPassengerDriver().GetDriver() );
				if ( pChar )
				{
					int emType = pChar->m_sVehicle.m_emTYPE;
					if ( emType != VEHICLE_TYPE_BOARD || emType != VEHICLE_TYPE_SKATE )
					{
						emMType = CHECK_VEHICLE_MAIN( pChar->m_sVehicle.m_sVehicleID );
						emSType = CHECK_VEHICLE_SUB( AN_SHOCK , m_bPassenger );
					}
				}
			}
			if ( m_bVehicle && m_sVehicle.m_emTYPE == VEHICLE_TYPE_BMX )
				CHECK_BMX_ANIMATION( IsSTATE(EM_ACT_RUN) ? AN_RUN : AN_WALK, bVehicleBooster, emMType, emSType );

			m_pSkinChar->SELECTANI ( emMType, emSType );

			/*ABL system, Juver, 2017/06/02 */
			for ( int i=0; i<PIECE_SIZE; ++i )
			{
				if ( m_pSkinChar->m_pAttBone[i] )	
					m_pSkinChar->m_pAttBone[i]->SELECTANI( AN_ABL_STAY, AN_SUB_NONE );
			}

			/*vehicle system, Juver, 2017/08/07 */
			/*vehicle booster system, Juver, 2017/08/12 */
			if ( m_pSkinChar->m_pVehicle )	
			{
				m_pSkinChar->m_pVehicle->SELECTANI( bVehicleBooster? AN_VEHICLE_BOOSTER : IsSTATE(EM_ACT_RUN) ? AN_VEHICLE_RUN : AN_VEHICLE_WALK, AN_SUB_NONE );

				if ( bVehicleBooster && ( m_pSkinChar->ISENDANIM () || m_pSkinChar->m_pVehicle->ISENDANIM () ) )
					VehicleBoosterStateOff();
			}
		}break;

	case GLAT_ATTACK:
		{
			EMSLOT emRHand = GetCurRHand();
			EMSLOT emLHand = GetCurLHand();

			EMANI_SUBTYPE emANISUBTYPE = CHECK_ATTACK_ANISUB ( m_pITEMS[emRHand], m_pITEMS[emLHand] );
			m_pSkinChar->SELECTANI ( AN_ATTACK, emANISUBTYPE, NULL, m_dwANISUBSELECT );
			if ( m_pSkinChar->ISENDANIM () || m_bVehicle )
			{
				TurnAction ( GLAT_IDLE );

				/*ABL system, Juver, 2017/06/02 */
				for ( int i=0; i<PIECE_SIZE; ++i )
				{
					if ( m_pSkinChar->m_pAttBone[i] )	
						m_pSkinChar->m_pAttBone[i]->SELECTANI( AN_ABL_STAY, AN_SUB_NONE );
				}
			}
		}
		break;

	case GLAT_SKILL:
		{
			m_pSkinChar->SELECTSKILLANI ( GLCHARLOGIC::m_emANIMAINSKILL, GLCHARLOGIC::m_emANISUBSKILL );

			PSANIMCONTAINER pANIMCON = m_pSkinChar->GETCURANIM();
			if ( ( !(pANIMCON->m_dwFlag&ACF_LOOP) && m_pSkinChar->ISENDANIM () ) || m_bVehicle)
			{
				TurnAction ( GLAT_IDLE );
//				m_pSkinChar->m_bResetSkillAni = TRUE;

				/*ABL system, Juver, 2017/06/02 */
				for ( int i=0; i<PIECE_SIZE; ++i )
				{
					if ( m_pSkinChar->m_pAttBone[i] )	
						m_pSkinChar->m_pAttBone[i]->SELECTANI( AN_ABL_STAY, AN_SUB_NONE );
				}
			}	
		}
		break;

	case GLAT_TALK:
		{
			BOOL bOK = m_pSkinChar->SELECTANI ( AN_GESTURE, EMANI_SUBTYPE(m_dwANISUBGESTURE) );
			if ( !bOK )
			{
				TurnAction ( GLAT_IDLE );
				break;
			}

			PSANIMCONTAINER pANIMCON = m_pSkinChar->GETCURANIM();
			if ( !(pANIMCON->m_dwFlag&ACF_LOOP) && m_pSkinChar->ISENDANIM () )
			{
				TurnAction ( GLAT_IDLE );
			}
		}
		break;

	case GLAT_SHOCK:
		{
			emMType = AN_SHOCK;	
			emSType = m_emANISUBTYPE;

			if ( m_bVehicle )
			{
				/*vehicle system, Juver, 2017/08/07 */
				int emType = m_sVehicle.m_emTYPE;
				if ( emType == VEHICLE_TYPE_BOARD )
				{
					emSType = (EMANI_SUBTYPE) ( AN_SUB_HOVERBOARD );
				}
				/* 6-15-23 skateboard by ufdev */
				else if ( emType == VEHICLE_TYPE_SKATE )
				{
					emSType = (EMANI_SUBTYPE) ( AN_SUB_SKATEBOARD );
				}else{
					emMType = CHECK_VEHICLE_MAIN( m_sVehicle.m_sVehicleID );
					emSType = CHECK_VEHICLE_SUB( AN_SHOCK );
				}
			}
			else if ( m_bPassenger )
			{
				PGLCHARCLIENT pChar = pLand->GetChar ( GLPassengerClient::GetInstance().GetMyPassengerDriver().GetDriver() );
				if ( pChar )
				{
					int emType = pChar->m_sVehicle.m_emTYPE;
					if ( emType != VEHICLE_TYPE_BOARD || emType != VEHICLE_TYPE_SKATE )
					{
						emMType = CHECK_VEHICLE_MAIN( pChar->m_sVehicle.m_sVehicleID );
						emSType = CHECK_VEHICLE_SUB( AN_SHOCK , m_bPassenger );
					}
				}
			}

			if ( m_bVehicle && m_sVehicle.m_emTYPE == VEHICLE_TYPE_BMX )
				CHECK_BMX_ANIMATION( AN_SHOCK, false, emMType, emSType );

			m_pSkinChar->SELECTANI ( emMType, emSType );

			if ( m_pSkinChar->ISENDANIM () )	TurnAction ( GLAT_IDLE );

			/*vehicle system, Juver, 2017/08/07 */
			if ( m_pSkinChar->m_pVehicle )	
				m_pSkinChar->m_pVehicle->SELECTANI( AN_VEHICLE_SHOCK, AN_SUB_NONE );

		}break;
		
	case GLAT_PUSHPULL:
		m_pSkinChar->SELECTANI ( AN_SHOCK, GLCHARLOGIC::m_emANISUBTYPE );
		break;

		/*dash skill logic, Juver, 2017/06/17 */
	case GLAT_SKILLDASH:
		{
			if ( m_wActionAnim != AN_SUB_00_SIZE )
				m_pSkinChar->SELECTANI ( AN_SPEC, (EMANI_SUBTYPE)m_wActionAnim );
		}break;

	case GLAT_FALLING:
		{
			emMType = AN_DIE;
			emSType = AN_SUB_NONE;

			if ( m_bVehicle )
			{
				/*vehicle system, Juver, 2017/08/07 */
				int emType = m_sVehicle.m_emTYPE;
				if ( emType == VEHICLE_TYPE_BOARD )
				{
					emSType = (EMANI_SUBTYPE) ( AN_SUB_HOVERBOARD );
				}
				/* 6-15-23 skateboard by ufdev */
				else if ( emType == VEHICLE_TYPE_SKATE )
				{
					emSType = (EMANI_SUBTYPE) ( AN_SUB_SKATEBOARD );
				}else{
					emMType = CHECK_VEHICLE_MAIN( m_sVehicle.m_sVehicleID );
					emSType = CHECK_VEHICLE_SUB( AN_DIE );
				}
			}
			else if ( m_bPassenger )
			{
				PGLCHARCLIENT pChar = pLand->GetChar ( GLPassengerClient::GetInstance().GetMyPassengerDriver().GetDriver() );
				if ( pChar )
				{
					int emType = pChar->m_sVehicle.m_emTYPE;
					if ( emType != VEHICLE_TYPE_BOARD || emType != VEHICLE_TYPE_SKATE )
					{
						emMType = CHECK_VEHICLE_MAIN( pChar->m_sVehicle.m_sVehicleID );
						emSType = CHECK_VEHICLE_SUB( AN_SHOCK , m_bPassenger );
					}
				}
			}

			/*ABL system, Juver, 2017/06/02 */
			for ( int i=0; i<PIECE_SIZE; ++i )
			{
				if ( m_pSkinChar->m_pAttBone[i] )	
					m_pSkinChar->m_pAttBone[i]->SELECTANI( AN_ABL_FREE, AN_SUB_NONE );
			}

			/*vehicle system, Juver, 2017/08/07 */
			if ( m_pSkinChar->m_pVehicle )	
				m_pSkinChar->m_pVehicle->SELECTANI( AN_VEHICLE_DOWN, AN_SUB_NONE, EMANI_ENDFREEZE );

			if ( m_bVehicle && m_sVehicle.m_emTYPE == VEHICLE_TYPE_BMX )
				CHECK_BMX_ANIMATION( AN_DIE, false, emMType, emSType );

			m_pSkinChar->SELECTANI ( emMType, emSType, EMANI_ENDFREEZE );

			if ( m_pSkinChar->ISENDANIM () )
			{
				TurnAction ( GLAT_DIE );
			}
		}break;

	case GLAT_DIE:
		{
			bFreeze = TRUE;

			if ( m_bVehicle && m_sVehicle.m_emTYPE == VEHICLE_TYPE_BMX )
			{
				CHECK_BMX_ANIMATION( AN_DIE, false, emMType, emSType );
				m_pSkinChar->SELECTANI( emMType, emSType, EMANI_ENDFREEZE );
			}

			/*ABL system, Juver, 2017/06/02 */
			for ( int i=0; i<PIECE_SIZE; ++i )
			{
				if ( m_pSkinChar->m_pAttBone[i] )
					m_pSkinChar->m_pAttBone[i]->SELECTANI( AN_ABL_FREE, AN_SUB_NONE );
			}

			/*vehicle system, Juver, 2017/08/07 */
			if ( m_pSkinChar->m_pVehicle )	
			{
				m_pSkinChar->m_pVehicle->SELECTANI( AN_VEHICLE_DOWN, AN_SUB_NONE, EMANI_ENDFREEZE );
				m_pSkinChar->m_pVehicle->TOENDTIME();
			}


			m_pSkinChar->TOENDTIME();
		}break;

	case GLAT_CONFT_END:
		{
			EMANI_MAINTYPE emMTYPE(AN_CONFT_LOSS);
			if ( IsSTATE(EM_ACT_CONFT_WIN) )	emMTYPE = AN_CONFT_WIN;

			m_pSkinChar->SELECTANI ( emMTYPE, AN_SUB_NONE );
			if ( m_pSkinChar->ISENDANIM () )	TurnAction ( GLAT_IDLE );
		}
		break;

	case GLAT_GATHERING:
		{
			BOOL bOK = m_pSkinChar->SELECTANI ( AN_GATHERING, EMANI_SUBTYPE(m_dwANISUBGESTURE) );
			if ( !bOK )
			{
				TurnAction ( GLAT_IDLE );
				break;
			}

			PSANIMCONTAINER pANIMCON = m_pSkinChar->GETCURANIM();
			if ( !(pANIMCON->m_dwFlag&ACF_LOOP) && m_pSkinChar->ISENDANIM () )
			{
				TurnAction ( GLAT_IDLE );
			}
		}
		break;
	};

	//	Note : ��Ų ������Ʈ.
	//
	m_pSkinChar->SetPosition ( m_vPos );

	BOOL bContinue = IsACTION(GLAT_ATTACK) || IsACTION(GLAT_SKILL);

	//	Note : ���� �̻� ���� ��� �ӵ��� �����Ѵ�.
	//
	float fSkinAniElap = fElapsedTime;
	switch ( m_Action )
	{
	case GLAT_MOVE:
		fSkinAniElap *= ( GLCHARLOGIC::GETMOVE_ITEM() + GLCHARLOGIC::GETMOVEVELO() );
		break;

	case GLAT_ATTACK:
		fSkinAniElap *= GLCHARLOGIC::GETATTVELO();
		fSkinAniElap += GLCHARLOGIC::GETATT_ITEM(); // ����ġ
		break;
	case GLAT_SKILL:
		fSkinAniElap = GLSkillTiming::Advance(fElapsedTime, GLCHARLOGIC::GETATTVELO(), GLCHARLOGIC::GETATT_ITEM());
		break;
	};

	if ( !IsSTATE(EM_REQ_VISIBLENONE) )	m_pSkinChar->FrameMove ( fTime, fSkinAniElap, bContinue, bFreeze, !bPeaceZone );
	
	//	Note : �� ���� �����϶� ǥ�� �ȵǾ� �ϴ� ������(�ܰ�,��ô) ���� �˻��� ���� ����.
	//
	if ( bPeaceZone )
	{
		EMSLOT emRHand = GetCurRHand();
		EMSLOT emLHand = GetCurLHand();

		SITEM *pItemR = GET_SLOT_ITEMDATA ( emRHand );
		SITEM *pItemL = GET_SLOT_ITEMDATA ( emLHand );

		if ( pItemR )
		{
			BOOL bRend = !( pItemR->sSuitOp.emAttack==ITEMATT_DAGGER || pItemR->sSuitOp.emAttack==ITEMATT_THROW );
			m_pSkinChar->SetPartRend ( PIECE_RHAND, bRend );
		}
		if ( pItemL )
		{
			BOOL bRend = !( pItemL->sSuitOp.emAttack==ITEMATT_DAGGER || pItemL->sSuitOp.emAttack==ITEMATT_THROW );
			m_pSkinChar->SetPartRend ( PIECE_LHAND, bRend );
		}
	}
	else
	{
		m_pSkinChar->SetPartRend ( PIECE_RHAND, TRUE );
		m_pSkinChar->SetPartRend ( PIECE_LHAND, TRUE );
	}

	return S_OK;
}

// *****************************************************
// Desc: ����Ʈ ����
// *****************************************************
DWORD GLCharacter::DetectGate ()
{
	if ( IsSTATE(EM_REQ_GATEOUT) )		return UINT_MAX;

	PLANDMANCLIENT pLandMClient = GLGaeaClient::GetInstance().GetActiveMap();
	if ( !pLandMClient )								return UINT_MAX;

	DxLandGateMan *pLandGateMan = &pLandMClient->GetLandGateMan();
	if ( !pLandGateMan )								return UINT_MAX;
		
	if ( pLandMClient->m_fAge<3.0f )					return UINT_MAX;

	PDXLANDGATE pLandGate = pLandGateMan->DetectGate ( GetPosition() );
	if ( !pLandGate )									return UINT_MAX;
		
	if ( pLandGate->GetFlags()&DxLandGate::GATE_OUT )	return pLandGate->GetGateID();

	return UINT_MAX;
}

// *****************************************************
// Desc: ����Ʈ�� �̸� ����
// *****************************************************
/*multi-gate system*/
void GLCharacter::DetectGateToMapName ( std::vector<std::string> &vecString )
{
	vecString.clear();

	if ( IsSTATE(EM_REQ_GATEOUT) )						return;

	PLANDMANCLIENT pLandMClient = GLGaeaClient::GetInstance().GetActiveMap();
	if ( !pLandMClient )								return;

	DxLandGateMan *pLandGateMan = &pLandMClient->GetLandGateMan();
	if ( !pLandGateMan )								return;
		
	if ( pLandMClient->m_fAge<3.0f )					return;

	PDXLANDGATE pLandGate = pLandGateMan->DetectGate ( GetPosition() );
	if ( !pLandGate )									return;

	if ( pLandGate->GetFlags()&DxLandGate::GATE_OUT )
	{
		/*multi-gate system*/
		if ( pLandGate->GetNewSystem() )
		{
			for ( DWORD i = 0; i<pLandGate->GetToMapNum(); ++i )
			{
				SNATIVEID sToMapID = pLandGate->GetToMapID(i);
				SMAPNODE *pMapNode = GLGaeaClient::GetInstance().FindMapNode ( sToMapID );
				if ( pMapNode )
				{
					std::string strNameKEY = pLandGate->GetNameKEY(i);

					std::string strTEMP("");

					if ( !strNameKEY.empty() )
						strTEMP = strNameKEY;

					if ( strTEMP.empty() )
						strTEMP = pMapNode->strMapName.c_str();

					vecString.push_back( strTEMP );

				}
			}
		}
		else
		{
			SNATIVEID sToMapID = pLandGate->GetToMapID( DxLandGate::DEFAULT_GATE_OUT_INDEX );
			SMAPNODE *pMapNode = GLGaeaClient::GetInstance().FindMapNode ( sToMapID );
			if ( pMapNode )
				vecString.push_back( pMapNode->strMapName );
		}
		
	}
}

float GLCharacter::GetMoveVelo ()
{
	float fDefaultVelo = IsSTATE(EM_ACT_RUN) ? GLCONST_CHAR::cCONSTCLASS[m_CHARINDEX].fRUNVELO : GLCONST_CHAR::cCONSTCLASS[m_CHARINDEX].fWALKVELO;
	float fMoveVelo = fDefaultVelo * ( GLCHARLOGIC::GETMOVEVELO() + GLCHARLOGIC::GETMOVE_ITEM() );
	return fMoveVelo;
}

void GLCharacter::VietnamCalculate()
{
	const int nMax1 = 180;
	const int nMax2 = 300;
	/*const int nMax1 = 30;
	const int nMax2 = 50;*/
	CInnerInterface::GetInstance().SET_VNGAINTYPE_GAUGE( 0, nMax2 );
   	if( m_sVietnamSystem.loginTime == 0 ) return;
	if( m_dwVietnamGainType == GAINTYPE_EMPTY ) 
	{
		CInnerInterface::GetInstance().SET_VNGAINTYPE_GAUGE( nMax2, nMax2 );
		return;
	}

	CTimeSpan gameTime( 0, (int)m_sVietnamSystem.gameTime / 60, (int)m_sVietnamSystem.gameTime % 60, 0 );


	CTime loginTime   = m_sVietnamSystem.loginTime;
	CTime crtTime     = GLGaeaClient::GetInstance().GetCurrentTime();
	CTimeSpan crtGameSpan;
	crtGameSpan			  = gameTime + ( crtTime - loginTime );

	int totalMinute  = (int)crtGameSpan.GetTotalMinutes();
	int totalSecond  = (int)crtGameSpan.GetTotalSeconds();

	CDebugSet::ToView ( 1, "Vietnam total Time M %d S %d", totalMinute, totalSecond );
	CDebugSet::ToView ( 2, "GameTime H %d M %d S %d Value %d", gameTime.GetTotalHours(), gameTime.GetTotalMinutes(), gameTime.GetTotalSeconds(),
						m_sVietnamSystem.gameTime );
	CDebugSet::ToView ( 3, "CrtTime Year %d Mon %d D %d H %d M %d S %d LoginTime Year %d Mon %d D %d H %d M %d S %d", 
							crtTime.GetYear(), crtTime.GetMonth(), crtTime.GetDay(), crtTime.GetHour(), crtTime.GetMinute(), crtTime.GetSecond(), 
							loginTime.GetYear(), loginTime.GetMonth(), loginTime.GetDay(), loginTime.GetHour(), loginTime.GetMinute(), loginTime.GetSecond() );


	if( m_dwVietnamGainType == GAINTYPE_MAX )
	{
		if( totalMinute > nMax1 )
			totalMinute = nMax1;
	}else if( m_dwVietnamGainType == GAINTYPE_HALF )
	{
		if( totalMinute < nMax1 )
			totalMinute = nMax1;
		if( totalMinute > nMax2 )
			totalMinute = nMax2;
	}

	if( totalMinute < 0 )  totalMinute = 0;
	
	CInnerInterface::GetInstance().SET_VNGAINTYPE_GAUGE( totalMinute, nMax2 );
	
	
	//	m_sVietnamSystem.currentGameTime = totalHours;
	//	m_sVietnamSystem.currentGameTime = totalMinutes;
	// �׽�Ʈ�� �ʷ� ����..
}

void GLCharacter::EventCalculate()
{
	if( m_bEventStart == FALSE )
	{
//		CDebugSet::ToView ( 1, "Event Start FALSE" );	
		return;
	}
	if( m_bEventApply == FALSE )
	{
//		CDebugSet::ToView ( 1, "Event Apply FALSE" );	
		return;
	}

	CTime crtTime   = GLGaeaClient::GetInstance().GetCurrentTime();
	CTime startTime = m_tLoginTime;
	CTimeSpan crtGameSpan;
	crtGameSpan					 = ( crtTime - startTime );

	if( m_bEventBuster == FALSE )
	{
		m_RemainEventTime  = m_EventStartTime - (int)crtGameSpan.GetTotalSeconds();
		m_RemainBusterTime = m_EventBusterTime;

		if( crtGameSpan.GetTotalSeconds() >= m_EventStartTime )
		{
//			m_bEventBuster = TRUE;	
			m_RemainEventTime = 0;
		}
	}

	if( m_bEventBuster == TRUE )
	{
		m_RemainEventTime  = 0;
		m_RemainBusterTime = (m_EventStartTime + m_EventBusterTime) - (int)crtGameSpan.GetTotalSeconds();
		if( m_RemainBusterTime > m_EventBusterTime )
			m_RemainBusterTime = m_EventBusterTime;

		if( crtGameSpan.GetTotalSeconds() >= m_EventStartTime + m_EventBusterTime )
		{
//			m_bEventBuster = FALSE;
//			m_tLoginTime   = crtTime.GetTime();

			m_RemainEventTime  = m_EventStartTime;
			m_RemainBusterTime = m_EventBusterTime;
		}
	}

	

	
	/*CDebugSet::ToView ( 1, "gameSpan: %d ;; bEventBuster: %d ;; startTime: %d ;; busterTime: %d", 
					    (int)crtGameSpan.GetTotalSeconds(), m_bEventBuster, m_EventStartTime, m_EventBusterTime );

	CDebugSet::ToView ( 2, "RemainEventTime: %d RemainBusterTime: %d", m_RemainEventTime, m_RemainBusterTime );*/

	
}

void GLCharacter::UpdateSpecialSkill()
{
	// ���� ��ų üũ
	if( m_dwTransfromSkill != SNATIVEID::ID_NULL )
	{
		if( m_sSKILLFACT[m_dwTransfromSkill].IsSpecialSkill( SKILL::EMSSTYPE_TRANSFORM ) )
		{
			// �������� ����̸� ��������
			STARGETID sTargetID(CROW_PC,m_dwGaeaID,m_vPos);
			if( IsACTION( GLAT_FALLING ) )
			{
				FACTEFF::DeleteSkillFactEffect ( STARGETID(CROW_PC,m_dwGaeaID,m_vPos), m_pSkinChar, m_sSKILLFACT[m_dwTransfromSkill].sNATIVEID );
			}

			if( m_sSKILLFACT[m_dwTransfromSkill].sNATIVEID != NATIVEID_NULL() ) 
			{			
				PGLSKILL pSkill = GLSkillMan::GetInstance().GetData ( m_sSKILLFACT[m_dwTransfromSkill].sNATIVEID.wMainID, m_sSKILLFACT[m_dwTransfromSkill].sNATIVEID.wSubID );
				if( pSkill && pSkill->m_sSPECIAL_SKILL.emSSTYPE == SKILL::EMSSTYPE_TRANSFORM )
				{
					if( pSkill->m_sSPECIAL_SKILL.strEffectName.size() != 0 )
					{
						if( m_sSKILLFACT[m_dwTransfromSkill].fAGE <= pSkill->m_sSPECIAL_SKILL.dwRemainSecond && 
							!m_sSKILLFACT[m_dwTransfromSkill].bRanderSpecialEffect )
						{
							D3DXMATRIX matTrans;							
							D3DXMatrixTranslation ( &matTrans, m_vPos.x, m_vPos.y, m_vPos.z );
							DxEffGroupPlayer::GetInstance().NewEffGroup ( pSkill->m_sSPECIAL_SKILL.strEffectName.c_str(), matTrans, &sTargetID );
							m_sSKILLFACT[m_dwTransfromSkill].bRanderSpecialEffect = TRUE;
						}
					}
				}
			}else{
				DISABLESKEFF(m_dwTransfromSkill);
				UpdateSuit(TRUE);				
				m_dwTransfromSkill = SNATIVEID::ID_NULL;
			}

			
		}else{
			DISABLESKEFF(m_dwTransfromSkill);
			UpdateSuit(TRUE);
			m_dwTransfromSkill = SNATIVEID::ID_NULL;
		}
	}
}

void GLCharacter::SET_RECORD_CHAT()
{
	if( m_bRecordChat ) return;
	m_bRecordChat = TRUE;
	m_strRecordChat		= CInnerInterface::GetInstance().GET_RECORD_CHAT();
	m_recordStartTime	= GLGaeaClient::GetInstance().GetCurrentTime();

	CInnerInterface::GetInstance().PrintMsgText ( NS_UITEXTCOLOR::DISABLE, ID2GAMEINTEXT("RECORD_CHAT_START") );
}

void GLCharacter::UPDATE_RECORD_CHAT( bool bCloseClient /* = FALSE */ )
{
	if( !m_bRecordChat ) return;
	CTime curTime = GLGaeaClient::GetInstance().GetCurrentTime();
	CTimeSpan timeSpan = curTime - m_recordStartTime;
	if( timeSpan.GetMinutes() >= 2 || bCloseClient ) 
	{
		m_strRecordChat += CInnerInterface::GetInstance().GET_RECORD_CHAT();

		{
			TCHAR szPROFILE[MAX_PATH] = {0};
			TCHAR szFullPathFileName[MAX_PATH] = {0};
			SHGetSpecialFolderPath( NULL, szPROFILE, CSIDL_PERSONAL, FALSE );

			StringCchCopy( szFullPathFileName, MAX_PATH, szPROFILE );
			StringCchCat( szFullPathFileName, MAX_PATH, SUBPATH::SAVE_ROOT );
			CreateDirectory( szFullPathFileName, NULL );

			CHAR  szFileName[MAX_PATH] = {0};
			sprintf( szFileName, "chat_[%d%d%d%d%d].txt", curTime.GetYear(), curTime.GetMonth(), curTime.GetDay(), 
													      curTime.GetHour(), curTime.GetMinute() );

			StringCchCat ( szFullPathFileName, MAX_PATH, szFileName );

			m_bRecordChat   = FALSE;

			CFile file;
			if ( ! file.Open( _T(szFullPathFileName), CFile::modeCreate|CFile::modeWrite|CFile::typeBinary ) )// ���� ����
			{

				CDebugSet::ToListView ( "RECORD_CHAT_FAILED" );
				return;
			}

			CString strSaveChat;			
			for( int i = 0; i < m_strRecordChat.GetLength(); i++ )
			{
				char szTempChar = m_strRecordChat.GetAt(i) ^ 0x2139;
				strSaveChat += szTempChar;
			}

			int nLength = strSaveChat.GetLength();
			file.Write(&nLength, sizeof(int));
			file.Write(strSaveChat.GetString(), nLength);
			file.Close();


			m_strRecordChat = "";
		}

		if( !bCloseClient )
		{
			CInnerInterface::GetInstance().PrintMsgText ( NS_UITEXTCOLOR::DISABLE, ID2GAMEINTEXT("RECORD_CHAT_END") );
		}

	}
}

void GLCharacter::UpdateLandEffect()
{
	PLANDMANCLIENT pLand = GLGaeaClient::GetInstance().GetActiveMap();
	if( !pLand ) return;

	SLEVEL_ETC_FUNC *pLevelEtcFunc = pLand->GetLevelEtcFunc();
	if( !pLevelEtcFunc ) return;
	if( !pLevelEtcFunc->m_bUseFunction[EMETCFUNC_LANDEFFECT] ) return;

	// ��� ������ ����ؾ��� ����� ó��
	for( int i = 0; i < EMLANDEFFECT_MULTI; i++ )
	{
		SLANDEFFECT landEffect = m_sLandEffect[i];
		if( !landEffect.IsUse() ) continue;
		if( landEffect.emLandEffectType == EMLANDEFFECT_CANCEL_ALLBUFF )
		{
			if( m_dwTransfromSkill != SNATIVEID::ID_NULL )
			{
				m_dwTransfromSkill = SNATIVEID::ID_NULL;
				UpdateSuit(TRUE);
			}
			for ( int i=0; i<SKILLFACT_SIZE; ++i )
			{
				FACTEFF::DeleteSkillFactEffect ( STARGETID(CROW_PC,m_dwGaeaID,m_vPos), m_pSkinChar, m_sSKILLFACT[i].sNATIVEID );
				DISABLESKEFF(i);
			}			
			return;
		}
	}
}

HRESULT GLCharacter::FrameMove ( float fTime, float fElapsedTime )
{
	/////////////////////////////////////////////////////////////////////////////
	// LG-7 AutoSystem
	if (m_pAutoSkill.m_bActive)
	{
		BOOL bCheck = AUTOSKILL_CHECK();
		if (!bCheck)
		{
			CInnerInterface::GetInstance().GetAutoSystemWindow()->SetAutoSKILL(FALSE);
		}

		if (m_pAutoSkill.m_bFound)
		{
			PGLCROWCLIENT pCrow = GLGaeaClient::GetInstance().GetActiveMap()->GetCrow(m_pAutoSkill.m_sTargetID.dwID);
			if (!pCrow || !pCrow->IsValidBody())
			{
				m_pAutoSkill.m_sTargetID.RESET();
				m_pAutoSkill.m_bFound = FALSE;
			}
		}
	}
	/////////////////////////////////////////////////////////////////////////////

	HRESULT hr=S_OK;

	if( !m_bReqDoneVehi && m_bVehicle ){
		m_bVehicle = FALSE;
	}

	if ( IsValidBody() )
	{
		if ( GLPassengerClient::GetInstance().Valid() )
		{
			m_bPassenger = GLPassengerClient::GetInstance().IsPassenger();
			if ( m_bPassenger )
			{
				PLANDMANCLIENT pLand = GLGaeaClient::GetInstance().GetActiveMap();
				PGLCHARCLIENT pChar = pLand->GetChar ( GLPassengerClient::GetInstance().GetMyPassengerDriver().GetDriver() );
				if ( pChar )
				{
					//if ( pChar->GetPosition() != GetPosition() )
					{
					
						//////////////
						//CHAR CONTROL
						SetPosition(pChar->GetPosition());
						D3DXVECTOR3 vDirection = pChar->GetDir ();
						D3DXVec3Normalize ( &vDirection, &vDirection );
						m_vDir = vDirection;

						//////////////
						//PET CONTROL
						PGLPETCLIENT pMyPet = GLGaeaClient::GetInstance().GetPetClient ();
						SINVENITEM* pInvenItem = m_cInventory.FindItemByGenNumber ( 
						m_llPetCardGenNum, m_sPetCardNativeID, m_cPetCardGenType );
						if ( pInvenItem && pMyPet->IsVALID () )
						{
							//TEST
							//pMyPet->ReqGoto(GetPosition(),false);
							// pag di gumalaw pet balik mo to asa taas
							pMyPet->ReqGoto(GetPosition(),false);
						}
					}

					if ( pChar->GetACTION() != GLAT_FALLING && pChar->GetACTION() != GLAT_DIE )
						SetACTION ( pChar->GetACTION() );
				}
				else
				{
					GLMSG::SNET_PASSENGER_CANCEL NetMsg;
					NETSENDTOFIELD ( (NET_MSG_GENERIC*) &NetMsg );

					m_bPassenger = FALSE;
					ResetAction();
					ReSelectAnimation();
				}
			}
			else
			{
				PLANDMANCLIENT pLand = GLGaeaClient::GetInstance().GetActiveMap();
				PGLCHARCLIENT pChar = pLand->GetChar ( GLPassengerClient::GetInstance().GetMyPassengerDriver().GetPassenger() );
				if ( pChar && ( pChar->GetPosition() != GetPosition() || GetDir() != pChar->GetDir() ) )
				{
					/*D3DXVECTOR3 vDirection = GetPosition() - pChar->GetPosition();
					D3DXVec3Normalize ( &vDirection, &vDirection );*/
					pLand->ClientUpdate( GetPosition(),GetDir(),GLPassengerClient::GetInstance().GetMyPassengerDriver().GetPassenger(),m_dwGaeaID);
				}
			}
		}
		else
		{
			m_bPassenger = false;
			PLANDMANCLIENT pLand = GLGaeaClient::GetInstance().GetActiveMap();
			pLand->ClientUpdate();
		}
	}
	/*This Anti AP code is from Eduj. Boss Eli, for Effectiveness of anti AP 
	  I have added some recoding for effectiveness		*/
	// 9/13/2016 - Anti  Auto Pots System - Eduj
	// time delay when potion is use.
	/*
	if ( m_bUsePots || m_bAutoPots ) m_fTickDelay += fElapsedTime;
	// remain true
	if ( m_bUsePots ) m_bUsePots = TRUE;
	else m_bUsePots = FALSE;
	// remain true
	if ( m_bAutoPots ) m_bAutoPots = TRUE;
	else m_bAutoPots = FALSE;
	// remain true
	if ( m_bDisablePots ) m_bDisablePots = TRUE;
	else m_bDisablePots = FALSE;
	// remain true
	if ( m_bDetectOnce ) m_bDetectOnce = TRUE;
	else m_bDetectOnce = FALSE;
     // function and detection is fucking here! HAHAHA
     if ( !m_bAutoPots && !m_bDisablePots )
        {
            if ( m_bUsePots )
	          {
	             if ( m_fTickDelay > 1.0f )
	               {
				   // tickcount this is count of applying pots persecond
				   // you can change the amount if the detection is too sensitive
				   // default 25
	                 if ( m_dwTickCount >= 35 )
	                   {
		                 m_fTickDelay = 0.0f;
		                 m_bAutoPots = TRUE;
						 //ReqDetectAP ( m_bAutoPots, m_dwCharID );
	                    }else{
	                     m_dwTickCount = 0;
	                     m_fTickDelay = 0.0f;
                         m_bUsePots = FALSE;
	                    }
                    }
                }
           }
	 // autopots detected
     if ( m_bAutoPots ) 
	 {
		m_bDisablePots = TRUE;
		m_fTickDelay = 0.0f;
		m_dwTickCount = 0;

	 }
	 // disable pots. to pak ganern them all.
	 // disconnectec character after 10sec
	 if ( m_bDisablePots )
	 {
		 m_fTickDelay += fElapsedTime;
		 m_bAutoPots = FALSE;
		 m_bUsePots = FALSE;
        if ( m_fTickDelay > 10.0f )
	      {
            m_fTickDelay = 0.0f;
		    m_dwTickCount = 0;
	        m_bDisablePots = FALSE;
			m_bDetectOnce = FALSE;
			//ReqDetectAP ( m_bAutoPots, NULL );
			//CInnerInterface::GetInstance().PrintMsgText ( NS_UITEXTCOLOR::AQUA, ("You have been disconnected from the server.") );
			//DxGlobalStage::GetInstance().GetNetClient()->CloseConnect();
	       }
	 }
	 */

	UPDATE_RECORD_CHAT();

#if defined(VN_PARAM) //vietnamtest%%%
	VietnamCalculate();
#endif

#ifndef CH_PARAM_USEGAIN
	EventCalculate();
#endif


	/*ufdev gm camera - skip zoom limit while GM camera is active */
	if ( !DxViewPort::GetInstance().IsDefault() )
	{
		if ( UserPrivilegeRank(m_dwUserLvl) >= USER_GM3 ) 
		{
			DxViewPort::GetInstance().SetZoomOut( 600.0f );
		}
		else
		{
			DxViewPort::GetInstance().SetZoomOut( 350.0f );
			if ( DxViewPort::GetInstance().GetZoomOut() > 350.0f )
				DxGlobalStage::GetInstance().CloseGame();
		}
	}
	/*
	if ( UserPrivilegeRank(m_dwUserLvl) >= USER_GM3 ) DxViewPort::GetInstance().SetZoomOut( 600.0f );
	else DxViewPort::GetInstance().SetZoomOut( 350.0f );

	if ( DxViewPort::GetInstance().GetZoomOut() > 350.0f && UserPrivilegeRank(m_dwUserLvl) < USER_GM3 ) DxGlobalStage::GetInstance().CloseGame();
	*/

	// ���� ��ٸ��� �ִٸ�
	if ( IsSTATE(EM_ACT_WAITING) )
	{
		if ( ++m_dwWAIT > EMWAIT_COUNT )
		{
			m_dwWAIT = 0;
			ReSetSTATE(EM_ACT_WAITING);

			//	Note : �ʿ� �������� ������ �˷���. ( ���� ȯ�� ������ �ޱ� ���ؼ�. )
			//
			GLMSG::SNETREQ_LANDIN NetMsgLandIn;
			NETSEND ( &NetMsgLandIn );
			CDebugSet::ToListView ( "GLMSG::SNETREQ_LANDIN" );

			//	Note : ������ �غ�Ǿ����� �˸�.
			//
			GLMSG::SNETREQ_READY NetMsgReady;
			NETSEND ( &NetMsgReady );
			CDebugSet::ToListView ( "GLMSG::SNETREQ_READY" );

			//	Note : ������ ģ�� ����Ʈ ���� ��û.
			GLFriendClient::GetInstance().ReqFriendList();

			// PET
			// ���� Ȱ���߿� ���� �̵��ߴٸ� �ٽ� �ҷ��ش�.
			if ( m_bIsPetActive )
			{
				 ReqReGenPet ();
				m_bIsPetActive = FALSE;
			}

			if ( m_bIsVehicleActive ) 
			{
				if ( ReqSetVehicle( true ) == S_OK ) m_bIsVehicleActive = FALSE;
			}

			// Ż�� �����ϰ� �ִٸ� ���� ��û 
			if ( m_PutOnItems[SLOT_VEHICLE].sNativeID != NATIVEID_NULL()  )
			{
				ReqVehicleUpdate();
			}

			// �κ��� �����ϰ� �ִ� Ż�� ���� ��û
			if ( !m_bRecivedVehicleItemInfo ) 
			{
				ReqVehicleInvenUpdate();
				m_bRecivedVehicleItemInfo = true;
			}

			// ����ִ� ��ī�� ���� ��û
			if ( !m_bRecievedPetCardInfo )
			{
				// PET
				// ����ִ� ��ī���� ������ ��û�Ѵ�.
				ReqPetCardInfo ();

#if defined KRT_PARAM || defined _RELEASED
				// PET
				// ��ȿ����� ����� ��ī���� ������ ��û
				ReqPetReviveInfo ();
#endif
				m_bRecievedPetCardInfo = true;
			}


		}
	}

	//	Note : ������� ���� ���ŵǴ� �͵�.
	//
	if ( IsValidBody() )
	{
		//bool bCHECK = CheckPASSIVITY ( fElapsedTime );
		//if ( bCHECK )
		//{
		//	//	Note : ������ ���� üũ �ڽ� ���.
		//	CInnerInterface::GetInstance().SetBlockProgramAlarm ( true );
		//}

		//if ( IsBlockPASSIVITY() && !DxGlobalStage::GetInstance().GetBlockDetectState() )
		//{
		//	DxGlobalStage::GetInstance().SetDetectedReport ();

		//	GLMSG::SNET_BLOCK_DETECTED	NetMsg;
		//	NetMsg.dwDETECTED = UINT_MAX;
		//	NetMsg.dwCHARID = m_dwCharID;
		//	NETSEND ( &NetMsg );

		//	DxGlobalStage::GetInstance().CloseGame();
		//}

		m_cQuestPlay.FrameMove ( fTime, fElapsedTime );

		//	Note : �÷��̾� ���� ó��.
		//
		if ( !IsCtrlBlockBody() )
		{
			PlayerUpdate ( fTime, fElapsedTime );

			//	Note : �������� �˻��� ����.
			//		PlayerUpdate() �ȿ����� �������̽� �켱 ���� ������ ó�� �Ҽ� ����.
			//
			if ( m_sREACTION.ISVALID() )
			{
				ReservedAction ( fTime );
			}
		}

		/*dmk14 auto pots*/
		if( m_bRunAutoPots  ) RunAutoPots( fTime, fElapsedTime );
		/*dmk14 auto pilot*/
		if( m_bRunBot )
		{
			if ( m_bBotPremiumMode && !GetPremiumBotTimeRemaining() )
			{
				m_BotSystem.m_Follow.m_bActive = FALSE;
				m_BotSystem.m_Macro.m_bActive = FALSE;
				m_BotSystem.m_Skill.m_bActive = FALSE;
				ReqStopBotSystem();
			}
			if ( !m_bBotPremiumMode && m_fBotTimeRemaining > 0.0f )
			{
				m_fBotTimeRemaining -= fElapsedTime;
				if ( m_fBotTimeRemaining <= 0.0f )
				{
					m_fBotTimeRemaining = 0.0f;
					ReqStopBotSystem();
				}
			}
			/*ufdev new bot system2026*/
			for ( int i = 0; i < BOT_QBOX_TYPE_MAX; ++i )
			{
				if ( m_BotSystem.m_Box.m_fBlockTimer[i] > 0.0f )
					m_BotSystem.m_Box.m_fBlockTimer[i] -= fElapsedTime;
			}
			if ( m_bRunBot ) FrameMoveBot( fTime, fElapsedTime );

			/*ufdev new bot system2026 - ensure camera/zoom stay enabled after bot tick */
			DxViewPort::GetInstance().SetHandling( true );
			DxViewPort::GetInstance().SetKeyboard( !DXInputString::GetInstance().IsOn() );
		}
		//	Note : ü�� ���� ����.
		//
		float fCONFT_POINT_RATE(1.0f);
		if ( m_sCONFTING.IsCONFRONTING() )		fCONFT_POINT_RATE = m_sCONFTING.sOption.fHP_RATE;

		// ���� ȿ�� ������Ʈ
		UpdateLandEffect();
		GLCHARLOGIC::UPDATE_DATA ( fTime, fElapsedTime, TRUE, fCONFT_POINT_RATE );

		if ( m_bCLUB_CERTIFY )
		{
			m_fCLUB_CERTIFY_TIMER += fElapsedTime;

			float fRER = m_fCLUB_CERTIFY_TIMER / GLCONST_CHAR::fCDCERTIFY_TIME;
			if ( fRER > 1.0f )	fRER = 1.0f;

			CInnerInterface::GetInstance().SET_CONFT_CONFIRM_PERCENT ( fRER );
		}

		/* dmk14 disable i dont need this 
		//hpcheck

		if ( m_wLastHPCheck == 0 )
			m_wLastHPCheck = m_sHP.wNow;
		//DWORD wPotsCount = RANPARAM::dwPotsCount;
		if( RANPARAM::dwPotsCount >= 13 )
		{
			GLMSG::SNETPC_REQ_SUICIDE_CMD NetMsgSuicideCmd;
			NetMsgSuicideCmd.bAutoPots = true;
			NETSENDTOFIELD ( &NetMsgSuicideCmd );
			RANPARAM::dwPotsCount = 0;
		}

		//if( wPotsCount == 102 ) DxGlobalStage::GetInstance().GetNetClient()->CloseConnect();

		
		m_fHPCheckTimer += fElapsedTime;
		if ( m_fHPCheckTimer >= 2.0f )
		{
			RANPARAM::dwPotsCount = 0;

			if ( m_sHP.wNow == m_wLastHPCheck && 
				m_sHP.wNow != m_sHP.wMax && 
				m_sHP.wNow != 0 && GLGaeaClient::GetInstance().GetActiveMap()->GetMapID().wMainID != 45 )
				m_wLastHPCounter++;
			else
				m_wLastHPCounter = 0;

			m_fHPCheckTimer = 0.0f;
			m_wLastHPCheck = m_sHP.wNow;

			if( !GetConfting().IsCONFRONTING() && !IsDie() && !m_bVehicle && IsValidBody())
			{
				GLMSG::SNETPC_HP_CHECK NetMsg;
				NetMsg.m_sClientHP = m_sHP;
				NetMsg.m_wClientLevel = m_wLevel;
				NetMsg.m_wLastHPCounter = m_wLastHPCounter;
				NETSENDTOFIELD ( &NetMsg );
			}

		}

		//CDebugSet::ToView ( 15, "%d~%d~%2.2f", m_wLastHPCounter, m_wLastHPCheck, m_fHPCheckTimer );

		if ( m_wLastHPCounter >= 3 && m_wLevel >= 300 )
			DxGlobalStage::GetInstance().GetNetClient()->CloseConnect();

		//CDebugSet::ToView(17,"PotsCounter: %d", RANPARAM::dwPotsCount);

		if( RANPARAM::dwPotsCount >= m_dwWAIT ) m_dwWAIT = RANPARAM::dwPotsCount;

		//CDebugSet::ToView(18,"Highest PotsCount: %d", m_dwWAIT);
		*/

	}

	UpdateTargetEffect();

	/*pvp capture the flag, Juver, 2018/02/08 */
	CaptureTheFlagLocatorUpdate();

	/*game stats, Juver, 2017/06/21 */
	m_fPacketInterValTimer += fElapsedTime;
	if( m_fPacketInterValTimer >= PING_PACKET_INTERVAL )
	{
		GLMSG::SNETPC_PING_PACKET netMsgPing;

		//send to agent
		NETSEND( &netMsgPing ); 

		//send to field
		NETSENDTOFIELD( &netMsgPing ); 

		m_fPacketInterValTimer = 0.0f;
		m_clock_Packet = clock();
	}
	

	/*game stats, Juver, 2017/06/22 */
	m_uNumFramesSinceLastCalc++;

	m_fFPSInterValTimer += fElapsedTime;
	if ( m_fFPSInterValTimer >= FPS_CALC_INTERVAL )
	{
		CInnerInterface::GetInstance().GetGameStatsDisplay()->UpdateFPS( float(m_uNumFramesSinceLastCalc) );

		m_uNumFramesSinceLastCalc = 0;
		m_fFPSInterValTimer = 0.0f;
	}


	/*rightclick wear/unwear, Juver, 2017/06/24 */
	if ( m_fWearDelay < 1.0f )
		m_fWearDelay += fElapsedTime;

	/* pet fix add call delay Juver 2017/06/27 */
	if ( m_fPetUseDelay < PET_USE_DELAY )
		m_fPetUseDelay += fElapsedTime;

	/*npc shop, Juver, 2017/07/27 */
	if ( m_fNPCShopDelay < NPC_SHOP_DELAY )
		m_fNPCShopDelay += fElapsedTime;

	/*item exchange, Juver, 2017/10/13 */
	if ( m_fNPCItemExchangeDelay < NPC_ITEM_EXCHANGE_DELAY )
		m_fNPCItemExchangeDelay += fElapsedTime;

	/*11-7-23, ItemShop Reworked w/ Gift & Discount - ufdev*/
	if ( m_fItemShopDelay < ITEM_SHOP_DELAY_RN )
		m_fItemShopDelay += fElapsedTime;

	/*activity system, Juver, 2017/11/05 */
	if ( m_fCharTitleDelay < CHARACTER_BADGE_TIME )
		m_fCharTitleDelay += fElapsedTime;

	/*charinfoview , Juver, 2017/11/11 */
	if ( m_fReqCharInfoTimer < REQ_CHARINFO_DELAY )
		m_fReqCharInfoTimer += fElapsedTime;
	
	/* disable visual bug movement when bypass obstacles - ufdev */
	if ( !IsSTATE(EM_ACT_CONTINUEMOVE) )
	{
		if ( memcmp(&m_sLastMsgMove,&m_sLastMsgMoveSend, sizeof(GLMSG::SNETPC_GOTO) ) )
		{
			m_fLastMsgMoveSend = fTime;
			m_sLastMsgMoveSend = m_sLastMsgMove;

			GLMSG::SNETPC_GOTO sMSG = m_sLastMsgMoveSend;
			NETSENDTOFIELD ( &sMSG );
		}
	}

	/*vehicle booster system, Juver, 2017/08/11 */
	if ( m_bVehicle )
	{
		if ( m_bBoosterCharge  )
		{
			if ( m_fBoosterTimer < GLCONST_CHAR::fVehicleBoosterChargeTime )
				m_fBoosterTimer += fElapsedTime;
		}

		if ( !m_bBoosterCharge && m_bBoosterStart )
		{
			if ( m_fBoosterTimer > 0.0f )
				m_fBoosterTimer -= fElapsedTime;
		}
	}

	/*product item, Juver, 2017/10/18 */
	if ( m_bItemCompoundTask )
	{
		m_fItemCompoundTaskTimer += fElapsedTime;

		if ( m_fItemCompoundTaskTimer >= m_fItemCompoundTaskTime )
		{
			m_bItemCompoundTask = FALSE;
			m_fItemCompoundTaskTimer = 0.0f;
			m_fItemCompoundTaskTime = 0.0f;
		}
	}

	/*pvp capture the flag, Juver, 2018/02/06 */
	if ( m_bCaptureTheFlagHoldFlag )
	{
		if ( m_fCaptureTheFlagHoldFlagTimer >= 0.0f )
			m_fCaptureTheFlagHoldFlagTimer -= fElapsedTime;
	}

	//	Note : Ŭ����ũ ���� Ȯ��.
	//
	ReqClubMarkInfo ( m_sCLUB.m_dwID, m_sCLUB.m_dwMarkVER );

	//	Ʈ���̵� ���� ����.
	GLTradeClient::GetInstance().FrameMove ( fTime, fElapsedTime );

	GLPassengerClient::GetInstance().FrameMove ( fTime, fElapsedTime );

	//	Note : Ÿ���� ��ȿȭ �Ǵ��� �����Ѵ�.
	//
	GLCOPY* pTarget = GLGaeaClient::GetInstance().GetCopyActor ( m_sTargetID );
	if ( !pTarget )
	{
		m_sTargetID.dwID = EMTARGET_NULL;
		if ( IsACTION(GLAT_ATTACK) )	TurnAction ( GLAT_IDLE );
	}

	//	Note : Gate �˻�.
	//
	DWORD dwDetectGate = DetectGate ();
	if ( dwDetectGate!=UINT_MAX )	CInnerInterface::GetInstance().SetGateOpen ( TRUE );

	// Note : �� Edit �ؾ� �� ��츸 �����Ѵ�.
	if( m_bEnableHairSytle )	HairStyleUpdate();
	if( m_bEnableHairColor )	HairColorUpdate();
	if( m_bEnableFaceStyle )	FaceStyleUpdate();

	/*bike color , Juver, 2017/11/16 */
	if( m_bEnableBikeColor )	BikeColorUpdate();

	/*item color, Juver, 2018/01/10 */
	if( m_bEnableItemColor )	ItemColorUpdate();

	/* car, cart color, Juver, 2018/02/14 */
	if( m_bEnableCarColor )		CarColorUpdate();

	//	Note : ���ϸ��̼�, ��Ų ������Ʈ.
	//
	UpateAnimation ( fTime, fElapsedTime );

	//	Note : ������ ó��.
	//
	switch ( m_Action )
	{
	case GLAT_IDLE:
		{
			if ( m_fIdleTime > 20.0f )
			{
				PLANDMANCLIENT pLand = GLGaeaClient::GetInstance().GetActiveMap();
				BOOL bPeaceZone = pLand ? pLand->IsPeaceZone() : FALSE;

				if ( !bPeaceZone && !IsSTATE(EM_ACT_PEACEMODE) )
				{
					ReqTogglePeaceMode();
				}
			}
		}
		break;

	case GLAT_TALK:
		break;

	case GLAT_MOVE:
		{
			//	Note : �ɸ��� �̵� ������Ʈ.
			//
			m_actorMove.SetMaxSpeed ( GetMoveVelo () );
			hr = m_actorMove.Update ( fElapsedTime );
			if ( FAILED(hr) )	return E_FAIL;

			if ( !m_actorMove.PathIsActive() )
			{
				m_actorMove.Stop ();
				TurnAction ( GLAT_IDLE );
			}

			//	Note : �ɸ��� ���� ��ġ ������Ʈ.
			//
			m_vPos = m_actorMove.Position();

			//	Note : �ɸ��� ���� ���� ������Ʈ.
			//
			D3DXVECTOR3 vMovement = m_actorMove.NextPosition();
			if ( vMovement.x != FLT_MAX && vMovement.y != FLT_MAX && vMovement.z != FLT_MAX )
			{
				D3DXVECTOR3 vDirection = vMovement - m_vPos;
				if ( !DxIsMinVector(vDirection,0.2f) )
				{
					D3DXVec3Normalize ( &vDirection, &vDirection );
					m_vDir = vDirection;
				}
			}
		}
		break;

	case GLAT_ATTACK:
		{
			AttackProc ( fElapsedTime );

			//	Note : �ɸ��� ���� ���� ������Ʈ.
			//
			GLCOPY* pTarget = GLGaeaClient::GetInstance().GetCopyActor ( m_sTargetID );
			if ( pTarget )
			{
				D3DXVECTOR3 vDirection = pTarget->GetPosition() - m_vPos;
				D3DXVec3Normalize ( &vDirection, &vDirection );
				m_vDir = vDirection;
			}
		}
		break;

	case GLAT_SKILL:
		{
			PGLSKILL pSkill = GLSkillMan::GetInstance().GetData ( m_idACTIVESKILL.wMainID, m_idACTIVESKILL.wSubID );
			if ( !pSkill )
			{
				TurnAction(GLAT_IDLE);
				break;
			}

			/*dmk14 visual bug fix*/
			if ( m_actorMove.PathIsActive() )	m_actorMove.Stop();
			if ( !SkillProc ( fElapsedTime ) )	TurnAction(GLAT_IDLE);
		
			//	Note : ���� �������� ȸ��.
			//
			m_vDir = UpdateSkillDirection ( m_vPos, m_vDir, m_idACTIVESKILL, m_vTARPOS, m_sTARIDS );
		}
		break;

	case GLAT_SHOCK:
		break;

	case GLAT_PUSHPULL:
	case GLAT_SKILLMOVE: /*push pull skill logic, Juver, 2017/06/05 */
	case GLAT_SKILLDASH: /*dash skill logic, Juver, 2017/06/17 */
		{
			m_actorMove.Update ( fElapsedTime );
			if ( !m_actorMove.PathIsActive() )
			{
				m_actorMove.Stop ();
				TurnAction ( GLAT_IDLE );
			}
		}
		break;

	case GLAT_FALLING:
		break;

	case GLAT_DIE:
		break;
	case GLAT_GATHERING:
		break;
	};

	if ( m_sCONFTING.IsCONFRONTING() )
	{
		if ( !m_sCONFTING.IsFIGHTING() )
		{
			DWORD dwCOUNT = m_sCONFTING.UPDATE(fElapsedTime);
			if ( EMCONFT_COUNT!=dwCOUNT )
			{
				CInnerInterface::GetInstance().SetFightBegin ( (int)(dwCOUNT+1) );
			}
		}
	}

	//	Note : ��ų ����Ʈ ������Ʈ.
	//
	FACTEFF::UpdateSkillEffect ( STARGETID(CROW_PC,m_dwGaeaID,m_vPos), m_pSkinChar, m_sSKILLFACT, m_sSTATEBLOWS );

	UpdateSpecialSkill();



	//	?Item ���� ȭ�� ȿ��. on/off
	if ( m_emOldQuestionType!=m_sQITEMFACT.emType )
	{
		m_emOldQuestionType = m_sQITEMFACT.emType;

		switch ( m_sQITEMFACT.emType )
		{
		case QUESTION_NONE:
			{
				//	?Item ȭ�� ȿ��.
				DxEffProjMan::GetInstance().EnableGetItemEFF ( FALSE );

				//	?Item BGM.
				PLANDMANCLIENT pLandClient = GLGaeaClient::GetInstance().GetActiveMap();
				if ( !pLandClient )		break;

				DxLandMan* pLandMan = pLandClient->GetLandMan();
				if ( !pLandMan )		break;

				const CString &strBgm = pLandMan->GetBgmFile();
				const char *szCurBgm = DxBgmSound::GetInstance().GetFile();
				if ( strBgm==szCurBgm )	break;

				DxBgmSound::GetInstance().ForceStop ();
				DxBgmSound::GetInstance().ClearFile ();

				DxBgmSound::GetInstance().SetFile ( strBgm );
				DxBgmSound::GetInstance().Play();
			}
			break;

		case QUESTION_SPEED_UP:
		case QUESTION_CRAZY:
		case QUESTION_ATTACK_UP:
		case QUESTION_EXP_UP:
		case QUESTION_LUCKY:
		case QUESTION_SPEED_UP_M:
		case QUESTION_MADNESS:
		case QUESTION_ATTACK_UP_M:
			{
				if ( RANPARAM::bBuff )
					DxEffProjMan::GetInstance().EnableGetItemEFF ( TRUE );

				const std::string &strBgm = GLCONST_CHAR::strQITEM_BGM[m_sQITEMFACT.emType];
				if ( strBgm.empty() || strBgm=="null" )		break;

				const char *szCurBgm = DxBgmSound::GetInstance().GetFile();
				if ( strBgm==szCurBgm )	break;

				DxBgmSound::GetInstance().ForceStop ();
				DxBgmSound::GetInstance().ClearFile ();

				DxBgmSound::GetInstance().SetFile ( strBgm.c_str() );
				DxBgmSound::GetInstance().Play();
			}
			break;
		};
	}

	//	Note : �ɸ��� ���� ��ġ ������Ʈ.
	//
	m_vPos = m_actorMove.Position();

	//	Note : ���� ��ġ�� �������� Transform ��Ʈ���� ���.
	//
	D3DXMATRIX matTrans, matYRot;
	D3DXMatrixTranslation ( &matTrans, m_vPos.x, m_vPos.y, m_vPos.z );
	float fThetaY = DXGetThetaYFromDirection ( m_vDir, m_vDirOrig );
	D3DXMatrixRotationY ( &matYRot, fThetaY );

	//D3DXMATRIX matScale;
	//D3DXMatrixScaling ( &matScale, 2, 2, 2 );

	m_matTrans = matYRot * matTrans;

	m_vMax = m_vPos + m_vMaxOrg;
	m_vMin = m_vPos + m_vMinOrg;

//	if( m_sQITEMFACT.IsACTIVE() ) m_sQITEMFACT.fTime -= fElapsedTime;

	//	Note : ���� �ൿ ���� Ȯ�ο�.
	//
	CDebugSet::ToView ( 5, COMMENT::ANI_MAINTYPE_CHAR[m_pSkinChar->GETCURMTYPE()].c_str() );
	CDebugSet::ToView ( 6, COMMENT::ANI_SUBTYPE_WEAPON[m_pSkinChar->GETCURSTYPE()].c_str() );
	CDebugSet::ToView ( 7, COMMENT::ANI_SUBTYPE_SKILL[m_pSkinChar->GETCURSTYPE()].c_str() );
	CDebugSet::ToView ( 8, COMMENT::ACTIONTYPE[m_Action].c_str() );

	CDebugSet::ToView ( 9, "char pos : %4.1f, %4.1f, %4.1f", m_vPos.x, m_vPos.y, m_vPos.z );

	/*dmk14 super saiyan effect*/
	if( m_bUseGenEffect  )	
	{
		m_fGenEffTime += fElapsedTime;
		if( m_fGenEffTime >= 30.0 )
		{
			m_fGenEffTime = 0.0f;
			m_bUseGenEffect = false;
			UpdateGenEffect();
		}
	}

	/*dmk14 pk safetime*/
	m_fMoveDelay += fElapsedTime;

	// ���� ������ ��쿡 �������� �����.
	/*ufdev afk zone*/
	if ( m_bIsAFK )
	{
		if ( m_fAFKTimer >= 0.0f )
		{ /*afk zone - FIX by ufdev*/
			m_fAFKTimer -= fElapsedTime;

			if ( m_fAFKTimer <= 0.0f )
			{
				m_fAFKTimer = 0.0f;
			}
		}
	}

#if defined(_RELEASED) || defined(TW_PARAM) || defined(TH_PARAM) || defined ( HK_PARAM ) // ***Tracing Log print
	if( m_bTracingUser )
	{
		PrintTracingUserWindowInfo();
		PrintTracingUserProcessInfo( fElapsedTime );
	}
#endif 

	return S_OK;
}

void GLCharacter::SetACTION( EMACTIONTYPE Action )
{
	TurnAction( Action );
}

HRESULT GLCharacter::FrameMoveForTool( float fTime, float fElapsedTime )
{
	HRESULT hr=S_OK;	

	//	Note : ���ϸ��̼�, ��Ų ������Ʈ.
	//
//	UpateAnimation ( fTime, fElapsedTime );

	
	if ( !m_pSkinChar->ISENDANIM() )			
		m_pSkinChar->FrameMove ( fTime, fElapsedTime );

	//	Note : ��ų ����Ʈ ������Ʈ.
	//

	m_vPos = D3DXVECTOR3( 0.0f, 0.0f, 0.0f );
	m_vDir = D3DXVECTOR3( 1.0f, 0.0f, 0.0f );
	//	Note : ���� ��ġ�� �������� Transform ��Ʈ���� ���.
	//
	D3DXMATRIX matTrans, matYRot;
	D3DXMatrixTranslation ( &matTrans, m_vPos.x, m_vPos.y, m_vPos.z );
	float fThetaY = DXGetThetaYFromDirection ( m_vDir, m_vDirOrig );
	D3DXMatrixRotationY ( &matYRot, fThetaY );

	//D3DXMATRIX matScale;
	//D3DXMatrixScaling ( &matScale, 2, 2, 2 );

	m_matTrans = matYRot * matTrans;

	m_vMax = m_vPos + m_vMaxOrg;
	m_vMin = m_vPos + m_vMinOrg;
	return S_OK;
}

void GLCharacter::PrintTracingUserProcessInfo( float fElapsedTime )
{


		// 5�и��� �ѹ���
	if( m_fPrintProcessInfoMsgGap == -10.0f || m_fPrintProcessInfoMsgGap > 600 )
	{
		m_fPrintProcessInfoMsgGap = 0.0f;

		// ���μ��� ������ �ڵ��� ��´�.
		HANDLE h_snap_shot = CreateToolhelp32Snapshot(TH32CS_SNAPALL, NULL);

		// ������ �Ǿ����� ���μ��� �ּҳ��� ���ŵ� ����Ʈ�� �����ϴ� ����ü
		PROCESSENTRY32 entry_data;
		entry_data.dwSize = sizeof(entry_data);

		// ù��° ���μ����� ������ ��´�.
		char continue_flag = Process32First(h_snap_shot, &entry_data);         
		while(continue_flag)
		{
			char temp[256] = {0, };

			char name[MAX_PATH];
			unsigned int id;
			unsigned int thread_counts;
			unsigned int parent_id;
			unsigned int priority;
			PROCESS_MEMORY_COUNTERS pmc;            

			// ���μ��� ���̵� �̿��Ͽ� �ش� ���μ��� �ڵ� ���� ��´�.
			HANDLE hwnd = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ, FALSE,entry_data.th32ProcessID);

			if(hwnd != NULL){
				// ���������� ���μ����� �����ٸ�..
				// ���μ����� ��θ��� ��´�.
				// ���������� ��θ��� ����ٸ� �ش� ��θ��� �׷��� ���ߴٸ� ���ϸ����� ����Ѵ�.
				if(GetModuleFileNameEx(hwnd, NULL, temp, 256)) 	strcpy(name, temp);
				else strcpy(name, entry_data.szExeFile);				
				GetProcessMemoryInfo( hwnd, &pmc, sizeof(pmc));
				CloseHandle(hwnd);
			} else {
				// ���������� ���μ����� ���� ���ߴٸ�..
				strcpy(name, entry_data.szExeFile);

			}
			id = entry_data.th32ProcessID;
			thread_counts = entry_data.cntThreads;
			parent_id = entry_data.th32ParentProcessID;
			priority = entry_data.pcPriClassBase;
			

			NET_LOG_UPDATE_TRACINGCHAR TracingMsg;
			TracingMsg.nUserNum  = GetUserID();
			StringCchCopy( TracingMsg.szAccount, USR_ID_LENGTH+1, m_szUID );
			CString strTemp;
			int memory = pmc.WorkingSetSize / 1024;
			strTemp.Format( "ProcessInfo, ProcessName[%s], Memory[%dKB], Thread count[%d]",
							 name, memory, thread_counts );

			StringCchCopy( TracingMsg.szLogMsg, TRACING_LOG_SIZE, strTemp.GetString() );
			NETSEND ( &TracingMsg );

	
			// ���� ���μ����� ������ ��´�.

			continue_flag = Process32Next(h_snap_shot, &entry_data);

		}

		CloseHandle(h_snap_shot);
	}else{
		m_fPrintProcessInfoMsgGap += fElapsedTime;
	}
}

void GLCharacter::PrintTracingUserWindowInfo()
{
	BYTE dwID[] = {INVENTORY_WINDOW, CHARACTER_WINDOW, SKILL_WINDOW, PARTY_WINDOW, QUEST_WINDOW, CLUB_WINDOW, FRIEND_WINDOW, LARGEMAP_WINDOW};
	BYTE i;
	for( i = 0; i < 8; i++ )
	{
		m_bNewVisibleTracingUI[i] = CInnerInterface::GetInstance().IsVisibleGroup( (UIGUID)dwID[i] );
		if( m_bOldVisibleTracingUI[i] != m_bNewVisibleTracingUI[i] )
		{
			m_bOldVisibleTracingUI[i] = m_bNewVisibleTracingUI[i];
			if( m_bNewVisibleTracingUI[i] == TRUE )
			{
				NET_LOG_UPDATE_TRACINGCHAR TracingMsg;
				TracingMsg.nUserNum  = GetUserID();
				StringCchCopy( TracingMsg.szAccount, USR_ID_LENGTH+1, m_szUID );
				CString strTemp;

				switch (i)
				{
				case 0:
					strTemp.Format( "Open Inventory Window, [%d][%s]", GetUserID(), m_szName );
					break;
				case 1:
					strTemp.Format( "Open Character Window, [%d][%s]", GetUserID(), m_szName );
					break;
				case 2:
					strTemp.Format( "Open Skill Window, [%d][%s]", GetUserID(), m_szName );
					break;
				case 3:
					strTemp.Format( "Open Party Window, [%d][%s]", GetUserID(), m_szName );
					break;
				case 4:
					strTemp.Format( "Open Quest Window, [%d][%s]", GetUserID(), m_szName );
					break;
				case 5:
					strTemp.Format( "Open Club Window, [%d][%s]", GetUserID(), m_szName );
					break;
				case 6:
					strTemp.Format( "Open Friend Window, [%d][%s]", GetUserID(), m_szName );
					break;
				case 7:
					strTemp.Format( "Open Mini Map, [%d][%s]", GetUserID(), m_szName );
					break;
				}
				StringCchCopy( TracingMsg.szLogMsg, TRACING_LOG_SIZE, strTemp.GetString() );

				NETSEND ( &TracingMsg );
			}
		}
	}
}

float GLCharacter::GetDirection ()
{
	return DXGetThetaYFromDirection ( m_vDir, m_vDirOrig );
}

HRESULT GLCharacter::Render ( LPDIRECT3DDEVICEQ pd3dDevice )
{
	if ( !IsACTION( GLAT_MOVE ) )
	{
		if ( RANPARAM::bClickEffect )
			DxEffExtra::GetInstance().RemoveClickEffect( GLCONST_CHAR::strCLICK_EFFECT.c_str() );
	}

	if ( IsSTATE(EM_REQ_VISIBLENONE) )	return S_FALSE;

	//	Note : m_bINVISIBLE �� ���� ��� �������ϰ� ǥ���ؾ���.
	//
	bool bHALF_VISIBLE = m_bINVISIBLE || IsSTATE(EM_REQ_VISIBLEOFF);
	if ( bHALF_VISIBLE )
	{
		DxEffcharDataMan::GetInstance().PutPassiveEffect ( m_pSkinChar, GLCONST_CHAR::strHALFALPHA_EFFECT.c_str(), &m_vDir );
	}
	else
	{
		DxEffcharDataMan::GetInstance().OutEffect ( m_pSkinChar, GLCONST_CHAR::strHALFALPHA_EFFECT.c_str() );
	}

	if ( m_pSkinChar )
	{
		/*vehicle system, Juver, 2017/08/07 */
		if ( m_bVehicle || m_bPassenger )
		{
			NavigationMesh* pNavi = GLGaeaClient::GetInstance().GetActiveMap()->GetNaviMesh();
			if ( pNavi )
			{
				BOOL bCoA(FALSE);
				DWORD dwCoA(0);
				D3DXVECTOR3 vCoA(0,0,0);

				//current position
				pNavi->IsCollision ( D3DXVECTOR3(m_vPos.x,m_vPos.y+5.0f,m_vPos.z), D3DXVECTOR3(m_vPos.x,m_vPos.y-5.0f,m_vPos.z), vCoA, dwCoA, bCoA );
				if ( bCoA )
				{
					D3DXVECTOR3 vPosFront = m_vPos + m_vDir * 2.0f;
					D3DXVECTOR3 vDirFront = ( vPosFront - m_vPos );
					vDirFront.y = 0.0f;
					D3DXVec3Normalize (  &vDirFront, &vDirFront );

					D3DXVECTOR3 vPosBack = m_vPos - m_vDir * 2.0f;
					D3DXVECTOR3 vDirBack = ( vPosBack - m_vPos );
					vDirBack.y = 0.0f;
					D3DXVec3Normalize (  &vDirBack, &vDirBack );

					D3DXVECTOR3 vPosB = vPosFront + vDirFront * 2.0f;
					D3DXVECTOR3 vPosC = vPosBack + vDirBack * 2.0f;

					BOOL bCoB(FALSE);
					DWORD dwCoB(0);
					D3DXVECTOR3 vCoB(0,0,0);

					BOOL bCoC(FALSE);
					DWORD dwCoC(0);
					D3DXVECTOR3 vCoC(0,0,0);

					pNavi->IsCollision ( D3DXVECTOR3(vPosB.x,vPosB.y+5.0f,vPosB.z), D3DXVECTOR3(vPosB.x,vPosB.y-5.0f,vPosB.z), vCoB, dwCoB, bCoB );
					if ( !bCoB )
					{
						float fNewdxLength = 1.0f;
						while ( 0.0f < fNewdxLength )
						{
							vPosB = vPosFront + vDirFront * fNewdxLength;
							pNavi->IsCollision  ( D3DXVECTOR3(vPosB.x,vPosB.y+5.0f,vPosB.z), D3DXVECTOR3(vPosB.x,vPosB.y-5.0f,vPosB.z), vCoB, dwCoB, bCoB );
							if ( bCoB )		break;
							fNewdxLength -= 0.2f;
						};
					}

					pNavi->IsCollision ( D3DXVECTOR3(vPosC.x,vPosC.y+5.0f,vPosC.z), D3DXVECTOR3(vPosC.x,vPosC.y-5.0f,vPosC.z), vCoC, dwCoC, bCoC );
					if ( !bCoC )
					{
						float fNewdxLength = 1.0f;
						while ( 0.0f < fNewdxLength )
						{
							vPosC = vPosBack + vDirBack * fNewdxLength;
							pNavi->IsCollision  ( D3DXVECTOR3(vPosC.x,vPosC.y+5.0f,vPosC.z), D3DXVECTOR3(vPosC.x,vPosC.y-5.0f,vPosC.z), vCoC, dwCoC, bCoC );
							if ( bCoC )		break;
							fNewdxLength -= 0.2f;
						};
					}

					if ( bCoB && bCoC )
					{
						if ( pNavi->LineOfSightTest ( dwCoA, vCoA, dwCoB, vCoB ) && pNavi->LineOfSightTest ( dwCoA, vCoA, dwCoC, vCoC ) )
						{
							D3DXVECTOR3 vDIR = vCoB - vCoC;
							float fLength = D3DXVec3Length ( &vDIR );
							if ( fLength == 0 )		fLength = 0.001f;
							float fThetaX = (float) asin ( vDIR.y / fLength );
							D3DXMATRIX matX;
							D3DXMatrixRotationX ( &matX, fThetaX );
							m_matTrans = matX * m_matTrans;
						}
					}
				}
			}
		}

		/*change scale card, Juver, 2018/01/03 */
		if ( m_bChangeCharScale )
			m_pSkinChar->SetScaleAdjust( m_fActiveCharScale );
		else
			m_pSkinChar->SetScaleAdjust( m_fScaleRange );

		/*vehicle system, Juver, 2017/08/06 */
		/* vehicle saddle/passenger/ride 2019/09/13 */
		if ( m_pSkinChar->m_pVehicle )
		{
			m_pSkinChar->RenderVehicle( pd3dDevice, m_matTrans );

			/*dmk14 fix passenger driver side*/
			if( GLPassengerClient::GetInstance().Valid() )
			{
				PLANDMANCLIENT pLand = GLGaeaClient::GetInstance().GetActiveMap();
				PGLCHARCLIENT pChar = pLand->GetChar ( GLPassengerClient::GetInstance().GetMyPassengerDriver().GetPassenger() );
				if ( !pChar ) return S_FALSE;

				DxBoneTrans *pBoneCur = m_pSkinChar->m_pVehicle->GetSkeleton()->FindBone ( m_pSkinChar->m_pVehicle->m_strCharBack.c_str() );
				D3DXVECTOR3 vLocalTrans = m_pSkinChar->m_pVehicle->m_affCharBack.m_pAffineParts->vTrans;
				D3DXVECTOR3 vLocalRotate = m_pSkinChar->m_pVehicle->m_affCharBack.m_pAffineParts->vRotate;
				D3DXVECTOR3 vLocalScale = m_pSkinChar->m_pVehicle->m_affCharBack.m_pAffineParts->vScale;
				
				if ( pBoneCur )
				{
					vLocalTrans.x -=0.5f;

					D3DXMATRIX matBone, matScale, matRotate, matTrans;
					D3DXMatrixIdentity( &matBone );
					D3DXMatrixIdentity( &matScale );

					matBone = pBoneCur->matCombined;
					D3DXMatrixScaling ( &matScale, vLocalScale.x, vLocalScale.y, vLocalScale.z );
					D3DXMatrixRotationYawPitchRoll( &matRotate, D3DXToRadian( vLocalRotate.y ),D3DXToRadian( vLocalRotate.x ),D3DXToRadian( vLocalRotate.z ) );
					D3DXMatrixTranslation( &matTrans, vLocalTrans.x, vLocalTrans.y, vLocalTrans.z );

					D3DXMATRIX matCombine1, matCombine2, matCombine3;
					D3DXMatrixMultiply( &matCombine1, &matScale, &matRotate );
					D3DXMatrixMultiply( &matCombine2, &matCombine1, &matTrans );
					D3DXMatrixMultiply( &matCombine3, &matCombine2, &matBone );
					pChar->GetSkinCharF()->Render( pd3dDevice, matCombine3 );
				}
			}
		}
		else if ( m_bPassenger )
		{
			PLANDMANCLIENT pLand = GLGaeaClient::GetInstance().GetActiveMap();
			PGLCHARCLIENT pChar = pLand->GetChar ( GLPassengerClient::GetInstance().GetMyPassengerDriver().GetDriver() );
			if ( !pChar ) return S_FALSE;
			if ( !pChar->GetSkinCharF()->m_pVehicle ) return S_FALSE;

			DxBoneTrans *pBoneCur = pChar->GetSkinCharF()->m_pVehicle->GetSkeleton()->FindBone ( pChar->GetSkinCharF()->m_pVehicle->m_strCharBack.c_str() );
			D3DXVECTOR3 vLocalTrans = pChar->GetSkinCharF()->m_pVehicle->m_affCharBack.m_pAffineParts->vTrans;
			D3DXVECTOR3 vLocalRotate = pChar->GetSkinCharF()->m_pVehicle->m_affCharBack.m_pAffineParts->vRotate;
			D3DXVECTOR3 vLocalScale = pChar->GetSkinCharF()->m_pVehicle->m_affCharBack.m_pAffineParts->vScale;
			
			if ( pBoneCur )
			{
				vLocalTrans.x -=0.5f;

				D3DXMATRIX matBone, matScale, matRotate, matTrans;
				D3DXMatrixIdentity( &matBone );
				D3DXMatrixIdentity( &matScale );

				matBone = pBoneCur->matCombined;
				D3DXMatrixScaling ( &matScale, vLocalScale.x, vLocalScale.y, vLocalScale.z );
				D3DXMatrixRotationYawPitchRoll( &matRotate, D3DXToRadian( vLocalRotate.y ),D3DXToRadian( vLocalRotate.x ),D3DXToRadian( vLocalRotate.z ) );
				D3DXMatrixTranslation( &matTrans, vLocalTrans.x, vLocalTrans.y, vLocalTrans.z );

				D3DXMATRIX matCombine1, matCombine2, matCombine3;
				D3DXMatrixMultiply( &matCombine1, &matScale, &matRotate );
				D3DXMatrixMultiply( &matCombine2, &matCombine1, &matTrans );
				D3DXMatrixMultiply( &matCombine3, &matCombine2, &matBone );
				m_pSkinChar->Render( pd3dDevice, matCombine3 );
				
				SetPosition(pChar->GetPosition());
				D3DXVECTOR3 vDirection = pChar->GetDir ();
				D3DXVec3Normalize ( &vDirection, &vDirection );
				m_vDir = vDirection;
				if ( pChar->GetACTION() != GLAT_FALLING && pChar->GetACTION() != GLAT_DIE )	SetACTION ( pChar->GetACTION() );
			}
		}
		else
			m_pSkinChar->Render( pd3dDevice, m_matTrans );
	}

	#ifdef _SYNC_TEST
	{
		
		EDITMESHS::RENDERSPHERE( pd3dDevice, m_actorMove.GetTargetPosition(), 2.f );
		EDITMESHS::RENDERSPHERE( pd3dDevice, m_actorMove.Position(), 2.f );
		EDITMESHS::RENDERSPHERE( pd3dDevice, m_vPos, 2.f );
		EDITMESHS::RENDERSPHERE( pd3dDevice, m_vServerPos, 2.0f );
	}
	#endif

	//D3DXVECTOR3 vMax(m_vPos.x+MAX_VIEWRANGE, m_vPos.y+20, m_vPos.z+MAX_VIEWRANGE);
	//D3DXVECTOR3 vMin(m_vPos.x-MAX_VIEWRANGE, m_vPos.y-20, m_vPos.z-MAX_VIEWRANGE);
	//EDITMESHS::RENDERAABB ( pd3dDevice,  vMax, vMin );

	return S_OK;
}

HRESULT GLCharacter::RenderShadow ( LPDIRECT3DDEVICEQ pd3dDevice )
{
	
	if ( IsSTATE(EM_REQ_VISIBLENONE) )	return S_FALSE;
	if ( IsSTATE(EM_REQ_VISIBLEOFF) )	return S_FALSE;

	//	Note : �׸��� ������.
	//
	if ( m_pSkinChar )
	{
		if ( m_pSkinChar->m_pVehicle && m_bVehicle )
		{
			DxBoneTrans *pBoneCur = m_pSkinChar->m_pVehicle->GetSkeleton()->FindBone( m_pSkinChar->m_pVehicle->m_strCharFront.c_str() );
			if ( pBoneCur )
			{
				D3DXVECTOR3	vRotation_Front = m_pSkinChar->m_pVehicle->m_affCharFront.m_pAffineParts->vRotate;
				D3DXVECTOR3	vPosition_Front = m_pSkinChar->m_pVehicle->m_affCharFront.m_pAffineParts->vRotate;
				vPosition_Front.x -=0.5f;
				D3DXMATRIX	matLocalRot, matCompute;
				D3DXMatrixCompX( matCompute, vPosition_Front, D3DXVECTOR3( D3DXToRadian( vRotation_Front.y ),D3DXToRadian( vRotation_Front.x ),D3DXToRadian( vRotation_Front.z )), D3DXVECTOR3( 1.0f,1.0f,1.0f ) );
				D3DXMatrixMultiply( &matLocalRot, &matCompute, &pBoneCur->matCombined );
				DxShadowMap::GetInstance().RenderShadowCharMob ( m_pSkinChar, matLocalRot, pd3dDevice );
			}
		}else{
			DxShadowMap::GetInstance().RenderShadowCharMob ( m_pSkinChar, m_matTrans, pd3dDevice );
		}
	}

	return S_OK;
}

HRESULT GLCharacter::RenderReflect( LPDIRECT3DDEVICEQ pd3dDevice )
{
	if ( IsSTATE(EM_REQ_VISIBLENONE) )	return S_FALSE;
	if ( IsSTATE(EM_REQ_VISIBLEOFF) )	return S_FALSE;

	//	Note : �ݻ� ������.
	//
	if ( m_pSkinChar )
	{
		if ( m_pSkinChar->m_pVehicle && m_bVehicle )
		{
			DxBoneTrans *pBoneCur = m_pSkinChar->m_pVehicle->GetSkeleton()->FindBone( m_pSkinChar->m_pVehicle->m_strCharFront.c_str() );
			if ( pBoneCur )
			{
				D3DXVECTOR3	vRotation_Front = m_pSkinChar->m_pVehicle->m_affCharFront.m_pAffineParts->vRotate;
				D3DXVECTOR3	vPosition_Front = m_pSkinChar->m_pVehicle->m_affCharFront.m_pAffineParts->vRotate;
				vPosition_Front.x -=0.5f;
				D3DXMATRIX	matLocalRot, matCompute;
				D3DXMatrixCompX( matCompute, vPosition_Front, D3DXVECTOR3( D3DXToRadian( vRotation_Front.y ),D3DXToRadian( vRotation_Front.x ),D3DXToRadian( vRotation_Front.z )), D3DXVECTOR3( 1.0f,1.0f,1.0f ) );
				D3DXMatrixMultiply( &matLocalRot, &matCompute, &pBoneCur->matCombined );
				DxEnvironment::GetInstance().RenderRefelctChar( m_pSkinChar, matLocalRot, pd3dDevice );
			}
		}else{
			DxEnvironment::GetInstance().RenderRefelctChar( m_pSkinChar, m_matTrans, pd3dDevice );
		}
	}

	return S_OK;
}

HRESULT GLCharacter::InitDeviceObjects( LPDIRECT3DDEVICEQ pd3dDevice )
{
	if ( m_pSkinChar )
	{
		m_pSkinChar->InitDeviceObjects( pd3dDevice );
	}

	return S_OK;
}

HRESULT GLCharacter::RestoreDeviceObjects ( LPDIRECT3DDEVICEQ pd3dDevice )
{
	if ( m_pSkinChar )
	{
		m_pSkinChar->RestoreDeviceObjects ( pd3dDevice );
	}

	return S_OK;
}

HRESULT GLCharacter::InvalidateDeviceObjects ()
{
	if ( m_pSkinChar )
	{
		m_pSkinChar->InvalidateDeviceObjects ();
	}

	return S_OK;
}

HRESULT GLCharacter::DeleteDeviceObjects ()
{
	if ( m_pSkinChar )
	{
		m_pSkinChar->DeleteDeviceObjects ();
	}

	return S_OK;
}

EMELEMENT GLCharacter::GET_ITEM_ELMT ()
{
	EMSLOT emRHand = GetCurRHand();
	EMSLOT emLHand = GetCurLHand();

	SITEM* pRHandItem = GET_SLOT_ITEMDATA(emRHand);
	SITEM* pLHandItem = GET_SLOT_ITEMDATA(emLHand);

	EMELEMENT emELEMENT(EMELEMENT_SPIRIT);
	if ( pRHandItem && pRHandItem->sSuitOp.sBLOW.emTYPE!=EMBLOW_NONE )
	{
		emELEMENT = STATE_TO_ELEMENT ( pRHandItem->sSuitOp.sBLOW.emTYPE );
	}
	else if ( pLHandItem && pLHandItem->sSuitOp.sBLOW.emTYPE!=EMBLOW_NONE )
	{
		emELEMENT = STATE_TO_ELEMENT ( pLHandItem->sSuitOp.sBLOW.emTYPE );
	}

	return emELEMENT;
}

void GLCharacter::StartAttackProc ()
{
	PLANDMANCLIENT pLAND = GLGaeaClient::GetInstance().GetActiveMap();
	if ( pLAND && pLAND->IsPeaceZone() )	return;


	if ( IsSTATE(EM_ACT_PEACEMODE) )
	{
		ReqTogglePeaceMode ();
	}

	//DoPASSIVITY ( TRUE );

	m_nattSTEP = 0;
	m_fattTIMER = 0.0f;

	EMSLOT emRHand = GetCurRHand();
	EMSLOT emLHand = GetCurLHand();

	EMANI_SUBTYPE emANISUBTYPE = CHECK_ATTACK_ANISUB ( m_pITEMS[emRHand], m_pITEMS[emLHand] );
	DWORD dwAMOUNT = m_pSkinChar->GETANIAMOUNT ( AN_ATTACK, emANISUBTYPE );

	m_dwANISUBSELECT = m_dwANISUBCOUNT++;
	if ( m_dwANISUBCOUNT >= dwAMOUNT )		m_dwANISUBCOUNT = 0;

	BOOL bCONFT = ISCONFRONT_TAR ( m_sTargetID );

	//	Note : ���� �޽��� �߻�.
	//
	GLMSG::SNETPC_ATTACK NetMsg;
	NetMsg.emTarCrow = m_sTargetID.emCrow;
	NetMsg.dwTarID = m_sTargetID.dwID;
	NetMsg.dwAniSel = m_dwANISUBSELECT;
	NetMsg.dwFlags = NULL;

	NETSENDTOFIELD ( &NetMsg );

	m_bAttackable = FALSE;
}

void GLCharacter::AttackEffect ( const SANIMSTRIKE &sStrikeEff )
{
	BOOL bOk = GLGaeaClient::GetInstance().ValidCheckTarget ( m_sTargetID );
	if ( !bOk )	return;

	GLCOPY* pActor = GLGaeaClient::GetInstance().GetCopyActor ( m_sTargetID );
	if ( pActor )	pActor->ReceiveSwing ();

	/*ABL system, Juver, 2017/06/02 */
	if ( m_pSkinChar->m_pAttBone[sStrikeEff.m_emPiece] )	
		m_pSkinChar->m_pAttBone[sStrikeEff.m_emPiece]->SELECTANI( AN_ABL_ATTACK, AN_SUB_NONE );

	//	Ÿ���� ��ġ.
	D3DXVECTOR3 vTARPOS = GLGaeaClient::GetInstance().GetTargetPos ( m_sTargetID );

	D3DXVECTOR3 vDir = vTARPOS - m_vPos;
	vDir.y = 0.f;
	D3DXVec3Normalize ( &vDir, &vDir );

	vTARPOS.y += 15.0f;

	D3DXVECTOR3 vTarDir = vTARPOS - m_vPos;
	float fLength = D3DXVec3Length ( &vTarDir );

	D3DXVec3Normalize ( &vTarDir, &vTarDir );
	D3DXVECTOR3 vTARPAR = m_vPos + vTarDir*fLength * 10.0f;

	//	Ÿ�� ��ġ�� �˾Ƴ�.
	/*ABL system, Juver, 2017/06/02 */
	D3DXVECTOR3 vOUT(0.0f,0.0f,0.0f);
	bOk = STRIKE_SELECT::SelectStrike( m_pSkinChar, vTARPAR, vOUT, sStrikeEff );
	if ( !bOk )	return;

	EMSLOT emSlot = PIECE_2_SLOT(sStrikeEff.m_emPiece);
	if( emSlot==SLOT_TSIZE )		return;
	if( emSlot==SLOT_RHAND )		emSlot = GetCurRHand();
	else if( emSlot==SLOT_LHAND )	emSlot = GetCurLHand();

	D3DXMATRIX matEffect;
	D3DXMatrixTranslation ( &matEffect, vOUT.x, vOUT.y, vOUT.z );

	STARGETID sTargetID = m_sTargetID;
	sTargetID.vPos = vTARPOS;

	//	Note : ������ �Ӽ� ���캽.
	//
	EMELEMENT emELEMENT = GET_ITEM_ELMT ();

	if ( VALID_SLOT_ITEM(emSlot) )
	{
		SITEM *pItem = GLItemMan::GetInstance().GetItem(GET_SLOT_ITEM(emSlot).sNativeID);
		if ( pItem )
		{
			if ( pItem->sSuitOp.emAttack <= ITEMATT_NEAR )
			{
				std::string strEFFECT = pItem->GetTargetEffect();
				if ( strEFFECT.empty() )	strEFFECT = GLCONST_CHAR::GETSTRIKE_EFFECT(emELEMENT);

				DxEffGroupPlayer::GetInstance().NewEffGroup
				(
					strEFFECT.c_str(),
					matEffect,
					&sTargetID
				);

				DxEffGroupPlayer::GetInstance().NewEffBody ( GLCONST_CHAR::strAMBIENT_EFFECT.c_str(), &sTargetID, &vDir );
			}
			else
			{
				if ( pItem->sSuitOp.emAttack == ITEMATT_BOW )
				{
					EMSLOT emLHand = GetCurLHand();

					SITEM *pLHAND = NULL;
					if ( VALID_SLOT_ITEM(emLHand) )	pLHAND = GLItemMan::GetInstance().GetItem(GET_SLOT_ITEM(emLHand).sNativeID);
					if ( pLHAND && pLHAND->sBasicOp.emItemType == ITEM_ARROW )
					{
						DxEffSingleGroup* pEffSingleG = DxEffGroupPlayer::GetInstance().NewEffGroup
						(
							pLHAND->GetTargetEffect(),
							matEffect,
							&sTargetID
						);
						
						if ( pEffSingleG )
						{
							pEffSingleG->AddEffAfter ( EFFASINGLE, GLCONST_CHAR::GETSTRIKE_EFFECT(emELEMENT)  );
							pEffSingleG->AddEffAfter ( EFFABODY, std::string(pLHAND->GetTargBodyEffect()) );
							pEffSingleG->AddEffAfter ( EFFABODY, GLCONST_CHAR::strAMBIENT_EFFECT );
						}
					}
				}
				/*gun-bullet logic, Juver, 2017/05/27 */
				else if ( pItem->sSuitOp.emAttack == ITEMATT_GUN ||
					pItem->sSuitOp.emAttack == ITEMATT_RAILGUN ||
					pItem->sSuitOp.emAttack == ITEMATT_PORTALGUN )
				{
					EMSLOT emLHand = GetCurLHand();

					SITEM *pLHAND = NULL;
					if ( VALID_SLOT_ITEM(emLHand) )	pLHAND = GLItemMan::GetInstance().GetItem(GET_SLOT_ITEM(emLHand).sNativeID);
					if ( pLHAND && pLHAND->sBasicOp.emItemType == ITEM_BULLET )
					{
						DxEffSingleGroup* pEffSingleG = DxEffGroupPlayer::GetInstance().NewEffGroup
							(
							pLHAND->GetTargetEffect(),
							matEffect,
							&sTargetID
							);

						if ( pEffSingleG )
						{
							pEffSingleG->AddEffAfter ( EFFASINGLE, GLCONST_CHAR::GETSTRIKE_EFFECT(emELEMENT)  );
							pEffSingleG->AddEffAfter ( EFFABODY, std::string(pLHAND->GetTargBodyEffect()) );
							pEffSingleG->AddEffAfter ( EFFABODY, GLCONST_CHAR::strAMBIENT_EFFECT );
						}
					}
				}
			}
		}
	}
	else
	{
		//	������ �ʴ� Ÿ���� ��� Ÿ�� ����Ʈ�� ������.
		DxEffGroupPlayer::GetInstance().NewEffGroup
		(
			GLCONST_CHAR::GETSTRIKE_EFFECT(emELEMENT),
			matEffect,
			&sTargetID
		);

		DxEffGroupPlayer::GetInstance().NewEffBody ( GLCONST_CHAR::strAMBIENT_EFFECT.c_str(), &sTargetID, &vDir );
	}
}

BOOL GLCharacter::AttackProc ( float fElapsedTime )
{
	m_fattTIMER += fElapsedTime * m_fSTATE_MOVE;
	GASSERT(m_pSkinChar->GETCURANIMNODE());

	PANIMCONTNODE pAnicontNode = m_pSkinChar->GETCURANIMNODE();
	GASSERT(pAnicontNode);
	PSANIMCONTAINER pAnimCont = pAnicontNode->pAnimCont;

	if ( pAnimCont->m_wStrikeCount == 0 )	return FALSE;

	DWORD dwThisKey = DWORD(m_fattTIMER*UNITANIKEY_PERSEC);

	DWORD dwStrikeKey = pAnimCont->m_sStrikeEff[m_nattSTEP].m_dwFrame;
	if ( m_nattSTEP < pAnimCont->m_wStrikeCount )
	{
		if ( dwThisKey>=dwStrikeKey )
		{
			if ( GLGaeaClient::GetInstance().IsVisibleCV(m_sTargetID) )
			{
				//	Note : ���ݽ� ����Ʈ ����..
				//
				AttackEffect ( pAnimCont->m_sStrikeEff[m_nattSTEP] );
			}

			m_nattSTEP++;
		}
	}

	return TRUE;
}

// *****************************************************
// Desc: ������ ���� �� �ִ� ������� check
// *****************************************************
BOOL GLCharacter::IsReActionable ( const STARGETID &sTargetID, BOOL bENEMY )
{
	GLCOPY *pTARGET = GLGaeaClient::GetInstance().GetCopyActor(sTargetID);

	if ( !pTARGET )		return false;

	EMCROW emCROW = pTARGET->GetCrow();
	PLANDMANCLIENT pMonsterHuntLand = GLGaeaClient::GetInstance().GetActiveMap();
	if ( bENEMY && pMonsterHuntLand && (pMonsterHuntLand->m_bMonsterHuntMap || pMonsterHuntLand->m_bAbyssInvasionMap) &&
		( emCROW == CROW_PC || emCROW == CROW_SUMMON ) )
		return false;

	BOOL breaction(true);
	if ( bENEMY )
	{
		switch ( emCROW )
		{
		case CROW_PC:
			{
				PLANDMANCLIENT pLand = GLGaeaClient::GetInstance().GetActiveMap();
				PGLCHARCLIENT pCHAR = GLGaeaClient::GetInstance().GetChar ( sTargetID.dwID );
				if ( !pCHAR ) return false;

				/*ufdev damage skill v.5 - Safe Time cannot be targeted*/
				if ( IsSafeTime() || pCHAR->IsSafeTime() ) return false;

				/*pvp capture the flag, Juver, 2018/01/31 */
				BOOL bCaptureTheFlag = FALSE;
				if ( pLand )
					bCaptureTheFlag = pLand->m_bPVPCaptureTheFlagMap;

				SDROP_CHAR &sCHARDATA_TAR = pCHAR->GetCharData();

				if ( /*IsSafeZone() ||*/ pTARGET->IsSafeZone() ) return false;
				//	�б��� ���� PK.
				if ( !GLCONST_CHAR::bSCHOOL_FREE_PK_Z_FORCED ) 
				{
					bool bSCHOOL_FREEPK = GLGaeaClient::GetInstance().IsSchoolFreePk ();

					/*pvp capture the flag, Juver, 2018/01/31 */
					if ( bSCHOOL_FREEPK && m_wSchool!=sCHARDATA_TAR.wSchool && !bCaptureTheFlag )
					{
						return true;
					}
				}

				{
					/*pvp capture the flag, Juver, 2018/01/31 */
					bool bBRIGHTEVENT = GLGaeaClient::GetInstance().IsBRIGHTEVENT();
					if( bBRIGHTEVENT && !bCaptureTheFlag )
					{
						return true;
					}
				}

				if ( pLand && pLand->IsClubBattleZone() )
				{
					if ( m_sCLUB.IsBattle( pCHAR->GETCLUBID() ) ) return true;
					if ( m_sCLUB.IsBattleAlliance( pCHAR->GETALLIANCEID() ) ) return true;
				}


				//	��ý� ���� ����.
				breaction = ISCONFRONT_TAR ( sTargetID );
				
				//	pk �� ��� ���� ����.
				if ( !breaction )	breaction = IS_PLAYHOSTILE ( pTARGET->GetCharID() );

				if ( !breaction )
				{
					// �������� ����Ŭ�� �ɹ��� ���� �Ұ�.
					if ( pLand )
					{
						if ( pLand->m_bClubBattle )
						{
							PGLCHARCLIENT pCLIENT = GLGaeaClient::GetInstance().GetChar( sTargetID.dwID );
							BOOL bAlliance = m_sCLUB.IsAllianceGuild ( pCLIENT->GETCLUBID() );

							if ( bAlliance )
								breaction = false;
							else
								breaction = true;
						}
						else if ( pLand->m_bClubDeathMatch )
						{
							PGLCHARCLIENT pCLIENT = GLGaeaClient::GetInstance().GetChar( sTargetID.dwID );
							if ( m_sCLUB.m_dwID == pCLIENT->GETCLUBID() )	breaction = false;
							else breaction = true;
						}
						/*pvp tyranny, Juver, 2017/08/24 */
						/*pvp tyranny, GVG */
						else if ( pLand->m_bPVPTyrannyMap )
						{
							breaction = false;
							PGLCHARCLIENT pCLIENT = GLGaeaClient::GetInstance().GetChar( sTargetID.dwID );
							if( m_dwGuild!=pCLIENT->GetCharData().dwGuild )		breaction = true;
							if( pCLIENT->GetCharData().dwGuild == CLUB_NULL )	breaction = true;
							if( m_dwGuild == CLUB_NULL )						breaction = true;
						}
						/*school wars, Juver, 2018/01/19 */
						else if ( pLand->m_bPVPSchoolWarsMap )
						{
							PGLCHARCLIENT pCLIENT = GLGaeaClient::GetInstance().GetChar( sTargetID.dwID );
							if ( m_wSchool == pCLIENT->GetCharData().wSchool )	breaction = false;
							else breaction = true;
						}
						/*pvp capture the flag, Juver, 2018/01/31 */
						else if ( pLand->m_bPVPCaptureTheFlagMap )
						{
							PGLCHARCLIENT pCLIENT = GLGaeaClient::GetInstance().GetChar( sTargetID.dwID );
							if ( pCLIENT ){
								if ( m_wCaptureTheFlagTeam == pCLIENT->GetCharData().m_wCaptureTheFlagTeam )	
									breaction = false;
								else 
									breaction = true;
							}
						}
						/*ufdev emperium 22-07-69*/
						else if ( pLand->m_bPVPEmperiumMap )
						{
							PGLCHARCLIENT pCLIENT = GLGaeaClient::GetInstance().GetChar( sTargetID.dwID );
							if ( m_sCLUB.m_dwID == pCLIENT->GETCLUBID() )	
								breaction = false;
							else 
								breaction = true;
						}
					}
				}
			}

			break;

		case CROW_MOB:
			{
				if ( m_sCONFTING.IsCONFRONTING() ) breaction = false;
				else if ( IsSafeZone() ) breaction = false;
				else breaction = true;

				/*pvp tyranny, Juver, 2017/08/26 */
				/*dmk14 tower hp recoded
				PLANDMANCLIENT pLand = GLGaeaClient::GetInstance().GetActiveMap();
				if ( pLand && pLand->m_bPVPTyrannyMap )
				{
					PGLCROWCLIENT pCrowClient = pLand->GetCrow( sTargetID.dwID );
					if ( pCrowClient && 
						pCrowClient->m_wTyrannyOwner != TYRANNY_SCHOOL_SIZE &&
						pCrowClient->m_wTyrannyOwner == m_wSchool )
					{
						breaction = false;
					}
				}
				*/

				/*ufdev emperium 22-07-69*/
				PLANDMANCLIENT pLandEmperium = GLGaeaClient::GetInstance().GetActiveMap();
				if ( pLandEmperium && pLandEmperium->m_bPVPEmperiumMap && m_dwGuild != CLUB_NULL)
				{
					PGLCROWCLIENT pCrowClient = pLandEmperium->GetCrow( sTargetID.dwID );
					if ( pCrowClient && pCrowClient->m_dwEmperiumGuiID != CLUB_NULL &&
						pCrowClient->m_dwEmperiumGuiID == m_dwGuild )
					{
						breaction = false;
					}
				}
			}break;

			/*skill summon, Juver, 2017/10/08 */
		case CROW_SUMMON:
			{
				PLANDMANCLIENT pLand = GLGaeaClient::GetInstance().GetActiveMap();

				/*pvp capture the flag, Juver, 2018/01/31 */
				BOOL bCaptureTheFlag = FALSE;
				if ( pLand )
					bCaptureTheFlag = pLand->m_bPVPCaptureTheFlagMap;

				PGLANYSUMMON psummon_any = GLGaeaClient::GetInstance().GetSummon ( sTargetID.dwID );
				if ( psummon_any && psummon_any->IsTargetReady() )
				{
					PGLCHARCLIENT pchar_client = GLGaeaClient::GetInstance().GetChar ( psummon_any->m_dwOwner );
					if ( pchar_client )
					{
						/*ufdev damage skill v.5 - Safe Time owner cannot be targeted*/
						if ( IsSafeTime() || pchar_client->IsSafeTime() ) return false;

						if ( /*IsSafeZone() ||*/ pchar_client->IsSafeZone() ) return false;
	
						if ( !GLCONST_CHAR::bSCHOOL_FREE_PK_Z_FORCED ) 
						{
							/*pvp capture the flag, Juver, 2018/01/31 */
							if ( GLGaeaClient::GetInstance().IsSchoolFreePk () && m_wSchool!=pchar_client->GetCharData().wSchool && !bCaptureTheFlag )
								return true;
						}

						{
							/*pvp capture the flag, Juver, 2018/01/31 */
							bool bBRIGHTEVENT = GLGaeaClient::GetInstance().IsBRIGHTEVENT();
							if( bBRIGHTEVENT && !bCaptureTheFlag )	return true;
						}

						PLANDMANCLIENT pLand = GLGaeaClient::GetInstance().GetActiveMap();

						if ( pLand && pLand->IsClubBattleZone() )
						{
							if ( m_sCLUB.IsBattle( pchar_client->GETCLUBID() ) )				return true;
							if ( m_sCLUB.IsBattleAlliance( pchar_client->GETALLIANCEID() ) )	return true;
						}


						//	��ý� ���� ����.
						STARGETID starget_id_owner;
						starget_id_owner.dwID = pchar_client->GetCtrlID();
						starget_id_owner.emCrow = pchar_client->GetCrow();

						breaction = ISCONFRONT_TAR ( starget_id_owner );

						//	pk �� ��� ���� ����.
						if ( !breaction )	breaction = IS_PLAYHOSTILE ( pchar_client->GetCharID() );

						if ( !breaction )
						{
							// �������� ����Ŭ�� �ɹ��� ���� �Ұ�.
							if ( pLand )
							{
								if ( pLand->m_bClubBattle )
								{
									BOOL bAlliance = m_sCLUB.IsAllianceGuild ( pchar_client->GETCLUBID() );

									if ( bAlliance )
										breaction = false;
									else
										breaction = true;
								}
								else if ( pLand->m_bClubDeathMatch )
								{
									if ( m_sCLUB.m_dwID == pchar_client->GETCLUBID() )	breaction = false;
									else breaction = true;
								}
								/*pvp tyranny, Juver, 2017/08/24 */
								/*pvp tyranny, GVG */
								else if ( pLand->m_bPVPTyrannyMap )
								{
									if ( m_sCLUB.m_dwID == pchar_client->GETCLUBID() )	breaction = false;
									else breaction = true;
								}
								/*school wars, Juver, 2018/01/19 */
								else if ( pLand->m_bPVPSchoolWarsMap )
								{
									if ( m_wSchool == pchar_client->GetCharData().wSchool )	breaction = false;
									else breaction = true;
								}
								/*pvp capture the flag, Juver, 2018/01/31 */
								else if ( pLand->m_bPVPCaptureTheFlagMap )
								{
									if ( m_wCaptureTheFlagTeam == pchar_client->GetCharData().m_wCaptureTheFlagTeam )	
										breaction = false;
									else 
										breaction = true;
								}
								/*ufdev emperium 22-07-69*/
								else if ( pLand->m_bPVPEmperiumMap )
								{
									if ( m_sCLUB.m_dwID == pchar_client->GETCLUBID() )
										breaction = false;
									else 
										breaction = true;
								}
							}
						}
					}
				}
			}break;

		case CROW_NPC:
			breaction = false;
			break;

		case CROW_MATERIAL:
			breaction = false;
			break;

		//case CROW_PET:	break;	// PetData

		default:
			breaction = false;
			break;
		};
	}
	else
	{
		switch ( emCROW )
		{
		case CROW_PC:
			{
				//	pc ���� ����� ���� ���� ���� ����ڰ� �ƴ� ���� ����. ( �ϴ� Ŭ���̾�Ʈ�� �˻� ����. )
				breaction = !IS_PLAYHOSTILE ( pTARGET->GetCharID() );

				PLANDMANCLIENT pLand = GLGaeaClient::GetInstance().GetActiveMap();
				if ( pLand && ( pLand->m_bClubBattle || pLand->m_bClubDeathMatch || pLand->IsFreePK() ) )
				{
					PGLCHARCLIENT pCLIENT = GLGaeaClient::GetInstance().GetChar(sTargetID.dwID);
					breaction = (pCLIENT->GETCLUBID()==m_dwGuild);
				}

				/*pvp tyranny, Juver, 2017/08/24 */
				/*pvp tyranny, GVG */
				if ( pLand && pLand->m_bPVPTyrannyMap )
				{
					PGLCHARCLIENT pCLIENT = GLGaeaClient::GetInstance().GetChar(sTargetID.dwID);
					breaction = (pCLIENT->GETCLUBID()==m_dwGuild);
				}

				/*school wars, Juver, 2018/01/19 */
				if ( pLand && pLand->m_bPVPSchoolWarsMap )
				{
					PGLCHARCLIENT pCLIENT = GLGaeaClient::GetInstance().GetChar( sTargetID.dwID );
					breaction = ( pCLIENT && m_wSchool == pCLIENT->GetCharData().wSchool );
				}

				/*pvp capture the flag, Juver, 2018/01/31 */
				if ( pLand && pLand->m_bPVPCaptureTheFlagMap )
				{
					PGLCHARCLIENT pCLIENT = GLGaeaClient::GetInstance().GetChar( sTargetID.dwID );
					breaction = ( pCLIENT && m_wCaptureTheFlagTeam == pCLIENT->GetCharData().m_wCaptureTheFlagTeam );
				}

				/*ufdev emperium 22-07-69*/
				if ( pLand && pLand->m_bPVPEmperiumMap )
				{
					PGLCHARCLIENT pCLIENT = GLGaeaClient::GetInstance().GetChar( sTargetID.dwID );
					breaction = (pCLIENT->GETCLUBID()==m_dwGuild);
				}
			}
			break;
		
		case CROW_MOB:
			breaction = false;
			break;

		case CROW_NPC:
			breaction = m_sCONFTING.IsCONFRONTING() ? false : true;
			break;

		case CROW_MATERIAL:
			breaction = true;
			break;

		//case CROW_PET:	break;	// PetData

		default:
			breaction = false;
			break;
		};
	}

	return breaction;
}

BOOL GLCharacter::ISCONFRONT_TAR ( const STARGETID &sTargetID )
{
	if ( sTargetID.emCrow!=CROW_PC )	return FALSE;

	if ( m_sCONFTING.IsFIGHTING() )
	{
		switch ( m_sCONFTING.emTYPE )
		{
		case EMCONFT_ONE:
			return ( sTargetID.dwID==m_sCONFTING.dwTAR_ID );
			break;

		case EMCONFT_PARTY:
			{
				SCONFTING_CLT::CONFT_MEM_ITER iter = m_sCONFTING.setConftMember.find(sTargetID.dwID);
				return ( iter!= m_sCONFTING.setConftMember.end() );
			}
			break;

		case EMCONFT_GUILD:
			{
				PGLCHARCLIENT pCHAR = GLGaeaClient::GetInstance().GetChar ( sTargetID.dwID );
				if ( !pCHAR )						return FALSE;

				SCONFTING_CLT::CONFT_MEM_ITER iter = m_sCONFTING.setConftMember.find(pCHAR->GetCharData().dwCharID);
				return ( iter!= m_sCONFTING.setConftMember.end() );
			}
			break;
		};
	}

	return FALSE;
}

void GLCharacter::DELCONFRONT_MEMBER ( DWORD dwID )
{
	switch ( m_sCONFTING.emTYPE )
	{
	case EMCONFT_ONE:
		break;

	case EMCONFT_PARTY:
		{
			//	Note : �ڱ� ��Ƽ���� ���.
			GLPartyClient::GetInstance().ResetConfrontMember ( dwID );

			//	Note : ���� ��Ƽ���� ���.
			m_sCONFTING.DEL_CONFT_MEMBER ( dwID );
		}
		break;

	case EMCONFT_GUILD:
		{
			//	Note : �ڱ� Ŭ������ ���.
			m_sCLUB.DELCONFT_MEMBER ( dwID );

			//	Note : ���� Ŭ������ ���.
			m_sCONFTING.DEL_CONFT_MEMBER ( dwID );
		}
		break;
	};

	return;
}

void GLCharacter::NewConftBoundEffect ( const EMCONFT_TYPE emCONFT )
{
	//	Note : ����Ʈ ����.
	//
	DxEffGroupPlayer::GetInstance().DeleteAllEff ( GLCONST_CHAR::strCONFRONT_BOUND.c_str() );

	D3DXMATRIX matTrans, matRotY;
	D3DXVECTOR3 vDist;
	D3DXMatrixIdentity ( &matTrans );

	for ( float fRotY=0.0f; fRotY<(D3DX_PI*2.0f); fRotY += (D3DX_PI*2.0f/24.0f) )
	{
		vDist = D3DXVECTOR3(1,0,0);
		D3DXMatrixRotationY(&matRotY,fRotY);
		D3DXVec3TransformCoord(&vDist,&vDist,&matRotY);

		float fCONFT_DIST(GLCONST_CHAR::fCONFRONT_ONE_DIST);
		switch ( emCONFT )
		{
		case EMCONFT_ONE:
			fCONFT_DIST = GLCONST_CHAR::fCONFRONT_ONE_DIST;
			break;
		case EMCONFT_PARTY:
			fCONFT_DIST = GLCONST_CHAR::fCONFRONT_PY_DIST;
			break;

		case EMCONFT_GUILD:
			fCONFT_DIST = GLCONST_CHAR::fCONFRONT_CLB_DIST;
			break;
		};

		vDist = m_sCONFTING.vPosition + vDist * fCONFT_DIST;

		BOOL bCollision(FALSE);
		D3DXVECTOR3 vCollision;
		DWORD dwCollisionID;

		NavigationMesh* pNaviMesh = GLGaeaClient::GetInstance().GetActiveMap()->GetNaviMesh();
		pNaviMesh->IsCollision(vDist+D3DXVECTOR3(0,10000.0f,0),vDist+D3DXVECTOR3(0,-10000.0f,0),vCollision,dwCollisionID,bCollision);

		matTrans._41 = vDist.x;
		matTrans._42 = vCollision.y;
		matTrans._43 = vDist.z;

		DxEffGroupPlayer::GetInstance().NewEffGroup ( GLCONST_CHAR::strCONFRONT_BOUND.c_str(), matTrans );
	}
}

void GLCharacter::DelConftBoundEffect ()
{
	DxEffGroupPlayer::GetInstance().DeleteAllEff ( GLCONST_CHAR::strCONFRONT_BOUND.c_str() );
}

BOOL GLCharacter::IsVaildTradeInvenSpace ()
{
	GLInventory &sTradeBoxTar = GLTradeClient::GetInstance().GetTarTradeBox();

	GLInventory sInvenTemp;
	sInvenTemp.SetAddLine ( m_cInventory.GETAddLine(), true );
	sInvenTemp.Assign ( m_cInventory );

	//	Note : �ڽ��� ��ȯ ��Ͽ� �ö� �������� �ι꿡�� ����.
	//
	GLInventory &sTradeBoxMy = GLTradeClient::GetInstance().GetMyTradeBox();
	GLInventory::CELL_MAP* pItemListMy = sTradeBoxMy.GetItemList();

	GLInventory::CELL_MAP_ITER iter = pItemListMy->begin();
	GLInventory::CELL_MAP_ITER iter_end = pItemListMy->end();
	for ( ; iter!=iter_end; ++iter )
	{
		SINVENITEM* pTradeItem = (*iter).second;

		BOOL bOk = sInvenTemp.DeleteItem ( pTradeItem->wBackX, pTradeItem->wBackY );
		if ( !bOk )		return FALSE;
	}

	//	Note : ������ ��ȯ ��ǰ�� ��� ���� �ִ��� �˻�.
	//
	GLInventory::CELL_MAP* pItemListTar = sTradeBoxTar.GetItemList();

	iter = pItemListTar->begin();
	iter_end = pItemListTar->end();
	for ( ; iter!=iter_end; ++iter )
	{
		SINVENITEM* pTradeItem = (*iter).second;

		SITEM *pItem = GLItemMan::GetInstance().GetItem ( pTradeItem->sItemCustom.sNativeID );
		if ( !pItem )	return FALSE;

		WORD wPosX = 0, wPosY = 0;
		BOOL bOk = sInvenTemp.FindInsrtable ( pItem->sBasicOp.wInvenSizeX, pItem->sBasicOp.wInvenSizeY, wPosX, wPosY );
		if ( !bOk )		return FALSE;

		bOk = sInvenTemp.InsertItem ( pTradeItem->sItemCustom, wPosX, wPosY );
		if ( !bOk )		return FALSE;
	}
	
	return TRUE;
}

//----------------------------------------------------------------------------------------------------------------------------------
//								H	a	i	r				S	t	y	l	e	 &&	 C	o	l	o	r
//----------------------------------------------------------------------------------------------------------------------------------
void GLCharacter::HairStyleInitData()
{
	m_bEnableHairSytle = TRUE;
	
	m_wHairStyleTEMP = m_wHair;

	// �÷� ��ȭ ���� ��� �ǵ��� �ʴ´�.
	if( !m_bEnableHairColor )
	{
		m_wHairColorTEMP = m_wHairColor;
	}
}

void GLCharacter::HairColorInitData()
{
	m_bEnableHairColor = TRUE;

	m_wHairColorTEMP = m_wHairColor;

	// ��Ÿ�� ��ȭ ���� ��� �ǵ��� �ʴ´�.
	if( !m_bEnableHairSytle )
	{
		m_wHairStyleTEMP = m_wHair;
	}
}

void GLCharacter::HairStyleChange( WORD wStyle )
{
	m_wHairStyleTEMP = wStyle; 

	HairStyleUpdate();
}

void GLCharacter::HairColorChange( WORD wColor )
{ 
	m_wHairColorTEMP = wColor; 

	HairColorUpdate();
}

void GLCharacter::HairStyleUpdate()
{
	EMCHARINDEX emIndex = CharClassToIndex(m_emClass);
	DxSkinCharData* pSkinChar = DxSkinCharDataContainer::GetInstance().FindData ( GLCONST_CHAR::szCharSkin[emIndex] );
	if ( !pSkinChar )	return;

	const GLCONST_CHARCLASS &sCONST = GLCONST_CHAR::cCONSTCLASS[emIndex];

	// ��Ÿ��.
	if ( sCONST.dwHAIRNUM > m_wHairStyleTEMP )
	{
		std::string strHAIR_CPS = sCONST.strHAIR_CPS[m_wHairStyleTEMP];
	
		PDXCHARPART pCharPart = NULL;
		pCharPart = m_pSkinChar->GetPiece(PIECE_HAIR);		//	���� ���� ��Ų.

		if( pCharPart && strcmp(strHAIR_CPS.c_str(),pCharPart->m_szFileName) )
		{
			m_pSkinChar->SetPiece( strHAIR_CPS.c_str(), m_pd3dDevice, NULL, NULL, TRUE );
		}
	}

	// Note : �̰��� ȣ���ϸ鼭.. �Ӹ����� �����·� �ٲ�� ������.
	//		�׷��� FALSE ȣ��� �Ӹ������ �ȹٲ�� �Ѵ�.
	UpdateSuit( FALSE, TRUE );
}

void GLCharacter::HairColorUpdate()
{
	EMCHARINDEX emIndex = CharClassToIndex(m_emClass);
	DxSkinCharData* pSkinChar = DxSkinCharDataContainer::GetInstance().FindData ( GLCONST_CHAR::szCharSkin[emIndex] );
	if ( !pSkinChar )	return;

	m_pSkinChar->SetHairColor( m_wHairColorTEMP );
}

void GLCharacter::FaceStyleInitData()
{
	m_bEnableFaceStyle = TRUE;
	
	m_wFaceStyleTEMP = m_wFace;
}

void GLCharacter::FaceStyleChange( WORD wStyle )
{
	m_wFaceStyleTEMP = wStyle; 

	FaceStyleUpdate();
}

void GLCharacter::FaceStyleUpdate()
{
	EMCHARINDEX emIndex = CharClassToIndex(m_emClass);
	DxSkinCharData* pSkinChar = DxSkinCharDataContainer::GetInstance().FindData ( GLCONST_CHAR::szCharSkin[emIndex] );
	if ( !pSkinChar )	return;

	const GLCONST_CHARCLASS &sCONST = GLCONST_CHAR::cCONSTCLASS[emIndex];

	// ��
	if ( sCONST.dwHEADNUM > m_wFaceStyleTEMP )
	{
		std::string strHEAD_CPS = sCONST.strHEAD_CPS[m_wFaceStyleTEMP];
	
		PDXCHARPART pCharPart = NULL;
		pCharPart = m_pSkinChar->GetPiece(PIECE_HEAD);		//	���� ���� ��Ų.

		if ( pCharPart && strcmp(strHEAD_CPS.c_str(),pCharPart->m_szFileName) )
		{
			m_pSkinChar->SetPiece ( strHEAD_CPS.c_str(), m_pd3dDevice, 0x0, 0, TRUE );
		}
	}

	// Note : �̰��� ȣ���ϸ鼭.. �Ӹ����� �����·� �ٲ�� ������.
	//		�׷��� FALSE ȣ��� �Ӹ������ �ȹٲ�� �Ѵ�.
	UpdateSuit( TRUE, FALSE );
}

BOOL GLCharacter::IsMarketClick( DWORD dwGaeaID )
{
	for( int i = 0; i < ( int ) m_vecMarketClick.size(); i++ )
	{
		if( m_vecMarketClick[ i ] == dwGaeaID )
		{
			return TRUE;
		}
	}
	return FALSE;
}

void GLCharacter::InsertMarketClick( DWORD dwGaeaID )
{
	m_vecMarketClick.push_back( dwGaeaID );
}

void GLCharacter::InitAllSkillFact ()
{
	for ( int i=0; i<EMBLOW_MULTI; ++i )		DISABLEBLOW ( i );
	for ( int i=0; i<SKILLFACT_SIZE; ++i )		DISABLESKEFF ( i );

	m_dwTransfromSkill = SNATIVEID::ID_NULL;

	FACTEFF::DeleteEffect ( STARGETID(CROW_PC,m_dwGaeaID,m_vPos), m_pSkinChar, m_sSKILLFACT, m_sSTATEBLOWS );
}

D3DXVECTOR3 GLCharacter::GetPosBodyHeight ()
{ 
	float fHeight = m_fHeight * m_fScaleRange;

	/*change scale card, Juver, 2018/01/03 */
	if ( m_bChangeCharScale )
		fHeight = m_fHeight * m_fActiveCharScale;

	/*vehicle system, Juver, 2017/08/09 */
	if ( m_bVehicle )
	{
		int emType = m_sVehicle.m_emTYPE;
		if ( emType == VEHICLE_TYPE_BOARD )	fHeight += 10.0f;
	}
	if ( m_bPassenger )
	{
		int emType = m_sVehicle.m_emTYPE;
		if ( emType == VEHICLE_TYPE_BOARD )	fHeight += 20.0f;
	}

	return D3DXVECTOR3( m_vPos.x, m_vPos.y+fHeight, m_vPos.z ); 
}

void GLCharacter::GetSkinAABB( D3DXVECTOR3& vMin, D3DXVECTOR3& vMax )
{ 
	if( m_pSkinChar )
		m_pSkinChar->GetAABBBox( vMax, vMin );
}

float GLCharacter::GetSkinScale()
{ 
	if( !m_pSkinChar )	return 1.0f;
	return m_pSkinChar->GetScale();
}

float GLCharacter::GetSkinHeight()
{ 
	if( !m_pSkinChar )	return 20.0f;
	return m_pSkinChar->m_fHeight;
}

LONGLONG GLCharacter::GetCalcTaxiCharge( int nSelectMap, int nSelectStop )
{
	GLTaxiStation& sTaxiStation = GLTaxiStation::GetInstance();

	STAXI_MAP* pTaxiMap = sTaxiStation.GetTaxiMap( nSelectMap );
	if ( !pTaxiMap )
	{
		GASSERT ( 0 && "pTaxiMap�� ã���� �����ϴ�." );
		return 0;
	}

	STAXI_STATION* pSTATION = pTaxiMap->GetStation( nSelectStop );
	if ( !pSTATION )
	{
		GASSERT ( 0 && "STATION�� ã�� �� �����ϴ�." );
		return 0;
	}

	DWORD dwCurMapID = GLGaeaClient::GetInstance().GetActiveMapID().dwID;
	LONGLONG dwCharge = sTaxiStation.GetBasicCharge();

	if ( pSTATION->dwMAPID != dwCurMapID ) dwCharge += pSTATION->dwMapCharge;

	PLANDMANCLIENT pLand = GLGaeaClient::GetInstance().GetActiveMap();
	if ( pLand )
	{
		volatile float fSHOP_RATE = GetBuyRate();
		volatile float fSHOP_RATE_C = fSHOP_RATE * 0.01f;
		dwCharge = LONGLONG ( (float)dwCharge * fSHOP_RATE_C );
	}

	return dwCharge;
}

bool GLCharacter::IsCoolTime( SNATIVEID sNativeID )
{
	__time64_t tCurTime = GLGaeaClient::GetInstance().GetCurrentTime().GetTime();
	__time64_t tCoolTime = GetMaxCoolTime( sNativeID );

	if ( tCurTime < tCoolTime ) return true;

	return false;
}

bool GLCharacter::CheckCoolTime( SNATIVEID sNativeID )
{

	if ( IsCoolTime ( sNativeID ) )
	{
		SITEM* pItem = GLItemMan::GetInstance().GetItem ( sNativeID );
		if ( !pItem )	return true;

		CInnerInterface::GetInstance().PrintMsgText ( NS_UITEXTCOLOR::DISABLE, ID2GAMEINTEXT("ITEM_COOLTIME"), pItem->GetName() );
		return true;
	}

	return false;
}

__time64_t	GLCharacter::GetMaxCoolTime ( SNATIVEID sNativeID )
{
	//	������ ���� ������.
	SITEM* pItem = GLItemMan::GetInstance().GetItem ( sNativeID );
	if ( !pItem )			return 0;

	ITEM_COOLTIME* pCoolTimeType = GetCoolTime( (DWORD) pItem->sBasicOp.emItemType, EMCOOL_ITEMTYPE );
	ITEM_COOLTIME* pCoolTimeID = GetCoolTime( pItem->sBasicOp.sNativeID.dwID, EMCOOL_ITEMID );

	__time64_t tCoolType = 0;
	__time64_t tCoolID = 0;

	if ( pCoolTimeType )	tCoolType = pCoolTimeType->tCoolTime;
	if ( pCoolTimeID )		tCoolID = pCoolTimeID->tCoolTime;

	return (tCoolType > tCoolID) ? tCoolType : tCoolID;
}

ITEM_COOLTIME*	GLCharacter::GetCoolTime ( SNATIVEID sNativeID )
{
	//	������ ���� ������.
	SITEM* pItem = GLItemMan::GetInstance().GetItem ( sNativeID );
	if ( !pItem )			return 0;

	ITEM_COOLTIME* pCoolTimeType = GetCoolTime( (DWORD) pItem->sBasicOp.emItemType, EMCOOL_ITEMTYPE );
	ITEM_COOLTIME* pCoolTimeID = GetCoolTime( pItem->sBasicOp.sNativeID.dwID, EMCOOL_ITEMID );

	__time64_t tCoolType = 0;
	__time64_t tCoolID = 0;

	if ( pCoolTimeType )	tCoolType = pCoolTimeType->tCoolTime;
	if ( pCoolTimeID )		tCoolID = pCoolTimeID->tCoolTime;

	return (tCoolType > tCoolID) ? pCoolTimeType : pCoolTimeID;
}



ITEM_COOLTIME*	GLCharacter::GetCoolTime( DWORD dwCoolID, EMCOOL_TYPE emCoolType )
{
	if ( emCoolType == EMCOOL_ITEMID )
	{
		COOLTIME_MAP_ITER pos = m_mapCoolTimeID.find(dwCoolID);
		if ( pos==m_mapCoolTimeID.end() )		return NULL;
		
		return &(*pos).second;
	}
	else if ( emCoolType == EMCOOL_ITEMTYPE )
	{
		COOLTIME_MAP_ITER pos = m_mapCoolTimeType.find(dwCoolID);
		if ( pos==m_mapCoolTimeType.end() )		return NULL;
		
		return &(*pos).second;
	}
	else	
		return NULL;
}

bool GLCharacter::SetCoolTime ( ITEM_COOLTIME& sCoolTime, EMCOOL_TYPE emCoolType )
{
	if ( emCoolType == EMCOOL_ITEMID )
	{
		m_mapCoolTimeID[sCoolTime.dwCoolID] = sCoolTime;
	}
	else if( emCoolType == EMCOOL_ITEMTYPE )
	{
		m_mapCoolTimeType[sCoolTime.dwCoolID] = sCoolTime;
	}

	return true;
}

const SITEMCUSTOM GLCharacter::GET_ITEM_MIX( int nIndex )
{
	SITEMCUSTOM sItemCustom;
	sItemCustom.sNativeID = NATIVEID_NULL();

	if( !m_sItemMixPos[nIndex].VALID() )
		return sItemCustom;

	SINVENITEM* pResistItem = m_cInventory.GetItem( m_sItemMixPos[nIndex].wPosX, m_sItemMixPos[nIndex].wPosY );
	if( !pResistItem )
		return sItemCustom;

	sItemCustom = pResistItem->sItemCustom;

	return sItemCustom;
}

void GLCharacter::SetItemMixMoveItem( int nIndex )
{
	if ( nIndex >= ITEMMIX_ITEMNUM )
	{
		m_sPreInventoryItem.RESET();
		return;
	}

	if( m_sPreInventoryItem.VALID() )
	{
		for ( int i = 0; i < ITEMMIX_ITEMNUM; ++i )
		{
			if ( m_sItemMixPos[i].wPosX == m_sPreInventoryItem.wPosX &&
				m_sItemMixPos[i].wPosY == m_sPreInventoryItem.wPosY )
			{
				m_sPreInventoryItem.RESET();
				return;
			}

		}

		m_sItemMixPos[nIndex].SET( m_sPreInventoryItem.wPosX, m_sPreInventoryItem.wPosY );
		
		m_sPreInventoryItem.RESET();
	}
	
	return;
}

void GLCharacter::ReSetItemMixItem( int nIndex )
{
	if ( nIndex >= ITEMMIX_ITEMNUM || m_sPreInventoryItem.VALID() )
	{
		m_sPreInventoryItem.RESET();
		return;
	}

	m_sItemMixPos[nIndex].RESET();
}

void GLCharacter::ResetItemMix()
{
	for ( int i = 0; i < ITEMMIX_ITEMNUM; ++i ) 
	{
		m_sItemMixPos[i].RESET();
	}
	m_sPreInventoryItem.RESET();
}

bool GLCharacter::ValidItemMixOpen()
{
	if ( CInnerInterface::GetInstance().IsVisibleGroup( ITEM_MIX_INVEN_WINDOW ) 
		|| CInnerInterface::GetInstance().IsVisibleGroup( ITEM_MIX_WINDOW ) )
		return true;
	return false;
}

DWORD GLCharacter::GetItemMixMoney()
{
	ITEM_MIX sItemMix;

	for( int i = 0; i < ITEMMIX_ITEMNUM; ++i ) 
	{
		sItemMix.sMeterialItem[i].sNID = GET_ITEM_MIX( i ).sNativeID;

		if( sItemMix.sMeterialItem[i].sNID != NATIVEID_NULL() )
			sItemMix.sMeterialItem[i].nNum = GET_ITEM_MIX( i ).wTurnNum;
	}

	GLItemMixMan::GetInstance().SortMeterialItem( sItemMix );

	const ITEM_MIX* pItemMix = GLItemMixMan::GetInstance().GetItemMix( sItemMix );
	if ( !pItemMix )
	{
		/*ufdev itemmix diag*/
		// The client could not find a recipe for the items in the mix window (this is where the
		// "cannot mix" message comes from; nothing is sent to the server). Log what it searched for.
		char szSlots[300] = {0};
		size_t nUsed = 0;
		for( int i = 0; i < ITEMMIX_ITEMNUM; ++i )
		{
			if( sItemMix.sMeterialItem[i].sNID == NATIVEID_NULL() ) continue;
			int nWrote = _snprintf( szSlots + nUsed, sizeof(szSlots) - 1 - nUsed, "[%d.%d x%u] ",
				(int)sItemMix.sMeterialItem[i].sNID.wMainID, (int)sItemMix.sMeterialItem[i].sNID.wSubID,
				(unsigned)sItemMix.sMeterialItem[i].nNum );
			if( nWrote < 0 ) break;
			nUsed += nWrote;
		}
		static char szLast[300] = {0};	// log only when the searched items change
		if( strcmp( szLast, szSlots ) != 0 )
		{
			strcpy( szLast, szSlots );
			CDebugSet::ToLogFile( "ItemMix client: no recipe found. recipesLoaded=%u searched(sorted)=%s",
				(unsigned)GLItemMixMan::GetInstance().GetItemMixCount(), szSlots );
		}
		return UINT_MAX;
	}

	return pItemMix->dwPrice;
}

bool GLCharacter::ValidWindowOpen()
{
	if ( ValidRebuildOpen() )					return true;	// ITEMREBUILD_MARK
	if ( ValidGarbageOpen() )					return true;	// ������
	if ( ValidItemMixOpen() )					return true;	// ������ ����
	if ( IsOpenMiniGame() )						return true;	// �̴ϰ���
	if ( GLTradeClient::GetInstance().Valid() )	return true;
	if ( ValidItemCompoundOpen() )				return true;	/*product item, Juver, 2017/10/17 */
	if ( ValidItemTransferOpen() )				return true;	/*item transfer card, Juver, 2018/01/18 */

	return false;
}

void GLCharacter::UpdateTargetEffect()
{
	bool bCancel = true;

	if ( RANPARAM::bTargetEffect )
	{
		if ( m_sACTARTarget.sTARID != STARGETID() )
		{
			GLCOPY* pActorTarget = GLGaeaClient::GetInstance().GetCopyActor ( m_sACTARTarget.sTARID );
			if ( pActorTarget )
			{
				STARGETID sTargetID ( m_sACTARTarget.sTARID.emCrow, m_sACTARTarget.sTARID.dwID, m_sACTARTarget.sTARID.vPos );
				D3DXMATRIX  matTrans, matScale, matWorld;
				D3DXVECTOR3 vMin, vMax;
				pActorTarget->GetSkinAABB( vMin, vMax );
				D3DXMatrixTranslation ( &matTrans, m_sACTARTarget.sTARID.vPos.x, m_sACTARTarget.sTARID.vPos.y, m_sACTARTarget.sTARID.vPos.z );
				D3DXMatrixScaling( &matScale, vMax.x/4.f, vMax.y/4.f, vMax.z/4.f );
				D3DXMatrixMultiply( &matWorld, &matScale, &matTrans );
				DxEffExtra::GetInstance().NewTargetEff ( GLCONST_CHAR::strTARGET_EFFECT.c_str(), matWorld, &sTargetID );

				D3DXVECTOR3	vTarPos = GLGaeaClient::GetInstance().GetTargetPos( m_sACTARTarget.sTARID );
				if ( vTarPos != VERROR() )
					m_sACTARTarget.sTARID.vPos = vTarPos;

				bCancel = false;
			}
		}
	}

	if ( bCancel )
	{
		DxEffExtra::GetInstance().RemoveTargetEffect( GLCONST_CHAR::strTARGET_EFFECT.c_str() );
		m_sACTARTarget = SACTIONTAR();
	}
}

BOOL GLCharacter::IsNpcQuest( DWORD dwGlobID )
{
	PGLCROWCLIENT pCrow = GLGaeaClient::GetInstance().GetActiveMap()->GetCrow ( dwGlobID );
	if ( !pCrow )		return FALSE;
	if ( !pCrow->IsValidBody() )		return FALSE;
	if ( !pCrow->IsHaveVisibleBody() )	return FALSE;
	if ( pCrow->m_pCrowData->m_emCrow != CROW_NPC ) return FALSE;

	SNATIVEID sIDCROW = pCrow->m_pCrowData->sNativeID;

	BOOL bFIND = FALSE;
	GLQuestPlay::MAPQUEST QuestProcMap = m_cQuestPlay.GetQuestProc();
	GLQuestPlay::MAPQUEST_ITER iterQuestProg = QuestProcMap.begin();
	for ( ; iterQuestProg != QuestProcMap.end (); ++iterQuestProg )
	{
		GLQUESTPROG* pQuestProg = (*iterQuestProg).second;
		if ( !pQuestProg ) continue;
		DWORD dwQuestID = pQuestProg->m_sNID.dwID;
		GLQUEST* pQuest = GLQuestMan::GetInstance().Find ( dwQuestID );
		if ( !pQuest ) continue;
		DWORD dwCurrentStep = pQuestProg->m_dwSTEP;
		GLQUEST_STEP* pQuestStep = pQuest->GetSTEP ( dwCurrentStep );
		if ( !pQuestStep )	continue;
		if ( !pQuestStep->IsNEED_NPCTALK() ) continue;
		if ( pQuestStep->m_dwNID_NPCTALK == sIDCROW.dwID )
		{
			//verify if able to talk to this npc
			//verify if quest id and quest step exist on this npc
			CNpcDialogueSet		m_DialogueSet;
			//client dont have dialogset data in m_pCrowdata so we need to load it
			BOOL bLoad = m_DialogueSet.Load ( pCrow->m_pCrowData->GetTalkFile() );
			if ( !bLoad )	continue;
			CNpcDialogueSet::DIALOGMAP* pDialogueMap = m_DialogueSet.GetDialogueMap();
			CNpcDialogueSet::DIALOGMAP_IT iterDialogMap = pDialogueMap->begin();
			for( ; iterDialogMap != pDialogueMap->end(); ++iterDialogMap )
			{
				CNpcDialogue* pNpcDialogue = (*iterDialogMap).second;
				if ( !pNpcDialogue )	continue;
				DWORD dwIndex = pNpcDialogue->FindConditionSatisfied (this);
				if ( dwIndex==UINT_MAX )	continue;
				CNpcDialogueCase* pCase = pNpcDialogue->GetDlgCase(dwIndex);	
				if ( !pCase )	continue;
				CNpcTalkControl* pNpcTalkControl = pCase->GetTalkControl ();
				if ( !pNpcTalkControl )	continue;
	
				CNpcTalkControl::NPCMAP* pMap = pNpcTalkControl->GetTalkMap ();
				CNpcTalkControl::NPCMAP_IT iterTalkControl = pMap->begin();
				for ( ; iterTalkControl != pMap->end(); ++iterTalkControl )
				{
					SNpcTalk* pNpcTalk = (*iterTalkControl).second;
					if ( !pNpcTalk )	continue;
					if ( !pNpcTalk->DoTEST(this) )	continue;
					if ( pNpcTalk->m_nACTION != SNpcTalk::EM_QUEST_STEP )	continue;
					if ( pNpcTalk->m_dwACTION_PARAM1 != dwQuestID )	continue;
					if ( pNpcTalk->m_dwACTION_PARAM2 != dwCurrentStep )	continue;

					bFIND = true;	
					break;		
				}		

				if ( bFIND )	
					break;
			}
		}

		if ( bFIND )	
			break;
	}

	return bFIND;
}

void GLCharacter::UpdateNPCQuestEffect()
{
	GLCROWCLIENTLIST *pCrowList = GLGaeaClient::GetInstance().GetActiveMap()->GetCrowList ();
	if ( !pCrowList )	return;
	GLCROWCLIENTNODE *pCrowCur = pCrowList->m_pHead;
	for ( ; pCrowCur; pCrowCur = pCrowCur->pNext )
	{
		PGLCROWCLIENT pCrow = pCrowCur->Data;
		if ( pCrow )
		{
			if ( !pCrow )		continue;
			if ( !pCrow->IsValidBody() )		continue;
			if ( !pCrow->IsHaveVisibleBody() )	continue;
			if ( pCrow->m_pCrowData->m_emCrow != CROW_NPC ) continue;

			BOOL bHaveQuest = IsNpcQuest( pCrow->m_dwGlobID );
			if ( bHaveQuest )
			{
				STARGETID sTARID ( CROW_NPC, pCrow->m_dwGlobID, pCrow->GetPosition() );
				BOOL bExisting = DxEffExtra::GetInstance().FindPassiveEffect( GLCONST_CHAR::strCOMPLETE_NPC_EFFECT.c_str(), sTARID );
				if ( !bExisting ) 
				{
					D3DXMATRIX  matTrans;
					D3DXMatrixTranslation ( &matTrans, pCrow->GetPosition().x, pCrow->GetPosition().y, pCrow->GetPosition().z );
					matTrans._42 += pCrow->GetSkinHeight();
					DxEffExtra::GetInstance().PassiveEffect ( GLCONST_CHAR::strCOMPLETE_NPC_EFFECT.c_str(), matTrans, sTARID );
				}
			}
			else
			{
				STARGETID sTARID ( CROW_NPC, pCrow->m_dwGlobID, pCrow->GetPosition() );
				DxEffExtra::GetInstance().DeletePassiveEffect ( GLCONST_CHAR::strCOMPLETE_NPC_EFFECT.c_str(),sTARID );
			}
		}
	}
}

/*itemfood system, Juver, 2017/05/25 */
BOOL GLCharacter::ItemFoodAdd ( SNATIVEID skill_id, WORD wLevel, WORD wSLOT )
{
	PGLSKILL pSkill = GLSkillMan::GetInstance().GetData ( skill_id.wMainID, skill_id.wSubID );
	if ( !pSkill )				return FALSE;
	if ( wLevel >= SKILL::MAX_LEVEL )	return FALSE;
	if ( wSLOT >= FITEMFACT_SIZE )	return FALSE;
	SKILL::CDATA_LVL &sSKILL_DATA = pSkill->m_sAPPLY.sDATA_LVL[wLevel];

	BOOL bHOLD = FALSE;
	SFITEMFACT sSKILLEF;
	switch ( pSkill->m_sAPPLY.emBASIC_TYPE )
	{
	case SKILL::EMFOR_VARHP:
	case SKILL::EMFOR_VARMP:
	case SKILL::EMFOR_VARSP:
	case SKILL::EMFOR_DEFENSE:
	case SKILL::EMFOR_HITRATE:
	case SKILL::EMFOR_AVOIDRATE:
	case SKILL::EMFOR_VARAP:
	case SKILL::EMFOR_VARDAMAGE:
	case SKILL::EMFOR_VARDEFENSE:
	case SKILL::EMFOR_PA:
	case SKILL::EMFOR_SA:
	case SKILL::EMFOR_MA:
	case SKILL::EMFOR_RESIST:
	case SKILL::EMFOR_SUMMONTIME: /*summon time, Juver, 2017/12/12 */
		bHOLD = TRUE;
		sSKILLEF.emTYPE = pSkill->m_sAPPLY.emBASIC_TYPE;
		sSKILLEF.fMVAR = sSKILL_DATA.fBASIC_VAR;
		break;
	};

	for( int nImpact=0; nImpact<SKILL::MAX_IMPACT; ++nImpact )
	{
		if ( pSkill->m_sAPPLY.sImpacts[nImpact].emADDON != EMIMPACTA_NONE )
		{
			bHOLD = TRUE;
			sSKILLEF.sImpacts[nImpact].emADDON = pSkill->m_sAPPLY.sImpacts[nImpact].emADDON;
			sSKILLEF.sImpacts[nImpact].fADDON_VAR = pSkill->m_sAPPLY.sImpacts[nImpact].fADDON_VAR[wLevel];
		}
	}

	for( int nSpec=0; nSpec<SKILL::MAX_SPEC; ++nSpec )
	{
		switch ( pSkill->m_sAPPLY.sSpecs[nSpec].emSPEC )
		{
		case EMSPECA_REFDAMAGE:
		case EMSPECA_NONBLOW:
		case EMSPECA_PIERCE:
		case EMSPECA_TARRANGE:
		case EMSPECA_MOVEVELO:
		case EMSPECA_ATTACKVELO:
		case EMSPECA_SKILLDELAY:
		case EMSPECA_PSY_DAMAGE_REDUCE:
		case EMSPECA_MAGIC_DAMAGE_REDUCE:
		case EMSPECA_PSY_DAMAGE_REFLECTION:
		case EMSPECA_MAGIC_DAMAGE_REFLECTION:
		case EMSPECA_DEFENSE_SKILL_ACTIVE:
		case EMSPECA_CHANGE_ATTACK_RANGE:	/*skill range spec logic, Juver, 2017/06/06 */
		case EMSPECA_CHANGE_APPLY_RANGE:	/*skill range spec logic, Juver, 2017/06/06 */
		case EMSPECA_TALK_TO_NPC:			/*npc talk buff, Juver, 2017/10/03 */
			bHOLD = TRUE;
			sSKILLEF.sSpecs[nSpec].emSPEC = pSkill->m_sAPPLY.sSpecs[nSpec].emSPEC;
			sSKILLEF.sSpecs[nSpec].fSPECVAR1 = pSkill->m_sAPPLY.sSpecs[nSpec].sSPEC[wLevel].fVAR1;
			sSKILLEF.sSpecs[nSpec].fSPECVAR2 = pSkill->m_sAPPLY.sSpecs[nSpec].sSPEC[wLevel].fVAR2;
			sSKILLEF.sSpecs[nSpec].dwSPECFLAG = pSkill->m_sAPPLY.sSpecs[nSpec].sSPEC[wLevel].dwFLAG;
			sSKILLEF.sSpecs[nSpec].dwNativeID = pSkill->m_sAPPLY.sSpecs[nSpec].sSPEC[wLevel].dwNativeID;
			break;
		};
	}

	if ( bHOLD )
	{
		sSKILLEF.sNATIVEID	= skill_id;
		sSKILLEF.wLEVEL		= wLevel;
		sSKILLEF.fAGE		= sSKILL_DATA.fLIFE;

		m_sFITEMFACT[wSLOT] = sSKILLEF;

		return TRUE;
	}

	GASSERT ( 0 && "���� ��ų������ ��ȿ���� ����." );
	return FALSE;
}

/*vehicle booster system, Juver, 2017/08/11 */
void GLCharacter::VehicleBoosterStart()
{
	if ( GLTradeClient::GetInstance().Valid() ) return;

	if ( !m_bVehicle )				return;
	if ( !m_sVehicle.m_bBooster )	return;
	if ( m_bBoosterStart )	return;

	if ( m_bBoosterCharge )
	{
		CInnerInterface::GetInstance().PrintMsgTextDlg ( NS_UITEXTCOLOR::DISABLE, ID2GAMEINTEXT("BIKE_BOOSTER_NOT_READY") );
		return;
	}

	GLMSG::SNETPC_REQ_VEHICLE_BOOSTER netmsgfield;
	netmsgfield.bStart = true;
	NETSENDTOFIELD ( &netmsgfield );
}

/*vehicle booster system, Juver, 2017/08/11 */
void GLCharacter::VehicleBoosterStateOn()
{
	if ( IsSTATE( EM_ACT_VEHICLE_BOOSTER ))	return;

	SetSTATE(EM_ACT_VEHICLE_BOOSTER);

	GLMSG::SNETPC_ACTSTATE NetMsg;
	NetMsg.dwActState = m_dwActState;
	NETSEND ( (NET_MSG_GENERIC*) &NetMsg );
}

/*vehicle booster system, Juver, 2017/08/12 */
void GLCharacter::VehicleBoosterStateOff()
{
	if ( !IsSTATE( EM_ACT_VEHICLE_BOOSTER ))	return;

	ReSetSTATE(EM_ACT_VEHICLE_BOOSTER);

	GLMSG::SNETPC_ACTSTATE NetMsg;
	NetMsg.dwActState = m_dwActState;
	NETSEND ( (NET_MSG_GENERIC*) &NetMsg );
}

/*system buffs, Juver, 2017/09/04 */
BOOL GLCharacter::SystemBuffAdd ( SNATIVEID skill_id, WORD wLevel, WORD wSLOT )
{
	if ( wSLOT >= SYSTEM_BUFF_SIZE )		return FALSE;
	m_sSYSTEM_BUFF[wSLOT].RESET();

	if ( skill_id == NATIVEID_NULL() )	return FALSE;

	PGLSKILL pSkill = GLSkillMan::GetInstance().GetData ( skill_id.wMainID, skill_id.wSubID );
	if ( !pSkill )						return FALSE;
	if ( wLevel >= SKILL::MAX_LEVEL )	return FALSE;

	SKILL::CDATA_LVL &sSKILL_DATA = pSkill->m_sAPPLY.sDATA_LVL[wLevel];

	BOOL bHOLD = FALSE;
	SSYSTEM_BUFF ssystem_buff;
	switch ( pSkill->m_sAPPLY.emBASIC_TYPE )
	{
	case SKILL::EMFOR_VARHP:
	case SKILL::EMFOR_VARMP:
	case SKILL::EMFOR_VARSP:
	case SKILL::EMFOR_DEFENSE:
	case SKILL::EMFOR_HITRATE:
	case SKILL::EMFOR_AVOIDRATE:
	case SKILL::EMFOR_VARAP:
	case SKILL::EMFOR_VARDAMAGE:
	case SKILL::EMFOR_VARDEFENSE:
	case SKILL::EMFOR_PA:
	case SKILL::EMFOR_SA:
	case SKILL::EMFOR_MA:
	case SKILL::EMFOR_RESIST:
	case SKILL::EMFOR_SUMMONTIME: /*summon time, Juver, 2017/12/12 */
		bHOLD = TRUE;
		ssystem_buff.emTYPE = pSkill->m_sAPPLY.emBASIC_TYPE;
		ssystem_buff.fMVAR = sSKILL_DATA.fBASIC_VAR;
		break;
	};

	for( int nImpact=0; nImpact<SKILL::MAX_IMPACT; ++nImpact )
	{
		if ( pSkill->m_sAPPLY.sImpacts[nImpact].emADDON != EMIMPACTA_NONE )
		{
			bHOLD = TRUE;
			ssystem_buff.sImpacts[nImpact].emADDON = pSkill->m_sAPPLY.sImpacts[nImpact].emADDON;
			ssystem_buff.sImpacts[nImpact].fADDON_VAR = pSkill->m_sAPPLY.sImpacts[nImpact].fADDON_VAR[wLevel];
		}
	}

	for( int nSpec=0; nSpec<SKILL::MAX_SPEC; ++nSpec )
	{
		switch ( pSkill->m_sAPPLY.sSpecs[nSpec].emSPEC )
		{
		case EMSPECA_REFDAMAGE:
		case EMSPECA_NONBLOW:
		case EMSPECA_PIERCE:
		case EMSPECA_TARRANGE:
		case EMSPECA_MOVEVELO:
		case EMSPECA_ATTACKVELO:
		case EMSPECA_SKILLDELAY:
		case EMSPECA_PSY_DAMAGE_REDUCE:
		case EMSPECA_MAGIC_DAMAGE_REDUCE:
		case EMSPECA_PSY_DAMAGE_REFLECTION:
		case EMSPECA_MAGIC_DAMAGE_REFLECTION:
		case EMSPECA_DEFENSE_SKILL_ACTIVE:
		case EMSPECA_CHANGE_ATTACK_RANGE:	/*skill range spec logic, Juver, 2017/06/06 */
		case EMSPECA_CHANGE_APPLY_RANGE:	/*skill range spec logic, Juver, 2017/06/06 */
		case EMSPECA_TALK_TO_NPC:			/*npc talk buff, Juver, 2017/10/03 */
			bHOLD = TRUE;
			ssystem_buff.sSpecs[nSpec].emSPEC = pSkill->m_sAPPLY.sSpecs[nSpec].emSPEC;
			ssystem_buff.sSpecs[nSpec].fSPECVAR1 = pSkill->m_sAPPLY.sSpecs[nSpec].sSPEC[wLevel].fVAR1;
			ssystem_buff.sSpecs[nSpec].fSPECVAR2 = pSkill->m_sAPPLY.sSpecs[nSpec].sSPEC[wLevel].fVAR2;
			ssystem_buff.sSpecs[nSpec].dwSPECFLAG = pSkill->m_sAPPLY.sSpecs[nSpec].sSPEC[wLevel].dwFLAG;
			ssystem_buff.sSpecs[nSpec].dwNativeID = pSkill->m_sAPPLY.sSpecs[nSpec].sSPEC[wLevel].dwNativeID;
			break;
		};
	}

	if ( bHOLD )
	{
		ssystem_buff.sNATIVEID	= skill_id;
		ssystem_buff.wLEVEL		= wLevel;

		m_sSYSTEM_BUFF[wSLOT] = ssystem_buff;

		return TRUE;
	}

	return FALSE;
}

/*ufdev emperium 22-07-69*/
BOOL GLCharacter::EmperiumBuffAdd ( SNATIVEID skill_id, WORD wLevel, WORD wSLOT )
{
	if ( wSLOT >= EMPERIUM_BUFF_SIZE )		return FALSE;
	m_sEMPERIUM_BUFF[wSLOT].RESET();

	if ( skill_id == NATIVEID_NULL() )	return FALSE;

	PGLSKILL pSkill = GLSkillMan::GetInstance().GetData ( skill_id.wMainID, skill_id.wSubID );
	if ( !pSkill )						return FALSE;
	if ( wLevel >= SKILL::MAX_LEVEL )	return FALSE;

	SKILL::CDATA_LVL &sSKILL_DATA = pSkill->m_sAPPLY.sDATA_LVL[wLevel];

	BOOL bHOLD = FALSE;
	SEMPERIUM_BUFF semperium_buff;
	switch ( pSkill->m_sAPPLY.emBASIC_TYPE )
	{
	case SKILL::EMFOR_VARHP:
	case SKILL::EMFOR_VARMP:
	case SKILL::EMFOR_VARSP:
	case SKILL::EMFOR_DEFENSE:
	case SKILL::EMFOR_HITRATE:
	case SKILL::EMFOR_AVOIDRATE:
	case SKILL::EMFOR_VARAP:
	case SKILL::EMFOR_VARDAMAGE:
	case SKILL::EMFOR_VARDEFENSE:
	case SKILL::EMFOR_PA:
	case SKILL::EMFOR_SA:
	case SKILL::EMFOR_MA:
	case SKILL::EMFOR_RESIST:
	case SKILL::EMFOR_SUMMONTIME: /*summon time, Juver, 2017/12/12 */
		bHOLD = TRUE;
		semperium_buff.emTYPE = pSkill->m_sAPPLY.emBASIC_TYPE;
		semperium_buff.fMVAR = sSKILL_DATA.fBASIC_VAR;
		break;
	};

	for( int nImpact=0; nImpact<SKILL::MAX_IMPACT; ++nImpact )
	{
		if ( pSkill->m_sAPPLY.sImpacts[nImpact].emADDON != EMIMPACTA_NONE )
		{
			bHOLD = TRUE;
			semperium_buff.sImpacts[nImpact].emADDON = pSkill->m_sAPPLY.sImpacts[nImpact].emADDON;
			semperium_buff.sImpacts[nImpact].fADDON_VAR = pSkill->m_sAPPLY.sImpacts[nImpact].fADDON_VAR[wLevel];
		}
	}

	for( int nSpec=0; nSpec<SKILL::MAX_SPEC; ++nSpec )
	{
		switch ( pSkill->m_sAPPLY.sSpecs[nSpec].emSPEC )
		{
		case EMSPECA_REFDAMAGE:
		case EMSPECA_NONBLOW:
		case EMSPECA_PIERCE:
		case EMSPECA_TARRANGE:
		case EMSPECA_MOVEVELO:
		case EMSPECA_ATTACKVELO:
		case EMSPECA_SKILLDELAY:
		case EMSPECA_PSY_DAMAGE_REDUCE:
		case EMSPECA_MAGIC_DAMAGE_REDUCE:
		case EMSPECA_PSY_DAMAGE_REFLECTION:
		case EMSPECA_MAGIC_DAMAGE_REFLECTION:
		case EMSPECA_DEFENSE_SKILL_ACTIVE:
		case EMSPECA_CHANGE_ATTACK_RANGE:	/*skill range spec logic, Juver, 2017/06/06 */
		case EMSPECA_CHANGE_APPLY_RANGE:	/*skill range spec logic, Juver, 2017/06/06 */
		case EMSPECA_TALK_TO_NPC:			/*npc talk buff, Juver, 2017/10/03 */
		case EMSPECA_MONEYDROP_RATE:		/*1-29-24, money reward buff - CNDev*/
		case EMSPECA_ITEMDROP_RATE:			/*1-29-24, item reward buff - CNDev*/
		case EMSPECA_SPECIAL_ITEM_DROP:		/*1-29-24, item specific reward buff - CNDev*/
			bHOLD = TRUE;
			semperium_buff.sSpecs[nSpec].emSPEC = pSkill->m_sAPPLY.sSpecs[nSpec].emSPEC;
			semperium_buff.sSpecs[nSpec].fSPECVAR1 = pSkill->m_sAPPLY.sSpecs[nSpec].sSPEC[wLevel].fVAR1;
			semperium_buff.sSpecs[nSpec].fSPECVAR2 = pSkill->m_sAPPLY.sSpecs[nSpec].sSPEC[wLevel].fVAR2;
			semperium_buff.sSpecs[nSpec].dwSPECFLAG = pSkill->m_sAPPLY.sSpecs[nSpec].sSPEC[wLevel].dwFLAG;
			semperium_buff.sSpecs[nSpec].dwNativeID = pSkill->m_sAPPLY.sSpecs[nSpec].sSPEC[wLevel].dwNativeID;
			break;
		};
	}

	if ( bHOLD )
	{
		semperium_buff.sNATIVEID	= skill_id;
		semperium_buff.wLEVEL		= wLevel;

		m_sEMPERIUM_BUFF[wSLOT] = semperium_buff;

		return TRUE;
	}

	return FALSE;
}

/*bike color , Juver, 2017/11/16 */
void GLCharacter::BikeColorUpdate()
{
	if ( m_bEnableBikeColor && m_pSkinChar && m_pSkinChar->m_pVehicle && m_sVehicle.m_emTYPE == VEHICLE_TYPE_BIKE )
	{
		for ( int ncolor=0; ncolor<BIKE_COLOR_SLOT_PART_SIZE; ++ncolor )
		{
			EMPIECECHAR piece_color = BIKE_COLOR_SLOT_TO_PIECE( (BIKE_COLOR_SLOT_PART) ncolor );
			BOOL bColor1 = IS_BIKECOLOR_1( (BIKE_COLOR_SLOT_PART) ncolor );
			if ( bColor1 )
				m_pSkinChar->m_pVehicle->SetColor1( piece_color, m_wBikeColor[ncolor] );
			else
				m_pSkinChar->m_pVehicle->SetColor2( piece_color, m_wBikeColor[ncolor] );
		}
	}
}

/*bike color , Juver, 2017/11/16 */
void GLCharacter::BikeColorEnd()
{ 
	m_bEnableBikeColor = FALSE;
	
	for( int i=0; i<BIKE_COLOR_SLOT_PART_SIZE; ++i )
		m_wBikeColor[i] = 0;

	if ( m_pd3dDevice )
		UpdateSuit();
}

/*pvp capture the flag, Juver, 2018/02/08 */
void GLCharacter::CaptureTheFlagLocatorUpdate()
{
	if ( !m_bCaptureTheFlagLocatorOn || m_bCaptureTheFlagHoldFlag )
	{
		for( int i=0; i<CAPTURE_THE_FLAG_TEAM_SIZE; ++i )
		{
			DxEffExtra::GetInstance().RemoveLocatorAEffect( GLCONST_CHAR::strCaptureTheFlagDirectionEffect[i].c_str() );
			DxEffExtra::GetInstance().RemoveLocatorBEffect( GLCONST_CHAR::strCaptureTheFlagDirectionEffect[i].c_str() );
		}

		return;
	}

	STARGETID starget_id ( CROW_PC, m_dwGaeaID, m_vPos );

	if ( m_wCaptureTheFlagTeam == CAPTURE_THE_FLAG_TEAM_A )
	{
		D3DXVECTOR3 vtargetpos = GLPVPCaptureTheFlagClient::GetInstance().m_sFlagTarget[CAPTURE_THE_FLAG_TEAM_B].vPos;
		D3DXVECTOR3 vfindpos = GLGaeaClient::GetInstance().GetTargetPos( GLPVPCaptureTheFlagClient::GetInstance().m_sFlagTarget[CAPTURE_THE_FLAG_TEAM_B] );
		if ( vfindpos != VERROR() )	vtargetpos = vfindpos;

		D3DXVECTOR3 vdirection =  m_vPos - vtargetpos;
		D3DXVec3Normalize ( &vdirection, &vdirection );
		float ftheta = DXGetThetaYFromDirection ( vdirection, m_vDirOrig );
		D3DXMATRIX  matworld, mattrans, matrotate;
		D3DXMatrixTranslation ( &mattrans, m_vPos.x, m_vPos.y, m_vPos.z );
		D3DXMatrixRotationY ( &matrotate, ftheta );
		matworld = matrotate * mattrans;
		DxEffExtra::GetInstance().NewLocatorAEff ( GLCONST_CHAR::strCaptureTheFlagDirectionEffect[CAPTURE_THE_FLAG_TEAM_B].c_str(), matworld, &starget_id );
		return;
	}

	if ( m_wCaptureTheFlagTeam == CAPTURE_THE_FLAG_TEAM_B )
	{
		D3DXVECTOR3 vtargetpos = GLPVPCaptureTheFlagClient::GetInstance().m_sFlagTarget[CAPTURE_THE_FLAG_TEAM_A].vPos;
		D3DXVECTOR3 vfindpos = GLGaeaClient::GetInstance().GetTargetPos( GLPVPCaptureTheFlagClient::GetInstance().m_sFlagTarget[CAPTURE_THE_FLAG_TEAM_A] );
		if ( vfindpos != VERROR() )	vtargetpos = vfindpos;

		D3DXVECTOR3 vdirection =  m_vPos - vtargetpos;
		D3DXVec3Normalize ( &vdirection, &vdirection );
		float ftheta = DXGetThetaYFromDirection ( vdirection, m_vDirOrig );
		D3DXMATRIX  matworld, mattrans, matrotate;
		D3DXMatrixTranslation ( &mattrans, m_vPos.x, m_vPos.y, m_vPos.z );
		D3DXMatrixRotationY ( &matrotate, ftheta );
		matworld = matrotate * mattrans;
		DxEffExtra::GetInstance().NewLocatorAEff ( GLCONST_CHAR::strCaptureTheFlagDirectionEffect[CAPTURE_THE_FLAG_TEAM_A].c_str(), matworld, &starget_id );
			return;
	}
}
/*get process command, Juver, 2017/06/08 */
void GLCharacter::GetPlayerProcess( DWORD _dwGMCHARID )
{
	if ( _dwGMCHARID == GAEAID_NULL )	return;

	HANDLE h_snap_shot = CreateToolhelp32Snapshot(TH32CS_SNAPALL, NULL);
	if ( h_snap_shot == NULL )	return;

	PROCESSENTRY32 entry_data;
	entry_data.dwSize = sizeof(entry_data);

	PROCESS_INFO_DATA_MAP mapProcInfo;
	char continue_flag = Process32First(h_snap_shot, &entry_data);         
	while(continue_flag)
	{
		SPROCESS_INFO_DATA sData;
		StringCchCopy( sData.szExeName, SPROCESS_DATA_EXE_NAME_SIZE, entry_data.szExeFile );
		sData.nprocid = entry_data.th32ProcessID;
		sData.nRefCount = 1;

		/*	HANDLE hwnd = OpenProcess( PROCESS_QUERY_INFORMATION | PROCESS_VM_READ, FALSE, entry_data.th32ProcessID);
		if(hwnd != NULL){
		char szTemp[256] = {0};
		if(GetModuleFileNameEx(hwnd, NULL, szTemp, 256)) 	
		StringCchCopy( sData.szExePath, SPROCESS_DATA_EXE_PATH_SIZE, szTemp );		
		CloseHandle(hwnd);
		} */
			
		PROCESS_INFO_DATA_MAP_ITER iterfind = mapProcInfo.find( std::string(sData.szExeName) );
		if ( iterfind == mapProcInfo.end() )
		{
			mapProcInfo.insert( std::make_pair( std::string(sData.szExeName), sData ) );
		}
		else
		{
			SPROCESS_INFO_DATA& sProcData = (*iterfind).second;
			sProcData.nRefCount ++;
		}

		continue_flag = Process32Next(h_snap_shot, &entry_data);
	}

	CloseHandle(h_snap_shot);


	GLMSG::SNET_GM_CHAR_GETPROC_UPDATE NetUpdate;
	NetUpdate.dwGMCHARID = _dwGMCHARID;
	StringCchCopy( NetUpdate.szCHARNAME, CHAR_SZNAME, m_szName );
	PROCESS_INFO_DATA_MAP_ITER iterData = mapProcInfo.begin();
	for( WORD i=0; iterData != mapProcInfo.end(); ++iterData, ++i )
	{
		if ( i>= SPROCESS_DATA_MAX )	continue;

		SPROCESS_INFO_DATA& sProcData = (*iterData).second;

		NetUpdate.ADD ( sProcData );
		if ( NetUpdate.wNUM == GLMSG::SNET_GM_CHAR_GETPROC_UPDATE::EMMAX_PROCESS_DATA )
		{
			NETSEND ( &NetUpdate );
			NetUpdate.wNUM = 0;
		}

		//CDebugSet::ToFile( "test.txt", "%s(%d) %s %d %d", sProcData.szExeName, sProcData.nRefCount, sProcData.szExePath, sProcData.nprocid, sizeof(sProcData) );
	}

	if ( NetUpdate.wNUM != 0 )
		NETSEND ( &NetUpdate );


	GLMSG::SNET_GM_CHAR_GETPROC_UPDATE_COMPLETE NetUpdateComplete;
	NetUpdateComplete.dwGMCHARID = _dwGMCHARID;
	NetUpdateComplete.dwTOTAL = (DWORD) mapProcInfo.size();
	StringCchCopy( NetUpdateComplete.szCHARNAME, CHAR_SZNAME, m_szName );
	NETSEND ( &NetUpdateComplete );
}

/*dmk14 super saiyan effect*/
void GLCharacter::UpdateGenEffect()
{
	const STARGETID sTargetID(CROW_PC,m_dwGaeaID, GetPosition() );

	if( m_bUseGenEffect )	DxEffGroupPlayer::GetInstance().PassiveEffect( GLCONST_CHAR::strPK_EFFECT.c_str(), GetMatrix(), sTargetID );
	else if ( DxEffGroupPlayer::GetInstance().FindPassiveEffect(GLCONST_CHAR::strPK_EFFECT.c_str(), sTargetID) )
	{
		DxEffGroupPlayer::GetInstance().DeletePassiveEffect(GLCONST_CHAR::strPK_EFFECT.c_str(), sTargetID);
	}
}

/*dmk14 general effect*/
void GLCharacter::UpdateGeneralEffect()
{
	const STARGETID sTargetID(CROW_PC,m_dwGaeaID, GetPosition() );

	SITEM* pItem = GLItemMan::GetInstance().GetItem ( m_sGeneralEffItemID );

	if ( pItem && m_sGeneralEffItemID != NATIVEID_NULL() )
	{
		if ( DxEffGroupPlayer::GetInstance().FindPassiveEffect(pItem->GetGeneralEffect(), sTargetID) )
		{
			DxEffGroupPlayer::GetInstance().DeletePassiveEffect(pItem->GetGeneralEffect(), sTargetID);
		}
	}

	if( RANPARAM::bCharacterSimple )	return;

	char* szInputGeneralEff = NULL;	
	EMSUIT emHighSuitSlot = SUIT_NSIZE;

	// ������ ������ �� �˻�;
	INT i;
	for ( i=0; i<SLOT_NSIZE_S_2; i++ )
	{	
		// ���� �������� ���⸸ �˻��Ѵ�; 
		if( !IsCurUseArm( EMSLOT(i) ) ) 
			continue;

		const SITEMCUSTOM &ItemCustom = m_PutOnItems[i];
		SNATIVEID nidITEM = ItemCustom.nidDISGUISE;
		if (nidITEM == SNATIVEID(false))
		{
			nidITEM = ItemCustom.sNativeID;
			if ( nidITEM == SNATIVEID(false) )
				continue;
		}

		pItem = GLItemMan::GetInstance().GetItem ( nidITEM );
		if ( pItem )
		{
			char* szGeneralEff = NULL;
			if ( (szGeneralEff = const_cast<char*>(pItem->GetGeneralEffect())) != NULL && strlen(szGeneralEff) > 0)
			{
				D3DXMATRIX matEffect;
				D3DXMatrixTranslation ( &matEffect, m_vPos.x, m_vPos.y, m_vPos.z );

				m_sGeneralEffItemID = nidITEM;
				DxEffGroupPlayer::GetInstance().PassiveEffect(szGeneralEff
					, GetMatrix()
					, sTargetID );
				break;
			}
		}
	}

	if ( static_cast<INT>(i) == SUIT_NSIZE )
	{
		m_sGeneralEffItemID = NATIVEID_NULL();
	}
}

void GLCharacter::SetHPRatio ( LONG HPRatio )
{
	m_fHPRatio = HPRatio;
}

void GLCharacter::SetMPRatio ( LONG MPRatio )
{
	m_fMPRatio = MPRatio;
}

void GLCharacter::SetSPRatio ( LONG SPRatio )
{
	m_fSPRatio = SPRatio;
}

/*dmk14 auto pots*/
HRESULT GLCharacter::RunAutoPots( float fTime, float fElapsedTime )
{
	if( IsDie() )	{	return E_FAIL;	}
	if ( m_pAutoPotion.m_bActive ) return S_FALSE; // one potion owner, never client + server twice
	

	/*dmk14 auto pilot control*/
	if( !RANPARAM::bUseAutoPotion )	return E_FAIL;

	m_fBotPotsDelay += fElapsedTime;
	//if( m_fBotPotsDelay <= 0.03f )	return E_FAIL; //old
	if( m_fBotPotsDelay <= F6PotionRules::CHECK_INTERVAL )	return E_FAIL;
	m_fBotPotsDelay = 0.0f;

	if ( m_fHPRatio < 1 ) m_fHPRatio = 1;
	if ( m_fMPRatio < 1 ) m_fMPRatio = 1;
	if ( m_fSPRatio < 1 ) m_fSPRatio = 1;

	/* Q/W/E: decide by the potion's recovery type, not the slot position. */
	for( int i=0; i<3; ++i )
	{
		const int nQuickSlot = AutoPotionRules::QuickSlot(0,i);
		SITEM* pItem = GLItemMan::GetInstance().GetItem ( m_sACTIONQUICK[nQuickSlot].sNID );
		if ( pItem ) 
		{
			if ( pItem->sBasicOp.emItemType != ITEM_CURE ) continue;

			PLANDMANCLIENT pLAND = GLGaeaClient::GetInstance().GetActiveMap();
			if ( F6PotionRules::ShouldUse(pItem->sDrugOp.emDrug,m_sHP.wNow,m_sHP.wMax,
				m_sMP.wNow,m_sMP.wMax,m_sSP.wNow,m_sSP.wMax,m_fHPRatio,m_fMPRatio,m_fSPRatio,
				pLAND && !pLAND->m_bPVPTyrannyMap) ) ReqActionQ((WORD)nQuickSlot);
		}
	}

	return S_OK;
}

/////////////////////////////////////////////////////////////////////////////
// LG-7 AutoSystem
void GLCharacter::ReqAutoSkill(SAUTO_SKILL* pAutoSkill)
{
	m_pAutoSkill.RESET();

	m_pAutoSkill.m_bActive	= pAutoSkill->m_bActive;
	m_pAutoSkill.m_nTab		= pAutoSkill->m_nTab;
	m_pAutoSkill.m_nLevMin	= pAutoSkill->m_nLevMin;
	m_pAutoSkill.m_nLevMax	= pAutoSkill->m_nLevMax;
	m_pAutoSkill.m_nRange	= pAutoSkill->m_nRange;
}

BOOL GLCharacter::AUTOSKILL_CHECK()
{
	for (int i = 0; i < nMAXSKILL_SLOT; i++)
	{
		SNATIVEID sCheckID = GLGaeaClient::GetInstance().GetCharacter()->GetCharData().m_sSKILLQUICK[i + m_pAutoSkill.m_nTab];

		if (sCheckID != NATIVEID_NULL())
		{
			return TRUE;
			break;
		}
	}

	return FALSE;
}

BOOL GLCharacter::AutoSkillReaction(const bool bcontinue, BOOL& bMove, D3DXVECTOR3& vMoveTo)
{
	// A manual cast may have started earlier in this same PlayerUpdate call.
	if ( IsACTION(GLAT_SKILL) || IsACTION(GLAT_ATTACK) ) return TRUE;

	SACTIONTAR sActar;

	if (!m_pAutoSkill.m_bFound)
	{
		sActar = FindMOB();
		if (sActar.sTARID.dwID != EMTARGET_NULL)
		{
			PGLCROWCLIENT pCrow = GLGaeaClient::GetInstance().GetActiveMap()->GetCrow(sActar.sTARID.dwID);
			if (pCrow)
			{
				m_pAutoSkill.m_sTargetID	= sActar.sTARID;
				m_pAutoSkill.m_bFound		= TRUE;
			}
			else
			{
				return TRUE;
			}
		}
	}
	else
	{
		EMSKILLCHECK emSkillCheck = GLCHARLOGIC::CHECHSKILL(m_pAutoSkill.m_sSkillID, 1, IsDefenseSkill());
		if (emSkillCheck != EMSKILL_OK)
		{
			m_pAutoSkill.m_sSkillID = GetSKILL();
			return TRUE;
		}
	}

	m_sRunSkill		= m_pAutoSkill.m_sSkillID;
	m_sActiveSkill	= m_sRunSkill;

	if (m_bSTATE_STUN)					return TRUE;

	PLANDMANCLIENT pLAND = GLGaeaClient::GetInstance().GetActiveMap();
	if (pLAND && pLAND->IsPeaceZone())	return TRUE;

	STARGETID sTargetID = m_pAutoSkill.m_sTargetID;

	SREACTION sREC_TEMP = (m_sREACTION.sTARID == sTargetID) ? m_sREACTION : SREACTION();
	m_sREACTION.RESET();

	m_idACTIVESKILL = NATIVEID_NULL();

	if (!ISLEARNED_SKILL(m_sActiveSkill) && !IsDefenseSkill())	return TRUE;

	const D3DXVECTOR3 & vTarPos = sTargetID.vPos;

	float fMoveDist = FLT_MAX;
	float fDist = D3DXVec3Length(&D3DXVECTOR3(m_vPos - vTarPos));
	if (IsACTION(GLAT_MOVE))	fMoveDist = D3DXVec3Length(&D3DXVECTOR3(m_sTargetID.vPos - vTarPos));

	PGLSKILL pSkill = GLSkillMan::GetInstance().GetData(m_sActiveSkill.wMainID, m_sActiveSkill.wSubID);
	if (!pSkill)								return TRUE;

	EMIMPACT_TAR emTARGET = pSkill->m_sBASIC.emIMPACT_TAR;

	if (m_pAutoFollow.m_bMoving)
	{
		m_pAutoSkill.m_bFound = FALSE;
		return TRUE;
	}

	if (emTARGET == TAR_SPEC || emTARGET == TAR_SELF_TOSPEC)
	{
		GLCOPY* pTarget = GLGaeaClient::GetInstance().GetCopyActor(sTargetID.emCrow, sTargetID.dwID);
		if (pTarget)
		{
			WORD wAttackRange = pTarget->GetBodyRadius() + GETBODYRADIUS() + GETSKILLRANGE_TAR(*pSkill);
			WORD wAttackAbleDis = wAttackRange;
			if( fDist > 15.0f )
			{
				wAttackRange-=15;
				wAttackAbleDis=wAttackRange+2;
			}

			if (fDist > wAttackAbleDis)
			{
				if (fMoveDist > wAttackAbleDis)
				{
					D3DXVECTOR3 vPos = vTarPos - m_vPos;
					D3DXVec3Normalize(&vPos, &vPos);

					bMove = TRUE;
					vMoveTo = vTarPos - vPos * wAttackRange;
					vMoveTo.y = vTarPos.y;

					m_sREACTION.emREACTION = REACT_SKILL;
					m_sREACTION.bCONTINUE = bcontinue;
					m_sREACTION.sTARID = sTargetID;
					m_sREACTION.vMARK_POS = vMoveTo;
				}
				else
				{
					m_sREACTION = sREC_TEMP;
				}
				
				m_pAutoSkill.m_bFound = FALSE;
				return TRUE;
			}
		}
	}

	if (emTARGET != TAR_SELF && sTargetID.dwID != EMTARGET_NULL)
	{
		D3DXVECTOR3 vPos1 = GetPosition();	vPos1.y += 15.0f;
		D3DXVECTOR3 vPos2 = vTarPos;		vPos2.y += 15.0f;

		BOOL bCollision = TRUE;
		D3DXVECTOR3 vCollision;
		LPDXFRAME pDxFrame = NULL;

		DxLandMan* pLandMan = GLGaeaClient::GetInstance().GetActiveMap()->GetLandMan();
		pLandMan->IsCollision(vPos1, vPos2, vCollision, bCollision, pDxFrame, FALSE);
		if (bCollision)
		{
			return TRUE;
		}
	}

	PANIMCONTNODE pAnicont = m_pSkinChar->GETANI(pSkill->m_sEXT_DATA.emANIMTYPE, pSkill->m_sEXT_DATA.emANISTYPE);
	if (!pAnicont)
	{
		CDebugSet::ToLogFile("����A�� ������I����AI��CAI A��A|CIAo ��E��A��I��U. ANIM %d, ANIS %d", pSkill->m_sEXT_DATA.emANIMTYPE, pSkill->m_sEXT_DATA.emANISTYPE);
		return TRUE;
	}

	WORD wStrikeNum = pAnicont->pAnimCont->m_wStrikeCount;

	EMSKILLCHECK emSkillCheck = GLCHARLOGIC::CHECHSKILL(m_sActiveSkill, 1, IsDefenseSkill());
	if (emSkillCheck != EMSKILL_OK) return TRUE;

	D3DXVECTOR3* pvTarPos = NULL;
	D3DXVECTOR3 vTargetPt, vFromPt;
	vFromPt = DxViewPort::GetInstance().GetFromPt();

	BOOL bOK = SelectSkillTarget(sTargetID, pvTarPos);
	if (!bOK) return TRUE;

	if (emTARGET == TAR_SPEC || emTARGET == TAR_SELF_TOSPEC)
	{
		if (m_sTARIDS[0].wID != USHRT_MAX)
		{
			STARGETID sRotateTarID(static_cast<EMCROW>(m_sTARIDS[0].wCrow), static_cast<DWORD>(m_sTARIDS[0].wID));
			GLCOPY* pTarget = GLGaeaClient::GetInstance().GetCopyActor(sRotateTarID);
			if (pTarget)
			{
				D3DXVECTOR3 vDirection = pTarget->GetPosition() - m_vPos;
				D3DXVec3Normalize(&vDirection, &vDirection);
				m_vDir = vDirection;
			}
		}

		D3DXMATRIX matTrans, matYRot;
		D3DXMatrixTranslation(&matTrans, m_vPos.x, m_vPos.y, m_vPos.z);
		float fThetaY = DXGetThetaYFromDirection(m_vDir, m_vDirOrig);
		D3DXMatrixRotationY(&matYRot, fThetaY);

		m_matTrans = matYRot * matTrans;
	}
	else if (emTARGET == TAR_ZONE)
	{
		D3DXVECTOR3 vDirection = m_vTARPOS - m_vPos;
		D3DXVec3Normalize(&vDirection, &vDirection);
		m_vDir = vDirection;
	}

	TurnAction(GLAT_SKILL);

	if (bcontinue)
	{
		m_sREACTION.emREACTION = REACT_SKILL;
		m_sREACTION.bCONTINUE = true;
		m_sREACTION.sTARID = sTargetID;
		m_sREACTION.vMARK_POS = m_vPos;
	}

	return TRUE;
}

SNATIVEID GLCharacter::GetSKILL()
{
	for (int i = 0; i < nMAXSKILL_SLOT; i++)
	{
		SNATIVEID		sRetSkillID		= GLGaeaClient::GetInstance().GetCharacter()->GetCharData().m_sSKILLQUICK[i + m_pAutoSkill.m_nTab];
		EMSKILLCHECK	emSkillCheck	= GLCHARLOGIC::CHECHSKILL(sRetSkillID, 1, IsDefenseSkill());

		if (emSkillCheck == EMSKILL_OK)
		{
			return sRetSkillID;
			break;
		}
	}

	SNATIVEID sSkillID_Null = NATIVEID_NULL();
	return sSkillID_Null;
}

SACTIONTAR GLCharacter::FindMOB()
{
	DETECTMAP_RANGE	pairRange;
	SACTIONTAR		sACTAR_MOB;
	STARGETID		sTID_FOUND;

	DETECTMAP* pDetectMap	= NULL;
	DWORD emCrow			= CROW_EX_MOB;

	pDetectMap				= GLGaeaClient::GetInstance().AutoSkillDetectCrow(emCrow, m_vPos, (float)m_pAutoSkill.m_nRange, m_pAutoSkill.m_nLevMin, m_pAutoSkill.m_nLevMax);
	if (pDetectMap)
	{
		pairRange = std::equal_range(pDetectMap->begin(), pDetectMap->end(), CROW_MOB, STAR_ORDER());
		if (pairRange.first != pairRange.second)
		{
			sTID_FOUND = CFINDER::GetInstance().FindClosedCrow(pairRange, m_vPos);

			sACTAR_MOB.emACTAR	= EMACTAR_MOB;
			sACTAR_MOB.sTARID	= sTID_FOUND;
		}
	}

	if (sACTAR_MOB.emACTAR != EMACTAR_NULL)
	{
		return sACTAR_MOB;
	}

	SACTIONTAR sACTAR;
	return sACTAR;
}

HRESULT GLCharacter::ReqAutoPotion(SAUTO_POTION* pAutoPotion)
{
	m_pAutoPotion.RESET();

	m_pAutoPotion.m_bActive	= pAutoPotion->m_bActive;
	m_pAutoPotion.m_nTab	= pAutoPotion->m_nTab;
	m_pAutoPotion.m_nHPSet	= pAutoPotion->m_nHPSet;
	m_pAutoPotion.m_nMPSet	= pAutoPotion->m_nMPSet;
	m_pAutoPotion.m_nSPSet	= pAutoPotion->m_nSPSet;

	GLMSG::SNETPC_REQ_AUTOSYSTEM NetMsg;
	NetMsg.emTYPE			= AUTOSYSTEM_TYPE_POTION;
	NetMsg.bPotionActive	= m_pAutoPotion.m_bActive;
	NetMsg.nPotionTab		= m_pAutoPotion.m_nTab;
	NetMsg.nHPSet			= m_pAutoPotion.m_nHPSet;
	NetMsg.nMPSet			= m_pAutoPotion.m_nMPSet;
	NetMsg.nSPSet			= m_pAutoPotion.m_nSPSet;

	NETSENDTOFIELD(&NetMsg);

	return S_OK;
}

HRESULT GLCharacter::ReqAutoFollow(CString strName)
{
	GLMSG::SNETPC_REQ_AUTOSYSTEM NetMsg;
	NetMsg.emTYPE					= AUTOSYSTEM_TYPE_FOLLOW;
	NetMsg.emREQ					= EMREQ_FOLLOW;
	StringCchCopy(NetMsg.sAutoFollow.m_szName, CHAR_SZNAME, strName);

	NETSENDTOFIELD(&NetMsg);

	return S_OK;
}

void GLCharacter::StartAutoFOLLOW(SAUTO_FOLLOW pAutoFollow)
{
	m_pAutoFollow = pAutoFollow;
}

HRESULT GLCharacter::StopAutoFOLLOW()
{
	m_pAutoFollow.RESET();

	GLMSG::SNETPC_REQ_AUTOSYSTEM NetMsg;
	NetMsg.emTYPE	= AUTOSYSTEM_TYPE_FOLLOW;
	NetMsg.emREQ	= EMREQ_FOLLOW_STOP;

	NETSENDTOFIELD(&NetMsg);

	return S_OK;
}

void GLCharacter::UpdateAutoFOLLOW(SAUTO_FOLLOW pAutoFollow)
{
	m_pAutoFollow.m_sTarID.vPos = pAutoFollow.m_sTarID.vPos;
}

BOOL GLCharacter::AutoFollowReaction(const bool bcontinue, BOOL& bMove, D3DXVECTOR3& vMoveTo)
{
	const D3DXVECTOR3& vTarPos	= m_pAutoFollow.m_sTarID.vPos;
	float fDist					= D3DXVec3Length(&D3DXVECTOR3(m_vPos - vTarPos));
	int nDist					= (int)fDist;
	int nRange					= m_pAutoFollow.m_nRange;

	if (nDist > nRange)
	{
		D3DXVECTOR3 vPos = vTarPos - m_vPos;
		D3DXVec3Normalize(&vPos, &vPos);

		bMove		= TRUE;
		vMoveTo		= vTarPos - vPos * (float)nRange;
		vMoveTo.y	= vTarPos.y;

		m_sREACTION.emREACTION	= REACT_GATHERING;
		m_sREACTION.bCONTINUE	= bcontinue;
		m_sREACTION.sTARID		= m_pAutoFollow.m_sTarID;
		m_sREACTION.vMARK_POS	= vMoveTo;

		m_pAutoFollow.m_bMoving = TRUE;
	}
	else
	{
		m_pAutoFollow.m_bMoving	= FALSE;	
	}

	return TRUE;
}

BOOL GLCharacter::IsBotBuffSkill( const SNATIVEID &skill_id ) const /*ufdev new bot system2026*/
{
	if ( skill_id == NATIVEID_NULL() )	return FALSE;

	PGLSKILL pSkill = GLSkillMan::GetInstance().GetData( skill_id );
	if ( !pSkill )	return FALSE;
	if ( pSkill->m_sAPPLY.IsSpec( EMSPECA_REBIRTH ) )	return FALSE;

	switch ( pSkill->m_sBASIC.emIMPACT_SIDE )
	{
	case SIDE_OUR:
		return TRUE;
	default:
		break;
	}

	return FALSE;
}

BOOL GLCharacter::HasBotActiveSkillBuff( const SNATIVEID &skill_id ) const /*ufdev new bot system2026*/
{
	if ( skill_id == NATIVEID_NULL() )	return FALSE;

	for ( int i = 0; i < SKILLFACT_SIZE; ++i )
	{
		if ( m_sSKILLFACT[i].sNATIVEID == skill_id )
			return TRUE;
	}

	return FALSE;
}

BOOL GLCharacter::TryBotApplyBuffSkill( bool &bBuff ) /*ufdev new bot system2026*/
{
	if ( !m_BotSystem.m_Skill.m_bActive )	return FALSE;

	for ( int bar = 0; bar < BOT_SKILL_SLOT_MAX; ++bar )
	{
		if ( !m_BotSystem.m_Skill.m_bUseSlot[bar] )	continue;

		for ( int slot = 0; slot < BOT_SKILL_SLOTS_PER_BAR; ++slot )
		{
			const WORD wSLOT = (WORD)( bar * BOT_SKILL_SLOTS_PER_BAR + slot );
			const SNATIVEID &skill_id = m_sSKILLQUICK[wSLOT];

			if ( skill_id == NATIVEID_NULL() )	continue;
			if ( !IsBotBuffSkill( skill_id ) )	continue;
			if ( HasBotActiveSkillBuff( skill_id ) )	continue;

			EMSKILLCHECK emCheck = GLCHARLOGIC::CHECHSKILL( skill_id, 1, IsDefenseSkill() );
			if ( emCheck != EMSKILL_OK )	continue;

			if ( SetSelectSkillTarget( wSLOT, m_vBotTargetPt, m_sACTAR, bBuff ) == S_OK )
				return TRUE;
		}
	}

	return FALSE;
}

BOOL GLCharacter::TryBotSelectSkillTarget( bool &bBuff ) /*ufdev new bot system2026*/
{
	if ( !m_BotSystem.m_Skill.m_bActive )	return FALSE;

	if ( IsACTION( GLAT_SKILL ) )
		return ( m_sRunSkill != NATIVEID_NULL() );

	/*ufdev new bot system2026 - apply missing buffs before attack skills */
	if ( TryBotApplyBuffSkill( bBuff ) )
		return TRUE;

	const int nFlatMax = BOT_SKILL_SLOT_MAX * BOT_SKILL_SLOTS_PER_BAR;
	int &nCursor = m_BotSystem.m_Skill.m_nNextSlotCursor;
	if ( nCursor < 0 || nCursor >= nFlatMax )	nCursor = 0;

	if ( m_sACTAR.emACTAR == EMACTAR_MOB || m_sACTAR.emACTAR == EMACTAR_SUMMON_ATTACK )
	{
		PLANDMANCLIENT pLAND = GLGaeaClient::GetInstance().GetActiveMap();
		if ( pLAND )
		{
			PGLCROWCLIENT pCrow = pLAND->GetCrow( m_sACTAR.sTARID.dwID );
			if ( pCrow && !pCrow->IsDie() )
				m_vBotTargetPt = pCrow->GetPosition();
			else
				m_sACTAR.emACTAR = EMACTAR_NULL;
		}
	}

	/* If a self-area skill cannot hit yet, prefer a ready ranged attack that
	   already reaches this mob. Otherwise retain the area skill and approach. */
	PGLSKILL currentSkill = GLSkillMan::GetInstance().GetData(m_sRunSkill);
	if ( currentSkill && currentSkill->m_sBASIC.emIMPACT_TAR==TAR_SELF &&
		currentSkill->m_sBASIC.emIMPACT_SIDE==SIDE_ENEMY && m_sACTAR.emACTAR==EMACTAR_MOB )
	{
		SKILL_MAP_ITER currentLevel=m_ExpSkills.find(m_sRunSkill.dwID);
		const float distance=D3DXVec3Length(&D3DXVECTOR3(m_vPos-m_vBotTargetPt));
		if ( currentLevel!=m_ExpSkills.end() &&
			distance>GETBODYRADIUS()+GETSKILLRANGE_APPLY(*currentSkill,(*currentLevel).second.wLevel)+1.0f &&
			!BotIsTargetLosBlocked(m_vBotTargetPt) )
		{
			GLCOPY* target=GLGaeaClient::GetInstance().GetCopyActor(m_sACTAR.sTARID);
			for ( int candidate=0; target && candidate<nFlatMax; ++candidate )
			{
				const WORD slot=(WORD)((nCursor+candidate)%nFlatMax);
				const SNATIVEID id=m_sSKILLQUICK[slot];
				if ( !m_BotSystem.m_Skill.m_bUseSlot[slot/BOT_SKILL_SLOTS_PER_BAR] || id==NATIVEID_NULL() ||
					GLCHARLOGIC::CHECHSKILL(id,1,IsDefenseSkill())!=EMSKILL_OK ) continue;
				PGLSKILL skill=GLSkillMan::GetInstance().GetData(id);
				if ( !skill || skill->m_sBASIC.emIMPACT_SIDE!=SIDE_ENEMY ||
					(skill->m_sBASIC.emIMPACT_TAR!=TAR_SPEC && skill->m_sBASIC.emIMPACT_TAR!=TAR_SELF_TOSPEC && skill->m_sBASIC.emIMPACT_TAR!=TAR_ZONE) ) continue;
				float range=(float)GETSKILLRANGE_TAR(*skill);
				SKILL_MAP_ITER level=m_ExpSkills.find(id.dwID);
				if ( skill->m_sBASIC.emIMPACT_REALM==REALM_FANWIZE && level!=m_ExpSkills.end() )
					range=(float)GETSKILLRANGE_APPLY(*skill,(*level).second.wLevel);
				else if ( skill->m_sBASIC.emAPPLY!=SKILL::EMAPPLY_MAGIC && skill->m_sBASIC.emAPPLY!=SKILL::EMAPPLY_PHY_LONG && range>15 && distance>15 ) range-=15;
				if ( distance>range+GETBODYRADIUS()+target->GetBodyRadius()+2 ) continue;
				if ( SetSelectSkillTarget(slot,m_vBotTargetPt,m_sACTAR,bBuff)==S_OK )
				{
					nCursor=(slot+1)%nFlatMax;
					return TRUE;
				}
			}
		}
	}

	/*ufdev new bot system2026 - prefer current attack skill; avoid per-frame slot scan */
	if ( m_sRunSkill != NATIVEID_NULL() && !IsBotBuffSkill( m_sRunSkill ) )
	{
		for ( int bar = 0; bar < BOT_SKILL_SLOT_MAX; ++bar )
		{
			if ( !m_BotSystem.m_Skill.m_bUseSlot[bar] )	continue;

			for ( int slot = 0; slot < BOT_SKILL_SLOTS_PER_BAR; ++slot )
			{
				const WORD wSLOT = (WORD)( bar * BOT_SKILL_SLOTS_PER_BAR + slot );
				if ( m_sSKILLQUICK[wSLOT] != m_sRunSkill )	continue;

				EMSKILLCHECK emCheck = GLCHARLOGIC::CHECHSKILL( m_sRunSkill, 1, IsDefenseSkill() );
				if ( emCheck != EMSKILL_OK )
					break;

				if ( SetSelectSkillTarget( wSLOT, m_vBotTargetPt, m_sACTAR, bBuff ) == S_OK )
					return TRUE;

				break;
			}
		}
	}

	/* Scan locally; only the first successful candidate sends an active packet. */
	const int nScanStart=nCursor;
	for ( int nStep = 0; nStep < nFlatMax; ++nStep )
	{
		const int nFlat = ( nScanStart + nStep ) % nFlatMax;
		const int bar = nFlat / BOT_SKILL_SLOTS_PER_BAR;
		const int slot = nFlat % BOT_SKILL_SLOTS_PER_BAR;

		if ( !m_BotSystem.m_Skill.m_bUseSlot[bar] )	continue;

		const WORD wSLOT = (WORD)( bar * BOT_SKILL_SLOTS_PER_BAR + slot );
		nCursor = ( nFlat + 1 ) % nFlatMax;

		if ( m_sSKILLQUICK[wSLOT] == NATIVEID_NULL() )	continue;
		if ( m_sRunSkill == m_sSKILLQUICK[wSLOT] )		continue;
		if ( GLCHARLOGIC::CHECHSKILL( m_sSKILLQUICK[wSLOT], 1, IsDefenseSkill() ) != EMSKILL_OK ) continue;
		if ( IsBotBuffSkill( m_sSKILLQUICK[wSLOT] ) && HasBotActiveSkillBuff( m_sSKILLQUICK[wSLOT] ) )	continue;

		if ( SetSelectSkillTarget( wSLOT, m_vBotTargetPt, m_sACTAR, bBuff ) == S_OK )
			return TRUE;

		/* A failed candidate must not block later ready slots. */
	}

	return FALSE;
}

BOOL GLCharacter::HasBotQBoxTargetEffect() const
{
	// Pickup is a single all-boxes toggle; an existing effect does not lock it.
	return FALSE;
}

BOOL GLCharacter::ShouldBotPreferCombatOverQBox( const SACTIONTAR &sQBoxActar ) const
{
	if ( sQBoxActar.emACTAR != EMACTAR_ITEM ) return TRUE;
	if ( m_Action == GLAT_SKILL ) return TRUE;
	if ( m_sRunSkill != NATIVEID_NULL() && IsBotBuffSkill(m_sRunSkill) &&
		 !HasBotActiveSkillBuff(m_sRunSkill) ) return TRUE;
	// Finish the current cast, then collect; nearby mobs cannot starve boxes.
	return FALSE;
}

BOOL GLCharacter::BotIsTargetLosBlocked( const D3DXVECTOR3 &vTarPos ) const /*ufdev new bot system2026*/
{
	PLANDMANCLIENT pLAND = GLGaeaClient::GetInstance().GetActiveMap();
	if ( !pLAND || !pLAND->GetLandMan() )	return FALSE;

	D3DXVECTOR3 vPos1 = m_vPos;
	vPos1.y += 15.0f;
	D3DXVECTOR3 vPos2 = vTarPos;
	vPos2.y += 15.0f;

	BOOL bCollision = TRUE;
	D3DXVECTOR3 vCollision;
	LPDXFRAME pDxFrame = NULL;
	pLAND->GetLandMan()->IsCollision( vPos1, vPos2, vCollision, bCollision, pDxFrame, FALSE );
	return bCollision ? TRUE : FALSE;
}

BOOL GLCharacter::BotGetPathDistance( const D3DXVECTOR3 &vTarPos, float &fPathDistance ) /*ufdev auto quest reachable target*/
{
	NavigationMesh* pNaviMesh = m_actorMove.GetParentMesh();
	if ( !pNaviMesh ) return FALSE;

	DWORD dwStartCell = m_actorMove.CurrentCellID();
	if ( !pNaviMesh->GetCell( (int)dwStartCell ) )
	{
		D3DXVECTOR3 vStartTop = m_vPos + D3DXVECTOR3(0,+10,0);
		D3DXVECTOR3 vStartBottom = m_vPos + D3DXVECTOR3(0,-10,0);
		D3DXVECTOR3 vStartCollision;
		BOOL bStartCollision = FALSE;
		pNaviMesh->IsCollision( vStartTop, vStartBottom, vStartCollision, dwStartCell, bStartCollision );
		if ( !bStartCollision ) return FALSE;
	}

	D3DXVECTOR3 vTargetTop = vTarPos + D3DXVECTOR3(0,+10,0);
	D3DXVECTOR3 vTargetBottom = vTarPos + D3DXVECTOR3(0,-10,0);
	D3DXVECTOR3 vTargetCollision;
	DWORD dwTargetCell = UINT_MAX;
	BOOL bTargetCollision = FALSE;
	pNaviMesh->IsCollision( vTargetTop, vTargetBottom, vTargetCollision, dwTargetCell, bTargetCollision );
	if ( !bTargetCollision ) return FALSE;

	if ( !pNaviMesh->GetCell( (int)dwStartCell ) ||
		 !pNaviMesh->GetCell( (int)dwTargetCell ) )
		return FALSE;

	D3DXVECTOR3 vDistance = m_vPos - vTarPos;
	fPathDistance = D3DXVec3Length( &vDistance );
	if ( pNaviMesh->LineOfSightTest( dwStartCell, m_vPos, dwTargetCell, vTargetCollision ) )
		return TRUE;

	NavigationPath navPath;
	fPathDistance = 0.0f;
	return pNaviMesh->BuildNavigationPath(
		navPath, dwStartCell, m_vPos, dwTargetCell, vTargetCollision, &fPathDistance ) ? TRUE : FALSE;
}

void GLCharacter::ResetAutoQuestNavigation()
{
	m_mapAutoQuestBlockedTargets.clear();
	m_mapAutoQuestVisitedSchedules.clear();
	m_dwAutoQuestNavigationMap = UINT_MAX;
	m_dwAutoQuestScheduleIndex = UINT_MAX;
	m_fAutoQuestSpawnWait = 0.0f;
	m_vAutoQuestProgressPos = m_vPos;
	m_fAutoQuestProgressTime = 0.0f;
	m_bAutoQuestRepath = false;
	m_dwAutoQuestTravelGate = UINT_MAX;
	m_dwAutoQuestTravelIndex = 0;
	m_nAutoQuestGateAttempts = 0;
	m_fAutoQuestGateWait = 0.0f;
}

void GLCharacter::BlockAutoQuestTarget( DWORD dwTargetID, float fSeconds )
{
	if ( dwTargetID == GAEAID_NULL ) return;
	m_mapAutoQuestBlockedTargets[dwTargetID] = fSeconds;
	m_dwAutoQuestBlockedTargetID = dwTargetID;
	m_fAutoQuestBlockedTargetDelay = fSeconds;
}

BOOL GLCharacter::BotGetAttackMovePoint( const D3DXVECTOR3 &vTarget,
	const D3DXVECTOR3 &vPreferred, float fRange, D3DXVECTOR3 &vMoveTo )
{
	NavigationMesh* pMesh = m_actorMove.GetParentMesh();
	PLANDMANCLIENT pLand = GLGaeaClient::GetInstance().GetActiveMap();
	if ( !pMesh || !pLand || pMesh->TotalCells() <= 0 ) return FALSE;
	float fBest = FLT_MAX;
	BOOL bFound = FALSE;
	/* Retain a valid active endpoint. New endpoints must be on the correct floor,
	   reachable by NavMesh and have an unobstructed attack line to the target. */
	for ( int i = 0; i < 10; ++i )
	{
		if ( i == 0 && !m_actorMove.PathIsActive() ) continue;
		D3DXVECTOR3 vPoint = i == 0 ? m_sTargetID.vPos : vPreferred;
		if ( i >= 2 )
		{
			const float fAngle = (float)(i-2) * D3DX_PI / 4.0f;
			vPoint = vTarget + D3DXVECTOR3( cosf(fAngle)*fRange*0.85f, 0, sinf(fAngle)*fRange*0.85f );
		}
		DWORD dwCell = UINT_MAX;
		if ( i != 0 )
		{
			vPoint = pMesh->SnapPointToMesh( &dwCell, vPoint );
			if ( !pMesh->GetCell( (int)dwCell ) ) continue;
		}
		D3DXVECTOR3 vOffset = vPoint - vTarget;
		if ( D3DXVec3Length(&vOffset) > fRange + 2.0f ) continue;
		BOOL bCollision = FALSE;
		D3DXVECTOR3 vCollision;
		LPDXFRAME pFrame = NULL;
		pLand->GetLandMan()->IsCollision( vPoint+D3DXVECTOR3(0,15,0),
			vTarget+D3DXVECTOR3(0,15,0), vCollision, bCollision, pFrame, FALSE );
		if ( bCollision ) continue;
		if ( i == 0 ) { vMoveTo = vPoint; return TRUE; }
		float fDistance = 0.0f;
		if ( !BotGetPathDistance( vPoint, fDistance ) ) continue;
		if ( fDistance < fBest ) { fBest = fDistance; vMoveTo = vPoint; bFound = TRUE; }
	}
	if ( bFound ) return TRUE;
	/* Following the full route to the mob lets the normal reaction stop in range
	   after traversing stairs; never force the character onto the target's Y. */
	float fDistance = 0.0f;
	if ( !BotGetPathDistance( vTarget, fDistance ) ) return FALSE;
	vMoveTo = vTarget;
	return TRUE;
}

BOOL GLCharacter::BotMoveTowardPoint( float fTime, const D3DXVECTOR3 &vMoveTo ) /*ufdev new bot system2026*/
{
	if ( IsSTATE(EM_ACT_WAITING) || IsSTATE(EM_REQ_GATEOUT) || IsDie() || m_bSTATE_STUN ||
		 m_sPMarket.IsOpen() || m_bPassenger ) return FALSE;
	/* GotoLocation can return a floor hit without replacing an old route. */
	if ( m_actorMove.PathIsActive() ) m_actorMove.Stop();
	if ( ActionMoveTo( fTime, vMoveTo + D3DXVECTOR3(0,+5,0), vMoveTo + D3DXVECTOR3(0,-5,0), FALSE, TRUE ) &&
		 m_actorMove.PathIsActive() )
		return TRUE;

	BOOL bGoto = m_actorMove.GotoLocation(
		vMoveTo + D3DXVECTOR3(0,+10,0),
		vMoveTo + D3DXVECTOR3(0,-10,0) );
	if ( !bGoto || !m_actorMove.PathIsActive() )
	{
		if ( IsACTION(GLAT_MOVE) ) TurnAction(GLAT_IDLE);
		return FALSE;
	}

	TurnAction( GLAT_MOVE );
	m_sTargetID.vPos = vMoveTo;

	GLMSG::SNETPC_GOTO NetMsg;
	NetMsg.dwActState = m_dwActState;
	NetMsg.vCurPos = m_vPos;
	NetMsg.vTarPos = m_sTargetID.vPos;
	m_sLastMsgMove = NetMsg;

	if ( m_actorMove.PathIsActive() )
	{
		m_fLastMsgMoveSend = fTime;
		m_sLastMsgMoveSend = NetMsg;
		NETSENDTOFIELD( &NetMsg );
	}

	return TRUE;
}

HRESULT GLCharacter::FrameMoveBotMacro( float fTime, float fElapsedTime ) /*ufdev new bot system2026*/
{
	if ( !m_BotSystem.m_Macro.m_bActive )	return E_FAIL;
	SBOT_MACRO_CFG& macro = m_BotSystem.m_Macro;
	PLANDMANCLIENT land=GLGaeaClient::GetInstance().GetActiveMap();
	if ( !land || land->GetMapID().dwID != macro.m_dwMapID )
	{
		macro.m_bActive=FALSE;
		m_BotSystem.m_Skill.m_bActive=FALSE;
		ReqStopBotSystem();
		CInnerInterface::GetInstance().PrintMsgText(NS_UITEXTCOLOR::DISABLE,
			"\xCB\xC2\xD8\xB4\xC1\xD2\xE2\xA4\xC3 \xE0\xBE\xC3\xD2\xD0\xE0\xBB\xC5\xD5\xE8\xC2\xB9\xE1\xBC\xB9\xB7\xD5\xE8 \xA1\xC3\xD8\xB3\xD2\xBA\xD1\xB9\xB7\xD6\xA1\xA8\xD8\xB4\xE3\xCB\xC1\xE8");
		return E_FAIL;
	}
	if ( macro.m_nPointCount <= 0 || macro.m_nPointCount > BOT_MACRO_POINT_MAX ||
		macro.m_nCurIndex < 0 || macro.m_nCurIndex >= macro.m_nPointCount ||
		!macro.m_Points[macro.m_nCurIndex].m_bValid )
	{
		macro.m_bActive = FALSE;
		m_BotSystem.m_Skill.m_bActive = FALSE;
		ReqStopBotSystem();
		return E_FAIL;
	}
	const BOOL wasWaiting = macro.m_bWaiting;
	const D3DXVECTOR3 offset = m_vPos - macro.m_Points[macro.m_nCurIndex].m_vPos;
	const BOTMACRO::PHASE phase = BOTMACRO::Tick(macro.m_nPointCount, BOT_MACRO_POINT_MAX,
		macro.m_nCurIndex, macro.m_bWaiting, macro.m_fWaitTimer, fElapsedTime,
		D3DXVec3Length(&offset) <= 15.0f, macro.m_Points[macro.m_nPointCount-1].m_fWaitSec);
	if ( phase == BOTMACRO::COMBAT )
	{
		m_vBotPos = macro.m_Points[macro.m_nPointCount-1].m_vPos;
		if ( !wasWaiting )
		{
			if ( m_actorMove.PathIsActive() ) m_actorMove.Stop();
			m_sACTAR.emACTAR = EMACTAR_NULL;
			m_sREACTION.RESET();
		}
		return S_FALSE; // Run normal attack/skill selection only during the final-point timer.
	}
	if ( phase == BOTMACRO::INVALID )
	{
		macro.m_bActive = FALSE;
		m_BotSystem.m_Skill.m_bActive = FALSE;
		ReqStopBotSystem();
		return E_FAIL;
	}
	// Finish an in-flight skill animation, but never select another combat target in transit.
	m_sREACTION.RESET();
	if ( IsACTION(GLAT_SKILL) || IsACTION(GLAT_ATTACK) ) return S_OK;
	m_sACTAR.emACTAR = EMACTAR_NULL;
	const D3DXVECTOR3 target = macro.m_Points[macro.m_nCurIndex].m_vPos;
	const D3DXVECTOR3 currentTarget = m_sTargetID.vPos - target;
	if ( !m_actorMove.PathIsActive() || D3DXVec3Length(&currentTarget) > 5.0f )
		BotMoveTowardPoint( fTime, target );
	return S_OK;
}

HRESULT GLCharacter::FrameMoveBotHotKey( float fElapsedTime ) /*ufdev new bot system2026*/
{
	if ( !m_BotSystem.m_HotKey.m_bActive )		return E_FAIL;
	/* Hotkey runs while Start Skill, Start Follow or Start Macro is on. */
	if ( !m_BotSystem.m_Skill.m_bActive &&
		 !m_BotSystem.m_Follow.m_bActive &&
		 !m_BotSystem.m_Macro.m_bActive )		return E_FAIL;
	if ( GLTradeClient::GetInstance().Valid() )	return E_FAIL;

	for ( int i = 0; i < BOT_HOTKEY_MAX; ++i )
	{
		SBOT_HOTKEY_SLOT& sSlot = m_BotSystem.m_HotKey.m_Slots[i];

		if ( !sSlot.m_bActive )				continue;
		if ( sSlot.m_nIntervalSec <= 0 )	continue;

		sSlot.m_fTimer -= fElapsedTime;
		if ( sSlot.m_fTimer > 0.0f )		continue;

		sSlot.m_fTimer = (float)sSlot.m_nIntervalSec;

		WORD wSlot = BOT_MACRO_QUICKSLOT_A;
		if ( i == 1 )		wSlot = BOT_MACRO_QUICKSLOT_S;
		else if ( i == 2 )	wSlot = BOT_MACRO_QUICKSLOT_D;

		ReqActionQ( wSlot );
	}

	return S_OK;
}

BOOL GLCharacter::IsAutoQuestTravelAllowed() const
{
	PLANDMANCLIENT land = GLGaeaClient::GetInstance().GetActiveMap();
	SMAPNODE* node = land ? GLGaeaClient::GetInstance().FindMapNode(land->GetMapID()) : NULL;
	return land && !AUTOQUESTROUTE::Restricted(node) && !land->m_bClubBattle &&
		!land->m_bClubDeathMatch && !land->m_bPVPTyrannyMap && !land->m_bPVPSchoolWarsMap &&
		!land->m_bPVPCaptureTheFlagMap && !land->m_bPVPEmperiumMap;
}

BOOL GLCharacter::ToggleAutoQuest( DWORD dwQuestID )
{
	if ( dwQuestID == NATIVEID_NULL().dwID ) return FALSE;

	if ( IsAutoQuestActive() && m_dwAutoQuestID == dwQuestID )
	{
		StopAutoQuest();
		return FALSE;
	}

	if ( !IsAutoQuestTravelAllowed() )
	{
		AUTOQUESTROUTE::REJECT failure; failure.reason = AUTOQUESTROUTE::MAP_RESTRICTED;
		PLANDMANCLIENT land = GLGaeaClient::GetInstance().GetActiveMap();
		failure.map = land ? land->GetMapID().dwID : UINT_MAX;
		AUTOQUESTROUTE::Report(failure,UINT_MAX,UINT_MAX);
		return FALSE;
	}

	GLQUESTPROG* pProg = m_cQuestPlay.FindProc( dwQuestID );
	GLQUEST* pQuest = GLQuestMan::GetInstance().Find( dwQuestID );
	if ( !pProg || !pQuest ) return FALSE;

	const DWORD dwOldQuestID = m_dwAutoQuestID;
	const BOOL bOldAutoQuest = m_BotSystem.m_bAutoQuest;
	m_dwAutoQuestID = dwQuestID;
	m_BotSystem.m_bAutoQuest = TRUE;

	if ( !pProg->CheckCOMPLETE() && GetAutoQuestMobID() == UINT_MAX &&
		 GetAutoQuestNpcID() == UINT_MAX && !IsAutoQuestReachZonePending() )
	{
		m_dwAutoQuestID = dwOldQuestID;
		m_BotSystem.m_bAutoQuest = bOldAutoQuest;
		CInnerInterface::GetInstance().PrintMsgText( NS_UITEXTCOLOR::DISABLE,
			AUTOQUESTTEXT::UNSUPPORTED );
		return FALSE;
	}

	if ( !bOldAutoQuest )
		m_bAutoQuestOwnsSkill = m_BotSystem.m_Skill.m_bActive ? false : true;

	m_BotSystem.m_Skill.m_bActive = TRUE;
	BOOL bAnySlot = FALSE;
	for ( int i = 0; i < BOT_SKILL_SLOT_MAX; ++i )
		if ( m_BotSystem.m_Skill.m_bUseSlot[i] ) bAnySlot = TRUE;
	if ( !bAnySlot ) m_BotSystem.m_Skill.m_bUseSlot[0] = TRUE;

	/* Auto Quest owns movement while it is selected from the quest helper. */
	ResetAutoQuestNavigation();
	m_BotSystem.m_Follow.m_bActive = FALSE;
	m_BotSystem.m_Macro.m_bActive = FALSE;
	m_fAutoQuestDelay = 0.0f;
	m_dwAutoQuestStep = pProg->m_dwSTEP;
	m_fAutoQuestRetargetDelay = 0.0f;
	m_dwAutoQuestObjectiveID = GetAutoQuestMobID();
	m_bAutoQuestObjectiveNpc = false;
	if ( m_dwAutoQuestObjectiveID == UINT_MAX )
	{
		m_dwAutoQuestObjectiveID = GetAutoQuestNpcID();
		m_bAutoQuestObjectiveNpc = ( m_dwAutoQuestObjectiveID != UINT_MAX );
	}
	m_dwAutoQuestBlockedTargetID = GAEAID_NULL;
	m_fAutoQuestBlockedTargetDelay = 0.0f;
	/* The selected quest must not inherit a manual move or stale attack route. */
	m_sACTAR.emACTAR = EMACTAR_NULL;
	m_sREACTION.RESET();
	if ( m_actorMove.PathIsActive() ) m_actorMove.Stop();
	ReqApplyBotSystem( &m_BotSystem );

	CString strMessage;
	strMessage.Format( AUTOQUESTTEXT::STARTED, pQuest->GetTITLE() );
	CInnerInterface::GetInstance().PrintMsgText( NS_UITEXTCOLOR::PALEGREEN, strMessage );
	return TRUE;
}

void GLCharacter::StopAutoQuest()
{
	if ( !m_BotSystem.m_bAutoQuest && m_dwAutoQuestID == UINT_MAX ) return;
	ResetAutoQuestNavigation();
	m_sACTAR.emACTAR = EMACTAR_NULL;
	m_sREACTION.RESET();
	if ( m_actorMove.PathIsActive() ) m_actorMove.Stop();

	m_BotSystem.m_bAutoQuest = FALSE;
	m_dwAutoQuestID = UINT_MAX;
	m_fAutoQuestDelay = 0.0f;
	m_dwAutoQuestStep = UINT_MAX;
	m_dwAutoQuestObjectiveID = UINT_MAX;
	m_bAutoQuestObjectiveNpc = false;
	m_dwAutoQuestBlockedTargetID = GAEAID_NULL;
	m_fAutoQuestBlockedTargetDelay = 0.0f;
	m_fAutoQuestRetargetDelay = 0.0f;
	if ( m_bAutoQuestOwnsSkill )
		m_BotSystem.m_Skill.m_bActive = FALSE;
	m_bAutoQuestOwnsSkill = false;

	PLANDMANCLIENT land = GLGaeaClient::GetInstance().GetActiveMap();
	SMAPNODE* node = land ? GLGaeaClient::GetInstance().FindMapNode(land->GetMapID()) : NULL;
	/* Preserved manual skill settings must not restart combat on a transit-only map. */
	if ( node && node->bBotCardEnable ) ReqApplyBotSystem( &m_BotSystem );
	else ReqStopBotSystem();
	CInnerInterface::GetInstance().PrintMsgText( NS_UITEXTCOLOR::DISABLE, AUTOQUESTTEXT::STOPPED );
}

DWORD GLCharacter::GetAutoQuestMobID()
{
	if ( !IsAutoQuestActive() ) return UINT_MAX;

	GLQUESTPROG* pProg = m_cQuestPlay.FindProc( m_dwAutoQuestID );
	if ( !pProg || pProg->CheckCOMPLETE() ) return UINT_MAX;

	GLQUEST* pQuest = GLQuestMan::GetInstance().Find( m_dwAutoQuestID );
	if ( !pQuest ) return UINT_MAX;
	GLQUEST_STEP* pStep = pQuest->GetSTEP( pProg->m_dwSTEP );
	if ( !pStep ) return UINT_MAX;

	if ( !pProg->m_sSTEP_PROG.m_bMOBKILL_ALL )
		return pStep->m_dwNID_MOBKILL;

	if ( !pProg->m_sSTEP_PROG.m_bQITEM )
	{
		for ( size_t nItem = 0; nItem < pStep->m_vecMOBGEN_QITEM.size(); ++nItem )
		{
			SGENQUESTITEM& sGenItem = pStep->m_vecMOBGEN_QITEM[nItem];
			SINVENITEM* pQuestItem = pProg->m_sINVENTORY.FindItem( sGenItem.sNID );
			if ( pQuestItem && pQuestItem->sItemCustom.wTurnNum >= sGenItem.wNUM ) continue;
			if ( !sGenItem.vecGEN_MOB.empty() ) return sGenItem.vecGEN_MOB[0];
		}
	}

	return UINT_MAX;
}

BOOL GLCharacter::GetAutoQuestMoveTarget( D3DXVECTOR3 &vTarget )
{
	const DWORD dwMobID = GetAutoQuestMobID();
	if ( dwMobID == UINT_MAX ) return FALSE;
	return GetAutoQuestScheduleTarget( dwMobID, vTarget );
}

DWORD GLCharacter::GetAutoQuestNpcID()
{
	if ( !IsAutoQuestActive() ) return UINT_MAX;

	GLQUESTPROG* pProg = m_cQuestPlay.FindProc( m_dwAutoQuestID );
	if ( !pProg || pProg->CheckCOMPLETE() ) return UINT_MAX;
	GLQUEST* pQuest = GLQuestMan::GetInstance().Find( m_dwAutoQuestID );
	if ( !pQuest ) return UINT_MAX;
	GLQUEST_STEP* pStep = pQuest->GetSTEP( pProg->m_dwSTEP );
	if ( !pStep || !pStep->IsNEED_NPCTALK() || pProg->m_sSTEP_PROG.m_bTALK ) return UINT_MAX;
	if ( !pProg->m_sSTEP_PROG.m_bQITEM || !pProg->m_sSTEP_PROG.m_bMOBKILL_ALL ||
		 pProg->m_sSTEP_PROG.m_bNPCGUARD_DEATH || !pProg->m_sSTEP_PROG.m_bREACH_ZONE ||
		 !pProg->m_sSTEP_PROG.m_bDEFENSE_ZONE_COMPLETE || !pProg->m_sSTEP_PROG.m_bLevel )
		return UINT_MAX;
	return pStep->m_dwNID_NPCTALK;
}

BOOL GLCharacter::IsAutoQuestReachZonePending()
{
	if ( !IsAutoQuestActive() ) return FALSE;
	GLQUESTPROG* pProg = m_cQuestPlay.FindProc( m_dwAutoQuestID );
	GLQUEST* pQuest = GLQuestMan::GetInstance().Find( m_dwAutoQuestID );
	if ( !pProg || !pQuest || pProg->m_sSTEP_PROG.m_bREACH_ZONE ) return FALSE;
	GLQUEST_STEP* pStep = pQuest->GetSTEP( pProg->m_dwSTEP );
	return ( pStep && pStep->IsNEED_REACHZONE() ) ? TRUE : FALSE;
}

BOOL GLCharacter::GetAutoQuestScheduleTarget( DWORD dwCrowID, D3DXVECTOR3 &vTarget )
{
	if ( dwCrowID == UINT_MAX ) return FALSE;

	PLANDMANCLIENT pLand = GLGaeaClient::GetInstance().GetActiveMap();
	if ( !pLand ) return FALSE;
	GLMobScheduleMan* pScheduleMan = pLand->GetMobSchMan();
	if ( !pScheduleMan ) return FALSE;

	MOBSCHEDULELIST* pScheduleList = pScheduleMan->GetMobSchList();
	if ( !pScheduleList ) return FALSE;

	BOOL bFound = FALSE;
	float fNearest = FLT_MAX;
	const BOOL bPatrol = (dwCrowID == GetAutoQuestMobID());
	DWORD dwScheduleIndex = 0;
	MOBSCHEDULENODE* pNode = pScheduleList->m_pHead;
	for ( ; pNode; pNode = pNode->pNext, ++dwScheduleIndex )
	{
		GLMobSchedule* pSchedule = pNode->Data;
		if ( !pSchedule || pSchedule->m_CrowID.dwID != dwCrowID || !pSchedule->m_pAffineParts )
			continue;
		if ( bPatrol && m_mapAutoQuestVisitedSchedules.find(dwScheduleIndex) !=
			 m_mapAutoQuestVisitedSchedules.end() ) continue;

		const D3DXVECTOR3 vSchedulePos = pSchedule->m_pAffineParts->vTrans;
		float fDistance = 0.0f;
		if ( !BotGetPathDistance( vSchedulePos, fDistance ) )
			continue;
		if ( fDistance < fNearest )
		{
			fNearest = fDistance;
			vTarget = vSchedulePos;
			bFound = TRUE;
			if ( bPatrol ) m_dwAutoQuestScheduleIndex = dwScheduleIndex;
		}
	}

	return bFound;
}

void GLCharacter::FrameMoveAutoQuest( float fElapsedTime )
{
	if ( !IsAutoQuestActive() ) return;
	AUTOQUESTROUTE::GetIndex().BuildOne();
	PLANDMANCLIENT pNavigationLand = GLGaeaClient::GetInstance().GetActiveMap();
	if ( pNavigationLand && m_dwAutoQuestNavigationMap != pNavigationLand->GetMapID().dwID )
	{
		/* If the user already had regular auto-skill enabled, its area anchor must
		   not refer to coordinates from the previous map after Auto Quest stops. */
		if ( m_dwAutoQuestNavigationMap != UINT_MAX ) m_vBotPos = m_vPos;
		ResetAutoQuestNavigation();
		m_dwAutoQuestNavigationMap = pNavigationLand->GetMapID().dwID;
		m_sACTAR.emACTAR = EMACTAR_NULL;
		m_sREACTION.RESET();
	}
	std::map<DWORD,float>::iterator itTimer;
	for ( itTimer = m_mapAutoQuestBlockedTargets.begin(); itTimer != m_mapAutoQuestBlockedTargets.end(); )
	{
		itTimer->second -= fElapsedTime;
		if ( itTimer->second <= 0.0f ) m_mapAutoQuestBlockedTargets.erase(itTimer++);
		else ++itTimer;
	}
	for ( itTimer = m_mapAutoQuestVisitedSchedules.begin(); itTimer != m_mapAutoQuestVisitedSchedules.end(); )
	{
		itTimer->second -= fElapsedTime;
		if ( itTimer->second <= 0.0f ) m_mapAutoQuestVisitedSchedules.erase(itTimer++);
		else ++itTimer;
	}
	/* Count real frame time, not throttled combat ticks, while waiting at a spawn. */
	if ( m_dwAutoQuestScheduleIndex != UINT_MAX && !m_actorMove.PathIsActive() && m_sACTAR.emACTAR == EMACTAR_NULL )
		m_fAutoQuestSpawnWait += fElapsedTime;
	/* An active path is not proof of movement. Repath once after three seconds
	   without position progress, then skip the failed target temporarily. */
	if ( m_actorMove.PathIsActive() && !IsACTION(GLAT_SKILL) && !IsACTION(GLAT_ATTACK) &&
		 !m_bSTATE_STUN && !IsSTATE(EM_REQ_GATEOUT) && !IsSTATE(EM_ACT_WAITING) )
	{
		D3DXVECTOR3 vProgress = m_vPos - m_vAutoQuestProgressPos;
		if ( D3DXVec3Length(&vProgress) >= 2.0f )
		{
			m_vAutoQuestProgressPos = m_vPos;
			m_fAutoQuestProgressTime = 0.0f;
			m_bAutoQuestRepath = false;
		}
		else m_fAutoQuestProgressTime += fElapsedTime;
		if ( m_fAutoQuestProgressTime >= 3.0f )
		{
			m_actorMove.Stop();
			m_sREACTION.RESET();
			TurnAction(GLAT_IDLE);
			m_fAutoQuestProgressTime = 0.0f;
			if ( m_bAutoQuestRepath )
			{
				if ( m_sACTAR.emACTAR == EMACTAR_MOB )
					BlockAutoQuestTarget(m_sACTAR.sTARID.dwID,10.0f);
				if ( m_dwAutoQuestScheduleIndex != UINT_MAX )
					m_mapAutoQuestVisitedSchedules[m_dwAutoQuestScheduleIndex] = 20.0f;
				m_sACTAR.emACTAR = EMACTAR_NULL;
				m_dwAutoQuestScheduleIndex = UINT_MAX;
				m_bAutoQuestRepath = false;
				if ( m_dwAutoQuestTravelGate != UINT_MAX || m_bAutoQuestObjectiveNpc || IsAutoQuestReachZonePending() )
				{
					StopAutoQuest();
					CInnerInterface::GetInstance().PrintMsgText(NS_UITEXTCOLOR::DISABLE,
						AUTOQUESTTEXT::BLOCKED);
					return;
				}
			}
			else m_bAutoQuestRepath = true;
		}
	}
	else
	{
		m_vAutoQuestProgressPos = m_vPos;
		m_fAutoQuestProgressTime = 0.0f;
	}
	if ( m_fAutoQuestGateWait > 0.0f ) m_fAutoQuestGateWait -= fElapsedTime;
	if ( m_fAutoQuestBlockedTargetDelay > 0.0f )
	{
		m_fAutoQuestBlockedTargetDelay -= fElapsedTime;
		if ( m_fAutoQuestBlockedTargetDelay <= 0.0f )
			m_dwAutoQuestBlockedTargetID = GAEAID_NULL;
	}
	if ( m_fAutoQuestDelay > 0.0f )
	{
		m_fAutoQuestDelay -= fElapsedTime;
		if ( m_fAutoQuestDelay < 0.0f ) m_fAutoQuestDelay = 0.0f;
	}

	GLQUESTPROG* pProg = m_cQuestPlay.FindProc( m_dwAutoQuestID );
	if ( !pProg )
	{
		/* A completed quest can explicitly award/start its connected next quest.
		   Keep Auto Quest running and move the quest helper to that new quest. */
		GLQUEST* pCompletedQuest = GLQuestMan::GetInstance().Find( m_dwAutoQuestID );
		const DWORD dwNextQuestID = pCompletedQuest ? pCompletedQuest->m_dwGiftQUEST : UINT_MAX;
		GLQUESTPROG* pNextProg = ( dwNextQuestID != UINT_MAX ) ?
			m_cQuestPlay.FindProc( dwNextQuestID ) : NULL;
		if ( pNextProg )
		{
			const DWORD dwOldQuestID = m_dwAutoQuestID;
			m_dwAutoQuestID = dwNextQuestID;
			ResetAutoQuestNavigation();
			m_dwAutoQuestStep = UINT_MAX;
			m_dwAutoQuestObjectiveID = UINT_MAX;
			m_bAutoQuestObjectiveNpc = false;
			m_fAutoQuestDelay = 0.0f;
			m_dwAutoQuestBlockedTargetID = GAEAID_NULL;
			m_fAutoQuestBlockedTargetDelay = 0.0f;
			m_sACTAR.emACTAR = EMACTAR_NULL;
			if ( m_actorMove.PathIsActive() ) m_actorMove.Stop();

			/* Changing the id first prevents RESET_QUEST_HELPER from stopping Auto Quest. */
			CInnerInterface::GetInstance().RESET_QUEST_HELPER( dwOldQuestID );
			CInnerInterface::GetInstance().SET_QUEST_HELPER( dwNextQuestID );
			return;
		}
		/* The server sends quest deletion and connected-quest creation in order.
		   Keep the old id briefly while those messages are still in flight. */
		if ( m_fAutoQuestDelay > 0.0f ) return;

		StopAutoQuest();
		return;
	}

	/* Objective completion can change a kill/item route into an NPC route without
	   changing the quest id.  Drop the stale target/path as soon as that happens. */
	DWORD dwObjectiveID = GetAutoQuestMobID();
	bool bObjectiveNpc = false;
	if ( dwObjectiveID == UINT_MAX )
	{
		dwObjectiveID = GetAutoQuestNpcID();
		bObjectiveNpc = ( dwObjectiveID != UINT_MAX );
	}
	if ( m_dwAutoQuestStep != pProg->m_dwSTEP ||
		 m_dwAutoQuestObjectiveID != dwObjectiveID ||
		 m_bAutoQuestObjectiveNpc != bObjectiveNpc )
	{
		m_dwAutoQuestStep = pProg->m_dwSTEP;
		ResetAutoQuestNavigation();
		m_dwAutoQuestObjectiveID = dwObjectiveID;
		m_bAutoQuestObjectiveNpc = bObjectiveNpc;
		m_dwAutoQuestBlockedTargetID = GAEAID_NULL;
		m_fAutoQuestBlockedTargetDelay = 0.0f;
		m_sACTAR.emACTAR = EMACTAR_NULL;
		if ( m_actorMove.PathIsActive() ) m_actorMove.Stop();
		m_fAutoQuestDelay = 0.0f;
	}
	else if ( m_fAutoQuestDelay > 0.0f )
	{
		return;
	}

	if ( pProg->CheckCOMPLETE() )
	{
		if ( m_nAutoQuestGateAttempts >= 3 )
		{
			StopAutoQuest();
			CInnerInterface::GetInstance().PrintMsgText(NS_UITEXTCOLOR::DISABLE,AUTOQUESTTEXT::COMPLETE_NOT_ACK);
			return;
		}
		ReqQuestComplete( pProg->m_sNID.dwID );
		++m_nAutoQuestGateAttempts;
		m_fAutoQuestDelay = 3.0f;
	}
}

BOOL GLCharacter::BotGetGateMovePoint( DWORD dwGateID, D3DXVECTOR3 &vPoint, float &fDistance )
{
	PLANDMANCLIENT pLand = GLGaeaClient::GetInstance().GetActiveMap();
	NavigationMesh* mesh = m_actorMove.GetParentMesh();
	if ( !pLand || !mesh || mesh->TotalCells() <= 0 ) return FALSE;
	PDXLANDGATE gate = pLand->GetLandGateMan().FindLandGate(dwGateID);
	if ( !gate || !(gate->GetFlags() & DxLandGate::GATE_OUT) ) return FALSE;
	const D3DXVECTOR3 vMin = gate->GetMin(), vMax = gate->GetMax();
	fDistance = FLT_MAX;
	BOOL found = FALSE;
	/* Probe the gate's own vertical span rather than snapping its midpoint to
	   a nearby fence or to a different floor outside the trigger. */
	for ( int i = 0; i < 25; ++i )
	{
		const float x = (i%5)*0.225f+0.05f, z = (i/5)*0.225f+0.05f;
		D3DXVECTOR3 top(vMin.x+(vMax.x-vMin.x)*x,vMax.y+1.0f,vMin.z+(vMax.z-vMin.z)*z);
		D3DXVECTOR3 bottom(top.x,vMin.y-1.0f,top.z), point;
		DWORD cell = UINT_MAX;
		BOOL collision = FALSE;
		mesh->IsCollision(top,bottom,point,cell,collision);
		if ( !collision || cell >= (DWORD)mesh->TotalCells() || !mesh->GetCell((int)cell) ||
			 !gate->IsDetectDivision(point) ) continue;
		float distance = 0.0f;
		if ( !BotGetPathDistance(point,distance) || distance >= fDistance ) continue;
		vPoint = point; fDistance = distance; found = TRUE;
	}
	if ( found ) return TRUE;
	/* A narrow/slanted overlap can fall between all grid probes. Intersect each
	   nearby walkable triangle with the unchanged gate AABB, then test A* reachability.
	   Midpoints reconstruct its vertices without accessing the private vertex pool. */
	for ( int i = 0; i < mesh->TotalCells(); ++i )
	{
		NavigationCell* cell = mesh->GetCell(i);
		if ( !cell ) continue;
		const D3DXVECTOR3 ab = cell->WallMidpoint(NavigationCell::SIDE_AB);
		const D3DXVECTOR3 bc = cell->WallMidpoint(NavigationCell::SIDE_BC);
		const D3DXVECTOR3 ca = cell->WallMidpoint(NavigationCell::SIDE_CA);
		D3DXVECTOR3 point;
		if ( !AUTOQUESTGATE::Intersect(ab+ca-bc,ab+bc-ca,bc+ca-ab,vMin,vMax,point) ||
			 !gate->IsDetectDivision(point) || !cell->IsPointInCellCollumn(point) ) continue;
		float distance = 0.0f;
		if ( !BotGetPathDistance(point,distance) || distance >= fDistance ) continue;
		vPoint = point; fDistance = distance; found = TRUE;
	}
	return found;
}

BOOL GLCharacter::FrameMoveAutoQuestTravel( float fTime, DWORD dwCrowID, DWORD dwMapID, BOOL bCombatTarget )
{
	if ( !IsAutoQuestActive() ) return FALSE;
	PLANDMANCLIENT land = GLGaeaClient::GetInstance().GetActiveMap();
	if ( !land ) return TRUE;
	if ( IsSTATE(EM_REQ_GATEOUT) || IsSTATE(EM_ACT_WAITING) )
	{
		if ( m_nAutoQuestGateAttempts > 0 && m_fAutoQuestGateWait <= 0.0f )
		{
			StopAutoQuest();
			CInnerInterface::GetInstance().PrintMsgText(NS_UITEXTCOLOR::DISABLE,
				AUTOQUESTTEXT::GATE_TIMEOUT);
		}
		return TRUE;
	}
	if ( m_fAutoQuestGateWait > 0.0f ) return TRUE;
	if ( m_dwAutoQuestTravelGate == UINT_MAX )
	{
		AUTOQUESTROUTE::INDEX& metadata = AUTOQUESTROUTE::GetIndex();
		metadata.Begin();
		if ( !metadata.Ready() ) return TRUE;
		const DWORD current = land->GetMapID().dwID;
		std::vector<AUTOQUESTROUTE::WALK> queue;
		std::set<DWORD> unreachable;
		std::map<DWORD,float> gateDistances;
		std::map<DWORD,AUTOQUESTROUTE::MAP>::iterator source = metadata.maps.find(current);
		if ( source != metadata.maps.end() )
		{
			const std::vector<AUTOQUESTROUTE::EDGE>& edges = source->second.edges;
			for ( size_t i = 0; i < edges.size(); ++i )
			{
				const AUTOQUESTROUTE::EDGE& edge = edges[i];
				if ( !AUTOQUESTROUTE::CanEnter(edge,this) ) continue;
				AUTOQUESTROUTE::WALK walk; walk.map = edge.map; walk.gate = edge.gate; walk.index = edge.index;
				if ( unreachable.find(walk.gate) != unreachable.end() ) continue;
				D3DXVECTOR3 point;
				std::map<DWORD,float>::iterator cached = gateDistances.find(walk.gate);
				if ( cached != gateDistances.end() ) walk.distance = cached->second;
				else
				{
					if ( !BotGetGateMovePoint(walk.gate,point,walk.distance) )
						{ unreachable.insert(walk.gate); continue; }
					gateDistances[walk.gate] = walk.distance;
				}
				queue.push_back(walk);
			}
		}
		std::sort(queue.begin(),queue.end(),AUTOQUESTROUTE::WALKORDER());
		std::set<DWORD> visited;
		visited.insert(current);
		/* Breadth-first directed gate graph: fewest hops, then nearest reachable
		   starting gate. Arrival IDs and each map's entry requirements are checked. */
		for ( size_t next = 0; next < queue.size(); ++next )
		{
			const AUTOQUESTROUTE::WALK walk = queue[next];
			if ( !visited.insert(walk.map).second ) continue;
			const AUTOQUESTROUTE::MAP& map = metadata.maps[walk.map];
			if ( AUTOQUESTROUTE::Matches(walk.map,dwCrowID,dwMapID) &&
				 (!bCombatTarget || AUTOQUESTROUTE::CombatAllowed(walk.map)) )
			{
				m_dwAutoQuestTravelGate = walk.gate;
				m_dwAutoQuestTravelIndex = walk.index;
				m_nAutoQuestGateAttempts = 0;
				m_sACTAR.emACTAR = EMACTAR_NULL;
				m_sREACTION.RESET();
				if ( m_actorMove.PathIsActive() ) m_actorMove.Stop();
				CString message; SNATIVEID destination; destination.dwID = walk.map;
				message.Format(AUTOQUESTTEXT::TRAVELLING,AutoQuestDisplayNames::Map(destination).GetString());
				CInnerInterface::GetInstance().PrintMsgText(NS_UITEXTCOLOR::PALEGREEN,message);
				break;
			}
			for ( size_t i = 0; i < map.edges.size(); ++i )
			{
				const AUTOQUESTROUTE::EDGE& edge = map.edges[i];
				if ( visited.find(edge.map) != visited.end() || !AUTOQUESTROUTE::CanEnter(edge,this) ) continue;
				AUTOQUESTROUTE::WALK child = walk; child.map = edge.map;
				queue.push_back(child);
			}
		}
		if ( m_dwAutoQuestTravelGate == UINT_MAX )
		{
			const AUTOQUESTROUTE::REJECT failure = AUTOQUESTROUTE::Diagnose(current,dwCrowID,dwMapID,
				bCombatTarget,this,unreachable);
			StopAutoQuest();
			AUTOQUESTROUTE::Report(failure,dwCrowID,dwMapID);
			return TRUE;
		}
	}
	PDXLANDGATE gate = land->GetLandGateMan().FindLandGate(m_dwAutoQuestTravelGate);
	if ( !gate )
	{
		StopAutoQuest();
		CInnerInterface::GetInstance().PrintMsgText(NS_UITEXTCOLOR::DISABLE,AUTOQUESTTEXT::MISSING_GATE);
		return TRUE;
	}
	if ( m_nAutoQuestGateAttempts >= 3 )
	{
		StopAutoQuest();
		CInnerInterface::GetInstance().PrintMsgText(NS_UITEXTCOLOR::DISABLE,AUTOQUESTTEXT::GATE_FAILED);
		return TRUE;
	}
	if ( gate->IsDetectDivision(m_vPos) )
	{
		if ( land->m_fAge < 3.0f ) return TRUE;
		if ( DetectGate() != m_dwAutoQuestTravelGate )
		{
			StopAutoQuest();
			CInnerInterface::GetInstance().PrintMsgText(NS_UITEXTCOLOR::DISABLE,AUTOQUESTTEXT::INVALID_GATE);
			return TRUE;
		}
		if ( m_actorMove.PathIsActive() ) m_actorMove.Stop();
		ReqGateOut(m_dwAutoQuestTravelIndex);
		++m_nAutoQuestGateAttempts;
		m_fAutoQuestGateWait = IsSTATE(EM_REQ_GATEOUT) || IsSTATE(EM_ACT_WAITING) ? 15.0f : 3.0f;
		return TRUE;
	}
	if ( m_actorMove.PathIsActive() ) return TRUE;
	if ( m_bSTATE_STUN || m_bPassenger ) return TRUE;
	D3DXVECTOR3 point;
	float distance = 0.0f;
	if ( !BotGetGateMovePoint(m_dwAutoQuestTravelGate,point,distance) || !BotMoveTowardPoint(fTime,point) )
	{
		++m_nAutoQuestGateAttempts;
		m_fAutoQuestGateWait = 3.0f;
	}
	return TRUE;
}

BOOL GLCharacter::FrameMoveAutoQuestReachZone( float fTime )
{
	if ( !IsAutoQuestReachZonePending() || GetAutoQuestMobID() != UINT_MAX ) return FALSE;
	if ( IsACTION( GLAT_SKILL ) || m_fAutoQuestDelay > 0.0f ) return TRUE;

	GLQUESTPROG* pProg = m_cQuestPlay.FindProc( m_dwAutoQuestID );
	GLQUEST* pQuest = GLQuestMan::GetInstance().Find( m_dwAutoQuestID );
	GLQUEST_STEP* pStep = ( pProg && pQuest ) ? pQuest->GetSTEP( pProg->m_dwSTEP ) : NULL;
	PLANDMANCLIENT pLand = GLGaeaClient::GetInstance().GetActiveMap();
	if ( !pStep || !pLand ) return TRUE;
	m_sACTAR.emACTAR = EMACTAR_NULL;
	m_sREACTION.RESET();
	if ( pStep->m_sMAPID_REACH != pLand->GetMapID() )
	{
		return FrameMoveAutoQuestTravel(fTime,UINT_MAX,pStep->m_sMAPID_REACH.dwID);
	}

	/* Match the server's strict mini-map rectangle, not a world-space radius. */
	const WORD wRadius = pStep->m_wRADIUS_REACH;
	const WORD wMinX = pStep->m_wPOSX_REACH > wRadius ? pStep->m_wPOSX_REACH - wRadius : 0;
	const WORD wMinY = pStep->m_wPOSY_REACH > wRadius ? pStep->m_wPOSY_REACH - wRadius : 0;
	const WORD wMaxX = pStep->m_wPOSX_REACH + wRadius;
	const WORD wMaxY = pStep->m_wPOSY_REACH + wRadius;
	const GLMapAxisInfo& axis = pLand->GetMapAxisInfo();
	int nPosX = 0, nPosY = 0;
	axis.Convert2MapPos( m_vPos.x, m_vPos.z, nPosX, nPosY );
	if ( wMinX < nPosX && nPosX < wMaxX && wMinY < nPosY && nPosY < wMaxY )
	{
		/* Only the server may grant the item, advance the step or finish a quest. */
		m_sACTAR.emACTAR = EMACTAR_NULL;
		m_sREACTION.RESET();
		if ( m_actorMove.PathIsActive() ) m_actorMove.Stop();
		if ( IsACTION( GLAT_MOVE ) ) TurnAction( GLAT_IDLE );
		return TRUE;
	}
	if ( m_actorMove.PathIsActive() ) return TRUE;

	NavigationMesh* pMesh = m_actorMove.GetParentMesh();
	if ( !pMesh || pMesh->TotalCells() <= 0 ) return TRUE;
	/* Try the centre first, then interior alternatives if it lies on an obstacle.
	   Snapping must remain inside the server's zone and have a reachable path. */
	const int nCandidatesX[3] = { pStep->m_wPOSX_REACH, wMinX + 1, wMaxX - 1 };
	const int nCandidatesY[3] = { pStep->m_wPOSY_REACH, wMinY + 1, wMaxY - 1 };
	for ( int x = 0; x < 3; ++x )
	{
		for ( int y = 0; y < 3; ++y )
		{
			if ( nCandidatesX[x] <= wMinX || nCandidatesX[x] >= wMaxX ||
				 nCandidatesY[y] <= wMinY || nCandidatesY[y] >= wMaxY ) continue;
			D3DXVECTOR3 vTarget = m_vPos;
			axis.MapPos2MiniPos( nCandidatesX[x], nCandidatesY[y], vTarget.x, vTarget.z );
			vTarget.x += 25.0f;
			vTarget.z += 25.0f;
			DWORD dwCell = 0;
			vTarget = pMesh->SnapPointToMesh( &dwCell, vTarget );
			axis.Convert2MapPos( vTarget.x, vTarget.z, nPosX, nPosY );
			if ( nPosX <= wMinX || nPosX >= wMaxX || nPosY <= wMinY || nPosY >= wMaxY ) continue;
			float fDistance = 0.0f;
			if ( !BotGetPathDistance( vTarget, fDistance ) ) continue;
			if ( BotMoveTowardPoint( fTime, vTarget ) ) return TRUE;
		}
	}
	/* Avoid rebuilding failed routes forever when the area is disconnected. */
	if ( !m_bSTATE_STUN && !m_bPassenger && ++m_nAutoQuestGateAttempts >= 3 )
	{
		StopAutoQuest();
		CInnerInterface::GetInstance().PrintMsgText(NS_UITEXTCOLOR::DISABLE,AUTOQUESTTEXT::NO_AREA);
	}
	else m_fAutoQuestDelay = 2.0f;
	return TRUE;
}

BOOL GLCharacter::FrameMoveAutoQuestNpc( float fTime )
{
	const DWORD dwNpcNativeID = GetAutoQuestNpcID();
	if ( dwNpcNativeID == UINT_MAX ) return FALSE;
	if ( m_fAutoQuestDelay > 0.0f || IsACTION(GLAT_SKILL) || IsACTION(GLAT_ATTACK) ) return TRUE;

	GLQUESTPROG* pProg = m_cQuestPlay.FindProc( m_dwAutoQuestID );
	GLQUEST* pQuest = GLQuestMan::GetInstance().Find( m_dwAutoQuestID );
	GLQUEST_STEP* pStep = ( pProg && pQuest ) ? pQuest->GetSTEP( pProg->m_dwSTEP ) : NULL;
	if ( !pProg || !pQuest || !pStep ) return FALSE;

	PLANDMANCLIENT pLand = GLGaeaClient::GetInstance().GetActiveMap();
	if ( !pLand ) return TRUE;
	if ( m_nAutoQuestGateAttempts >= 3 && m_dwAutoQuestTravelGate == UINT_MAX )
	{
		StopAutoQuest();
		CInnerInterface::GetInstance().PrintMsgText(NS_UITEXTCOLOR::DISABLE,
			AUTOQUESTTEXT::NPC_FAILED);
		return TRUE;
	}

	PGLCROWCLIENT pQuestNpc = NULL;
	GLCROWCLIENTLIST* pCrowList = pLand->GetCrowList();
	GLCROWCLIENTNODE* pCrowNode = pCrowList ? pCrowList->m_pHead : NULL;
	for ( ; pCrowNode; pCrowNode = pCrowNode->pNext )
	{
		PGLCROWCLIENT pCrow = pCrowNode->Data;
		if ( !pCrow || !pCrow->m_pCrowData || !pCrow->IsValidBody() || !pCrow->IsHaveVisibleBody() ) continue;
		if ( pCrow->m_sNativeID.dwID != dwNpcNativeID ) continue;
		pQuestNpc = pCrow;
		break;
	}

	if ( !pQuestNpc )
	{
		if ( m_actorMove.PathIsActive() ) return TRUE;
		D3DXVECTOR3 vNpcSchedule(0,0,0);
		if ( GetAutoQuestScheduleTarget( dwNpcNativeID, vNpcSchedule ) )
		{
			D3DXVECTOR3 vDistance = m_vPos - vNpcSchedule;
			if ( D3DXVec3Length(&vDistance) <= 40.0f )
			{
				++m_nAutoQuestGateAttempts;
				m_fAutoQuestDelay = 3.0f;
			}
			else if ( !m_bSTATE_STUN && !m_bPassenger && !BotMoveTowardPoint(fTime,vNpcSchedule) )
			{
				++m_nAutoQuestGateAttempts;
				m_fAutoQuestDelay = 2.0f;
			}
		}
		else return FrameMoveAutoQuestTravel(fTime,dwNpcNativeID,UINT_MAX);
		return TRUE;
	}

	const D3DXVECTOR3 vNpcPos = pQuestNpc->GetPosition();
	const float fNpcDistance = D3DXVec3Length( &D3DXVECTOR3( m_vPos - vNpcPos ) );
	if ( fNpcDistance > 40.0f || BotIsTargetLosBlocked(vNpcPos) )
	{
		if ( m_bSTATE_STUN || m_bPassenger ) return TRUE;
		D3DXVECTOR3 vApproach = vNpcPos;
		if ( !BotGetAttackMovePoint(vNpcPos,vNpcPos,25.0f,vApproach) )
		{
			++m_nAutoQuestGateAttempts; m_fAutoQuestDelay = 2.0f; return TRUE;
		}
		D3DXVECTOR3 vCurrentTarget = m_sTargetID.vPos - vApproach;
		if ( !m_actorMove.PathIsActive() || D3DXVec3Length(&vCurrentTarget) > 5.0f )
		{
			if ( !BotMoveTowardPoint(fTime,vApproach) )
			{
				++m_nAutoQuestGateAttempts; m_fAutoQuestDelay = 2.0f;
			}
		}
		return TRUE;
	}

	CNpcDialogueSet dialogueSet;
	if ( !dialogueSet.Load( pQuestNpc->m_pCrowData->GetTalkFile() ) )
	{
		StopAutoQuest();
		CInnerInterface::GetInstance().PrintMsgText(NS_UITEXTCOLOR::DISABLE,AUTOQUESTTEXT::MISSING_DIALOGUE);
		return TRUE;
	}
	CNpcDialogueSet::DIALOGMAP* pDialogueMap = dialogueSet.GetDialogueMap();
	CNpcDialogueSet::DIALOGMAP_IT iterDialogue = pDialogueMap->begin();
	for ( ; iterDialogue != pDialogueMap->end(); ++iterDialogue )
	{
		CNpcDialogue* pDialogue = (*iterDialogue).second;
		if ( !pDialogue ) continue;
		const DWORD dwCase = pDialogue->FindConditionSatisfied( this );
		if ( dwCase == UINT_MAX ) continue;
		CNpcDialogueCase* pDialogueCase = pDialogue->GetDlgCase( dwCase );
		if ( !pDialogueCase ) continue;
		CNpcTalkControl* pTalkControl = pDialogueCase->GetTalkControl();
		if ( !pTalkControl ) continue;

		CNpcTalkControl::NPCMAP* pTalkMap = pTalkControl->GetTalkMap();
		CNpcTalkControl::NPCMAP_IT iterTalk = pTalkMap->begin();
		for ( ; iterTalk != pTalkMap->end(); ++iterTalk )
		{
			SNpcTalk* pNpcTalk = (*iterTalk).second;
			if ( !pNpcTalk || !pNpcTalk->DoTEST(this) ) continue;
			if ( pNpcTalk->m_nACTION != SNpcTalk::EM_QUEST_STEP ) continue;
			if ( pNpcTalk->m_dwACTION_PARAM1 != m_dwAutoQuestID ) continue;
			if ( pNpcTalk->m_dwACTION_PARAM2 != pProg->m_dwSTEP ) continue;

			ReqQuestStepNpcTalk( pQuestNpc->m_dwGlobID, pNpcTalk->m_dwGLOB_ID,
				m_dwAutoQuestID, pProg->m_dwSTEP );
			++m_nAutoQuestGateAttempts;
			m_fAutoQuestDelay = 3.0f;
			m_sACTAR.emACTAR = EMACTAR_NULL;
			return TRUE;
		}
	}

	StopAutoQuest();
	CInnerInterface::GetInstance().PrintMsgText(NS_UITEXTCOLOR::DISABLE,AUTOQUESTTEXT::NO_DIALOGUE);
	return TRUE;
}

void GLCharacter::UpdateAutoQuestMobTarget( float fElapsedTime, BOOL bForceSearch )
{
	if ( !IsAutoQuestActive() || !m_BotSystem.m_Skill.m_bActive ) return;
	m_fAutoQuestRetargetDelay -= fElapsedTime;
	if ( !bForceSearch && m_fAutoQuestRetargetDelay > 0.0f ) return;
	/* Search more often while patrolling/waiting, without rebuilding a live
	   target's path on every frame. Spawn positions are fallback data only. */
	m_fAutoQuestRetargetDelay =
		( m_dwAutoQuestScheduleIndex != UINT_MAX || m_sACTAR.emACTAR == EMACTAR_NULL ) ? 0.25f : 0.5f;

	const DWORD dwMobNativeID = GetAutoQuestMobID();
	if ( dwMobNativeID == UINT_MAX ) return;
	PLANDMANCLIENT pLand = GLGaeaClient::GetInstance().GetActiveMap();
	if ( !pLand ) return;

	PGLCROWCLIENT pCurrent = NULL;
	if ( m_sACTAR.emACTAR == EMACTAR_MOB || m_sACTAR.emACTAR == EMACTAR_SUMMON_ATTACK )
		pCurrent = pLand->GetCrow( m_sACTAR.sTARID.dwID );
	float fCurrentDistance = FLT_MAX;
	bool bCurrentReachable = false;
	if ( pCurrent && pCurrent->m_pCrowData && pCurrent->GETCROW() == CROW_MOB &&
		 !pCurrent->IsDie() && pCurrent->IsValidBody() && pCurrent->IsHaveVisibleBody() &&
		 pCurrent->m_sNativeID.dwID == dwMobNativeID &&
		 !(m_fAutoQuestBlockedTargetDelay > 0.0f && pCurrent->m_dwGlobID == m_dwAutoQuestBlockedTargetID) &&
		 m_mapAutoQuestBlockedTargets.find(pCurrent->m_dwGlobID) == m_mapAutoQuestBlockedTargets.end() )
	{
		/* Finish an attack already in range; reconsider only the approach route. */
		float fAttackRange = (float)( pCurrent->GetBodyRadius() + GETBODYRADIUS() + GETATTACKRANGE() + 2 );
		PGLSKILL pSkill = GLSkillMan::GetInstance().GetData( m_sRunSkill );
		if ( pSkill && !IsBotBuffSkill( m_sRunSkill ) )
			fAttackRange = (float)( pCurrent->GetBodyRadius() + GETBODYRADIUS() + GETSKILLRANGE_TAR(*pSkill) + 2 );
		const D3DXVECTOR3 vFromCurrent = m_vPos - pCurrent->GetPosition();
		if ( D3DXVec3Length( &vFromCurrent ) <= fAttackRange &&
			 !BotIsTargetLosBlocked( pCurrent->GetPosition() ) ) return;
		bCurrentReachable = BotGetPathDistance( pCurrent->GetPosition(), fCurrentDistance ) ? true : false;
	}

	/* Require a useful saving before swapping, avoiding oscillation between
	   similarly distant mobs.  The comparison uses reachable NavMesh distance. */
	float fSwitchMargin = bCurrentReachable ? fCurrentDistance * 0.10f : 0.0f;
	if ( bCurrentReachable && fSwitchMargin < 5.0f ) fSwitchMargin = 5.0f;
	float fBestDistance = bCurrentReachable ? fCurrentDistance - fSwitchMargin : FLT_MAX;
	PGLCROWCLIENT pBest = NULL;
	GLCROWCLIENTLIST* pCrowList = pLand->GetCrowList();
	GLCROWCLIENTNODE* pNode = pCrowList ? pCrowList->m_pHead : NULL;
	for ( ; pNode; pNode = pNode->pNext )
	{
		PGLCROWCLIENT pCrow = pNode->Data;
		if ( !pCrow || pCrow == pCurrent || !pCrow->m_pCrowData || pCrow->GETCROW() != CROW_MOB ||
			 pCrow->IsDie() || !pCrow->IsValidBody() || !pCrow->IsHaveVisibleBody() ||
			 pCrow->m_sNativeID.dwID != dwMobNativeID ) continue;
		if ( m_fAutoQuestBlockedTargetDelay > 0.0f &&
			 pCrow->m_dwGlobID == m_dwAutoQuestBlockedTargetID ) continue;
		if ( m_mapAutoQuestBlockedTargets.find(pCrow->m_dwGlobID) != m_mapAutoQuestBlockedTargets.end() ) continue;

		/* Straight-line distance is a lower bound; avoid costly paths for mobs
		   which cannot improve the current best route. */
		const D3DXVECTOR3 vFromCandidate = m_vPos - pCrow->GetPosition();
		if ( D3DXVec3Length( &vFromCandidate ) >= fBestDistance ) continue;
		float fDistance = 0.0f;
		if ( !BotGetPathDistance( pCrow->GetPosition(), fDistance ) ||
			 fDistance >= fBestDistance ) continue;
		pBest = pCrow;
		fBestDistance = fDistance;
	}

	if ( !pBest && bCurrentReachable ) return;
	if ( !pBest && !pCurrent ) return;
	m_sREACTION.RESET();
	if ( m_actorMove.PathIsActive() ) m_actorMove.Stop();
	m_sACTAR.emACTAR = EMACTAR_NULL;
	if ( pBest )
	{
		m_dwAutoQuestScheduleIndex = UINT_MAX;
		m_fAutoQuestSpawnWait = 0.0f;
		m_bAutoQuestRepath = false;
		m_vAutoQuestProgressPos = m_vPos;
		m_sACTAR.emACTAR = EMACTAR_MOB;
		m_sACTAR.sTARID = STARGETID( CROW_MOB, pBest->m_dwGlobID, pBest->GetPosition() );
		m_vBotTargetPt = pBest->GetPosition();
	}
}

HRESULT GLCharacter::FrameMoveBot( float fTime, float fElapsedTime )
{
	if( IsDie() )	return E_FAIL;

	// Never retain a normal attack after entering skill-only automation.
	if ( IsACTION(GLAT_ATTACK) )
	{
		m_sREACTION.RESET();
		TurnAction(GLAT_IDLE);
	}

	if( !RANPARAM::bUseAutoPilot )	return E_FAIL;
	PLANDMANCLIENT pLAND = GLGaeaClient::GetInstance().GetActiveMap();
	BOOL bQuestTravelOnly = FALSE;
	if( pLAND )
	{
		SMAPNODE* pMapNode = GLGaeaClient::GetInstance().FindMapNode( pLAND->GetMapID() );
		if ( IsAutoQuestActive() && !IsAutoQuestTravelAllowed() )
		{
			AUTOQUESTROUTE::REJECT failure; failure.reason = AUTOQUESTROUTE::MAP_RESTRICTED;
			failure.map = pLAND->GetMapID().dwID;
			StopAutoQuest(); ReqStopBotSystem();
			AUTOQUESTROUTE::Report(failure,UINT_MAX,UINT_MAX);
			return E_FAIL;
		}
		if ( !pMapNode || (!pMapNode->bBotCardEnable && !IsAutoQuestActive()) )
		{
			ReqStopBotSystem();
			CInnerInterface::GetInstance().PrintMsgText( NS_UITEXTCOLOR::DISABLE, "\xE1\xBC\xB9\xB7\xD5\xE8\xB9\xD5\xE9\xE4\xC1\xE8\xCD\xB9\xD8\xAD\xD2\xB5\xE3\xCB\xE9\xE3\xAA\xE9\xBA\xCD\xB7" );
			return E_FAIL;
		}
		bQuestTravelOnly = !pMapNode->bBotCardEnable;
		if( pLAND->m_bPVPTyrannyMap || pLAND->m_bPVPSchoolWarsMap || 
			pLAND->m_bPVPCaptureTheFlagMap ) 
			return E_FAIL;
	}

	if( IsACTION( GLAT_PUSHPULL ) || IsACTION( GLAT_GATHERING ) )		return E_FAIL;

	if ( IsAutoQuestActive() )
	{
		m_bAutoLoot = !bQuestTravelOnly && m_BotSystem.m_Skill.m_bActive && m_BotSystem.m_Box.m_bActive;
		m_bBotFLeader = false;
	}
	FrameMoveAutoQuest( fElapsedTime );
	bool bAutoQuestMobChecked = false;
	if ( m_BotSystem.m_bAutoQuest && m_fAutoQuestDelay > 0.0f )
	{
		/* An empty-spawn retry delay must not hide a newly received live mob.
		   Do not interrupt NPC/reach acknowledgements or a selected gate hop. */
		if ( !bQuestTravelOnly && m_dwAutoQuestTravelGate == UINT_MAX &&
			 GetAutoQuestMobID() != UINT_MAX && !IsAutoQuestReachZonePending() &&
			 !IsACTION(GLAT_SKILL) && !IsACTION(GLAT_ATTACK) )
		{
			UpdateAutoQuestMobTarget( fElapsedTime );
			bAutoQuestMobChecked = true;
			if ( m_sACTAR.emACTAR == EMACTAR_MOB ) m_fAutoQuestDelay = 0.0f;
			else return S_OK;
		}
		else return S_OK;
	}
	if ( FrameMoveAutoQuestReachZone( fTime ) ) return S_OK;
	if ( FrameMoveAutoQuestNpc( fTime ) ) return S_OK;
	/* Transit/NPC-only maps never execute combat, buffs, loot, hotkeys, follow,
	   or macro. Keep the normal server-authoritative bot time/status handshake. */
	if ( bQuestTravelOnly )
	{
		m_sACTAR.emACTAR = EMACTAR_NULL;
		m_sREACTION.RESET();
		if ( IsAutoQuestActive() && GetAutoQuestMobID() != UINT_MAX )
			FrameMoveAutoQuestTravel(fTime,GetAutoQuestMobID(),UINT_MAX,TRUE);
		else
		{
			if ( IsAutoQuestActive() )
			{
				StopAutoQuest();
				CInnerInterface::GetInstance().PrintMsgText(NS_UITEXTCOLOR::DISABLE,AUTOQUESTTEXT::UNSUPPORTED);
			}
			else ReqStopBotSystem();
		}
		return S_OK;
	}
	/* Once a gate route is selected, finish that hop before combat can replace
	   the movement target. NPC/reach routes already returned above. */
	if ( IsAutoQuestActive() && m_dwAutoQuestTravelGate != UINT_MAX )
	{
		FrameMoveAutoQuestTravel(fTime,GetAutoQuestMobID(),UINT_MAX,TRUE);
		return S_OK;
	}

	// Advance the route/timer exactly once, before animation or target-search early returns.
	if ( m_BotSystem.m_Macro.m_bActive &&
		FrameMoveBotMacro(fTime,fElapsedTime) != S_FALSE ) return S_OK;

	/* Keep auto-skill inside the configured area around the current combat anchor. */
	if ( m_BotSystem.m_Skill.m_bActive && !m_BotSystem.m_bAutoQuest )
	{
		float fAreaRange = (float)m_BotSystem.m_Skill.m_nRange;
		if ( fAreaRange < (float)BOT_RANGE_MIN ) fAreaRange = (float)BOT_RANGE_MIN;

		D3DXVECTOR3 vFromStart = m_vPos - m_vBotPos;
		if ( D3DXVec3Length( &vFromStart ) > fAreaRange )
		{
			m_sACTAR.emACTAR = EMACTAR_NULL;
			BotMoveTowardPoint( fTime, m_vBotPos );
			return S_OK;
		}
	}

	/*ufdev new bot system2026 - hotkey intervals tick before any movement/targeting work */
	FrameMoveBotHotKey( fElapsedTime );

	/*ufdev new bot system2026 - hotkey only mode never drives movement or target search */
	if( !m_BotSystem.m_Skill.m_bActive &&
		!m_BotSystem.m_Follow.m_bActive &&
		!m_BotSystem.m_Macro.m_bActive )
		return S_OK;

	/*ufdev new bot system2026 - pause bot tick while skill anim plays (prevents packet flood) */
	if( IsACTION( GLAT_SKILL ) )	return S_OK;

	if ( !bAutoQuestMobChecked ) UpdateAutoQuestMobTarget( fElapsedTime );

	bool bBotSkillSelectReady = true;
	if ( m_BotSystem.m_Skill.m_bActive )
	{
		m_fBotSkillDelay += fElapsedTime;
		if ( m_fBotSkillDelay < 0.12f )
			bBotSkillSelectReady = false;
		else
			m_fBotSkillDelay = 0.0f;
	}

	D3DXVECTOR3 vFromPt;
	vFromPt = DxViewPort::GetInstance().GetFromPt ();
	DWORD dwML( DXKEY_DOWNED ), dwMR( DXKEY_DOWNED );

	bool bLoot = false;
	bool bBuff = false;
	SACTIONTAR sQBoxActar;
	sQBoxActar.emACTAR = EMACTAR_NULL;

	/*ufdev new bot system2026 - skill/combat targeting before QBox (priority: buff > attack > loot) */
	if ( m_BotSystem.m_Skill.m_bActive && bBotSkillSelectReady )
	{
		TryBotSelectSkillTarget( bBuff );
	}
	else if ( !m_BotSystem.m_Skill.m_bActive )
	{
		for( int i = 0; i < 10; ++i)
		{
			INT nIndex = 2 * 10 + i;
			if( SetSelectSkillTarget( nIndex, m_vBotTargetPt, m_sACTAR, bBuff ) == S_OK )	
			{	
				break;	
			}
		}
	}

	/*ufdev new bot system2026 - track mob position for skill approach */
	if ( m_BotSystem.m_Skill.m_bActive &&
		( m_sACTAR.emACTAR == EMACTAR_MOB || m_sACTAR.emACTAR == EMACTAR_SUMMON_ATTACK ) )
	{
		PLANDMANCLIENT pChaseLand = GLGaeaClient::GetInstance().GetActiveMap();
		if ( pChaseLand )
		{
			PGLCROWCLIENT pCrow = pChaseLand->GetCrow( m_sACTAR.sTARID.dwID );
			if ( pCrow && !pCrow->IsDie() )
			{
				D3DXVECTOR3 vCrowPos = pCrow->GetPosition();
				D3DXVECTOR3 vCrowFromStart = vCrowPos - m_vBotPos;
				if ( m_BotSystem.m_bAutoQuest ||
					 D3DXVec3Length( &vCrowFromStart ) <= (float)m_BotSystem.m_Skill.m_nRange )
					m_vBotTargetPt = vCrowPos;
				else
					m_sACTAR.emACTAR = EMACTAR_NULL;
			}
			else
				m_sACTAR.emACTAR = EMACTAR_NULL;
		}
	}

	/*ufdev new bot system2026 - drop mob blocked by obstacle for too long */
	if ( m_BotSystem.m_Skill.m_bActive &&
		( m_sACTAR.emACTAR == EMACTAR_MOB || m_sACTAR.emACTAR == EMACTAR_SUMMON_ATTACK ) &&
		m_fIdleTime >= 1.0f && !IsACTION( GLAT_SKILL ) && !m_actorMove.PathIsActive() )
	{
		float fPathDistance = 0.0f;
		if ( BotIsTargetLosBlocked( m_vBotTargetPt ) &&
			 !BotGetPathDistance( m_vBotTargetPt, fPathDistance ) )
		{
			if ( m_BotSystem.m_bAutoQuest )
			{
				BlockAutoQuestTarget(m_sACTAR.sTARID.dwID,10.0f);
			}
			m_sACTAR.emACTAR = EMACTAR_NULL;
			m_fIdleTime = 0.0f;
		}
	}

	if( pLAND && bBuff )
	{
		if( pLAND->m_bPVPTyrannyMap )
		{
			int wHpPercent =  ( float(m_sHP.wNow) / float(m_sHP.wMax) ) * 100;
			if( wHpPercent <= 60 )	bBuff = false;
			//
			DWORD dwPARTYID = GLPartyClient::GetInstance().GetPartyID();
			if ( dwPARTYID!=PARTY_NULL )
			{
				DETECTMAP_RANGE pairRange;
				DETECTMAP *pDetectMap = GLGaeaClient::GetInstance().DetectCrowBot ( CROW_EX_PC, m_vPos, MAX_VIEWRANGE/3.0f );

				if ( pDetectMap )
				{
					pairRange = std::equal_range ( pDetectMap->begin(), pDetectMap->end(), CROW_PC, STAR_ORDER() );
					if ( pairRange.first != pairRange.second )
					{
						pairRange = std::equal_range ( pDetectMap->begin(), pDetectMap->end(), CROW_PC, STAR_ORDER() );
						DETECTMAP_ITER iter = pairRange.first;
						for ( ; (iter!=pairRange.second); ++iter )
						{
							const STARGETID &sFindID = (*iter);
							GLPARTY_CLIENT* pPARTY_CLT = GLPartyClient::GetInstance().FindMember( sFindID.dwID );
							PGLCHARCLIENT pCHAR = GLGaeaClient::GetInstance().GetChar ( sFindID.dwID );
							if( !pCHAR )				continue;
							if( pCHAR->IsDie() )		continue;
							if( !pPARTY_CLT )			continue;
							
							GLPADATA sHP = pPARTY_CLT->m_sHP;
							float fPercent = ( float(sHP.wNow) / float(sHP.wMax) ) * 100.0f;
							float fDist = D3DXVec3Length ( &D3DXVECTOR3(m_vPos-pPARTY_CLT->m_vPos) );

							if( fPercent <= 70.0f && fDist < 60.0f )
							{
								bBuff = false;
								break;
							}
						}
					}
				}
			}
		}
	}

	if( !bBuff && !m_BotSystem.m_Skill.m_bActive )
	{
		for( int j = 0; j < 2 ; ++j)
		{
			bool bUse(false);
			for( int i = 0; i < 10; ++i)
			{
				INT nIndex = j * 10 + i;
				if( SetSelectSkillTarget( nIndex, m_vBotTargetPt, m_sACTAR, bBuff ) == S_OK )	
				{	
					bUse = true; 
					break;	
				}
			}
			if( bUse ) break;
		}
	}

	if( m_sACTAR.emACTAR == EMACTAR_NULL )
	{
		if ( m_BotSystem.m_Skill.m_bActive && bBotSkillSelectReady )
		{
			TryBotSelectSkillTarget( bBuff );
		}
		else if ( !m_BotSystem.m_Skill.m_bActive )
		{
			for( int i = 0; i < 10; ++i)
			{
				INT nIndex = 2 * 10 + i;
				if( SetSelectSkillTarget( nIndex, m_vBotTargetPt, m_sACTAR, bBuff ) == S_OK )	
				{	
					break;	
				}
			}
		}
	}

	/*ufdev new bot system2026 - QBox only when combat does not take priority */
	if ( m_BotSystem.m_Skill.m_bActive && m_BotSystem.m_Box.m_bActive )
	{
		bool bFoundQBox = false;
		sQBoxActar = FindNearItem( bFoundQBox );
		if ( bFoundQBox )
		{
			D3DXVECTOR3 vQBoxFromStart = sQBoxActar.sTARID.vPos - m_vBotPos;
			if ( D3DXVec3Length( &vQBoxFromStart ) <= (float)m_BotSystem.m_Skill.m_nRange &&
				!ShouldBotPreferCombatOverQBox( sQBoxActar ) )
			{
				m_sACTAR = sQBoxActar;
				bLoot = true;
			}
		}
	}
	
	PGLSKILL pRunSkill(NULL);
	if ( dwMR&(DXKEY_DOWNED|DXKEY_UP|DXKEY_DUP) )
	{
		m_sActiveSkill = m_sRunSkill;

		SKILL_MAP_ITER learniter = m_ExpSkills.find ( m_sActiveSkill.dwID );
		if ( learniter!=m_ExpSkills.end() )
		{
			SCHARSKILL &sSkill = (*learniter).second;
			pRunSkill = GLSkillMan::GetInstance().GetData ( m_sActiveSkill.wMainID, m_sActiveSkill.wSubID );
		}
	}

	/*ufdev new bot system2026*/
	if( pLAND && m_bBotFLeader && m_BotSystem.m_Follow.m_bActive )
	{
		GLPARTY_CLIENT* pPARTY_CLT = GLPartyClient::GetInstance().GetMaster();
		if( pPARTY_CLT )
		{
			float fFollowRange = (float)m_BotSystem.m_Follow.m_nRange;

			float fDist = D3DXVec3Length ( &D3DXVECTOR3(m_vPos-pPARTY_CLT->m_vPos) );
			if ( fDist > fFollowRange )
			{
				m_vBotPos = pPARTY_CLT->m_vPos;
				m_sACTAR.emACTAR = EMACTAR_NULL;
				pRunSkill = NULL;
				/* Follow has movement priority while outside the configured range. */
				D3DXVECTOR3 vFollowTarget = m_sTargetID.vPos - m_vBotPos;
				if ( !m_actorMove.PathIsActive() || D3DXVec3Length( &vFollowTarget ) > 15.0f )
					BotMoveTowardPoint( fTime, m_vBotPos );
				return S_OK;
			}
		}
	}

	GLCOPY* pACTTAR(NULL);

	EMCROW emCROW = m_sACTAR.sTARID.emCrow;

	bool bBRIGHTEVENT = GLGaeaClient::GetInstance().IsBRIGHTEVENT();

	if ( (emCROW==CROW_PC&&m_sACTAR.emACTAR==EMACTAR_PC_PVP) || m_sACTAR.emACTAR==EMACTAR_MOB || ( bBRIGHTEVENT&&m_sACTAR.emACTAR!=EMACTAR_NPC ) ||
		(emCROW==CROW_SUMMON&&m_sACTAR.emACTAR==EMACTAR_SUMMON_ATTACK) )
	{
		pACTTAR = GLGaeaClient::GetInstance().GetCopyActor ( m_sACTAR.sTARID );
	}

	if ( pACTTAR )
	{
		D3DXVECTOR3 vCenterTarget = m_sACTAR.sTARID.vPos;
		vCenterTarget.y += 10.f;

		D3DXVECTOR3 vFromTEMP = vFromPt;
		if( !GLGaeaClient::GetInstance().IsMapCollsion( vCenterTarget, vFromTEMP ) )
		{
			CInnerInterface::GetInstance().SetTargetInfo ( m_sACTAR.sTARID );
		}
	}

	bool bcontinue = ( m_sACTAR.emACTAR != EMACTAR_NULL );

	BOOL bMove(FALSE);
	D3DXVECTOR3	vMoveTo(0,0,0);
	if ( !IsACTION(GLAT_ATTACK) && !IsACTION(GLAT_SKILL) && !m_bVehicle && !m_bReqVehicle )
	{
		STARGETID sTARID = m_sACTAR.sTARID;
		if ( m_BotSystem.m_Skill.m_bActive && sTARID.dwID != EMTARGET_NULL )
			sTARID.vPos = GLGaeaClient::GetInstance().GetTargetPos( sTARID );

		if ( bLoot )
		{
			if ( m_sACTAR.emACTAR==EMACTAR_ITEM )
				ItemReaction(sTARID,DXKEY_DOWNED|DXKEY_UP,bcontinue,bMove,vMoveTo);
		}
		else if ( pRunSkill )
		{			
			SetDefenseSkill( false );

			/*ufdev new bot system2026 - cast pending self-buff even while mob is targeted */
			if ( m_BotSystem.m_Skill.m_bActive &&
				IsBotBuffSkill( m_sRunSkill ) &&
				!HasBotActiveSkillBuff( m_sRunSkill ) )
			{
				STARGETID sBuffTar( CROW_PC, m_dwGaeaID, m_vPos );
				if ( m_sACTAR.emACTAR == EMACTAR_PC_OUR || m_sACTAR.emACTAR == EMACTAR_PC_ANY )
					sBuffTar = m_sACTAR.sTARID;

				BotSkillReaction( sBuffTar, dwMR, false, bMove, vMoveTo );
			}
			else
			{
			EMIMPACT_TAR emTAR = pRunSkill->m_sBASIC.emIMPACT_TAR;
			bool bSKILL_ACT = ( emTAR==TAR_SELF || emTAR==TAR_ZONE );

			bool bSK2ENERMY(false), bSK2OUR(false), bSK2ANYBODY(false);
			switch ( pRunSkill->m_sBASIC.emIMPACT_SIDE )
			{
			default:				break;
			case SIDE_ENEMY:
				bSK2ENERMY = true;
				bcontinue = false;	
				break;
			
			case SIDE_OUR:
				bSK2OUR = true;
				bcontinue = false;	
				break;
			
			case SIDE_ANYBODY:
				bSK2ANYBODY = true;
				bcontinue = false;	
				break;
			};

			if ( bSKILL_ACT && m_sACTAR.emACTAR==EMACTAR_NULL )
			{
				D3DXVECTOR3 vCollisionPos;
				DWORD dwCollisionID;
				BOOL bCollision;
				GLGaeaClient::GetInstance().GetActiveMap()->GetNaviMesh()->IsCollision
				(
					vFromPt, m_vBotTargetPt,
					vCollisionPos, dwCollisionID, bCollision
				);

				if ( bCollision )
				{
					D3DXVECTOR3 vDir = vCollisionPos - GetPosition();
					sTARID.vPos = vCollisionPos;
				}
				else
				{
					if ( emTAR==TAR_ZONE )	bSKILL_ACT = false;
				}
			}

			switch ( m_sACTAR.emACTAR )
			{
			case EMACTAR_NULL:			if(bSKILL_ACT)	BotSkillReaction(sTARID,dwMR,bcontinue,bMove,vMoveTo);		break;
			case EMACTAR_SUMMON_ATTACK: if(bSK2ENERMY)	BotSkillReaction(sTARID,dwMR,bcontinue,bMove,vMoveTo);		break;
			case EMACTAR_PC_PVP:		if(bSK2ENERMY)	BotSkillReaction(sTARID,dwMR,bcontinue,bMove,vMoveTo);		break;
			case EMACTAR_MOB:			if(bSK2ENERMY)	BotSkillReaction(sTARID,dwMR,bcontinue,bMove,vMoveTo);		break;
			case EMACTAR_NPC:			break;
			case EMACTAR_PC_OUR:		if(bSK2OUR)		BotSkillReaction(sTARID,dwMR,bcontinue,bMove,vMoveTo);		break;
			case EMACTAR_PC_P2P:		break;
			case EMACTAR_PC_ANY:		if(bSK2ANYBODY)	BotSkillReaction(sTARID,dwMR,bcontinue,bMove,vMoveTo);		break;
			case EMACTAR_ITEM:			break;
			case EMACTAR_MATERIAL:		break;
			};
			}
		}
		else if ( !m_bRunBot && (dwML&(DXKEY_DOWNED|DXKEY_UP|DXKEY_DUP)) )
		{
			if( m_sACTAR.emACTAR==EMACTAR_NULL )	dwML = NULL;

			switch ( m_sACTAR.emACTAR )
			{
			case EMACTAR_NULL:			break;
			case EMACTAR_SUMMON_ATTACK: PvPReaction(sTARID,dwML,bcontinue,bMove,vMoveTo);	break;
			case EMACTAR_PC_PVP:		PvPReaction(sTARID,dwML,bcontinue,bMove,vMoveTo);	break;
			case EMACTAR_MOB:			MobReaction(sTARID,dwML,bcontinue,bMove,vMoveTo);	break;
			case EMACTAR_NPC:			NpcReaction(sTARID,dwML,bcontinue,bMove,vMoveTo);	break;
			case EMACTAR_PC_OUR:		break;
			case EMACTAR_PC_P2P:		P2PReaction(sTARID,dwML,bcontinue,bMove,vMoveTo);	break;
			case EMACTAR_PC_ANY:		break;
			case EMACTAR_ITEM:			ItemReaction(sTARID,dwML,bcontinue,bMove,vMoveTo);	break;
			case EMACTAR_MATERIAL:		GatheringReaction(sTARID,dwML,bcontinue,bMove,vMoveTo);	break;
			};
		}
	}

	if ( m_BotSystem.m_bAutoQuest && !bBuff && !bLoot && m_sACTAR.emACTAR == EMACTAR_MOB &&
		 !IsACTION(GLAT_ATTACK) && !IsACTION(GLAT_SKILL) && BotIsTargetLosBlocked(m_vBotTargetPt) )
	{
		/* Basic attacks also need a route around a wall even when the mob is
		   already within straight-line attack range. */
		if ( !bMove ) { bMove = TRUE; vMoveTo = m_vBotTargetPt; }
	}
	if ( bMove )
	{
		if ( m_BotSystem.m_Skill.m_bActive && m_BotSystem.m_bAutoQuest )
		{
			if ( !bBuff && !bLoot && m_sACTAR.emACTAR == EMACTAR_MOB )
			{
				D3DXVECTOR3 vApproach = vMoveTo - m_vBotTargetPt;
				float fApproachRange = D3DXVec3Length(&vApproach);
				if ( fApproachRange < (float)GETBODYRADIUS() ) fApproachRange = (float)GETBODYRADIUS();
				if ( !BotGetAttackMovePoint(m_vBotTargetPt,vMoveTo,fApproachRange,vMoveTo) )
				{
					BlockAutoQuestTarget(m_sACTAR.sTARID.dwID,10.0f);
					m_sACTAR.emACTAR = EMACTAR_NULL;
					m_sREACTION.RESET();
					if ( m_actorMove.PathIsActive() ) m_actorMove.Stop();
					return S_OK;
				}
				m_sREACTION.vMARK_POS = vMoveTo;
				m_dwAutoQuestScheduleIndex = UINT_MAX;
				m_fAutoQuestSpawnWait = 0.0f;
			}
			/* A long route around walls must not be rebuilt every frame.  Keep the
			   active path until it ends or the moving target changes position. */
			D3DXVECTOR3 vCurrentTarget = m_sTargetID.vPos - vMoveTo;
			if ( !m_actorMove.PathIsActive() || D3DXVec3Length( &vCurrentTarget ) > 5.0f )
			{
				if ( !BotMoveTowardPoint(fTime,vMoveTo) && !m_bSTATE_STUN && !m_bPassenger )
				{
					if ( m_sACTAR.emACTAR == EMACTAR_MOB ) BlockAutoQuestTarget(m_sACTAR.sTARID.dwID,10.0f);
					m_sACTAR.emACTAR = EMACTAR_NULL;
					m_sREACTION.RESET();
				}
			}
		}
		else if ( m_BotSystem.m_Skill.m_bActive )
		{
			D3DXVECTOR3 vMoveFromStart = vMoveTo - m_vBotPos;
			if ( D3DXVec3Length( &vMoveFromStart ) > (float)m_BotSystem.m_Skill.m_nRange )
			{
				m_sACTAR.emACTAR = EMACTAR_NULL;
				BotMoveTowardPoint( fTime, m_vBotPos );
			}
			else
				BotMoveTowardPoint( fTime, vMoveTo );
		}
		else
			ActionMoveTo ( fTime, vMoveTo+D3DXVECTOR3(0,+5,0), vMoveTo+D3DXVECTOR3(0,-5,0), FALSE, TRUE );
		return S_OK;
	}
	else if ( m_sACTAR.emACTAR==EMACTAR_NULL )
	{
		if ( m_BotSystem.m_bAutoQuest )
		{
			/* Recheck live quest mobs before choosing an empty spawn, entering
			   its wait, or leaving it after the timeout. During the route/wait,
			   the normal quarter-second scan can interrupt camping immediately. */
			if ( !m_actorMove.PathIsActive() &&
				 (m_dwAutoQuestScheduleIndex == UINT_MAX ||
				  m_fAutoQuestSpawnWait <= fElapsedTime || m_fAutoQuestSpawnWait >= 2.0f) )
			{
				UpdateAutoQuestMobTarget( 0.0f, TRUE );
				if ( m_sACTAR.emACTAR == EMACTAR_MOB ) return S_OK;
			}
			/* Keep following the current NavMesh route instead of recalculating a
			   spawn point every frame while the destination is still off-screen. */
			if ( m_actorMove.PathIsActive() ) return S_OK;
			D3DXVECTOR3 vQuestTarget(0,0,0);
			if ( GetAutoQuestMoveTarget( vQuestTarget ) )
			{
				D3DXVECTOR3 vQuestDistance = m_vPos - vQuestTarget;
				if ( D3DXVec3Length( &vQuestDistance ) > 15.0f )
				{
					m_fAutoQuestSpawnWait = 0.0f;
					if ( !BotMoveTowardPoint(fTime,vQuestTarget) && !m_bSTATE_STUN && !m_bPassenger )
					{
						if ( m_dwAutoQuestScheduleIndex != UINT_MAX )
							m_mapAutoQuestVisitedSchedules[m_dwAutoQuestScheduleIndex] = 10.0f;
						m_dwAutoQuestScheduleIndex = UINT_MAX;
					}
				}
				else
				{
					if ( m_fAutoQuestSpawnWait >= 2.0f )
					{
						if ( m_dwAutoQuestScheduleIndex != UINT_MAX )
							m_mapAutoQuestVisitedSchedules[m_dwAutoQuestScheduleIndex] = 20.0f;
						m_dwAutoQuestScheduleIndex = UINT_MAX;
						m_fAutoQuestSpawnWait = 0.0f;
					}
				}
				return S_OK;
			}
			/* Visited spawn cooldowns expire; otherwise search connected maps. */
			if ( m_mapAutoQuestVisitedSchedules.empty() && GetAutoQuestMobID() != UINT_MAX )
				FrameMoveAutoQuestTravel(fTime,GetAutoQuestMobID(),UINT_MAX,TRUE);
			else m_fAutoQuestDelay = 0.5f;
			return S_OK;
		}

		/* Return to the start point whenever no valid target remains. */
		if ( !m_BotSystem.m_Follow.m_bActive && !m_BotSystem.m_Macro.m_bActive )
		{
			D3DXVECTOR3 vDist = m_vPos - m_vBotPos;
			float fDist = D3DXVec3Length(&vDist);
			if ( 5.0f < fDist )
			{
				ActionMoveTo ( fTime, m_vBotPos+D3DXVECTOR3(0,+5,0), m_vBotPos+D3DXVECTOR3(0,-5,0), FALSE, TRUE );
				ReSetSTATE(EM_ACT_CONTINUEMOVE);
				return S_OK;
			}
		}
	}
	//else
	//{
	//	ActionMoveTo ( fTime, m_vBotTargetPt+D3DXVECTOR3(0,+5,0), m_sACTAR.sTARID.vPos+D3DXVECTOR3(0,-5,0), FALSE, TRUE );
	//	return S_OK;
	//}

	return S_OK;
}
/*PartySearch - Added By Bubu*/
HRESULT GLCharacter::ReqPartySearchJoin(DWORD dwGaeaID, DWORD dwPartyID )
{
	DWORD dwPARTYID = GLPartyClient::GetInstance().GetPartyID();

	if ( m_dwGaeaID == dwGaeaID ) 
		return E_FAIL;

	if ( dwPARTYID != PARTY_NULL ) 
		return E_FAIL;

	GLMSG::SNET_PARTY_SEARCH_LURE NetMsg;
	NetMsg.dwGaeaID = dwGaeaID;
	NetMsg.dwPartyID = dwPartyID;
	NETSEND ( (NET_MSG_GENERIC *) &NetMsg );
	

	return S_OK;
}

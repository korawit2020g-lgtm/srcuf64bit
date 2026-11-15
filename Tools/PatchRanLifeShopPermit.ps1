# A one-time byte-preserving ASCII replacement for the legacy non-UTF8 file.
# No database, game execution or non-F source is accessed.
Set-StrictMode -Version Latest
$ErrorActionPreference='Stop'
$taskTarget='F:\srcuf64bit\Lib_Client\G-Logic\GLCharPMarketMsg.cpp'
$taskEncoding=[Text.Encoding]::GetEncoding(28591)
$taskOriginalBytes=[IO.File]::ReadAllBytes($taskTarget)
$taskOriginal=$taskEncoding.GetString($taskOriginalBytes)
if ($taskOriginal.Contains('ranLifeShopPermit')) { throw 'Already patched; review existing changes.' }
$taskStart=$taskOriginal.IndexOf('HRESULT GLChar::MsgPMarketOpen ( NET_MSG_GENERIC* nmg )',[StringComparison]::Ordinal)
$taskEnd=$taskOriginal.IndexOf('HRESULT GLChar::MsgPMarketClose ( NET_MSG_GENERIC* nmg )',$taskStart,[StringComparison]::Ordinal)
if ($taskStart -lt 0 -or $taskEnd -le $taskStart) { throw 'Market function boundaries not found.' }
$taskBody=$taskOriginal.Substring($taskStart,$taskEnd-$taskStart)
function Replace-UniqueAscii([string]$text,[string]$old,[string]$new) {
    if (($text.IndexOf($old,[StringComparison]::Ordinal) -lt 0) -or
        ($text.IndexOf($old,[StringComparison]::Ordinal) -ne $text.LastIndexOf($old,[StringComparison]::Ordinal))) {
        throw ('Expected one ASCII match: '+$old)
    }
    return $text.Replace($old,$new)
}
$taskNL=if ($taskBody.Contains("`r`n")) { "`r`n" } else { "`n" }
$taskFlag=@'
	const bool ranLifeShopPermit = IsRanLifePersistent() &&
		RanLife::CommerceAIIdentity(GetRanLifeUserNum(),m_dwCharID) &&
		GetUserID()==GetRanLifeUserNum() && GetRanLifeUserNum()<=20024U &&
		RanLife::GetTownRole(*this)==RanLife::TOWN_SHOP && m_sMapID==SNATIVEID(22,0) &&
		GLGaeaServer::GetInstance().GetCharID(m_dwCharID)==this &&
		GLGaeaServer::GetInstance().GetChar(m_dwGaeaID)==this &&
		!IsSTATE(EM_ACT_DIE) && !IsSTATE(EM_REQ_LOGOUT) && IsSTATE(EM_GETVA_AFTER) &&
		!m_sTrade.Valid() && !VALID_HOLD_ITEM();
'@ -replace "`r?`n",$taskNL
$taskBody=Replace-UniqueAscii $taskBody "GLMSG::SNETPC_PMARKET_OPEN_FB`tNetMsgFB;" ("GLMSG::SNETPC_PMARKET_OPEN_FB`tNetMsgFB;"+$taskNL+$taskFlag)
$taskBody=Replace-UniqueAscii $taskBody 'if ( !pINVENITEM )' 'if ( !pINVENITEM && !ranLifeShopPermit )'
$taskBody=Replace-UniqueAscii $taskBody 'if ( CheckCoolTime( pINVENITEM->sItemCustom.sNativeID ) )' 'if ( !ranLifeShopPermit && CheckCoolTime( pINVENITEM->sItemCustom.sNativeID ) )'
$taskBody=Replace-UniqueAscii $taskBody 'SITEM *pITEM = GLItemMan::GetInstance().GetItem ( pINVENITEM->sItemCustom.sNativeID );' 'SITEM *pITEM = pINVENITEM ? GLItemMan::GetInstance().GetItem ( pINVENITEM->sItemCustom.sNativeID ) : NULL;'
$taskBody=Replace-UniqueAscii $taskBody 'if ( !pITEM )' 'if ( !pITEM && !ranLifeShopPermit )'
$taskBody=Replace-UniqueAscii $taskBody 'if ( pITEM->sBasicOp.emItemType!=ITEM_PRIVATEMARKET )' 'if ( !ranLifeShopPermit && pITEM->sBasicOp.emItemType!=ITEM_PRIVATEMARKET )'
$taskBody=Replace-UniqueAscii $taskBody 'DoDrugInvenItem ( pNetMsg->wPosX, pNetMsg->wPosY );' 'if (!ranLifeShopPermit) DoDrugInvenItem ( pNetMsg->wPosX, pNetMsg->wPosY );'
$taskValidate=@'
	if (ranLifeShopPermit)
	{
		GLPrivateMarket::MAPITEM& listed=m_sPMarket.GetItemList();
		for (GLPrivateMarket::MAPITEM_ITER i=listed.begin();i!=listed.end();++i)
		{
			const SSALEITEM& sale=i->second;
			SINVENITEM* actual=m_cInventory.GetItem(sale.sINVENPOS.wMainID,sale.sINVENPOS.wSubID);
			SITEM* definition=GLItemMan::GetInstance().GetItem(sale.sITEMCUSTOM.sNativeID);
			SITEM* disguise=GLItemMan::GetInstance().GetItem(sale.sITEMCUSTOM.nidDISGUISE);
			if (!actual || !definition || definition->IsTIMELMT() || sale.bSOLD || sale.dwNUMBER!=1 ||
				sale.llPRICE<5000 || sale.llPRICE>50000 ||
				memcmp(&actual->sItemCustom,&sale.sITEMCUSTOM,sizeof(SITEMCUSTOM)) ||
				!RanLife::CommerceEligibleMobStock(sale.sITEMCUSTOM.cGenType,sale.sITEMCUSTOM.lnGenNum,
					definition->sBasicOp.IsEXCHANGE(),definition->sBasicOp.IsEVENT(),definition->ISPILE(),
					definition->sBasicOp.emItemType==ITEM_QITEM,
					sale.sITEMCUSTOM.dwPetID!=0 || sale.sITEMCUSTOM.dwVehicleID!=0 ||
						definition->sBasicOp.emItemType==ITEM_PET_CARD || definition->sBasicOp.emItemType==ITEM_VEHICLE,
					!disguise || (disguise->sBasicOp.IsEXCHANGE() && !disguise->sBasicOp.IsEVENT()))) return S_FALSE;
		}
	}
'@ -replace "`r?`n",$taskNL
$taskBody=Replace-UniqueAscii $taskBody 'bool bOPEN = m_sPMarket.DoMarketOpen();' ($taskValidate+$taskNL+"`tbool bOPEN = m_sPMarket.DoMarketOpen();")
$taskNew=$taskOriginal.Substring(0,$taskStart)+$taskBody+$taskOriginal.Substring($taskEnd)
$taskNew=Replace-UniqueAscii $taskNew '#include "./GLGaeaServer.h"' ('#include "./GLGaeaServer.h"'+$taskNL+'#include "./RanLife/RanLifeTownField.h"'+$taskNL+'#include "./RanLife/RanLifeCommercePolicy.h"')
# Latin-1 is a reversible byte map. Every non-ASCII source byte is retained.
$taskOldNonAscii=@($taskOriginalBytes | Where-Object { $_ -ge 128 })
$taskNewBytes=$taskEncoding.GetBytes($taskNew)
$taskNewNonAscii=@($taskNewBytes | Where-Object { $_ -ge 128 })
if ($taskOldNonAscii.Count -ne $taskNewNonAscii.Count -or
    [Convert]::ToBase64String([byte[]]$taskOldNonAscii) -ne [Convert]::ToBase64String([byte[]]$taskNewNonAscii)) {
    throw 'Legacy source byte preservation failed.'
}
[IO.File]::WriteAllBytes($taskTarget,$taskNewBytes)
'PASS_AI_SHOP_ONLY_PERMIT_ASCII_PATCH_LEGACY_BYTES_PRESERVED'

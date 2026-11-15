"""Apply the bounded Global195 bot/client changes, preserving original encodings."""
from pathlib import Path
import hashlib
import json
import re
import sys
sys.dont_write_bytecode = True
root = Path(__file__).resolve().parents[1]
review = root / 'change-reviews/Global195-20261028-01'
review.mkdir(parents=True, exist_ok=True)
changes = []

def edit(relative, operation):
    path = root / relative
    saved = review / 'source-before' / relative
    before = saved.read_bytes() if saved.exists() else path.read_bytes()
    after = operation(before)
    if before == after:
        raise ValueError('No change: '+relative)
    if path.read_bytes() not in (before, after):
        raise ValueError('Concurrent source change: '+relative)
    saved.parent.mkdir(parents=True, exist_ok=True)
    saved.write_bytes(before)
    path.write_bytes(after)
    changes.append({'path': relative, 'before': hashlib.sha256(before).hexdigest(),
                    'after': hashlib.sha256(after).hexdigest()})

def once(data, old, new):
    if isinstance(old, str): old = old.encode('ascii')
    if isinstance(new, str): new = new.encode('ascii')
    if data.count(old) != 1:
        raise ValueError('Expected unique source anchor: '+repr(old[:95]))
    return data.replace(old, new, 1)

edit('GameClient/GameClient.cpp', lambda d: once(once(d,
    'CInstanceLimit g_limit(20);', 'CInstanceLimit g_limit(3);'),
    'Maximum 20 game clients reached.', 'Maximum 3 game clients reached.'))

def character(data):
    begin = data.index(b'BOOL GLCharacter::HasBotQBoxTargetEffect()')
    end = data.index(b'BOOL GLCharacter::ShouldBotPreferCombatOverQBox', begin)
    nl = b'\r\n' if b'\r\n' in data[begin:end] else b'\n'
    replacement = nl.join([
        b'BOOL GLCharacter::HasBotQBoxTargetEffect() const', b'{',
        b'\t// Pickup is a single all-boxes toggle; an existing effect does not lock it.',
        b'\treturn FALSE;', b'}', b'', b''])
    data = data[:begin] + replacement + data[end:]
    begin = data.index(b'HRESULT GLCharacter::FrameMoveBot( ')
    front, bot = data[:begin], data[begin:]
    bot = once(bot, b'\tif( IsDie() )\treturn E_FAIL;',
        b'\tif( IsDie() )\treturn E_FAIL;'+nl+nl+
        b'\t// Never retain a normal attack after entering skill-only automation.'+nl+
        b'\tif ( IsACTION(GLAT_ATTACK) )'+nl+b'\t{'+nl+
        b'\t\tm_sREACTION.RESET();'+nl+b'\t\tTurnAction(GLAT_IDLE);'+nl+b'\t}')
    bot = once(bot, 'else if ( dwML&(DXKEY_DOWNED|DXKEY_UP|DXKEY_DUP) )',
                    'else if ( !m_bRunBot && (dwML&(DXKEY_DOWNED|DXKEY_UP|DXKEY_DUP)) )')
    data=front+bot
    begin=data.index(b'BOOL GLCharacter::ShouldBotPreferCombatOverQBox(')
    end=data.index(b'BOOL GLCharacter::BotIsTargetLosBlocked(',begin)
    data=data[:begin]+nl.join([
        b'BOOL GLCharacter::ShouldBotPreferCombatOverQBox( const SACTIONTAR &sQBoxActar ) const',
        b'{',b'\tif ( sQBoxActar.emACTAR != EMACTAR_ITEM ) return TRUE;',
        b'\tif ( m_Action == GLAT_SKILL ) return TRUE;',
        b'\tif ( m_sRunSkill != NATIVEID_NULL() && IsBotBuffSkill(m_sRunSkill) &&',
        b'\t\t !HasBotActiveSkillBuff(m_sRunSkill) ) return TRUE;',
        b'\t// Finish the current cast, then collect; nearby mobs cannot starve boxes.',
        b'\treturn FALSE;',b'}',b'',b''])+data[end:]
    anchor=b'void GLCharacter::MobReaction ( const STARGETID &sTargetID, const DWORD dwML, const bool bcontinue, BOOL &bMove, D3DXVECTOR3 &vMoveTo )'+nl+b'{'+nl
    return once(data,anchor,anchor+b'\tif ( m_bRunBot ) return; // Automated combat never requests a normal attack.'+nl)
edit('Lib_Client/G-Logic/GLCharacter.cpp', character)

def start(data):
    match = re.search(rb'\tm_bRunBot = true;(\r?\n)\tm_bLastBotStatusSent = true;', data)
    if not match: raise ValueError('Bot approval anchor missing')
    nl = match[1]
    data=once(data, b'\tm_bRunBot = true;'+nl+b'\tm_bLastBotStatusSent = true;',
        b'\t// Cancel the existing normal attack before the bot can run its first tick.'+nl+
        b'\tm_sREACTION.RESET();'+nl+b'\tif ( IsACTION(GLAT_ATTACK) ) TurnAction(GLAT_IDLE);'+nl+
        b'\tm_bRunBot = true;'+nl+b'\tm_bLastBotStatusSent = true;')
    anchor=b'\tm_bAutoLoot = ( m_BotSystem.m_Skill.m_bActive && m_BotSystem.m_Box.m_bActive ) ? true : false;'
    at=data.index(anchor)+len(anchor)
    eol=b'\r\n' if data[at:at+2]==b'\r\n' else b'\n'
    return once(data,anchor,anchor+eol+eol+eol.join([
        b'\t// The explicit collect setting also enables native QBox opening.',
        b'\tif ( m_bAutoLoot )',b'\t{',
        b'\t\tCQBoxButton* pQBox = CInnerInterface::GetInstance().GetQBoxButton();',
        b'\t\tif ( pQBox && !pQBox->GetQBoxEnable() )',b'\t\t{',
        b'\t\t\tpQBox->SetQBoxEnable(true);',b'\t\t\tReqQBoxEnableState(true);',
        b'\t\t}',b'\t}']))
edit('Lib_Client/G-Logic/GLCharactorReq.cpp', start)

def ui(data):
    nl = b'\r\n' if b'\r\n' in data else b'\n'
    def text(value):
        return ''.join('\\x%02X' % b for b in value.encode('cp874')).encode('ascii')
    begin = data.index(b'\tconst SAUTOBOT_QBOX_ENTRY AUTOBOT_QBOX_ENTRIES[] =')
    end = data.index(b'\tconst int AUTOBOT_QBOX_COUNT', begin)
    data = data[:begin] + nl.join([
        b'\tconst SAUTOBOT_QBOX_ENTRY AUTOBOT_QBOX_ENTRIES[] =', b'\t{',
        b'\t\t{ -1, "'+text('ไม่เก็บ')+b'" },',
        b'\t\t{  0, "'+text('เก็บ')+b'" },', b'\t};', b'', b'']) + data[end:]
    # Identify the saved-preference block independently of its method name.
    anchor = b'\tm_nQBoxComboIndex = 0;'+nl+b'\tfor ( int i = 1; i < AUTOBOT_QBOX_COUNT; ++i )'
    begin = data.index(anchor)
    end = data.index(b'\tm_vecMacroSteps.clear();', begin)
    data = data[:begin] + nl.join([
        b'\tm_nQBoxComboIndex = bot.m_Box.m_bActive ? 1 : 0;',
        b'\tfor ( int i = 0; i < BOT_QBOX_TYPE_MAX; ++i )', b'\t{',
        b'\t\tif ( bot.m_Box.m_bPickType[i] ) { m_nQBoxComboIndex = 1; break; }',
        b'\t}', b'', b'']) + data[end:]
    begin = data.index(b'\tif ( m_nQBoxComboIndex > 0 && m_nQBoxComboIndex < AUTOBOT_QBOX_COUNT )')
    end = data.index(b'\tsBot.m_Follow.m_bActive', begin)
    data = data[:begin] + nl.join([
        b'\tif ( m_nQBoxComboIndex == 1 )', b'\t{',
        b'\t\tfor ( int i = 0; i < BOT_QBOX_TYPE_MAX; ++i )',
        b'\t\t\tsBot.m_Box.m_bPickType[i] = TRUE;',
        b'\t\tsBot.m_Box.m_bActive = sBot.m_Skill.m_bActive;',
        b'\t}', b'', b'']) + data[end:]
    return data
edit('Lib_ClientUI/Interface/AutoBotWindow/AutoBotWindow.cpp', ui)

def offline(data):
    nl = b'\r\n' if b'\r\n' in data else b'\n'
    old = (b'        if (distance<=normalRange && BeginNormalAttack(CROW_MOB,mob->m_dwGlobID,0)==S_OK &&'+nl+
           b'            IsACTION(GLAT_ATTACK)) state.attackKind=1;')
    return once(data, old, b'        // Skill-only bot: wait for a usable skill instead of a normal-attack fallback.')
edit('Lib_Client/G-Logic/GLBotSystem/OfflineBotCombat.inl', offline)

(review / 'source-changes.json').write_text(json.dumps(changes, indent=2), encoding='utf-8')
print(json.dumps(changes, indent=2))

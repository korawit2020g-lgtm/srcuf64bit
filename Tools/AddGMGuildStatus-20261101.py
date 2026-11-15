from pathlib import Path
root=Path(r'F:\srcuf64bit')
def edit(file,operations):
    p=root/file; b=p.read_bytes(); newline='\r\n' if b'\r\n' in b else '\n'
    for a,c in operations:
        a=a.replace('\n',newline).encode('ascii'); c=c.replace('\n',newline).encode('ascii')
        assert b.count(a)==1,(file,a[:80]); b=b.replace(a,c)
    p.write_bytes(b)
edit('Lib_Client/dxincommand.cpp',[
 ('strCOMMAND=="/ranlife_party" || strCOMMAND=="/ranlife_guild" ||',
  'strCOMMAND=="/ranlife_party" || strCOMMAND=="/ranlife_guild" ||\n            strCOMMAND=="/ranlife_guild_status" ||'),
 ('if (strCOMMAND=="/ranlife_guild")\n','if (strCOMMAND=="/ranlife_guild" || strCOMMAND=="/ranlife_guild_status")\n'),
 ('request.dwAction=RanLifeGm::ACTION_GUILD_CREATE;',
  'request.dwAction=strCOMMAND=="/ranlife_guild" ? RanLifeGm::ACTION_GUILD_CREATE : RanLifeGm::ACTION_GUILD_STATUS;')])
edit('Lib_Network/s_CAgentServerMsg.cpp',[
 ('\t\tif (pending != g_RanLifeGmPending.end())',
  '\t\tconst bool guildStatus=((GLMSG::SNET_GM_RANLIFE_C2A*)nmg)->dwAction==RanLifeGm::ACTION_GUILD_STATUS;\n\t\tif (pending != g_RanLifeGmPending.end() && !guildStatus)'),
 ('\t\t// Serialize mutation acknowledgements across all GMs.',
  '\t\tif (request->dwAction==RanLifeGm::ACTION_GUILD_STATUS)\n\t\t{\n\t\t\tchar report[RanLifeGm::DETAIL_BYTES]={0};\n\t\t\tRanLifeGMGuild::Status(request->dwTemplateCharID,report,sizeof(report));\n\t\t\tSendRanLifeGmText(*this,dwClient,report);\n\t\t\tg_RanLifeGmLastCommand[dwGaeaID]=now;\n\t\t\treturn NET_OK;\n\t\t}\n\n\t\t// Serialize mutation acknowledgements across all GMs.')])
print('Read-only guild status can query without replacing an in-flight mutation')

from pathlib import Path
p=Path(r'F:\srcuf64bit\Lib_Network\s_CAgentServerMsg.cpp')
b=p.read_bytes()
operations=[
 ('\tif (nmg->nType==NET_MSG_GCTRL_CLUB_NEW_DB2AGT &&\n\t\t(!pMsg->bLocalOrigin || nmg->dwSize!=sizeof(GLMSG::SNET_CLUB_NEW_DB2AGT))) return NET_ERROR;',
  '\tif (nmg->nType==NET_MSG_GCTRL_CLUB_NEW_DB2AGT)\n\t{\n\t\tif (!pMsg->bLocalOrigin || nmg->dwSize!=sizeof(GLMSG::SNET_CLUB_NEW_DB2AGT)) return NET_ERROR;\n\t\t// Virtual slots are not indexes into the real client-manager array.\n\t\treturn SUCCEEDED(GLAgentServer::GetInstance().MsgProcess(nmg,pMsg->dwClient,GAEAID_NULL)) ? NET_OK : NET_ERROR;\n\t}'),
 ('\t\t\tSendRanLifeGmText(*this, dwClient,\n\t\t\t\t"Field unavailable; saved mode intent will reconcile automatically");',
  '\t\t\tSendRanLifeGmText(*this, dwClient,validControl ?\n\t\t\t\t"Control request was not acknowledged by Field; query control/guild status before retry" :\n\t\t\t\t"Field unavailable; saved mode intent will reconcile automatically");')]
for a,c in operations:
    a=a.encode('ascii'); c=c.encode('ascii'); assert b.count(a)==1,a[:80]; b=b.replace(a,c)
p.write_bytes(b)
print('Trusted local guild callback bypasses ordinary client-slot indexing; failure feedback corrected')

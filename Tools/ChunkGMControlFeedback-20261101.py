from pathlib import Path
p=Path(r'F:\srcuf64bit\Lib_Network\s_CAgentServerMsg.cpp')
b=p.read_bytes()
a='''		NET_CHAT_FB feedback;
		feedback.emType = CHAT_TYPE_PRIVATE;
		StringCchCopy(feedback.szName, CHR_ID_LENGTH+1, "RanLife");
		StringCchCopy(feedback.szChatMsg, CHAT_MSG_SIZE+1, szText);
		agent.SendClient(dwClient, &feedback);'''.encode('ascii')
c='''        const char* remaining=szText;
        while (*remaining)
        {
            while (*remaining==' ') ++remaining;
            if (!*remaining) break;
            const DWORD length=DWORD(strlen(remaining));
            const DWORD part=RanLifeGm::MessageChunk(remaining,length,CHAT_MSG_SIZE);
            if (!part) break;
            NET_CHAT_FB feedback;
            memset(feedback.szName,0,sizeof(feedback.szName));
            memset(feedback.szChatMsg,0,sizeof(feedback.szChatMsg));
            feedback.emType=CHAT_TYPE_PRIVATE;
            StringCchCopyA(feedback.szName,CHR_ID_LENGTH+1,"RanLife");
            StringCchCopyNA(feedback.szChatMsg,CHAT_MSG_SIZE+1,remaining,part);
            agent.SendClient(dwClient,&feedback);
            remaining+=part;
        }'''.encode('ascii')
assert b.count(a)==1
p.write_bytes(b.replace(a,c))
print('Long GM feedback now arrives in bounded complete chat chunks, not truncated at 100 bytes')

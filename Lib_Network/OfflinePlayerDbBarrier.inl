// Included once in the Field message TU. The canonical GameDB executor is
// serialized across ExecuteJob/ExecuteJobLast. A callback is evidence of queue
// ordering, not of a save: the Field must still observe the full-save fence.
namespace OfflineBarrierDetail
{
    class Barrier : public CDbAction
    {
        CFieldServer* field;
        OfflinePlayer::BarrierResult result;
    public:
        Barrier(CFieldServer* server,const OfflinePlayer::Control& owner,DWORD sequence):field(server)
        {
            result.user=owner.user;result.character=owner.character;result.boot=owner.boot;
            result.generation=owner.generation;result.token=owner.token;result.sequence=sequence;
        }
        virtual int Execute(CServer* server)
        {
            if(server!=field || !GLGaeaServer::GetInstance().GetDBMan()) return NET_ERROR;
            return field->InsertMsg(0,&result);
        }
    };
    class SaveRetry : public CDbAction
    {
        DWORD user;
    public:
        SaveRetry(DWORD account):user(account){}
        virtual int Execute(CServer*)
        {CDbActSaveChar::RetryFailedPlayerSave(user);return NET_OK;}
    };
}
bool CFieldServer::QueueOfflineBarrier(const OfflinePlayer::Control& owner,DWORD sequence)
{
    if(!sequence || !GLGaeaServer::GetInstance().GetDBMan()) return false;
    CDbExecuter::GetInstance()->AddJob(new OfflineBarrierDetail::Barrier(this,owner,sequence));
    return true;
}
bool CFieldServer::QueueOfflineSaveRetry(DWORD user)
{
    if(!user || !GLGaeaServer::GetInstance().GetDBMan()) return false;
    CDbExecuter::GetInstance()->AddJob(new OfflineBarrierDetail::SaveRetry(user));return true;
}

#include <stdio.h>
#include <stdlib.h>
#include "../Lib_Network/OfflinePlayerTransportLifetime.h"

using namespace OfflinePlayer::Transport;
static unsigned long checks=0;
#define CHECK(value) do { ++checks; if (!(value)) { \
    printf("FAIL line %d: %s\n",__LINE__,#value); exit(1); } } while (0)

static int managerA=0,managerB=0,buffer[8]={0},message[8]={0};

static EndpointKey Bind(LifetimeCore& core,const void* manager,UInt32 slot=100)
{
    EndpointKey endpoint;
    CHECK(core.Bind(manager,slot,SocketIdentity(1234)+slot,endpoint));
    CHECK(endpoint.Valid());
    return endpoint;
}
static Snapshot Read(LifetimeCore& core,const EndpointKey& endpoint)
{
    Snapshot state;
    CHECK(core.ReadSnapshot(endpoint,state));
    CHECK(core.CanRelease(endpoint)==(state.frozen && state.sealed &&
        !state.io && !state.handlers && !state.queued && !state.posting));
    return state;
}
static void DrainOperation(LifetimeCore& core,const OperationKey& operation)
{
    HandlerKey handler;
    CHECK(core.BeginCompletion(operation,handler));
    CHECK(!core.EndHandler(handler));
    CHECK(core.Retire(operation));
    CHECK(!core.Retire(operation));
    CHECK(core.EndHandler(handler));
    CHECK(!core.EndHandler(handler));
}
static void ReleaseEmpty(LifetimeCore& core,const EndpointKey& endpoint)
{
    CHECK(core.Freeze(endpoint)); CHECK(core.Seal(endpoint));
    CHECK(core.CanRelease(endpoint)); CHECK(core.Release(endpoint));
    CHECK(!core.Release(endpoint)); CHECK(!core.CanRelease(endpoint));
}

static void TestEndpointIdentityAndGates()
{
    LifetimeCore core;
    EndpointKey first=Bind(core,&managerA), second=Bind(core,&managerB);
    CHECK(first.epoch!=second.epoch);
    CHECK(core.EndpointCount()==2);
    EndpointKey rejected;
    CHECK(!core.Bind(&managerA,100,888,rejected)); CHECK(!rejected.Valid());
    CHECK(!core.Bind(0,100,888,rejected));
    CHECK(!core.Bind(&managerA,0xffffffffU,888,rejected));
    CHECK(!core.Seal(first)); CHECK(!core.Release(first));
    CHECK(core.AllowNetworkDispatch(first));
    EndpointKey stale=first; ++stale.epoch;
    CHECK(!core.Freeze(stale)); CHECK(!core.Seal(stale));
    CHECK(!core.CanRelease(stale)); CHECK(!core.AllowNetworkDispatch(stale));
    OperationKey op;
    CHECK(!core.BeginPost(stale,&buffer[0],IO_RECEIVE,op));
    CHECK(!core.BeginPost(first,0,IO_RECEIVE,op));
    CHECK(!core.BeginPost(first,&buffer[0],IoKind(99),op));
    CHECK(core.Freeze(first)); CHECK(core.Freeze(first));
    CHECK(!core.AllowNetworkDispatch(first));
    CHECK(!core.CanRelease(first)); // Closure has not been acknowledged.
    CHECK(!core.BeginPost(first,&buffer[0],IO_RECEIVE,op));
    QueueKey queued;
    CHECK(!core.QueueBegin(first,&message[0],queued));
    CHECK(core.Seal(first)); CHECK(core.Seal(first));
    CHECK(core.CanRelease(first)); CHECK(core.Release(first));
    EndpointKey replacement=Bind(core,&managerA);
    CHECK(replacement.epoch>first.epoch);
    CHECK(!core.Freeze(first)); CHECK(!core.Release(first));
    CHECK(core.AllowNetworkDispatch(replacement));
    CHECK(Read(core,replacement).socketIdentity==1334);
    ReleaseEmpty(core,replacement); ReleaseEmpty(core,second);
    CHECK(core.EndpointCount()==0);
}

static void TestPostAndCompletionLifetime()
{
    LifetimeCore core;
    EndpointKey first=Bind(core,&managerA), other=Bind(core,&managerB);
    OperationKey op,found,duplicate;
    HandlerKey handler,rejected;
    CHECK(core.BeginPost(first,&buffer[0],IO_RECEIVE,op));
    CHECK(Read(core,first).io==1 && Read(core,first).posting==1);
    CHECK(!core.FindOperation(&managerA,100,&buffer[0],found));
    CHECK(!core.BeginCompletion(op,handler)); // Adapter must finish registering the post result.
    CHECK(!core.Retire(op)); CHECK(!core.Freeze(first)); CHECK(!core.Seal(first));
    CHECK(!core.BeginPost(other,&buffer[0],IO_SEND,duplicate));
    CHECK(!core.FinishPost(op,PostResult(99)));
    CHECK(Read(core,first).posting==1);
    CHECK(core.FinishPost(op,POST_ACCEPTED));
    CHECK(!core.FinishPost(op,POST_ACCEPTED));
    CHECK(core.FindOperation(&managerA,100,&buffer[0],found)); CHECK(found.Same(op));
    CHECK(!core.FindOperation(&managerB,100,&buffer[0],found));
    CHECK(!core.FindOperation(&managerA,101,&buffer[0],found));
    OperationKey forged=op; forged.endpoint=other;
    CHECK(!core.BeginCompletion(forged,handler));
    CHECK(core.Freeze(first)); CHECK(core.Seal(first));
    CHECK(!core.CanRelease(first)); // Returning from closesocket is NOT drain proof.
    CHECK(core.BeginCompletion(op,handler));
    CHECK(!core.BeginCompletion(op,rejected));
    CHECK(!core.FindOperation(&managerA,100,&buffer[0],found));
    CHECK(Read(core,first).io==1 && Read(core,first).handlers==1);
    CHECK(!core.EndHandler(handler)); CHECK(!core.Release(first));
    CHECK(core.Retire(op));
    CHECK(Read(core,first).io==0 && Read(core,first).handlers==1);
    CHECK(!core.Release(first)); // In-handler close/parse continuation still alive.

    // Returning the retired object to its pool permits another endpoint to use
    // that address, but the old handler still pins its own original slot.
    OperationKey replacement;
    CHECK(core.BeginPost(other,&buffer[0],IO_SEND,replacement));
    CHECK(replacement.token!=op.token);
    CHECK(!core.Retire(op)); CHECK(!core.FinishPost(op,POST_FAILED_NO_COMPLETION));
    CHECK(Read(core,other).io==1 && Read(core,other).posting==1);
    CHECK(core.EndHandler(handler)); CHECK(!core.EndHandler(handler));
    CHECK(core.Release(first));
    CHECK(core.FinishPost(replacement,POST_ACCEPTED));
    DrainOperation(core,replacement); ReleaseEmpty(core,other);
}

static void TestPartialSendOwnership()
{
    LifetimeCore core;
    EndpointKey endpoint=Bind(core,&managerA);
    OperationKey original,reposted,unused;
    HandlerKey oldHandler,newHandler;
    CHECK(core.BeginPost(endpoint,&buffer[0],IO_SEND,original));
    CHECK(core.FinishPost(original,POST_ACCEPTED));
    CHECK(core.BeginCompletion(original,oldHandler));
    CHECK(core.Repost(oldHandler,original,reposted));
    CHECK(reposted.overlapped==original.overlapped && reposted.token!=original.token);
    CHECK(Read(core,endpoint).io==1 && Read(core,endpoint).posting==1 &&
        Read(core,endpoint).handlers==1);
    CHECK(!core.Retire(original)); CHECK(!core.Repost(oldHandler,original,unused));
    CHECK(!core.Freeze(endpoint));
    CHECK(core.FinishPost(reposted,POST_ACCEPTED));
    CHECK(core.BeginCompletion(reposted,newHandler));
    CHECK(core.Retire(reposted));
    CHECK(core.Freeze(endpoint)); CHECK(core.Seal(endpoint));
    CHECK(Read(core,endpoint).io==0 && Read(core,endpoint).handlers==2);
    CHECK(!core.Release(endpoint));
    CHECK(core.EndHandler(newHandler)); CHECK(!core.Release(endpoint));
    CHECK(core.EndHandler(oldHandler)); CHECK(core.Release(endpoint));

    endpoint=Bind(core,&managerA);
    CHECK(core.BeginPost(endpoint,&buffer[0],IO_SEND,original));
    CHECK(core.FinishPost(original,POST_ACCEPTED));
    CHECK(core.BeginCompletion(original,oldHandler));
    CHECK(core.Freeze(endpoint)); CHECK(core.Seal(endpoint));
    CHECK(!core.Repost(oldHandler,original,reposted));
    CHECK(core.Retire(original)); CHECK(core.EndHandler(oldHandler));
    CHECK(core.Release(endpoint));

    endpoint=Bind(core,&managerA);
    CHECK(core.BeginPost(endpoint,&buffer[0],IO_RECEIVE,original));
    CHECK(core.FinishPost(original,POST_ACCEPTED));
    CHECK(core.BeginCompletion(original,oldHandler));
    CHECK(!core.Repost(oldHandler,original,reposted)); // A receive uses a new posted object.
    CHECK(core.Retire(original)); CHECK(core.EndHandler(oldHandler));
    ReleaseEmpty(core,endpoint);

    // Adapters may replace the current send key in place. A failure must not
    // destroy the key still needed for terminal retirement.
    endpoint=Bind(core,&managerA);
    CHECK(core.BeginPost(endpoint,&buffer[0],IO_SEND,original));
    CHECK(core.FinishPost(original,POST_ACCEPTED));
    CHECK(core.BeginCompletion(original,oldHandler));
    const OperationKey before=original;
    CHECK(core.Repost(oldHandler,original,original));
    CHECK(original.token!=before.token && original.overlapped==before.overlapped);
    CHECK(core.FinishPost(original,POST_ACCEPTED));
    CHECK(core.EndHandler(oldHandler));
    CHECK(core.BeginCompletion(original,newHandler));
    CHECK(core.Freeze(endpoint)); CHECK(core.Seal(endpoint));
    const OperationKey held=original;
    CHECK(!core.Repost(newHandler,original,original)); CHECK(original.Same(held));
    CHECK(core.Retire(original)); CHECK(core.EndHandler(newHandler));
    CHECK(core.Release(endpoint));
}

static void TestImmediateFailuresAndSyntheticCompletion()
{
    LifetimeCore core;
    EndpointKey endpoint=Bind(core,&managerA);
    OperationKey receive,send,reposted;
    HandlerKey handler;
    CHECK(core.BeginPost(endpoint,&buffer[0],IO_RECEIVE,receive));
    CHECK(!core.FinishPost(receive,POST_SYNTHETIC));
    CHECK(Read(core,endpoint).posting==1);
    CHECK(core.FinishPost(receive,POST_FAILED_NO_COMPLETION));
    CHECK(!core.BeginCompletion(receive,handler));
    CHECK(Read(core,endpoint).io==0 && Read(core,endpoint).posting==0);

    CHECK(core.BeginPost(endpoint,&buffer[0],IO_SEND,send));
    CHECK(core.FinishPost(send,POST_SYNTHETIC));
    CHECK(core.Freeze(endpoint)); CHECK(core.Seal(endpoint));
    CHECK(!core.CanRelease(endpoint));
    DrainOperation(core,send); CHECK(core.Release(endpoint));

    // Immediate WSASend failure plus failed PostQueuedCompletionStatus has no
    // future callback. Retire locally, not by waiting for a phantom completion.
    endpoint=Bind(core,&managerA);
    CHECK(core.BeginPost(endpoint,&buffer[0],IO_SEND,send));
    CHECK(core.FinishPost(send,POST_FAILED_NO_COMPLETION));
    CHECK(!core.BeginCompletion(send,handler));
    ReleaseEmpty(core,endpoint);

    // A partial send's repost can fail immediately while its previous handler
    // is still on the stack. Both kinds of ownership must be retired.
    endpoint=Bind(core,&managerA);
    CHECK(core.BeginPost(endpoint,&buffer[0],IO_SEND,send));
    CHECK(core.FinishPost(send,POST_ACCEPTED));
    CHECK(core.BeginCompletion(send,handler));
    CHECK(core.Repost(handler,send,reposted));
    CHECK(core.FinishPost(reposted,POST_FAILED_NO_COMPLETION));
    CHECK(core.Freeze(endpoint)); CHECK(core.Seal(endpoint));
    CHECK(!core.CanRelease(endpoint));
    CHECK(core.EndHandler(handler)); CHECK(core.Release(endpoint));
}

static void TestQueuedMessageLifetimeAndPointerReuse()
{
    LifetimeCore core;
    EndpointKey endpoint=Bind(core,&managerA);
    QueueKey first,second,found;
    CHECK(core.QueueBegin(endpoint,&message[0],first));
    CHECK(core.QueueBegin(endpoint,&message[1],second));
    CHECK(!core.QueueBegin(endpoint,&message[0],found));
    CHECK(!core.QueueBegin(endpoint,0,found));
    CHECK(core.FindQueue(&message[0],found)); CHECK(found.Same(first));
    CHECK(Read(core,endpoint).queued==2);
    CHECK(core.Freeze(endpoint)); CHECK(core.Seal(endpoint));
    CHECK(!core.AllowNetworkDispatch(first.endpoint));
    CHECK(!core.Release(endpoint));
    CHECK(core.QueueEnd(first)); CHECK(!core.QueueEnd(first));
    CHECK(!core.FindQueue(&message[0],found));
    CHECK(!core.Release(endpoint));
    QueueKey forged=second; ++forged.endpoint.epoch;
    CHECK(!core.QueueEnd(forged));
    CHECK(core.QueueEnd(second)); CHECK(core.Release(endpoint));
    EndpointKey replacement=Bind(core,&managerA);
    CHECK(replacement.epoch!=endpoint.epoch);
    CHECK(core.QueueBegin(replacement,&message[0],found));
    CHECK(found.token!=first.token);
    CHECK(!core.QueueEnd(first)); CHECK(Read(core,replacement).queued==1);
    CHECK(core.QueueEnd(found)); ReleaseEmpty(core,replacement);
}

static void TestBoundsAndSequenceExhaustion()
{
    const Limits invalid[]={Limits(0),Limits(1,0),Limits(1,1,0),Limits(1,1,1,0),
        Limits(1,1,1,1,0),Limits(1,1,1,1,~Sequence(0)),Limits(0xffffffffU)};
    for (UInt32 i=0;i<sizeof(invalid)/sizeof(invalid[0]);++i)
    {
        LifetimeCore core(invalid[i]); EndpointKey endpoint;
        CHECK(!invalid[i].Valid()); CHECK(!core.Bind(&managerA,100,123,endpoint));
        CHECK(core.EndpointCount()==0);
    }
    LifetimeCore core(Limits(2,2,1,1));
    EndpointKey first=Bind(core,&managerA),second=Bind(core,&managerB),third;
    CHECK(!core.Bind(&managerA,101,124,third));
    OperationKey a,b,c;
    CHECK(core.BeginPost(first,&buffer[0],IO_RECEIVE,a));
    CHECK(core.BeginPost(second,&buffer[1],IO_SEND,b));
    CHECK(!core.BeginPost(first,&buffer[2],IO_SEND,c));
    CHECK(core.OperationCount()==2);
    CHECK(core.FinishPost(a,POST_ACCEPTED)); CHECK(core.FinishPost(b,POST_ACCEPTED));
    HandlerKey ha,hb;
    CHECK(core.BeginCompletion(a,ha)); CHECK(!core.BeginCompletion(b,hb));
    CHECK(Read(core,second).io==1 && Read(core,second).handlers==0);
    CHECK(core.Retire(a)); CHECK(core.EndHandler(ha));
    CHECK(core.BeginCompletion(b,hb)); CHECK(core.Retire(b)); CHECK(core.EndHandler(hb));
    QueueKey qa,qb;
    CHECK(core.QueueBegin(first,&message[0],qa));
    CHECK(!core.QueueBegin(second,&message[1],qb));
    CHECK(core.QueueCount()==1); CHECK(core.QueueEnd(qa));
    ReleaseEmpty(core,first); ReleaseEmpty(core,second);

    LifetimeCore epochs(Limits(1,2,2,2,2));
    first=Bind(epochs,&managerA); ReleaseEmpty(epochs,first);
    second=Bind(epochs,&managerA); ReleaseEmpty(epochs,second);
    CHECK(second.epoch>first.epoch);
    CHECK(!epochs.Bind(&managerA,100,1,third)); CHECK(epochs.EndpointCount()==0);

    LifetimeCore sequences(Limits(1,2,2,2,2));
    first=Bind(sequences,&managerA);
    for (UInt32 j=0;j<2;++j)
    {
        CHECK(sequences.BeginPost(first,&buffer[0],IO_SEND,a));
        CHECK(sequences.FinishPost(a,POST_ACCEPTED));
        DrainOperation(sequences,a);
        CHECK(sequences.QueueBegin(first,&message[0],qa)); CHECK(sequences.QueueEnd(qa));
    }
    CHECK(!sequences.BeginPost(first,&buffer[0],IO_SEND,a));
    CHECK(!sequences.QueueBegin(first,&message[0],qa));
    CHECK(Read(sequences,first).io==0 && Read(sequences,first).queued==0);
    ReleaseEmpty(sequences,first);
}

static void TestAdversarialDrainOrders()
{
    LifetimeCore core(Limits(1,1,1,1));
    EndpointKey previous;
    OperationKey oldOperation;
    HandlerKey oldHandler;
    QueueKey oldQueue;
    UInt32 seed=12345;
    for (UInt32 round=0;round<1000;++round)
    {
        EndpointKey endpoint=Bind(core,&managerA,100);
        OperationKey operation;
        HandlerKey handler;
        QueueKey queue;
        CHECK(core.BeginPost(endpoint,&buffer[0],IO_RECEIVE,operation));
        CHECK(core.FinishPost(operation,POST_ACCEPTED));
        CHECK(core.QueueBegin(endpoint,&message[0],queue));
        if (round)
        {
            CHECK(endpoint.epoch>previous.epoch);
            CHECK(!core.Release(previous)); CHECK(!core.Freeze(previous));
            CHECK(!core.Retire(oldOperation)); CHECK(!core.EndHandler(oldHandler));
            CHECK(!core.QueueEnd(oldQueue));
        }
        CHECK(core.Freeze(endpoint)); CHECK(core.Seal(endpoint));
        CHECK(!core.CanRelease(endpoint));
        seed=seed*1664525U+1013904223U;
        const bool queueFirst=(seed & 0x10000U)!=0;
        if (queueFirst) CHECK(core.QueueEnd(queue));
        CHECK(core.BeginCompletion(operation,handler));
        CHECK(!core.CanRelease(endpoint));
        CHECK(!core.Release(endpoint)); CHECK(!core.EndHandler(handler));
        CHECK(core.Retire(operation));
        CHECK(Read(core,endpoint).io==0 && Read(core,endpoint).handlers==1);
        CHECK(!core.CanRelease(endpoint));
        if (!queueFirst) CHECK(core.QueueEnd(queue));
        CHECK(!core.CanRelease(endpoint));
        CHECK(core.EndHandler(handler)); CHECK(core.CanRelease(endpoint));
        CHECK(core.Release(endpoint));
        previous=endpoint; oldOperation=operation; oldHandler=handler; oldQueue=queue;
        CHECK(core.EndpointCount()==0 && core.OperationCount()==0 &&
            core.HandlerCount()==0 && core.QueueCount()==0);
    }
}

int main()
{
    TestEndpointIdentityAndGates(); TestPostAndCompletionLifetime();
    TestPartialSendOwnership(); TestImmediateFailuresAndSyntheticCompletion();
    TestQueuedMessageLifetimeAndPointerReuse(); TestBoundsAndSequenceExhaustion();
    TestAdversarialDrainOrders();
    printf("Offline player transport lifetime: PASS (%lu checks), pointer=%u; serialized model only, no Winsock/IOCP/DB\n",
        checks,unsigned(sizeof(void*)));
    return 0;
}

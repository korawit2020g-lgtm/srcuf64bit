/*ufdev safe*/
#include "UFNet.h"
#include <string.h>

// XTEA constants
#define UFNET_DELTA 0x9E3779B9u
#define UFNET_ROUNDS 32          // 32 cycles = 64 Feistel rounds (standard XTEA)

// Encrypt one 64-bit block (v0,v1) in place with the 128-bit key.
static void XteaEncryptBlock(DWORD v[2], const DWORD key[4])
{
    DWORD v0 = v[0], v1 = v[1], sum = 0;
    for (int i = 0; i < UFNET_ROUNDS; ++i)
    {
        v0  += (((v1 << 4) ^ (v1 >> 5)) + v1) ^ (sum + key[sum & 3]);
        sum += UFNET_DELTA;
        v1  += (((v0 << 4) ^ (v0 >> 5)) + v0) ^ (sum + key[(sum >> 11) & 3]);
    }
    v[0] = v0; v[1] = v1;
}

// Produce the 8-byte keystream block for a given direction + block index.
static void Keystream(const UFNetCtx* ctx, int dir, unsigned __int64 blockIndex, BYTE out[8])
{
    DWORD v[2];
    v[0] = (DWORD)(blockIndex & 0xFFFFFFFFu);
    v[1] = (DWORD)(blockIndex >> 32)
         ^ ctx->nonce
         ^ (dir == UFNET_TX ? 0xA5A5A5A5u : 0x5A5A5A5Au); // separate TX/RX streams
    XteaEncryptBlock(v, ctx->key);
    memcpy(out, v, 8);
}

// Core XOR over an arbitrary byte range starting at *pos (advances *pos).
static void Transform(const UFNetCtx* ctx, int dir, unsigned __int64* pos, BYTE* buf, int len)
{
    unsigned __int64 p = *pos;
    BYTE ks[8];
    unsigned __int64 curBlock = (unsigned __int64)-1; // force first fill
    for (int i = 0; i < len; ++i)
    {
        unsigned __int64 blk = p >> 3;       // p / 8
        unsigned int     off = (unsigned int)(p & 7); // p % 8
        if (blk != curBlock) { Keystream(ctx, dir, blk, ks); curBlock = blk; }
        buf[i] = (BYTE)(buf[i] ^ ks[off]);
        ++p;
    }
    *pos = p;
}

void UFNet_Clear(UFNetCtx* ctx)
{
    if (!ctx) return;
    memset(ctx, 0, sizeof(*ctx));
    ctx->keyed = 0;
}

void UFNet_SessionInit(UFNetCtx* ctx, const DWORD key[4], DWORD nonce)
{
    if (!ctx) return;
    ctx->key[0] = key[0]; ctx->key[1] = key[1];
    ctx->key[2] = key[2]; ctx->key[3] = key[3];
    ctx->nonce  = nonce;
    ctx->txPos  = 0;
    ctx->rxPos  = 0;
    ctx->keyed  = 1;
}

void UFNet_SessionInitStatic(UFNetCtx* ctx)
{
    DWORD k[4];
    k[0] = UFNET_SK0; k[1] = UFNET_SK1; k[2] = UFNET_SK2; k[3] = UFNET_SK3;
    UFNet_SessionInit(ctx, k, UFNET_SNONCE);
}

// client -> server channel uses txPos + TX stream
void UFNet_EncryptOut(UFNetCtx* ctx, void* buf, int len)
{
#if UFNET_ENABLE
    if (!ctx || !ctx->keyed || len <= 0 || !buf) return;
    Transform(ctx, UFNET_TX, &ctx->txPos, (BYTE*)buf, len);
#else
    (void)ctx; (void)buf; (void)len;
#endif
}

// server -> client channel uses rxPos + RX stream
void UFNet_DecryptIn(UFNetCtx* ctx, void* buf, int len)
{
#if UFNET_ENABLE
    if (!ctx || !ctx->keyed || len <= 0 || !buf) return;
    Transform(ctx, UFNET_RX, &ctx->rxPos, (BYTE*)buf, len);
#else
    (void)ctx; (void)buf; (void)len;
#endif
}

// SERVER: bytes from client = client->server channel (TX stream, txPos).
void UFNet_ServerRecv(UFNetCtx* ctx, void* buf, int len)
{
#if UFNET_ENABLE
    if (!ctx || !ctx->keyed || len <= 0 || !buf) return;
    Transform(ctx, UFNET_TX, &ctx->txPos, (BYTE*)buf, len);
#else
    (void)ctx; (void)buf; (void)len;
#endif
}

// SERVER: bytes to client = server->client channel (RX stream, rxPos).
void UFNet_ServerSend(UFNetCtx* ctx, void* buf, int len)
{
#if UFNET_ENABLE
    if (!ctx || !ctx->keyed || len <= 0 || !buf) return;
    Transform(ctx, UFNET_RX, &ctx->rxPos, (BYTE*)buf, len);
#else
    (void)ctx; (void)buf; (void)len;
#endif
}

//------------------------------------------------------------------------------
// Key derivation (KDF). Reproducible on both client and server.
//   1. build a 16-byte key buffer by repeating/padding the secret,
//   2. fold the per-session salt into the 4 key DWORDs with fixed mixers,
//   3. run the XTEA-CTR keystream (TX channel, fixed nonce 0x55465348 'UFSH')
//      over a zero buffer and take the first 20 bytes: 16 -> key, 4 -> nonce.
//------------------------------------------------------------------------------
void UFNet_DeriveSessionKey(const void* secret, int secretLen, DWORD salt,
                            DWORD key[4], DWORD* nonce)
{
    BYTE kb[16];
    for (int i = 0; i < 16; ++i)
        kb[i] = (secretLen > 0) ? ((const BYTE*)secret)[i % secretLen] : 0;

    UFNetCtx k;
    memset(&k, 0, sizeof(k));
    memcpy(k.key, kb, 16);
    k.key[0] ^= salt;
    k.key[1] ^= (salt * 2654435761u);
    k.key[2] ^= (salt ^ 0x9E3779B9u);
    k.key[3] ^= (salt + 0x7F4A7C15u);
    k.nonce  = 0x55465348u;   // 'UFSH'
    k.keyed  = 1;
    k.txPos  = 0;

    BYTE out[20];
    memset(out, 0, sizeof(out));
    Transform(&k, UFNET_TX, &k.txPos, out, 20);  // keystream over zeros

    memcpy(key, out, 16);
    DWORD nz; memcpy(&nz, out + 16, 4);
    if (nonce) *nonce = nz;
}

//------------------------------------------------------------------------------
// Self-test: confirms (a) encrypt->decrypt roundtrips, and (b) splitting the
// stream into two writes produces the same result as one write (proving the
// byte-offset keystream is continuous across calls / partial sends).
//------------------------------------------------------------------------------
int UFNet_SelfTest(void)
{
    DWORD key[4] = { 0x01234567u, 0x89ABCDEFu, 0xFEDCBA98u, 0x76543210u };
    DWORD nonce  = 0xCAFEF00Du;

    BYTE original[37];
    for (int i = 0; i < 37; ++i) original[i] = (BYTE)(i * 7 + 3);

    // (a) One channel = one keystream. The sender encrypts the channel; the
    //     receiver decrypts using the SAME channel keystream. Here the client's
    //     EncryptOut (TX = client->server) is decrypted by the server, which
    //     must use the TX stream for that channel (see UFNet_ServerSpec.md).
    UFNetCtx sender;   UFNet_Clear(&sender);   UFNet_SessionInit(&sender, key, nonce);
    UFNetCtx receiver; UFNet_Clear(&receiver); UFNet_SessionInit(&receiver, key, nonce);
    BYTE wire[37]; memcpy(wire, original, 37);
    Transform(&sender,   UFNET_TX, &sender.txPos,   wire, 37); // encrypt (C->S)
    Transform(&receiver, UFNET_TX, &receiver.rxPos, wire, 37); // decrypt (C->S)
    if (memcmp(wire, original, 37) != 0) return 0;

    // sanity: the opposite channel (RX = server->client) is a DIFFERENT stream,
    // so decrypting C->S ciphertext as S->C must NOT recover the plaintext.
    UFNetCtx enc; UFNet_Clear(&enc); UFNet_SessionInit(&enc, key, nonce);
    UFNetCtx wrong; UFNet_Clear(&wrong); UFNet_SessionInit(&wrong, key, nonce);
    BYTE bad[37]; memcpy(bad, original, 37);
    Transform(&enc,   UFNET_TX, &enc.txPos,   bad, 37);      // encrypt on C->S stream
    Transform(&wrong, UFNET_RX, &wrong.rxPos, bad, 37);      // decrypt on wrong stream
    if (memcmp(bad, original, 37) == 0) return 0;            // must differ

    // (b) split-write continuity: encrypt [0..15] then [15..37] equals one pass
    UFNetCtx s1; UFNet_Clear(&s1); UFNet_SessionInit(&s1, key, nonce);
    BYTE split[37]; memcpy(split, original, 37);
    Transform(&s1, UFNET_TX, &s1.txPos, split, 15);
    Transform(&s1, UFNET_TX, &s1.txPos, split + 15, 37 - 15);

    UFNetCtx s2; UFNet_Clear(&s2); UFNet_SessionInit(&s2, key, nonce);
    BYTE whole[37]; memcpy(whole, original, 37);
    Transform(&s2, UFNET_TX, &s2.txPos, whole, 37);

    if (memcmp(split, whole, 37) != 0) return 0;

    return 1;
}

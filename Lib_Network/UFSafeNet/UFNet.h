/*ufdev safe*/
//==============================================================================
//  UF Safe - UFNet transport cipher (anti-WPE / anti-replay).
//
//  A LENGTH-PRESERVING stream cipher applied at the very edge of the socket
//  (just before ::send, just after ::recv). Because it adds no bytes, it does
//  not touch the game's existing framing / length accounting.
//
//  Cipher: XTEA in counter (CTR) mode. The keystream for each byte depends on
//  (session key, session nonce, direction, absolute byte offset), so:
//    * WPE/rPE capturing the wire sees only position-dependent ciphertext,
//    * replaying a captured packet fails (the server's keystream offset has
//      moved on -> it decrypts to garbage and is rejected),
//    * editing any byte corrupts the plaintext after decryption -> rejected.
//
//  This sits OUTSIDE the existing DES/TEA/DH layers and is transparent to them.
//  IT MUST BE MIRRORED ON THE SERVER (see UFNet_ServerSpec.md). Until the
//  server is updated, keep UFNET_ENABLE = 0 so the live protocol is unchanged.
//==============================================================================
#ifndef UFSAFE_NET_H
#define UFSAFE_NET_H

#include <windows.h>

// Master switch. 0 = passthrough (no transform). ENABLED: both client and the
// server are built from this same Lib_Network, so the cipher matches on both
// ends automatically. Set back to 0 to ship an un-encrypted build.
#ifndef UFNET_ENABLE
#define UFNET_ENABLE 0
#endif

enum UFNetDir { UFNET_TX = 0, UFNET_RX = 1 };

// Compiled static session key (16-byte) + nonce, identical on client & server
// because both link this header. Keyed from the first byte of every connection
// so there is no mid-stream handshake to misalign. CHANGE THESE per deployment
// (any 32-bit values) and rebuild BOTH client and all servers together.
#define UFNET_SK0     0x9E2A7C41u
#define UFNET_SK1     0x13D6F0B7u
#define UFNET_SK2     0xC4517AE9u
#define UFNET_SK3     0x6B8FD235u
#define UFNET_SNONCE  0x55465331u   /* 'UFS1' */

// Per-connection cipher context. One instance lives inside each CNetClient.
struct UFNetCtx
{
    DWORD            key[4];   // 128-bit session key
    DWORD            nonce;    // per-session nonce (distinct per connection)
    unsigned __int64 txPos;    // bytes encrypted outbound so far
    unsigned __int64 rxPos;    // bytes decrypted inbound so far
    int              keyed;    // 0 = passthrough, 1 = active
};

// Reset to passthrough (call in the CNetClient constructor).
void UFNet_Clear(UFNetCtx* ctx);

// Establish the session key/nonce AFTER the handshake (e.g. derived from the
// existing DH shared secret). Resets both byte counters to 0. Both ends must
// call this at the same logical point so the keystreams align from offset 0.
void UFNet_SessionInit(UFNetCtx* ctx, const DWORD key[4], DWORD nonce);

// Deterministic key-derivation: turn a shared secret (e.g. the DH secret) plus
// a per-session salt (e.g. the session/account id, known to both ends) into a
// 128-bit key + nonce. The SERVER MUST run the identical derivation with the
// same secret and salt. See UFNet_ServerSpec.md for the exact definition.
void UFNet_DeriveSessionKey(const void* secret, int secretLen, DWORD salt,
                            DWORD key[4], DWORD* nonce);

// Key a context from the compiled static key/nonce and reset both counters to
// 0. Call at the first byte of each connection: client = on connect success,
// server = on client accept. Idempotent per connection.
void UFNet_SessionInitStatic(UFNetCtx* ctx);

// ---- CLIENT side (perspective of MiniA.exe) --------------------------------
// EncryptOut = client->server channel (TX). DecryptIn = server->client (RX).
// In-place, length-preserving, advance the channel counter. No-op until keyed.
void UFNet_EncryptOut(UFNetCtx* ctx, void* buf, int len);
void UFNet_DecryptIn (UFNetCtx* ctx, void* buf, int len);

// ---- SERVER side -----------------------------------------------------------
// ServerRecv = decrypt bytes arriving FROM a client (client->server / TX stream).
// ServerSend = encrypt bytes going  TO   a client (server->client / RX stream).
// These use the same two channels so they pair exactly with the client calls.
void UFNet_ServerRecv(UFNetCtx* ctx, void* buf, int len);
void UFNet_ServerSend(UFNetCtx* ctx, void* buf, int len);

// Built-in correctness check (key/nonce roundtrip + split-write continuity).
// Returns 1 on success. Handy to call once at startup in debug.
int  UFNet_SelfTest(void);

#endif // UFSAFE_NET_H

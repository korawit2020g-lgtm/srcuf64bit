/*ufdev safe*/
//==============================================================================
//  UF Safe - UFGuardedValue<T>
//
//  Purpose: defeat plain memory scanners (Cheat Engine "exact value" scan) and
//  detect external edits of critical game values (HP, gold, position, etc.).
//
//  How it works:
//    * the real value is never stored in plain form in memory; it is kept
//      XOR-masked with a per-instance random key, so a scan for the literal
//      number finds nothing,
//    * a second, independently-masked shadow copy is kept; every read compares
//      the two. If a cheater pokes either copy, the two disagree and Verify()
//      reports UF_VALUE_TAMPER.
//
//  Cost: a couple of integer ops per get/set. Negligible. VS2003 templates OK.
//
//  Usage:
//      UFGuardedValue<long> m_gold;
//      m_gold = 1000;            // set
//      long g = m_gold;          // get
//      if (!m_gold.Verify()) ... // optional explicit tamper check
//==============================================================================
#ifndef UFSAFE_GUARDED_VALUE_H
#define UFSAFE_GUARDED_VALUE_H

#include <windows.h>
#include "UFSafe.h"

namespace UFSafe
{
    template <class T>
    class UFGuardedValue
    {
    public:
        UFGuardedValue()
        {
            m_key  = MakeKey();
            m_key2 = MakeKey() ^ 0x5A5A5A5A;
            Store((T)0);
        }

        UFGuardedValue(const T& v)
        {
            m_key  = MakeKey();
            m_key2 = MakeKey() ^ 0x5A5A5A5A;
            Store(v);
        }

        // assignment / read --------------------------------------------------
        UFGuardedValue& operator=(const T& v) { Store(v); return *this; }
        operator T() const { return Load(); }

        T Get() const { return Load(); }
        void Set(const T& v) { Store(v); }

        // explicit tamper check; also auto-invoked on every Load()
        bool Verify() const
        {
            return Decode(m_enc, m_key) == Decode(m_enc2, m_key2);
        }

    private:
        // We mask byte-wise through DWORD-sized rolling keys; works for any T
        // whose size is a multiple that fits the loop (POD scalars / small PODs).
        static DWORD MakeKey()
        {
            DWORD t = GetTickCount();
            DWORD c = (DWORD)(DWORD_PTR)(&t);     // stack-address entropy
            DWORD k = (t * 1103515245u) + 12345u; // LCG step
            return k ^ (c << 7) ^ (c >> 3) ^ 0xA53C9E17u;
        }

        static T Decode(const T& enc, DWORD key)
        {
            T out = enc;
            unsigned char* p = (unsigned char*)&out;
            for (unsigned int i = 0; i < sizeof(T); ++i)
            {
                p[i] = (unsigned char)(p[i] ^ (unsigned char)(key >> ((i & 3) * 8)));
            }
            return out;
        }

        static T Encode(const T& raw, DWORD key) { return Decode(raw, key); } // XOR is symmetric

        void Store(const T& v)
        {
            m_enc  = Encode(v, m_key);
            m_enc2 = Encode(v, m_key2);
        }

        T Load() const
        {
            T a = Decode(m_enc,  m_key);
            T b = Decode(m_enc2, m_key2);
            if (!(a == b))
            {
                UFSafe::Report(UFSafe::UF_VALUE_TAMPER, "guarded-value");
            }
            return a;
        }

        T     m_enc;   // masked primary copy
        T     m_enc2;  // masked shadow copy
        DWORD m_key;
        DWORD m_key2;
    };
}

#endif // UFSAFE_GUARDED_VALUE_H

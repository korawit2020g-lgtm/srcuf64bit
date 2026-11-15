#ifndef PACKET_SAFETY_H
#define PACKET_SAFETY_H

inline bool PacketCanAppend(int used, int incoming, int capacity)
{
    return used >= 0 && incoming >= 0 && used <= capacity && incoming <= capacity-used;
}

// Bounded per-character command buckets. No global account/IP map allocation.
class SensitiveRequestGate
{
    unsigned long last[4];
    bool seen[4];
public:
    SensitiveRequestGate() { Reset(); }
    void Reset() { for(int i=0;i<4;++i) {last[i]=0; seen[i]=false;} }
    bool Allow(unsigned int slot, unsigned long now, unsigned long interval)
    {
        if(slot>=4) return false;
        if(seen[slot] && (unsigned long)(now-last[slot])<interval) return false;
        seen[slot]=true; last[slot]=now; return true;
    }
};
#endif

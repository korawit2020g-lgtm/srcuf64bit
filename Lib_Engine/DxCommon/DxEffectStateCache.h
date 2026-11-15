#pragma once

// Only used inside one effect queue's render pass. Reset after the draw state
// block is applied; never retain device-state assumptions across other renderers.
class DxEffectStateCache
{
    struct Entry { DWORD key; DWORD value; };
    enum { CAPACITY = 16 };
    Entry m_render[CAPACITY];
    Entry m_texture[CAPACITY];
    unsigned m_renderCount;
    unsigned m_textureCount;

    static bool Matches(const Entry* entries, unsigned count, DWORD key, DWORD value)
    {
        for (unsigned i = 0; i < count; ++i)
            if (entries[i].key == key) return entries[i].value == value;
        return false;
    }
    static void Remember(Entry* entries, unsigned& count, DWORD key, DWORD value)
    {
        for (unsigned i = 0; i < count; ++i)
            if (entries[i].key == key) { entries[i].value = value; return; }
        if (count < CAPACITY) { entries[count].key = key; entries[count++].value = value; }
    }
    static void Forget(Entry* entries, unsigned& count, DWORD key)
    {
        for (unsigned i = 0; i < count; ++i)
            if (entries[i].key == key) { entries[i] = entries[--count]; return; }
    }
public:
    DxEffectStateCache() : m_renderCount(0), m_textureCount(0) {}
    void Reset() { m_renderCount = m_textureCount = 0; }

    template<class Device>
    void SetRenderState(Device* device, D3DRENDERSTATETYPE type, DWORD value)
    {
        const DWORD key = static_cast<DWORD>(type);
        if (Matches(m_render, m_renderCount, key, value)) return;
        if (SUCCEEDED(device->SetRenderState(type, value)))
            Remember(m_render, m_renderCount, key, value);
        else
            Forget(m_render, m_renderCount, key);
    }
    template<class Device>
    void SetTextureStageState(Device* device, D3DTEXTURESTAGESTATETYPE type, DWORD value)
    {
        const DWORD key = static_cast<DWORD>(type);
        if (Matches(m_texture, m_textureCount, key, value)) return;
        if (SUCCEEDED(device->SetTextureStageState(0, type, value)))
            Remember(m_texture, m_textureCount, key, value);
        else
            Forget(m_texture, m_textureCount, key);
    }
};

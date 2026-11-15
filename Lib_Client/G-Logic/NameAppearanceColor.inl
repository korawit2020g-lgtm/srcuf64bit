// Quantized to 10 Hz so name boxes are not rebuilt every render frame.
static D3DCOLOR MerchantNameColor()
{
    DWORD phase = ((GetTickCount() / 100) % 60) * 255 / 10;
    DWORD segment = phase / 255;
    DWORD step = phase % 255;
    switch ( segment )
    {
    case 0: return D3DCOLOR_XRGB(255, step, 0);
    case 1: return D3DCOLOR_XRGB(255-step, 255, 0);
    case 2: return D3DCOLOR_XRGB(0, 255, step);
    case 3: return D3DCOLOR_XRGB(0, 255-step, 255);
    case 4: return D3DCOLOR_XRGB(step, 0, 255);
    default: return D3DCOLOR_XRGB(255, 0, 255-step);
    }
}

#pragma once

#include "../BasicButton.h"
#include "../BasicTextButton.h"
#include "../BasicProgressBar.h"
#include "../../../Lib_Engine/GUInterface/UIRenderQueue.h"
#include "../../../Lib_Engine/DxCommon/DxViewPort.h"
#include <float.h>
#include <math.h>

// Legacy VC7 port of srcgs AutoHuntRadar: world-space XZ ring, native UI queue,
// transparent strokes only. No new textures, shaders or device-lost resources.
namespace BotVisuals
{
inline HRESULT Quad( LPDIRECT3DDEVICEQ device, UIVERTEX* vertices )
{
	if ( CUIRenderQueue::Get()->Render( NULL, vertices ) ) return S_OK;
	CUIRenderQueue::Get()->RenderImmediately();
	device->SetTexture( 0, NULL );
	device->SetFVF( UIVERTEX::D3DFVF_UIVERTEX );
	return device->DrawPrimitiveUP( D3DPT_TRIANGLEFAN, 2, vertices, sizeof(UIVERTEX) );
}
inline void Box( LPDIRECT3DDEVICEQ device, float x, float y, float width, float height, D3DCOLOR color )
{
	if ( width <= 0 || height <= 0 ) return;
	UIVERTEX vertices[4];
	vertices[0] = UIVERTEX( x, y, 0, 1, 0, 0, color );
	vertices[1] = UIVERTEX( x + width, y, 0, 1, 0, 0, color );
	vertices[2] = UIVERTEX( x + width, y + height, 0, 1, 0, 0, color );
	vertices[3] = UIVERTEX( x, y + height, 0, 1, 0, 0, color );
	Quad( device, vertices );
}
inline void Aura( LPDIRECT3DDEVICEQ device, const UIRECT& rect )
{
	const int pulse = 110 + (int)( 55 * sin( GetTickCount() * 0.004 ) );
	for ( int i = 3; i >= 0; --i )
	{
		const D3DCOLOR color = D3DCOLOR_ARGB( i ? pulse / (i * 4) : pulse, 65, 255, 175 );
		Box( device, rect.left-i, rect.top-i, rect.sizeX+i*2, 1, color );
		Box( device, rect.left-i, rect.bottom+i-1, rect.sizeX+i*2, 1, color );
		Box( device, rect.left-i, rect.top-i, 1, rect.sizeY+i*2, color );
		Box( device, rect.right+i-1, rect.top-i, 1, rect.sizeY+i*2, color );
	}
}
inline bool ClipAxis( float p, float q, float& first, float& last )
{
	if ( fabs(p) < 0.00001f ) return q >= 0;
	const float t = q / p;
	if ( p < 0 ) { if ( t > last ) return false; if ( t > first ) first = t; }
	else { if ( t < first ) return false; if ( t < last ) last = t; }
	return true;
}
inline void Stroke( LPDIRECT3DDEVICEQ device, D3DXVECTOR3 a, D3DXVECTOR3 b,
	float width, float height, float halfWidth, D3DCOLOR color )
{
	if ( !_finite(a.x) || !_finite(a.y) || !_finite(a.z) ||
		!_finite(b.x) || !_finite(b.y) || !_finite(b.z) || a.z < 0 || b.z < 0 || a.z > 1 || b.z > 1 ) return;
	float first = 0, last = 1;
	const float dx = b.x-a.x, dy = b.y-a.y;
	if ( !ClipAxis(-dx,a.x,first,last) || !ClipAxis(dx,width-a.x,first,last) ||
		!ClipAxis(-dy,a.y,first,last) || !ClipAxis(dy,height-a.y,first,last) ) return;
	b.x = a.x + dx*last; b.y = a.y + dy*last;
	a.x += dx*first; a.y += dy*first;
	const float length = (float)sqrt( (b.x-a.x)*(b.x-a.x)+(b.y-a.y)*(b.y-a.y) );
	if ( length < 0.01f ) return;
	const float nx = -(b.y-a.y)*halfWidth/length, ny = (b.x-a.x)*halfWidth/length;
	UIVERTEX vertices[4];
	vertices[0] = UIVERTEX(a.x+nx,a.y+ny,0,1,0,0,color);
	vertices[1] = UIVERTEX(b.x+nx,b.y+ny,0,1,0,0,color);
	vertices[2] = UIVERTEX(b.x-nx,b.y-ny,0,1,0,0,color);
	vertices[3] = UIVERTEX(a.x-nx,a.y-ny,0,1,0,0,color);
	Quad(device,vertices);
}
inline void Radar( LPDIRECT3DDEVICEQ device, const D3DXVECTOR3& anchor, int radius )
{
	if ( !_finite(anchor.x) || !_finite(anchor.y) || !_finite(anchor.z) || radius < 1 || radius > 300 ) return;
	D3DVIEWPORT9 viewport;
	if ( FAILED(device->GetViewport(&viewport)) ) return;
	D3DXVECTOR3 previous;
	const float phase = (GetTickCount()%4000)/4000.0f;
	for ( int i=0; i<=256; ++i )
	{
		const float angle = i*D3DX_PI*2/256;
		D3DXVECTOR3 world( anchor.x+(float)cos(angle)*radius, anchor.y+2, anchor.z+(float)sin(angle)*radius );
		D3DXVECTOR3 screen = DxViewPort::GetInstance().ComputeVec3Project(&world,NULL);
		if ( i )
		{
			Stroke(device,previous,screen,(float)viewport.Width,(float)viewport.Height,3,D3DCOLOR_ARGB(25,60,230,220));
			Stroke(device,previous,screen,(float)viewport.Width,(float)viewport.Height,0.9f,D3DCOLOR_ARGB(190,65,235,230));
			if ( fabs(i/256.0f-phase) < 0.035f )
				Stroke(device,previous,screen,(float)viewport.Width,(float)viewport.Height,1.6f,D3DCOLOR_ARGB(230,170,255,220));
		}
		previous = screen;
	}
	// srcgs-style expanding scan: the true boundary can be outside the
	// viewport at large ranges. This pulse remains in world space too.
	if ( phase>0.03f )
	{
		const float scanRadius=radius*phase;
		for ( int i=0; i<=128; ++i )
		{
			const float angle=i*D3DX_PI*2/128;
			D3DXVECTOR3 world(anchor.x+(float)cos(angle)*scanRadius,anchor.y+2,anchor.z+(float)sin(angle)*scanRadius);
			const D3DXVECTOR3 screen=DxViewPort::GetInstance().ComputeVec3Project(&world,NULL);
			if ( i ) Stroke(device,previous,screen,(float)viewport.Width,(float)viewport.Height,1.1f,
				D3DCOLOR_ARGB((int)(110*(1-phase)),90,255,225));
			previous=screen;
		}
	}
	D3DXVECTOR3 worldCenter(anchor.x,anchor.y+2,anchor.z);
	const D3DXVECTOR3 center=DxViewPort::GetInstance().ComputeVec3Project(&worldCenter,NULL);
	if ( _finite(center.x) && _finite(center.y) && _finite(center.z) && center.z>=0 && center.z<=1 )
	{
		Stroke(device,D3DXVECTOR3(center.x-7,center.y,center.z),D3DXVECTOR3(center.x+7,center.y,center.z),
			(float)viewport.Width,(float)viewport.Height,1,D3DCOLOR_ARGB(220,100,255,225));
		Stroke(device,D3DXVECTOR3(center.x,center.y-7,center.z),D3DXVECTOR3(center.x,center.y+7,center.z),
			(float)viewport.Width,(float)viewport.Height,1,D3DCOLOR_ARGB(220,100,255,225));
	}
}
}

class CBotAuraButton : public CBasicButton
{
public:
	virtual HRESULT Render( LPDIRECT3DDEVICEQ device )
	{
		if ( !IsVisible() ) return S_OK;
		HRESULT result = CUIGroup::Render(device);
		if ( IsFlip() ) BotVisuals::Aura(device,GetGlobalPos());
		return result;
	}
};
class CBotAuraTextButton : public CBasicTextButton
{
public:
	virtual HRESULT Render( LPDIRECT3DDEVICEQ device )
	{
		if ( !IsVisible() ) return S_OK;
		HRESULT result = CBasicTextButton::Render(device);
		if ( IsFlip() ) BotVisuals::Aura(device,GetGlobalPos());
		return result;
	}
};
// Native button skin with a permanent accent; press/confirmation behavior stays native.
class CBotAccentTextButton : public CBotAuraTextButton
{
	D3DCOLOR m_accent;
public:
	explicit CBotAccentTextButton(D3DCOLOR accent) : m_accent(accent) {}
	virtual HRESULT Render( LPDIRECT3DDEVICEQ device )
	{
		if ( !IsVisible() ) return S_OK;
		HRESULT result=CBotAuraTextButton::Render(device);
		const UIRECT& r=GetGlobalPos();
		BotVisuals::Box(device,r.left,r.top,r.sizeX,1,m_accent);
		BotVisuals::Box(device,r.left,r.bottom-1,r.sizeX,1,m_accent);
		BotVisuals::Box(device,r.left,r.top,1,r.sizeY,m_accent);
		BotVisuals::Box(device,r.right-1,r.top,1,r.sizeY,m_accent);
		return result;
	}
};

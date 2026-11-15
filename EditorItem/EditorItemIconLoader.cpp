#include "stdafx.h"
#include "EditorItemIconLoader.h"

#include <d3dx9tex.h>

namespace
{
	IDirect3D9*			g_pD3D = NULL;
	IDirect3DDevice9*		g_pd3dDevice = NULL;
	HWND					g_hWndMsgOnly = NULL;

	void DestroyMsgOnlyWindow()
	{
		if ( g_hWndMsgOnly )
		{
			::DestroyWindow( g_hWndMsgOnly );
			g_hWndMsgOnly = NULL;
		}
	}

	HWND EnsureMsgOnlyWindow()
	{
		if ( g_hWndMsgOnly && ::IsWindow( g_hWndMsgOnly ) )
			return g_hWndMsgOnly;

		// Prefer the real app main window when available.
		if ( AfxGetApp() && AfxGetApp()->GetMainWnd() && AfxGetApp()->GetMainWnd()->GetSafeHwnd() )
			return AfxGetApp()->GetMainWnd()->GetSafeHwnd();

		g_hWndMsgOnly = ::CreateWindowEx(
			0,
			_T("STATIC"),
			_T(""),
			WS_POPUP,
			0, 0, 0, 0,
			HWND_MESSAGE,
			NULL,
			NULL,
			NULL
		);

		return g_hWndMsgOnly;
	}
}

IDirect3DDevice9* EditorItem_GetIconLoaderDevice() /*ufdev show icon item*/
{
	if ( g_pd3dDevice )
		return g_pd3dDevice;

	if ( !g_pD3D )
		g_pD3D = Direct3DCreate9( D3D_SDK_VERSION );
	if ( !g_pD3D )
		return NULL;

	HWND hWndFocus = EnsureMsgOnlyWindow();
	if ( !hWndFocus )
		return NULL;

	D3DPRESENT_PARAMETERS d3dpp;
	ZeroMemory( &d3dpp, sizeof(d3dpp) );
	d3dpp.Windowed = TRUE;
	d3dpp.SwapEffect = D3DSWAPEFFECT_DISCARD;
	d3dpp.hDeviceWindow = hWndFocus;
	d3dpp.BackBufferCount = 1;
	d3dpp.BackBufferFormat = D3DFMT_UNKNOWN;
	d3dpp.EnableAutoDepthStencil = FALSE;
	d3dpp.PresentationInterval = D3DPRESENT_INTERVAL_IMMEDIATE;

	D3DCAPS9 caps;
	ZeroMemory( &caps, sizeof(caps) );
	g_pD3D->GetDeviceCaps( D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, &caps );

	DWORD dwVP = 0;
	if ( caps.VertexProcessingCaps != 0 )
		dwVP = D3DCREATE_HARDWARE_VERTEXPROCESSING;
	else
		dwVP = D3DCREATE_SOFTWARE_VERTEXPROCESSING;

	DWORD dwCreate = dwVP | D3DCREATE_FPU_PRESERVE;

	HRESULT hr = g_pD3D->CreateDevice(
		D3DADAPTER_DEFAULT,
		D3DDEVTYPE_HAL,
		hWndFocus,
		dwCreate,
		&d3dpp,
		&g_pd3dDevice
	);

	if ( FAILED(hr) || !g_pd3dDevice )
	{
		hr = g_pD3D->CreateDevice(
			D3DADAPTER_DEFAULT,
			D3DDEVTYPE_HAL,
			hWndFocus,
			D3DCREATE_SOFTWARE_VERTEXPROCESSING | D3DCREATE_FPU_PRESERVE,
			&d3dpp,
			&g_pd3dDevice
		);
	}

	if ( FAILED(hr) || !g_pd3dDevice )
	{
		g_pd3dDevice = NULL;
		if ( g_pD3D ) { g_pD3D->Release(); g_pD3D = NULL; }
		DestroyMsgOnlyWindow();
		return NULL;
	}

	return g_pd3dDevice;
}

void EditorItem_ShutdownIconLoaderDevice() /*ufdev show icon item*/
{
	if ( g_pd3dDevice )
	{
		g_pd3dDevice->Release();
		g_pd3dDevice = NULL;
	}
	if ( g_pD3D )
	{
		g_pD3D->Release();
		g_pD3D = NULL;
	}
	DestroyMsgOnlyWindow();
}

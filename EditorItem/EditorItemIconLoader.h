#pragma once

#include <d3d9.h>

// Minimal D3D9 device used only for decoding DDS -> GDI bitmap in EditorItem.
// Created lazily because EditorItem may not have a fully initialized render device early.

IDirect3DDevice9* EditorItem_GetIconLoaderDevice(); /*ufdev show icon item*/
void EditorItem_ShutdownIconLoaderDevice(); /*ufdev show icon item*/


/** $VER: pch.h (2026.12.26) P. Stuer **/

#pragma once

#include <CppCoreCheck/Warnings.h>

#pragma warning(disable: 4100 4625 4626 4710 4711 4738 5045 ALL_CPPCORECHECK_WARNINGS)

#include <SDKDDKVer.h>

#define NOMINMAX
#define WIN32_LEAN_AND_MEAN

#include <helpers/foobar2000+atl.h>
#include <helpers/helpers.h>

#include <dxgi1_6.h>
#include <dxgidebug.h>
#include <d3d11_2.h>
#include <d3dcompiler.h>
#include <d2d1_3.h>
#include <d2d1helper.h>
#include <dcomp.h>
#include <dwrite_1.h>

#include <DirectXMath.h>

#include <wincodec.h>

#include <comdef.h> // For _com_error

#include <wrl/client.h>

using Microsoft::WRL::ComPtr;

#include <stdlib.h>
#include <strsafe.h>

#if defined(_DEBUG) && !defined(__SANITIZE_ADDRESS__)
#define _CRTDBG_MAP_ALLOC
#include <crtdbg.h>
#endif

#include <algorithm>
#include <atomic>
#include <bit>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <memory>
#include <numbers>
#include <ranges>
#include <string>

#include <libmsc.h>

#ifndef Assert
#if defined(DEBUG) || defined(_DEBUG)
#define Assert(b) do {if (!(b)) { ::OutputDebugStringA("Assert: " #b "\n");}} while(0)
#else
#define Assert(b)
#endif
#endif

#ifndef THIS_HINSTANCE
EXTERN_C IMAGE_DOS_HEADER __ImageBase;
#define THIS_HINSTANCE ((HINSTANCE) &__ImageBase)
#endif

constexpr WCHAR NegativeInfinity[3] = { '-', 0x221E, '\0' };

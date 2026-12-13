#pragma once

// WinSDK 模块化头：roapi.h 属于 clang module WinSDK.RoApi，会带出 IInspectable；
// winstring.h 提供 HSTRING。不能直接 #include <inspectable.h>（非模块化头，
// Swift 6.4 SDK 下与 WinSDK.RoApi 中的重复包含冲突）。
#include <wtypesbase.h>
#include <minwindef.h>
#include <winnt.h>
#include <combaseapi.h>
#include <roapi.h>
#include <winstring.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

IInspectable * single_threaded_vector_inspectable(int count, const wchar_t *start);
IInspectable * single_threaded_observable_vector_inspectable(int count, const wchar_t *start);

// 解箱单个元素（装箱字符串的运行时类是 IReference`1<String>）。
// 返回 HRESULT（>= 0 成功），成功时 *result 归调用方所有
//（WindowsDeleteString 释放）。

int32_t inspectable_get_string(IInspectable *value, HSTRING *result);

// 解箱 Int32 元素（装箱整数的运行时类是 IReference`1<Int32>）。
// 返回 HRESULT（>= 0 成功），成功时 *result 为解箱的值。

int32_t inspectable_get_int32(IInspectable *value, int32_t *result);

// 解箱整数元素：先按 Int32、再按 Int64 解（IReference`1<Int32> / IReference`1<Int64>）。
// 返回 HRESULT（>= 0 成功），成功时 *result 为解箱的值。

int32_t inspectable_get_int(IInspectable *value, int64_t *result);

// 解箱 Color 元素（装箱颜色的运行时类是 IReference`1<Color>）。
// 返回 HRESULT（>= 0 成功），成功时四个分量各自写到指针参数。

int32_t inspectable_get_color(IInspectable *value, uint8_t *a, uint8_t *r, uint8_t *g, uint8_t *b);

// 给实现了 IInitializeWithWindow 的对象指定属主窗口（桌面应用没有 CoreWindow，
// MessageDialog 这类对象弹出前必须先设置）。hwnd 是窗口句柄的整数值。
// 返回 HRESULT（>= 0 成功）。

int32_t inspectable_initialize_with_window(IInspectable *value, int64_t hwnd);

// 向量 index 处的元素，保留它在向量里的 COM 身份。返回 HRESULT（>= 0 成功），
// 成功时 *result 归调用方所有（Release 释放）。

int32_t vector_get_at(IInspectable *vector, int32_t index, IInspectable **result);

#ifdef __cplusplus
}
#endif

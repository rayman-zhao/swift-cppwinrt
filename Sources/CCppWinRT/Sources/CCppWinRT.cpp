#include "../Include/CCppWinRT.h"
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.UI.h>
#include <ShObjIdl_core.h>
#include <winstring.h>

using namespace winrt::Windows::Foundation;
using namespace winrt::Windows::Foundation::Collections;

constexpr int32_t E_INVALIDARG_ = static_cast<int32_t>(0x80070057);
constexpr int32_t E_FAIL_ = static_cast<int32_t>(0x80004005);

namespace
{
    // 共享的解箱实现：装箱字符串的规范解法是 unbox_value（非字符串元素抛
    // hresult_no_interface）。
    int32_t unbox_to_hstring(winrt::Windows::Foundation::IInspectable const& value, HSTRING *result) noexcept
    {
        try
        {
            auto string = winrt::unbox_value<winrt::hstring>(value);
            if (FAILED(WindowsCreateString(string.c_str(), static_cast<uint32_t>(string.size()), result)))
            {
                return E_FAIL_;
            }
            return 0;
        }
        catch (winrt::hresult_error const& e) { return static_cast<int32_t>(e.code().value); }
        catch (...) { return E_FAIL_; }
    }

    // 标量同理：unbox_value<T> 对类型不符的装箱抛 hresult_no_interface。
    template <typename T>
    int32_t unbox_scalar(winrt::Windows::Foundation::IInspectable const& value, T *result) noexcept
    {
        try
        {
            *result = winrt::unbox_value<T>(value);
            return 0;
        }
        catch (winrt::hresult_error const& e) { return static_cast<int32_t>(e.code().value); }
        catch (...) { return E_FAIL_; }
    }

    // 两种向量工厂共用的装填：start 指向首个字符串之前的一个空串（Swift 侧入参以单个 0
    // 起头），所以每轮先跨过再读。返回的指针带一个引用，归调用方。
    ::IInspectable * fill_vector(IVector<winrt::Windows::Foundation::IInspectable> const& vector, int count, const wchar_t *start)
    {
        for (int i = 0; i < count; ++i)
        {
            start += wcslen(start) + 1;
            vector.Append(winrt::box_value(start));
        }

        return vector.as<::IInspectable>().detach();
    }
}

::IInspectable * single_threaded_vector_inspectable(int count, const wchar_t *start)
{
    return fill_vector(winrt::single_threaded_vector<winrt::Windows::Foundation::IInspectable>(), count, start);
}

::IInspectable * single_threaded_observable_vector_inspectable(int count, const wchar_t *start)
{
    return fill_vector(winrt::single_threaded_observable_vector<winrt::Windows::Foundation::IInspectable>(), count, start);
}

int32_t inspectable_get_string(::IInspectable *value, HSTRING *result)
{
    if (!value || !result) return E_INVALIDARG_;
    winrt::com_ptr<::IInspectable> ptr;
    ptr.copy_from(value);
    return unbox_to_hstring(ptr.as<winrt::Windows::Foundation::IInspectable>(), result);
}

int32_t inspectable_get_int32(::IInspectable *value, int32_t *result)
{
    if (!value || !result) return E_INVALIDARG_;
    winrt::com_ptr<::IInspectable> ptr;
    ptr.copy_from(value);
    return unbox_scalar<int32_t>(ptr.as<winrt::Windows::Foundation::IInspectable>(), result);
}

int32_t inspectable_get_int(::IInspectable *value, int64_t *result)
{
    if (!value || !result) return E_INVALIDARG_;
    winrt::com_ptr<::IInspectable> ptr;
    ptr.copy_from(value);
    auto const inspectable = ptr.as<winrt::Windows::Foundation::IInspectable>();
    int32_t narrow = 0;
    if (unbox_scalar<int32_t>(inspectable, &narrow) >= 0)
    {
        *result = narrow;
        return 0;
    }
    return unbox_scalar<int64_t>(inspectable, result);
}

int32_t inspectable_get_color(::IInspectable *value, uint8_t *a, uint8_t *r, uint8_t *g, uint8_t *b)
{
    if (!value || !a || !r || !g || !b) return E_INVALIDARG_;
    winrt::com_ptr<::IInspectable> ptr;
    ptr.copy_from(value);
    winrt::Windows::UI::Color color{};
    int32_t const result = unbox_scalar<winrt::Windows::UI::Color>(ptr.as<winrt::Windows::Foundation::IInspectable>(), &color);
    if (result >= 0)
    {
        *a = color.A;
        *r = color.R;
        *g = color.G;
        *b = color.B;
    }
    return result;
}

int32_t inspectable_initialize_with_window(::IInspectable *value, int64_t hwnd)
{
    if (!value) return E_INVALIDARG_;
    winrt::com_ptr<::IInspectable> ptr;
    ptr.copy_from(value);
    ::IInitializeWithWindow *window = nullptr;
    int32_t const queried = ptr->QueryInterface(__uuidof(::IInitializeWithWindow), reinterpret_cast<void **>(&window));
    if (queried < 0) return queried;
    int32_t const result = window->Initialize(reinterpret_cast<HWND>(hwnd));
    window->Release();
    return result;
}

int32_t vector_get_at(::IInspectable *vector, int32_t index, ::IInspectable **result)
{
    if (!vector || !result || index < 0) return E_INVALIDARG_;
    *result = nullptr;
    try
    {
        winrt::com_ptr<::IInspectable> ptr;
        ptr.copy_from(vector);
        *result = static_cast<::IInspectable *>(winrt::detach_abi(
            ptr.as<IVector<winrt::Windows::Foundation::IInspectable>>().GetAt(static_cast<uint32_t>(index))));
        return 0;
    }
    catch (winrt::hresult_error const& e) { return static_cast<int32_t>(e.code().value); }
    catch (...) { return E_FAIL_; }
}

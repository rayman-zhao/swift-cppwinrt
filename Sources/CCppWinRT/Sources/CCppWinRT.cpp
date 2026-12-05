#include "../Include/CCppWinRT.h"
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winstring.h>

using namespace winrt::Windows::Foundation;
using namespace winrt::Windows::Foundation::Collections;

::IInspectable * single_threaded_vector_inspectable(int count, const wchar_t *start)
{
    auto vi = winrt::single_threaded_vector<winrt::Windows::Foundation::IInspectable>();

    for (int i = 0; i < count; ++i)
    {
        start += wcslen(start) + 1;
        vi.Append(winrt::box_value(start));
    }

    auto iinsp = vi.as<::IInspectable>();
    auto *iinsp_ptr = iinsp.get();
    iinsp_ptr->AddRef();
    return iinsp_ptr;
}

::IInspectable * single_threaded_observable_vector_inspectable(int count, const wchar_t *start)
{
    auto vi = winrt::single_threaded_observable_vector<winrt::Windows::Foundation::IInspectable>();

    for (int i = 0; i < count; ++i)
    {
        start += wcslen(start) + 1;
        vi.Append(winrt::box_value(start));
    }

    auto iinsp = vi.as<::IInspectable>();
    auto *iinsp_ptr = iinsp.get();
    iinsp_ptr->AddRef();
    return iinsp_ptr;
}

namespace
{
    // 共享的解箱实现：装箱字符串的规范解法是 unbox_value（非字符串元素抛
    // hresult_no_interface）。
    int32_t unbox_to_hstring(
        winrt::Windows::Foundation::IInspectable const& value, HSTRING *result) noexcept
    {
        constexpr int32_t E_FAIL_ = static_cast<int32_t>(0x80004005);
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
    int32_t unbox_scalar(
        winrt::Windows::Foundation::IInspectable const& value, T *result) noexcept
    {
        constexpr int32_t E_FAIL_ = static_cast<int32_t>(0x80004005);
        try
        {
            *result = winrt::unbox_value<T>(value);
            return 0;
        }
        catch (winrt::hresult_error const& e) { return static_cast<int32_t>(e.code().value); }
        catch (...) { return E_FAIL_; }
    }
}

int32_t inspectable_get_string(::IInspectable *value, HSTRING *result)
{
    constexpr int32_t E_INVALIDARG_ = static_cast<int32_t>(0x80070057);
    if (!value || !result) return E_INVALIDARG_;
    winrt::com_ptr<::IInspectable> ptr;
    ptr.copy_from(value);
    return unbox_to_hstring(ptr.as<winrt::Windows::Foundation::IInspectable>(), result);
}

int32_t inspectable_get_int32(::IInspectable *value, int32_t *result)
{
    constexpr int32_t E_INVALIDARG_ = static_cast<int32_t>(0x80070057);
    if (!value || !result) return E_INVALIDARG_;
    winrt::com_ptr<::IInspectable> ptr;
    ptr.copy_from(value);
    return unbox_scalar<int32_t>(ptr.as<winrt::Windows::Foundation::IInspectable>(), result);
}

int32_t vector_get_at(::IInspectable *vector, int32_t index, ::IInspectable **result)
{
    constexpr int32_t E_INVALIDARG_ = static_cast<int32_t>(0x80070057);
    constexpr int32_t E_FAIL_ = static_cast<int32_t>(0x80004005);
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

import CCppWinRT
import UWP
import WinUI
import WindowsFoundation

public func single_threaded_vector_inspectable(_ items: [String]) -> WindowsFoundation.IInspectable? {
    let comPtr = ComPtrs.initialize { abi in
        let joined = items.reduce(into: [UInt16(0)]) { $0 += ($1.utf16 + [0]) }
        abi = single_threaded_vector_inspectable(Int32(items.count), joined)
    }
    guard let comPtr else { return nil }

    return WindowsFoundation.IInspectable(comPtr)
}

public func single_threaded_observable_vector_inspectable(_ items: [String]) -> WindowsFoundation.IInspectable? {
    let comPtr = ComPtrs.initialize { abi in
        let joined = items.reduce(into: [UInt16(0)]) { $0 += ($1.utf16 + [0]) }
        abi = single_threaded_observable_vector_inspectable(Int32(items.count), joined)
    }
    guard let comPtr else { return nil }

    return WindowsFoundation.IInspectable(comPtr)
}

/// 创建单线程可观察向量并直接给出类型化句柄：`Append` / `InsertAt` / `RemoveAt`
/// 等原地增删会发出原生 `VectorChanged`（`IObservableVectorAny.add_VectorChanged`
/// 可订阅）。调用线程需已初始化 WinRT apartment（经 `import CWinRT` 直接调用
/// `RoInitialize` 即可）。
public func single_threaded_observable_vector(_ items: [String]) -> WinUI.IVectorAny? {
    guard let source = single_threaded_observable_vector_inspectable(items) else { return nil }
    return try? source.QueryInterface()
}

extension WinUI.IVectorAny {

    /// index 处的字符串元素；越界或非字符串元素返回 nil
    /// (越界经 GetAt 抛 E_BOUNDS 自然失败)。解箱经 `boxedString`。
    public func string(at index: Int) -> String? {
        guard let value = try? GetAt(UInt32(index)) else { return nil }
        return (value as? String) ?? (value as? WindowsFoundation.IInspectable)?.boxedString
    }

    public func int(at index: Int) -> Int? {
        guard let value = try? GetAt(UInt32(index)) else { return nil }
        return (value as? Int) ?? (value as? WindowsFoundation.IInspectable)?.boxedInt
    }

    /// index 处的元素，保留它在向量里的 COM 身份；越界返回 nil。
    /// XAML 按身份比对条目（`ContainerFromItem`、`ScrollIntoView`、ListView 的 `PrepareConnectedAnimation` /
    /// `TryStartConnectedAnimationAsync`），而 Swift 对象每次传进 WinRT 都是一个新身份：`GetAt` 取回的 Swift 对象
    /// 再交还给 XAML，XAML 找不到它。要把条目交还给 XAML 时用这里取出的对象。
    public func item(at index: Int) -> WindowsFoundation.IInspectable? {
        let vector = UnsafeMutableRawPointer(pUnk.borrow).assumingMemoryBound(to: CCppWinRT.IInspectable.self)
        let comPtr = ComPtrs.initialize { abi in
            _ = vector_get_at(vector, Int32(index), &abi)
        }
        guard let comPtr else { return nil }
        return WindowsFoundation.IInspectable(comPtr)
    }
}

extension WindowsFoundation.IVectorView where T == Any? {

    /// index 处的字符串元素（如 ItemsView 的 `selectedItems` 视图）；
    /// 越界或非字符串元素返回 nil。与 `IVectorAny.string(at:)` 同名同义。
    /// 注：协议一致性的 getAt 内部为 try!，越界会致命崩溃，须先按 count 预检。
    public func string(at index: Int) -> String? {
        guard index >= 0, index < count else { return nil }
        guard let value = getAt(UInt32(index)) else { return nil }
        return (value as? String) ?? (value as? WindowsFoundation.IInspectable)?.boxedString
    }

    public func int(at index: Int) -> Int? {
        guard index >= 0, index < count else { return nil }
        guard let value = getAt(UInt32(index)) else { return nil }
        return (value as? Int) ?? (value as? WindowsFoundation.IInspectable)?.boxedInt
    }
}

extension WindowsFoundation.IInspectable {

    /// 装箱字符串内容。经 `unbox_value<hstring>` 原生解箱（同
    /// `IVectorAny.string(at:)` 的理由，投影的 Any 解包不认 IReference`1<String>）；
    /// 非字符串返回 nil。适合从 `Any?` 里取出 WinRT 集合（如 ItemsView 的
    /// `selectedItems`）中的字符串元素。
    public var boxedString: String? {
        var hstring: HSTRING?
        guard inspectable_get_string(rawInspectable(self), &hstring) >= 0,
            let hstring
        else { return nil }
        return String(hString: HString(consuming: hstring))
    }

    /// 装箱 Int32 的值，经 `unbox_value<int32_t>` 原生解箱；非 Int32 装箱返回 nil。
    public var boxedInt32: Int32? {
        var value: Int32 = 0
        guard inspectable_get_int32(rawInspectable(self), &value) >= 0 else { return nil }
        return value
    }

    /// 装箱整数的值：Int32 与 Int64 装箱都认（Swift 的 `Int32` 与 `Int` 各装一种，
    /// `boxedInt32` 解不了后者），经 `unbox_value` 原生解箱；其他类型返回 nil。
    public var boxedInt: Int? {
        var value: Int64 = 0
        guard inspectable_get_int(rawInspectable(self), &value) >= 0 else { return nil }
        return Int(value)
    }

    /// 装箱 Color 的值（如资源字典里的颜色资源），经 `unbox_value<Color>` 原生解箱；非 Color 装箱返回 nil。
    public var boxedColor: UWP.Color? {
        var a: UInt8 = 0, r: UInt8 = 0, g: UInt8 = 0, b: UInt8 = 0
        guard inspectable_get_color(rawInspectable(self), &a, &r, &g, &b) >= 0 else { return nil }
        return UWP.Color(a: a, r: r, g: g, b: b)
    }

    /// 给对象指定属主窗口（`IInitializeWithWindow`）：桌面应用没有 CoreWindow，`MessageDialog` 这类对象弹出前必须先设置；
    /// `hwnd` 是窗口句柄的整数值（桌面应用的 `AppWindowId.value` 就是顶层 HWND），投影类经 `thisPtr` 调用。
    public func initializeWithWindow(_ hwnd: UInt64) throws {
        try CHECKED(inspectable_initialize_with_window(rawInspectable(self), Int64(bitPattern: hwnd)))
    }
}

private func rawInspectable(
    _ value: WindowsFoundation.IInspectable
) -> UnsafeMutablePointer<CCppWinRT.IInspectable>! {
    UnsafeMutableRawPointer(value.pUnk.borrow)
        .assumingMemoryBound(to: CCppWinRT.IInspectable.self)
}

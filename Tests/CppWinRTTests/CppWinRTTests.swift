import CWinRT
import CppWinRT
import Testing
import WinUI
import WindowsFoundation

/// 事件处理器是 @Sendable 闭包（可能在任意线程触发），可变计数用此盒子持有。
final class MutableCounter: @unchecked Sendable {
    var value = 0
}

/// 可观察向量链路验证：工厂创建 → 类型化句柄原地增删 → VectorChanged 通知
/// 逐次触发 → 退订后静默。
@Suite struct ObservableVectorTests {

    @Test func mutationsFireVectorChanged() throws {
        // box_value 走 PropertyValue 激活工厂，本线程需先初始化 WinRT apartment
        // (RoInitialize 经 CWinRT 模块直接可用；线程已有 apartment 时返回
        // RPC_E_CHANGED_MODE，属可接受)。
        let hr = RoInitialize(RO_INIT_MULTITHREADED)
        #expect(hr >= 0 || hr == Int32(bitPattern: 0x8001_0106))

        let vector = try #require(single_threaded_observable_vector(["a", "b"]))
        #expect(try vector.get_Size() == 2)
        // 装箱字符串读回：GetAt + 解箱合一；单元素经 boxedString 同样可解。
        #expect(vector.string(at: 0) == "a")
        #expect(vector.string(at: 1) == "b")
        #expect(vector.string(at: 2) == nil)
        let boxed = try vector.GetAt(0) as? WindowsFoundation.IInspectable
        #expect(boxed?.boxedString == "a")
        // 只读视图（IVectorView）上的同名读取。
        let view = try vector.GetView()
        #expect(view?.string(at: 0) == "a")
        #expect(view?.string(at: 1) == "b")
        #expect(view?.string(at: 2) == nil)

        let observable: WinUI.IObservableVectorAny = try vector.QueryInterface()
        let changeCount = MutableCounter()
        let token = try observable.add_VectorChanged { _, _ in
            changeCount.value += 1
        }

        try vector.Append("c")
        #expect(try vector.get_Size() == 3)

        try vector.InsertAt(0, "z")
        #expect(try vector.get_Size() == 4)

        try vector.RemoveAtEnd()
        #expect(try vector.get_Size() == 3)

        try vector.RemoveAt(1)
        #expect(try vector.get_Size() == 2)

        try vector.Clear()
        #expect(try vector.get_Size() == 0)

        for value in ["1", "2", "3"] {
            try vector.Append(value)
        }
        #expect(try vector.get_Size() == 3)

        // 5 次单点变更（append/insert/removeAtEnd/removeAt/clear）+ 3 次追加，各通知一次。
        #expect(changeCount.value == 8)

        // 退订后不再通知。
        try observable.remove_VectorChanged(token)
        try vector.Append("4")
        #expect(try vector.get_Size() == 4)
        #expect(changeCount.value == 8)
    }

    /// 条目身份：`GetAt` 取回的是 Swift 对象，再传进 WinRT 就是一个新身份；`item(at:)` 给出向量里那个 COM 对象。
    @Test func itemKeepsTheVectorsIdentity() throws {
        let hr = RoInitialize(RO_INIT_MULTITHREADED)
        #expect(hr >= 0 || hr == Int32(bitPattern: 0x8001_0106))

        final class Model {}
        let vector = try #require(single_threaded_observable_vector([]))
        try vector.Append(Model())
        let item = try #require(vector.item(at: 0))
        // 投影包装没有身份表，比较原始指针。
        #expect(vector.item(at: 0)?.pUnk.borrow == item.pUnk.borrow)
        #expect(vector.item(at: 1) == nil)
    }

    /// 整数解箱：Swift 的 `Int32` 与 `Int` 各装一种盒，`boxedInt` 两种都认，`boxedInt32` 只认前者。
    @Test func boxedIntUnboxesBothWidths() throws {
        let hr = RoInitialize(RO_INIT_MULTITHREADED)
        #expect(hr >= 0 || hr == Int32(bitPattern: 0x8001_0106))

        let vector = try #require(single_threaded_observable_vector([]))
        try vector.Append(Int32(3))
        try vector.Append(5)
        let narrow = try #require(vector.item(at: 0))
        let wide = try #require(vector.item(at: 1))
        #expect(narrow.boxedInt == 3)
        #expect(narrow.boxedInt32 == 3)
        #expect(wide.boxedInt == 5)
        #expect(wide.boxedInt32 == nil)

        try vector.Append("x")
        #expect(vector.item(at: 2)?.boxedInt == nil)
    }

    /// 不可观察向量与可观察向量共用同一套装填：入参开头的占位空串不能吃掉首元素。
    @Test func plainVectorKeepsEveryItem() throws {
        let hr = RoInitialize(RO_INIT_MULTITHREADED)
        #expect(hr >= 0 || hr == Int32(bitPattern: 0x8001_0106))

        let source = try #require(single_threaded_vector_inspectable(["a", "b"]))
        let vector: WinUI.IVectorAny = try source.QueryInterface()
        #expect(try vector.get_Size() == 2)
        #expect(vector.string(at: 0) == "a")
        #expect(vector.string(at: 1) == "b")
    }
}

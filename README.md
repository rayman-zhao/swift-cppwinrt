# swift-cppwinrt

Exposes C++/WinRT to Swift as the `CppWinRT` module: a small C++ shim (`Sources/CCppWinRT`) behind thin Swift wrappers,
for the WinRT objects the projection alone cannot create or read back. Swift apps consume WinRT through the projection
and come here only for what it leaves out.

- `single_threaded_vector_inspectable(_:)` — a read-only vector of strings, for an `ItemsSource` that is only shown;
- `single_threaded_observable_vector_inspectable(_:)` / `single_threaded_observable_vector(_:)` — an observable vector
  whose `Append` / `InsertAt` / `RemoveAt` raise the native `VectorChanged`, for lists an app changes in place;
- `IVectorAny.item(at:)` — the element with the identity it has in the vector (XAML matches items by COM identity, and
  a Swift object gets a new identity every time it crosses into WinRT), plus `string(at:)` / `int(at:)` element readers
  on `IVectorAny` and on `IVectorView where T == Any?`;
- `IInspectable.boxedString`, `boxedInt32`, `boxedInt`, `boxedColor` — values read back through `Any`, which the
  projection returns as an opaque `IInspectable` that `as? String` / `as? Int` cannot cast;
- `IInspectable.initializeWithWindow(_:)` — gives an object its owner window (`IInitializeWithWindow`), which
  `MessageDialog` needs before it can show in a desktop app.

Build and test with `swift build` and `swift test`; there is nothing to generate.

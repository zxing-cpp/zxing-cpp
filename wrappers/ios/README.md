# Apple Platforms (iOS / macOS)

## Installation

### Swift Package Manager (Recommended)

#### Using Xcode
1. Open your project in Xcode and navigate to **File > Add Package Dependencies...**
2. Enter the repository URL:
   ```text
   https://github.com/zxing-cpp/zxing-cpp.git
   ```
3. Set the **Dependency Rule** to **Up to Next Major Version** starting from `3.2.1`.
4. Click **Add Package** and link `ZXingCpp` to your target.

#### Using `Package.swift`
Add `zxing-cpp` to the `dependencies` array in your `Package.swift` file:

```swift
dependencies: [
    .package(url: "https://github.com/zxing-cpp/zxing-cpp.git", from: "3.2.1")
]
```

Then add `ZXingCpp` to your target's dependencies:

```swift
targets: [
    .target(
        name: "YourTargetName",
        dependencies: [
            .product(name: "ZXingCpp", package: "zxing-cpp")
        ]
    )
]
```

### CocoaPods

> **Note:** The public CocoaPods Trunk became permanently read-only in December 2026, so versions starting from `3.2.1` are installed directly from Git rather than the central Trunk repository.

Add the following to your `Podfile`:

```ruby
target 'YourTargetName' do
  use_frameworks!

  pod 'zxing-cpp', :git => 'https://github.com/zxing-cpp/zxing-cpp.git', :tag => 'v3.2.1-pod1'
end
```

Then run:

```bash
pod install
```

The module to be imported is named `ZXingCpp`.

## Usage

For general usage of the ObjectiveC/Swift wrapper, please have a look at the source code provided in the [demo project](demo).

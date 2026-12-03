Pod::Spec.new do |s|
  s.name = 'zxing-cpp'
  s.version = '3.2.1' # e.g. '1.0.0-rc1'
  s.summary = 'C++ port of ZXing'
  s.homepage = 'https://github.com/zxing-cpp/zxing-cpp'
  s.author = 'axxel'
  s.readme = 'https://raw.githubusercontent.com/zxing-cpp/zxing-cpp/master/wrappers/ios/README.md'
  s.license = {
    :type => 'Apache License 2.0',
    :file => 'LICENSE'
  }
  s.source = {
    :git => 'https://github.com/zxing-cpp/zxing-cpp.git',
    :tag => 'v3.2.1-pod1' # "v#{s.version}"
  }
  s.module_name = 'ZXingCpp'
  s.ios.deployment_target = '12.0'
  s.osx.deployment_target = '13.0'
  s.library = ['c++']
  s.compiler_flags = [
    '-DZXING_INTERNAL',
    '-DZXING_C_API',
    '-Wno-comma'
  ]
  s.pod_target_xcconfig = {
    'CLANG_CXX_LANGUAGE_STANDARD' => 'c++20',
    'HEADER_SEARCH_PATHS' => '$(PODS_TARGET_SRCROOT)/wrappers/ios/Sources/Wrapper'
  }

  s.default_subspec = 'Wrapper'

  s.subspec 'Core' do |ss|
    ss.source_files = 'core/src/**/*.{h,c,cpp}', 'wrappers/ios/Sources/Wrapper/Version.h'
    ss.exclude_files = [ 'core/src/libzint/**' ]
    # Keep all Core headers private: exposing the raw C++ API as public headers
    # makes CocoaPods generate a module/umbrella import path that fails to build.
    ss.private_header_files = 'core/src/**/*.h', 'wrappers/ios/Sources/Wrapper/Version.h'
  end

  s.subspec 'Wrapper' do |ss|
    ss.dependency 'zxing-cpp/Core'
    ss.frameworks = 'CoreGraphics', 'CoreImage', 'CoreVideo'
    ss.source_files = 'wrappers/ios/Sources/Wrapper/**/*.{h,m,mm}'
    ss.public_header_files = 'wrappers/ios/Sources/Wrapper/Reader/{ZXIBarcodeReader,ZXIResult,ZXIPosition,ZXIPoint,ZXIGTIN,ZXIReaderOptions}.h',
                             'wrappers/ios/Sources/Wrapper/Writer/{ZXIBarcodeWriter,ZXIWriterOptions}.h',
                             'wrappers/ios/Sources/Wrapper/{ZXIErrors,ZXIFormat}.h'
    ss.exclude_files = 'wrappers/ios/Sources/Wrapper/UmbrellaHeader.h'
  end
end

# 构建 / Building DB-5035 Qing Compressor 1.3.2

## 源码与依赖 / Source and dependencies

源代码根目录 / Source root: `source-vst3-aax-projucer-ui-fixes-20260614-194248/vst3-juce`.
JUCE 8.0.13 is fetched by CMake; clap-juce-extensions is vendored in the sibling directory.
Requirements: CMake 3.22+, C++17, Visual Studio 2022 C++ on Windows or Xcode command-line tools on macOS.

## Windows

The CMake targets include the offline guide and the optional Python 3 client in `Contents/Resources` on Windows VST3 and macOS VST3/AU. From the source root, use `python scripts/db5035_agent.py guide` to inspect the static guide. The plug-in itself does not require Python. Use the CMake build for distribution.

发布请用 CMake，确认包内保留静态说明和读取脚本。仅命令行客户端需要 Python 3，插件本身不依赖 Python。

In a Visual Studio developer shell:
```powershell
cmake -S source-vst3-aax-projucer-ui-fixes-20260614-194248/vst3-juce -B build-win -G "Visual Studio 17 2022" -A x64
cmake --build build-win --config Release --target DB5035Compressor_VST3 DB5035MatchSelfTest DB5035ProcessorTest
ctest --test-dir build-win -C Release --output-on-failure
```

Windows 1.3.2 was already built and verified locally. Release packaging reuses that output;
the Windows workflow is manual-only and is not run again just for cross-platform delivery.
中文：Windows 发布复用已经通过 Plan A 的本地正式成品，默认不重复触发 Windows Actions。

## macOS

```sh
cmake -S source-vst3-aax-projucer-ui-fixes-20260614-194248/vst3-juce -B build-mac -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_DEPLOYMENT_TARGET=11.0 -DCMAKE_OSX_ARCHITECTURES=arm64
cmake --build build-mac --target DB5035Compressor_VST3 --parallel 3
```

Use x86_64 for Intel VST3. For Universal 2 AU, pass
`'-DCMAKE_OSX_ARCHITECTURES=arm64;x86_64'` and build DB5035Compressor_AU.
COPY_PLUGIN_AFTER_BUILD is FALSE. CI explicitly installs AU in the runner's user
Components folder before `auval -v aufx Db3Q CdxA`.
The manual macOS workflow builds only the three Mac packages, checks architecture
and version, ad-hoc signs/verifies bundles, tests native VST3 shared processing,
and validates AU on the native Apple Silicon runner. Intel AU architecture is
checked; this is not a claim of real Intel Logic testing or Apple notarization.

中文：Mac 最低编译目标为 macOS 11.0；三类构建使用相同的产品源码。VST3 的两个原生架构运行
生产处理器与响度自测；Universal 2 AU 在 Apple Silicon runner 上运行 auval。
签名为 ad-hoc，并非 Developer ID 公证。完整宿主兼容性仍需实际 DAW 测试。

## Source identity / 同源

The public source files, tests, resources, project metadata and vendored dependency
match the Windows 1.3.2 source. The CMake relocations are the sibling path to
clap-juce-extensions and lowercase tests directory, preserving the public layout.
No compressor DSP, loudness algorithm or resource was changed for release.

Windows x64 VST3 module SHA-256:
`6991ac6526c2f9a1ba7b20be71f732ff971b41a73a931db2635ab69a29d0fda3`.

The formal source snapshot is a completed frozen historical record; subsequent
publishing never uses it as a mutable workspace or verification source.

CI now uses macos-15 / macos-15-intel, as macos-14 is retired. AU discovery requires
a force refresh of AudioComponentRegistrar on the disposable runner after copying
the component. The 1.2.2 user-directory installation passed native auval after that
refresh; no system-folder fallback was needed. The workflow supports source_ref and
platform selection to recover only missing builds, and retains signed artifacts
if validation fails for diagnosis. Never publish an artifact merely because it exists.

## Installers / 安装器

From the repository root, point Inno Setup 6 at the **parent** of the verified
Windows VST3 bundle and an output folder. Include the module, manifest, offline guide and helper.
在仓库根目录执行以下命令。输入路径是已验证 VST3 包的上一级目录。默认不触发 Windows CI。

```powershell
ISCC.exe "/DPayloadRoot=$payload" "/DOutputRoot=$output" packaging/windows/DB5035.iss
```

On macOS, dispatch the manual workflow with all targets. Its fourth job verifies
the source commit and hashes, combines the native VST3 slices with lipo, signs the
result ad hoc, and uses pkgbuild and productbuild for independent AU and VST3
choices. The test script is strictly for disposable hosted runners. The installer
is unsigned and not notarized. No change to the Windows-verified processor is needed.

Mac 手动工作流选择 all。第四个任务校验前三个产物、合并两种 VST3 架构、重新临时签名，
使用系统工具生成一个带独立组件选项的 PKG。安装测试脚本仅用于一次性云端机器。
安装器未签名、未公证。Windows 与 Mac 使用相同的处理器源码。

## 1.3.2 · Display V1 / 原生验证复用

VST3 only: build tests/probe separately with JUCE_MODULES_DIR set to JUCE's modules directory. Use a private DB5035_AGENT_DIR and tests/display_compare.py with the probe, old and new modules. Do not point the fixture at a running session. The helper owns captures; reading never opens the editor.

仅 VST3：将 JUCE_MODULES_DIR 指向 JUCE 的 modules，单独构建 tests/probe。在独立的 DB5035_AGENT_DIR 中运行 tests/display_compare.py，参数为探针、旧版、新版。不要连接工作中的工程。采集由原助手控制。

For 1.3.2, targets=au and reuse_native=true reuse the [native VST3 checks](https://github.com/Ziqing-Gu/DB-5035-Compressor/actions/runs/50619575559) while the artifacts are available. Packaging verifies both ZIP hashes, source identity, signatures and architectures. For later reproduction use all targets with reuse disabled.

1.3.2 的两个 VST3 来自上述原生验证；只补编 AU 时，打包前核对产品源码、压缩包哈希、签名和架构。历史产物失效后请关闭复用并用 all 重新构建。

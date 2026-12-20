# Changelog / 版本记录

## 2026-12-20 · v1.3.1 → v1.3.2

### 1.3.2 · 2026-12-20 · Stable

- **VST3：关窗后仍可查看已采集的压缩曲线。** 支持 Display V1 的宿主可从同一已授权实例读取最近最多 128 个连续音频块的输入、输出和增益衰减峰值。可区分实时与冻结记录；没有可用记录或已过期时不会显示成零。它不是音频波形。
- **VST3: inspect captured compression after closing the editor.** A Display V1 host can read input, output and gain-reduction peaks from up to 128 recent contiguous audio blocks of the same authorized instance. Live and frozen records remain distinct. Missing or expired data is not reported as zero. This is not a waveform.
- Agent Read 默认关闭。发现接口不会授予权限或触发采集；仍需用原助手发起采集。改参后请重新采集并重播同一段。AU 保留原助手，不提供 VST3 专用接口。压缩、LUFS、参数和插件标识不变。
- Agent Read stays off by default. Discovery neither grants access nor starts recording. Request a capture with the existing helper and replay the same passage after edits. AU retains its helper without the VST3-only interface. Compression, LUFS, parameters and plug-in identity are unchanged.

- 按需复用已有历史，不另起分析器、不消耗界面峰值。每次采集有独立代次和修订号；时间从采集开始计，不是工程的绝对时间。遇到不等长块或跳转，使用原生助手查看详情。请退出宿主后升级原格式的整个插件包。没有单独的 DSP 修复。
- Reads reuse retained history without another analyzer or consuming GUI peaks. Each capture has a generation and revision. Time is capture-relative, not an absolute project position. For irregular blocks or seeks use the original helper. Quit hosts before updating the entire bundle in the existing format. No separate DSP fix.

## 2026-12-19 · v1.2.8 → v1.3.1

1.2.9 与 1.3.0 未单独发布。三版均保留现有插件标识、音频算法与原参数顺序。升级请保存工程、退出宿主，覆盖同一格式的完整插件包；不要只换二进制文件。插件护士旧发送端的 PDC 限制仍适用。

1.2.9 and 1.3.0 were not separate public releases. All three builds retain the plug-in identity, audio algorithm and existing parameter order. Save sessions, quit hosts and replace the complete bundle in the same format, not just the binary. The PDC limitation of older QQ ChainScope senders still applies.

### 1.3.1 · 2026-12-19 · Stable

- 关闭 Agent Read 或尚未加载插件时，仍可查看插件包内的 `Contents/Resources/agent-guide.json`，或运行同目录的 `python db5035_agent.py guide`。这只提供说明，不会打开读取权限。Help 也标出了入口。改参后可立即核对设置；评估压缩效果要重新采集并重播同一段。冻结曲线不会重算，已有 Match 建议不一定来自新一遍。
- Even with Agent Read off or the plug-in unloaded, open `Contents/Resources/agent-guide.json` in the bundle or run `python db5035_agent.py guide` from that folder. This explains the interface without granting access. Help points to the guide. Check settings immediately after edits, but start a new capture and replay the same passage to judge the sound. Frozen data is not recomputed and an existing Match suggestion may predate the change.

### 1.3.0 · 2026-12-19 · 本地稳定版 / Local stable build

- 在原有参数末尾增加可自动化的 **Agent Read**（默认 0 关、1 开）。有宿主控制权限时可经宿主切换，不必打开界面。确认实例后再读，重新开启会换编号。开关不随音色预设或 A/B 保存。未请求采集时不记录图表，读取线程空闲时不再定时轮询。
- **Agent Read** is appended as an automatable parameter (0 off by default, 1 on). With permission it can be switched through the host without opening the editor. Confirm the instance ID before reading; re-enabling assigns a new ID. Presets and A/B do not store access. No graph is collected without a request, and the idle reader no longer polls.

### 1.2.9 · 2026-12-19 · 本地开发版 / Local development build

- Help 新增按实例授权的本机只读功能，可查当前参数、侧链和已有响度匹配结果，按需采集输入、输出和压缩量的块峰值。每实例一次最多 10 秒或 8192 块，90 秒后释放。不是波形、截图或离线分析；不传输音频，不取走表头峰值，不开启 LUFS。
- Help adds per-instance local read access to settings, sidechain status and available Match results. On request it captures input, output and gain-reduction peaks per processing block (one window per instance, up to 10 seconds or 8,192 blocks, released after 90 seconds). These are not waveforms, screenshots or offline analysis. No audio is transmitted, GUI peaks are not consumed and LUFS is not enabled by the reader.

## 2026-12-13 · v1.2.2 → v1.2.8

1.2.3–1.2.7 为中间开发版本，未单独公开发布。 / 1.2.3–1.2.7 were intermediate development builds, not separate public releases.

### 1.2.8 · 2026-12-13 · Stable

- 两套皮肤的 HELP 新增底鼓触发贝斯的 EX 侧链示例，解释选源、监听和空输入；去掉加群信息，保留禁商用提示。小窗口可滚动。未改动 1.2.7 的音频处理。Windows 通过 726 项运行检查及 Steinberg 扫描。此次改用分平台安装器，Mac 可单选 VST3、AU 或两者。
- Both skins now explain EX routing, auditioning and missing keys with a kick/bass example in HELP. It scrolls in small windows and keeps the non-commercial notice without the group invitation. Audio processing is unchanged from 1.2.7. Windows passed 726 runtime checks and the Steinberg scan. Separate platform installers replace manual copying; Mac users can select VST3, AU or both.

### 1.2.7 · 2026-12-13 · Windows 本地验证 / Local Windows build

- 修复 EX 没有外部输入时误用主轨触发的问题，切换信号源时清除高通残留。此时 SC LISTEN 静音，关闭监听仍有主轨输出。旧工程如需自身触发，请选 INNER。708 项检查通过。
- Fixed EX falling back to the main input when no external signal is present. Changing sources clears the high-pass history. Unfed EX is silent in SC LISTEN; normal output remains audible. Select INNER for self-triggering in older sessions. 708 checks passed.

### 1.2.6 · 2026-12-13 · Windows 本地验证 / Local Windows build

- 顶栏 INNER / EX 与 EXT S/C 或 S/C INSERT 同步，切换不丢路由和电平。SC 数字只代表已选发送端数量。保留宿主参数与自动化；644 项检查通过。
- INNER / EX mirrors EXT S/C or S/C INSERT without dropping routing or levels. The SC count indicates selected senders only. Existing host parameters and automation are preserved. 644 checks passed.

### 1.2.5 · 2026-12-13 · Windows 本地验证 / Local Windows build

- 选源按钮改名 SC。SC LISTEN 临时监听混合、调节电平和 S/C HPF 后的检测信号；关闭编辑器、旁通或离线渲染时退出。监听不改变压缩量或 Match。602 项检查通过。
- Renamed the selector SC. SC LISTEN temporarily auditions the detector after mixing, level adjustment and S/C HPF, exiting on editor close, bypass or offline render. Auditioning does not alter gain reduction or Match. 602 checks passed.

### 1.2.4 · 2026-12-13 · Windows 本地验证 / Local Windows build

- 侧链电平上下拖动，Shift 十倍微调，Alt / Option 单击归零，双击输入（包括 -inf）。取消选择或 DAW only 保留预调电平；可混入宿主侧链。兼容 1.2.3 路由，170 项检查通过。
- Drag levels vertically, hold Shift for 10× finer steps, Alt/Option-click for 0 dB or double-click to type (including -inf). Unchecking or choosing DAW only retains levels. The DAW key can be mixed in. Reads 1.2.3 routing. 170 checks passed.

### 1.2.3 · 2026-12-13 · Windows 本地验证 / Local Windows build

- 两套皮肤支持同一进程内插件护士 A Send、B Return 和 C Mixboard 的 Multi 发送作为外部侧链，而非响度源。路由随工程、A/B 和撤销恢复。150 项检查通过。使用 EX 加已选 Multi 时增加一个宿主预备块延迟；首次连接可能需要预卷。插件护士 1.8.39 在某些宿主延迟补偿顺序下可能缺块，建议改用宿主侧链。此限制仍适用于 1.2.8。
- Both skins accept in-process Multi sends from QQ ChainScope A Send, B Return and C Mixboard as external keys, not loudness inputs. Sessions, A/B and undo recall routing. 150 checks passed. EX with Multi selected adds one prepared host block of latency. Allow pre-roll on first connection. Some plug-in delay compensation schedules can cause missing blocks with ChainScope 1.8.39; use a native DAW sidechain instead. This limitation remains in 1.2.8.

## 2026-11-17 发布区间 / Publication range

Last remote / 上次远端: 1.2.0 (main 0b324f861e2399af45c54f5b7c6c39011b63fcf1, Release v1.2.0).
Target / 本次目标: 1.2.2. Actual versions / 实际版本: 1.2.1, 1.2.2.
README, development records and this changelog cover both; missing: none / 遗漏：无。

### 1.2.2 — Stable：响度开关完善 / Loudness-toggle refinements
**日期 / Date:** 2026-11-17. **状态 / Status:** Stable，用户明确指定 / explicitly designated by the user.
- 中文：修复首次测量的重复清零；旧工程缺少开关时明确恢复为 ON；重新载入预设及快速 OFF→ON 后丢弃旧测量，不会误用旧建议。新增参数位于原参数之后，并使用独立 AU version hint，保持原参数自动化顺序。小窗口命令条避免重叠；Help、工程及插件版本统一为 1.2.2。
- English: Fixed a repeated reset at measurement start; legacy sessions explicitly default to ON; preset reload and rapid OFF→ON transitions discard stale measurements. The new parameter is appended with its own AU version hint to retain existing automation order. The command strip avoids overlap in narrow windows; Help, project and plug-in metadata report 1.2.2.
- 中文：OFF 完全跳过播放头查询、测量副本、K-weighting、LUFS 统计和 Match 计算。Match 灰显且不可点击，但已应用的 Gain 不会自动撤回，压缩、Blend 和 VU 保持原行为。ON 重新累计播放期间的 Dry / 全 Wet 响度，至少一个 400 ms 测量块后可得到建议；点击 Match 写入 Gain。
- English: OFF bypasses playhead polling, measurement copies, K-weighting, LUFS statistics and Match calculations. Match is greyed out and disabled; previously applied Gain is retained, with compression, Blend and VU unchanged. ON starts fresh Dry/full-Wet playback measurement; at least one 400 ms block is needed before a recommendation can be applied by clicking Match.
- 中文：Windows 已完成 BS.1770 自测、122 项生产处理器/界面检查、24 组逐样本音频一致性检查及 Steinberg 加载/分类检查，已交付并由用户指定 Stable。Mac 三类成品由同源 CI 构建验证；具体结果随本次发布记录补充，不将自动检查等同于全部宿主实测。
- English: Windows passed BS.1770 self-tests, 122 processor/UI checks, 24 bit-identical audio comparisons and Steinberg loading/category checks, and was delivered and designated Stable. Three Mac artifacts are built from the same source in CI; release records state the actual results. Automated validation is not comprehensive DAW testing.
- 中文：DSP、响度算法、资源、Gain 精度及原有插件标识均未更改。新开关随工程/预设保存，默认 ON；兼容 1.2.0 及更早状态。Mac 尚未经过 Apple Developer ID 公证。
- English: DSP, loudness algorithm, resources, Gain precision and plug-in identity are unchanged. The new toggle is saved in sessions/presets and defaults to ON, including legacy states. Mac builds are not Apple Developer ID notarized.

### 1.2.1 — 响度测量开关初版 / Initial loudness measurement toggle
**日期 / Date:** 2026-11-17. **状态 / Status:** 已交付的开发版本，未单独发布 Release，已由 1.2.2 取代 / delivered development version, not separately released, superseded by 1.2.2.
- 中文：Classic/Vintage 共用顶部新增 LUFS ON/OFF；OFF 禁用 Match 并停止响度测量/统计/计算；重新 ON 从零测量。开关随工程预设保存，缺失字段的旧工程使用 ON；Gain、Blend、VU、A/B 与压缩声音不受切换影响。CMake、Projucer、Help 和插件元数据为 1.2.1。
- English: Added a shared Classic/Vintage LUFS ON/OFF control. OFF disables Match and stops loudness measurement/statistics/calculation; ON restarts measurement. The toggle is stored in sessions/presets, with ON for missing legacy fields; Gain, Blend, VU, A/B and compression audio are unaffected. CMake, Projucer, Help and plug-in metadata were 1.2.1.
- 中文：实现位于 Windows/macOS VST3/AU 共用源码；当时仅交付 Windows 测试，恢复状态与测量启动细节随后在 1.2.2 中完善。
- English: Implemented in the shared Windows/macOS VST3/AU sources; only a Windows test build was delivered then. State restoration and measurement-start details were subsequently refined in 1.2.2.


## 以前的发布记录 / Earlier publication records


本文件记录公开源码版本变化。README 保留直接可读的中英双语概要；本文件提供更详细的行为与验证记录。

## 发布区间核对 / Release-range audit

- 远端上次完整记录版本 / Last fully documented remote version: `1.1.0`
- 本次目标版本 / Target version: `1.2.0`
- 证据 / Evidence: public `main` commit `e8e2e21`, remote README, local Git history, and 1.2.0 stable handoff
- 区间内真实版本 / Real versions in range: `1.2.0`
- README 已记录 / Documented in README: `1.2.0`
- CHANGELOG 已记录 / Documented in CHANGELOG: `1.2.0`
- 遗漏版本 / Missing versions: 无 / None
- 开发状态补充 / Development-state note: the Match Gain work existed briefly as an unversioned candidate based on 1.1.0, then was explicitly promoted to 1.2.0 and approved as Stable. It was not a separate numbered release.

## 1.2.0 — Integrated LUFS Match Gain

**发布日期 / Release date:** 2026-08-26
**状态 / Status:** Stable
**基于 / Based on:** 1.1.0

### 中文

#### 新增功能

- 新增播放期间的自动 Match Gain，采用 ITU-R BS.1770 / EBU R128 Integrated LUFS。
- 新增 Classic/Vintage 共用的顶部三态按钮：`MATCH`、`M...`、`M ±x.xx`。

#### Bug 修复

- 修复最初增量构建中 Windows 文件属性仍显示 1.1.0 的资源缓存问题；正式构建改用全新目录后，Help、FileVersion、ProductVersion 与 VST3 清单统一为 1.2.0。

#### 行为变化

- Match 比较 Dry 与用户 Gain/Blend 之前的全 Wet 信号，并把建议值写入现有 `makeupGain`。
- Gain 真实步进和 UI 显示提高到 0.01 dB。
- 播放重启、播放位置跳变、旁通或 COMP IN 不可用时重新开始累计。

#### 性能优化

- LUFS 测量使用固定 400 ms block 与 100 ms hop；没有改变既有压缩核心、过采样、Ratio 或 Timing 校准。

#### 兼容性变化

- 没有新增、删除或重排宿主参数；旧项目、自动化和 A/B 快照继续兼容。

#### 已知问题与验证

- Windows x64 已完成 Release 编译、BS.1770 自测、Steinberg validator、宿主实测和用户确认。
- macOS Apple Silicon VST3、Intel VST3 和 Universal 2 AU 需要在 Plan D 从同一公开 commit 构建并验证。

#### 升级注意事项

- 升级前完全关闭 DAW，只保留一个 `DB-5035 Qing Compressor.vst3` 副本，覆盖后重新扫描插件。

### English

#### Added

- Added automatic Match Gain during transport playback using ITU-R BS.1770 / EBU R128 Integrated LUFS.
- Added a compact shared Classic/Vintage three-state control: `MATCH`, `M...`, and `M ±x.xx`.

#### Fixed

- Fixed stale Windows 1.1.0 file metadata from the first incremental candidate build. A clean build now aligns Help, FileVersion, ProductVersion, and the VST3 manifest at 1.2.0.

#### Changed behavior

- Match compares Dry with fully processed Wet before user Gain and Blend, then writes the recommendation to the existing `makeupGain`.
- Gain parameter step and UI display precision are now 0.01 dB.
- Measurement restarts after new playback, a playhead discontinuity, bypass, or unavailable COMP IN processing.

#### Performance

- Loudness measurement uses fixed 400 ms blocks and a 100 ms hop. Existing compression, oversampling, Ratio, and Timing calibration are unchanged.

#### Compatibility

- No host parameter was added, deleted, or reordered. Existing projects, automation, and A/B snapshots remain compatible.

#### Known limitations and validation

- Windows x64 passed a Release build, BS.1770 self-test, Steinberg validator, host testing, and user acceptance.
- macOS Apple Silicon VST3, Intel VST3, and Universal 2 AU must still be built and validated from the same public commit during Plan D.

#### Upgrade notes

- Fully quit the DAW before upgrading, keep only one `DB-5035 Qing Compressor.vst3` copy, and rescan plug-ins after replacement.

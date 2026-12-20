# DB-5035 Qing Compressor

Qing Audio · 1.3.2 Stable

## 1. 产品介绍 / About the product

DB-5035 Qing Compressor 是 Qing Audio 的二极管桥式动态压缩插件，用于人声、贝斯、打击乐与总线处理。它通过硬件测量反馈调整动态行为与染色，以 Ratio、Timing、Fast、侧链高通及 Blend 控制压缩；Classic 与 Vintage 双界面、过采样、Undo/Redo、双向 A/B 和 IN/OUT/REDUCTION VU 表让工作流更直观。

DB-5035 Qing Compressor is Qing Audio's diode-bridge dynamics plug-in for vocals, bass, percussion and buses. Its dynamics and colour were refined using hardware measurement feedback, with Ratio, Timing, Fast, sidechain high-pass and Blend controls. Classic/Vintage interfaces, oversampling, Undo/Redo, bidirectional A/B and IN/OUT/REDUCTION VU metering support an intuitive workflow.

自动 Match Gain 在宿主播放期间比较 Dry 输入与 Gain/Blend 之前的全 Wet 信号的 Integrated LUFS，点击建议值即可写入精度为 0.01 dB 的 Gain。1.2.2 新增的 LUFS ON/OFF 可以完全停用这条测量和计算路径，而不改变音频处理。它匹配的是 Wet 补偿，不是 Blend 后的最终 Mix。

Automatic Match Gain compares Integrated LUFS of the Dry input and fully processed Wet signal before Gain/Blend during host playback. Click its recommendation to set Gain with 0.01 dB precision. The LUFS ON/OFF control in 1.2.2 can disable that measurement and calculation path without changing audio processing. It recommends Wet makeup, not a final post-Blend Mix target.

**1.3.1 · Agent Read** — 在 HELP 中授权本机读取。关闭时仍可查看插件包内的离线说明；只有显式请求才采集计量曲线。 / Enable local read access in HELP. The offline guide remains accessible when disabled. Meter history is captured only on request.

**1.2.8 · 外部侧链 / External sidechain** — 在贝斯轨选择 EX，用底鼓的宿主侧链或插件护士 Multi 触发压缩。点 SC 选源，用 SC LISTEN 听高通后的信号。 / On bass, select EX and key compression from a kick via the DAW or QQ ChainScope Multi. Choose sources with SC and audition the filtered key with SC LISTEN.

![1.2.0 Match Gain 示例 / Match Gain example from 1.2.0](docs/images/db5035-match-gain-1.2.0.png)

上图展示 1.2.0 的 Match，1.2.2 在同一命令条增加 LUFS ON/OFF。Vintage 界面贡献者：[tangshaozhu](https://github.com/tangshaozhu)，原始贡献见 [PR #3](https://github.com/Ziqing-Gu/DB-5035-Compressor/pull/3)；原旋钮拖动手感保留。
The image shows Match in 1.2.0; 1.2.2 adds LUFS ON/OFF to the same strip. Vintage UI contribution: [tangshaozhu](https://github.com/tangshaozhu), [PR #3](https://github.com/Ziqing-Gu/DB-5035-Compressor/pull/3). The original knob drag response is retained.

开发构建见 [BUILD.md](BUILD.md)，持续交接见 [AI_DEVELOPMENT_HANDOFF.md](AI_DEVELOPMENT_HANDOFF.md)；每次修改代码后必须追加开发经过，保留旧历史。 / See [BUILD.md](BUILD.md) and [AI_DEVELOPMENT_HANDOFF.md](AI_DEVELOPMENT_HANDOFF.md); every code update must append its development history.

## 2. 许可证 / License

### ⚠️ 禁止商业使用 / NO COMMERCIAL USE
**Qing Audio 非商业源码共享许可证 1.0 / Qing Audio Non-Commercial Source-Share License 1.0**

**本项目源码公开，但不属于 OSI 认可的开源软件。 / Source is available, but this is not OSI-approved open-source software.**

> **禁止任何商业使用。** 仅允许个人、学习、教育、研究、评估、爱好及其他非商业用途。发布原版、二进制版或修改版时，必须同时免费公开完整对应源代码，保留作者、版权和许可证声明，醒目标明原项目名称、作者、来源链接、修改者、修改日期及修改内容，并使整个修改版继续采用同一许可证。完整条款见 [LICENSE](LICENSE)。
>
> **NO COMMERCIAL USE.** Use is permitted only for personal, educational, research, evaluation, hobby, charitable, and other non-commercial purposes. Any distributed original, binary, or modified version must provide the complete corresponding source without charge, preserve authorship, copyright, and license notices, prominently identify the original project, author, source URL, modifier, date, and changes, and license the entire modified work under the same terms. See [LICENSE](LICENSE).
>
> 许可证政策变更与后续 AI 维护说明见 [LICENSE_POLICY_CHANGE.md](LICENSE_POLICY_CHANGE.md)。 / See [LICENSE_POLICY_CHANGE.md](LICENSE_POLICY_CHANGE.md) for policy and future AI maintenance instructions.

许可证标识为 `LicenseRef-Qing-Audio-NC-Source-Share-1.0`，没有 “or later” 选项。第三方许可独立适用，既有分发版本已授予的权利不变。 / Identifier: `LicenseRef-Qing-Audio-NC-Source-Share-1.0`, with no “or later” option. Third-party licenses remain separate; previously distributed copies retain rights already granted.

## 3. 最新版本下载与安装说明 / Latest downloads and installation guides

1.3.2 源码已更新，安装包发布前下方仍为 1.3.1。 / The 1.3.2 source is available. Until its installers are published, the downloads below remain 1.3.1.

**[下载最新版 / Download latest](https://github.com/Ziqing-Gu/DB-5035-Compressor/releases/latest)** · [1.3.1 Stable · 2026-12-19](https://github.com/Ziqing-Gu/DB-5035-Compressor/releases/tag/v1.3.1)

| 系统与格式 / Platform and format | 下载 / Download |
| --- | --- |
| Windows 10/11 x64 · VST3 | [DB-5035-Qing-Compressor-1.3.1-Windows-x64-Setup.exe](https://github.com/Ziqing-Gu/DB-5035-Compressor/releases/download/v1.3.1/DB-5035-Qing-Compressor-1.3.1-Windows-x64-Setup.exe) |
| macOS 11+ · Apple Silicon / Intel · VST3 / AU | [DB-5035-Qing-Compressor-1.3.1-macOS.pkg](https://github.com/Ziqing-Gu/DB-5035-Compressor/releases/download/v1.3.1/DB-5035-Qing-Compressor-1.3.1-macOS.pkg) |
| 中文安装与升级 | [DB-5035-1.3.1-中文安装说明.txt](https://github.com/Ziqing-Gu/DB-5035-Compressor/releases/download/v1.3.1/DB-5035-1.3.1-.txt) |
| Installation & upgrade | [DB-5035-Qing-Compressor-1.3.1-Install-EN.txt](https://github.com/Ziqing-Gu/DB-5035-Compressor/releases/download/v1.3.1/DB-5035-Qing-Compressor-1.3.1-Install-EN.txt) |

操作说明见插件内置 **HELP**。 / For usage instructions, open **HELP** in the plug-in.

**Mac 怎么选？** 只用 Cubase、Nuendo 等 VST3 宿主，取消勾选 AU；只用 Logic Pro 或 GarageBand，选 AU 即可。两类宿主都用就都选。两个组件均兼容 Apple Silicon 和 Intel，取消勾选不会卸载该组件。旧工程仍需安装原插件格式。

**Which Mac components?** For VST3 hosts such as Cubase and Nuendo, clear AU. For Logic Pro or GarageBand alone, choose AU only. Select both for mixed use. Both formats support Apple Silicon and Intel. Deselecting does not uninstall a format. Keep the format used by existing sessions.

保存工程，退出宿主，运行对应平台的安装器并重新扫描。旧版若在 Mac 个人插件目录，请先把要升级的同名副本移出扫描路径，避免与系统目录重复。安装器未做发行者签名，Mac 插件为 ad-hoc 签名，未公证。请核对发布来源和校验值。GitHub 的 **Source code (zip)** 和 **Source code (tar.gz)** 不是安装包。

Save sessions, quit all hosts, run the installer for your platform and rescan. Move older user-level copies of selected Mac formats outside scan paths to avoid duplicate system installs. Installers are unsigned; Mac plug-ins are ad-hoc signed, not notarized. Verify the source and checksums. GitHub's **Source code (zip)** and **Source code (tar.gz)** are not installers.

**注意 / Notes** · 旧工程要继续使用原格式。插件护士 Multi 需要同进程，若旧发送端在延迟补偿时缺块，请改用宿主侧链。Agent 只读块峰值，不是波形或截图；安装完整插件包后可离线查看说明。

Keep the format used by older sessions. QQ ChainScope Multi requires a shared process; use the DAW sidechain if an older sender drops blocks under delay compensation. Agent history contains block peaks, not waveforms or screenshots. Install the entire bundle to retain the offline guide.

**验证 / Verification** · [源码 / Source](https://github.com/Ziqing-Gu/DB-5035-Compressor/tree/458d764f5921cd8238e2595d6e2ab50facae572e) · [macOS CI](https://github.com/Ziqing-Gu/DB-5035-Compressor/actions/runs/50446963521)

Windows x64：复用已验证的 VST3，隔离验证全新安装和从 1.3.0 升级。Mac：Apple Silicon 和 Intel 原生处理器及响度测试、Apple Silicon 的 auval、VST3 与 AU 单选、全选及保留未选 AU 测试通过。未逐一人工测试所有宿主。

Windows x64: reused the validated VST3 and tested a clean install and an upgrade from 1.3.0 in isolation. Mac: native Apple Silicon and Intel processor and loudness tests, Apple Silicon auval, single-format and default dual-format installations and preservation of deselected AU passed. Not manually tested in every host.

## 4. 逐版本更新记录 / Version history

### 1.3.2 · 2026-12-20 · Stable

- **VST3：关窗后仍可查看已采集的压缩曲线。** 支持 Display V1 的宿主可从同一已授权实例读取最近最多 128 个连续音频块的输入、输出和增益衰减峰值。可区分实时与冻结记录；没有可用记录或已过期时不会显示成零。它不是音频波形。
- **VST3: inspect captured compression after closing the editor.** A Display V1 host can read input, output and gain-reduction peaks from up to 128 recent contiguous audio blocks of the same authorized instance. Live and frozen records remain distinct. Missing or expired data is not reported as zero. This is not a waveform.
- Agent Read 默认关闭。发现接口不会授予权限或触发采集；仍需用原助手发起采集。改参后请重新采集并重播同一段。AU 保留原助手，不提供 VST3 专用接口。压缩、LUFS、参数和插件标识不变。
- Agent Read stays off by default. Discovery neither grants access nor starts recording. Request a capture with the existing helper and replay the same passage after edits. AU retains its helper without the VST3-only interface. Compression, LUFS, parameters and plug-in identity are unchanged.

### 1.3.1 · 2026-12-19 · Stable

- 关闭 Agent Read 或尚未加载插件时，仍可查看插件包内的 `Contents/Resources/agent-guide.json`，或运行同目录的 `python db5035_agent.py guide`。这只提供说明，不会打开读取权限。Help 也标出了入口。改参后可立即核对设置；评估压缩效果要重新采集并重播同一段。冻结曲线不会重算，已有 Match 建议不一定来自新一遍。
- Even with Agent Read off or the plug-in unloaded, open `Contents/Resources/agent-guide.json` in the bundle or run `python db5035_agent.py guide` from that folder. This explains the interface without granting access. Help points to the guide. Check settings immediately after edits, but start a new capture and replay the same passage to judge the sound. Frozen data is not recomputed and an existing Match suggestion may predate the change.

### 1.3.0 · 2026-12-19 · 本地稳定版 / Local stable build

- 在原有参数末尾增加可自动化的 **Agent Read**（默认 0 关、1 开）。有宿主控制权限时可经宿主切换，不必打开界面。确认实例后再读，重新开启会换编号。开关不随音色预设或 A/B 保存。未请求采集时不记录图表，读取线程空闲时不再定时轮询。
- **Agent Read** is appended as an automatable parameter (0 off by default, 1 on). With permission it can be switched through the host without opening the editor. Confirm the instance ID before reading; re-enabling assigns a new ID. Presets and A/B do not store access. No graph is collected without a request, and the idle reader no longer polls.

### 1.2.9 · 2026-12-19 · 本地开发版 / Local development build

- Help 新增按实例授权的本机只读功能，可查当前参数、侧链和已有响度匹配结果，按需采集输入、输出和压缩量的块峰值。每实例一次最多 10 秒或 8192 块，90 秒后释放。不是波形、截图或离线分析；不传输音频，不取走表头峰值，不开启 LUFS。
- Help adds per-instance local read access to settings, sidechain status and available Match results. On request it captures input, output and gain-reduction peaks per processing block (one window per instance, up to 10 seconds or 8,192 blocks, released after 90 seconds). These are not waveforms, screenshots or offline analysis. No audio is transmitted, GUI peaks are not consumed and LUFS is not enabled by the reader.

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

### 1.2.2 — Stable：响度开关完善 / Loudness-toggle refinements
**日期 / Date:** 2026-11-17. **状态 / Status:** Stable，用户明确指定 / explicitly designated by the user.
- 中文：修复首次测量的重复清零；旧工程缺少开关时明确恢复为 ON；重新载入预设及快速 OFF→ON 后丢弃旧测量，不会误用旧建议。新增参数位于原参数之后，并使用独立 AU version hint，保持原参数自动化顺序。小窗口命令条避免重叠；Help、工程及插件版本统一为 1.2.2。
- English: Fixed a repeated reset at measurement start; legacy sessions explicitly default to ON; preset reload and rapid OFF→ON transitions discard stale measurements. The new parameter is appended with its own AU version hint to retain existing automation order. The command strip avoids overlap in narrow windows; Help, project and plug-in metadata report 1.2.2.
- 中文：OFF 完全跳过播放头查询、测量副本、K-weighting、LUFS 统计和 Match 计算。Match 灰显且不可点击，但已应用的 Gain 不会自动撤回，压缩、Blend 和 VU 保持原行为。ON 重新累计播放期间的 Dry / 全 Wet 响度，至少一个 400 ms 测量块后可得到建议；点击 Match 写入 Gain。
- English: OFF bypasses playhead polling, measurement copies, K-weighting, LUFS statistics and Match calculations. Match is greyed out and disabled; previously applied Gain is retained, with compression, Blend and VU unchanged. ON starts fresh Dry/full-Wet playback measurement; at least one 400 ms block is needed before a recommendation can be applied by clicking Match.
- 中文：Windows 已完成 BS.1770 自测、122 项生产处理器/界面检查、24 组逐样本音频一致性检查及 Steinberg 加载/分类检查，已交付并由用户指定 Stable。Mac 三类成品由同源 CI 构建并核验，两种 VST3 各通过 122 项检查，AU 通过 Apple Silicon auval；不将自动检查等同于全部宿主实测。
- English: Windows passed BS.1770 self-tests, 122 processor/UI checks, 24 bit-identical audio comparisons and Steinberg loading/category checks, and was delivered and designated Stable. All three Mac artifacts were built and verified from the same source; each native VST3 passed 122 checks and AU passed Apple Silicon auval. Automated validation is not comprehensive DAW testing.
- 中文：DSP、响度算法、资源、Gain 精度及原有插件标识均未更改。新开关随工程/预设保存，默认 ON；兼容 1.2.0 及更早状态。Mac 尚未经过 Apple Developer ID 公证。
- English: DSP, loudness algorithm, resources, Gain precision and plug-in identity are unchanged. The new toggle is saved in sessions/presets and defaults to ON, including legacy states. Mac builds are not Apple Developer ID notarized.

### 1.2.1 — 响度测量开关初版 / Initial loudness measurement toggle
**日期 / Date:** 2026-11-17. **状态 / Status:** 已交付的开发版本，未单独发布 Release，已由 1.2.2 取代 / delivered development version, not separately released, superseded by 1.2.2.
- 中文：Classic/Vintage 共用顶部新增 LUFS ON/OFF；OFF 禁用 Match 并停止响度测量/统计/计算；重新 ON 从零测量。开关随工程预设保存，缺失字段的旧工程使用 ON；Gain、Blend、VU、A/B 与压缩声音不受切换影响。CMake、Projucer、Help 和插件元数据为 1.2.1。
- English: Added a shared Classic/Vintage LUFS ON/OFF control. OFF disables Match and stops loudness measurement/statistics/calculation; ON restarts measurement. The toggle is stored in sessions/presets, with ON for missing legacy fields; Gain, Blend, VU, A/B and compression audio are unaffected. CMake, Projucer, Help and plug-in metadata were 1.2.1.
- 中文：实现位于 Windows/macOS VST3/AU 共用源码；当时仅交付 Windows 测试，恢复状态与测量启动细节随后在 1.2.2 中完善。
- English: Implemented in the shared Windows/macOS VST3/AU sources; only a Windows test build was delivered then. State restoration and measurement-start details were subsequently refined in 1.2.2.

### 1.2.0 更新 / What's new in 1.2.0

**发布日期 / Release date:** 2026-08-26
**状态 / Status:** Stable（用户已在 Windows 宿主完成测试并确认 / user-tested and approved on a Windows host）
**基于 / Based on:** 1.1.0
**开发状态记录 / Development-state note:** Match Gain 最初以未升版候选状态完成，随后因用户要求可辨识版本而统一升级为 1.2.0；旧构建缓存导致的 Windows 1.1.0 文件属性问题已通过全新构建目录解决。 / Match Gain was first completed as an unversioned candidate, then promoted to 1.2.0 for clear identification. A stale Windows 1.1.0 file-resource cache was resolved with a clean build directory.

![DB-5035 1.2.0 Match Gain：播放期间完成 LUFS 测量后，顶部按钮显示建议增益 M +3.65](docs/images/db5035-match-gain-1.2.0.png)

#### 中文

- **新增自动 Match Gain：** DB-5035 会在宿主播放期间，同时测量 Dry 输入与全 Wet 压缩信号的 Integrated LUFS，并计算需要补偿的 Gain。
- **符合 BS.1770 / EBU R128：** 使用 K-weighting、400 ms 测量块、75% 重叠以及绝对/相对门限，不以 Peak、RMS 或瞬时响度代替长期响度匹配。
- **测量位置明确：** Wet 测量包含压缩、染色、瞬态穿透、Timing 内部校准和固定输出带宽，但位于用户 Gain 与 Blend 之前；因此结果不会被当前 Makeup Gain 或 Dry/Wet 混合比例重复影响。
- **简单的三态操作：** `MATCH` 表示等待播放，`M...` 表示正在累计，出现如图所示的 `M +3.65` 后，点击按钮即可把建议值写入 Gain。
- **Gain 精度提升：** Gain 的实际步进与界面显示统一提高到 `0.01 dB`，方便与其它 LUFS Match 插件精确对齐。
- **Classic 与 Vintage 共用：** Match 位于顶部命令条，不破坏 Vintage 复古面板设计，两套 UI 都能使用同一套功能。
- **兼容旧工程：** 没有新增或重排宿主自动化参数；Match 写入现有 `makeupGain`，原项目、自动化和 A/B 快照继续兼容。
- **版本同步：** CMake、Projucer、Windows 文件属性、VST3 清单与 Help 页面均显示 `Version 1.2.0`。

#### 使用方法

1. 在工程中正常播放需要匹配的片段。
2. 等待按钮由 `M...` 变成带正负号的建议值，例如 `M +3.65`。
3. 点击该按钮，建议值会写入 Gain；如需重新测量，可停止后重新播放或移动播放位置。

#### English

- **New automatic Match Gain:** During host playback, DB-5035 measures the Integrated LUFS of the Dry input and the fully processed Wet signal, then calculates the required Gain compensation.
- **BS.1770 / EBU R128 measurement:** It uses K-weighting, 400 ms blocks, 75% overlap, and absolute/relative gating instead of substituting peak, RMS, or momentary loudness.
- **Defined measurement point:** Wet measurement includes compression, colour, transient pass, internal Timing calibration, and fixed output bandwidth, but is taken before user Gain and Blend. The result is therefore not counted twice by the current makeup setting or Dry/Wet mix.
- **Simple three-state workflow:** `MATCH` waits for playback, `M...` means measurement is in progress, and a result such as `M +3.65` can be clicked to write the recommendation to Gain.
- **Higher Gain precision:** The real parameter step and UI display now use `0.01 dB`, allowing closer alignment with other LUFS matching tools.
- **Shared by Classic and Vintage:** Match lives in the top command strip, preserving the Vintage panel design while keeping the feature available in both UI modes.
- **Existing-session compatibility:** No host automation parameter was added or reordered. Match writes to the existing `makeupGain`, preserving projects, automation, and A/B snapshots.
- **Synchronized versioning:** CMake, Projucer, Windows file metadata, the VST3 manifest, and Help all report `Version 1.2.0`.

#### How to use

1. Play the section that you want to loudness-match.
2. Wait until `M...` becomes a signed recommendation such as `M +3.65`.
3. Click the button to write the recommendation to Gain. Stop/restart playback or move the playhead to begin a fresh measurement.

### 1.1.0 更新 / What's new in 1.1.0

#### 中文

- **修复 Fast Timing 大瞬态异响：** 解决部分 Vocal 大瞬态压缩瞬间出现的轻微爆裂、短促沙哑、“啪”声、高频毛刺和瞬间过载感。
- **Transient Pass 平滑：** 最大放行量由 `0.98` 调整为 `0.65`；加入约 `0.20 ms` 的平滑进入与约 `1.0 ms` 的平滑退出，避免单采样点内发生接近全量的干湿切换。
- **Release Memory 平滑：** 释放记忆改为约 `2.0 ms` 平滑进入，保留原有程序相关慢速衰减。
- **硬件校准保持不变：** 其余 Ratio、Timing、压缩曲线、Dynamic Sag、染色和过采样算法没有改动。
- **正式升级：** 恢复正式插件名称、Plugin Code 和 Bundle ID，1.1.0 会作为 1.09 的直接升级版被宿主识别；Help 同步显示 `Version 1.1.0`。

#### English

- **Fixed Fast Timing transient artefacts:** Removes occasional clicks, short rasp, HF splatter and overload-like distortion on unusually large vocal attacks.
- **Smoothed Transient Pass:** Reduced its maximum from `0.98` to `0.65`, with an approximately `0.20 ms` rise and `1.0 ms` fall to prevent near-total dry/wet switching within one sample.
- **Smoothed Release Memory:** Added an approximately `2.0 ms` entry ramp while retaining the original program-dependent slow decay.
- **Calibration retained:** Other Ratio, Timing, compression-curve, Dynamic Sag, colour and oversampling behaviour is unchanged.
- **Official upgrade identity:** The original product name, plug-in code and bundle ID are restored so 1.1.0 replaces 1.09 normally. Help reports `Version 1.1.0`.

### 1.09 更新 / What's new in 1.09

#### 中文

- **修复过采样下的 DAW Bypass 时间偏移：** 新增由宿主识别的 Bypass 参数，并让旁通信号保持与当前过采样模式完全相同的已上报延迟。用于平行处理时，按下 DAW 的 Bypass 不再因为时间位置跳变而产生梳状滤波或相位失真。
- **旁通切换不中断：** 延迟匹配的干声通道在插件正常工作时持续运行，按下 Bypass 时不会先出现一小段静音。
- **压缩状态复位：** 关闭 `COMP IN` 时会完整清除包络与 Sidechain 检测历史，重新开启后不再继承关闭前的旧压缩状态。
- **版本同步：** CMake、Projucer 和 Help 用户界面均已更新为 `Version 1.09`。

#### English

- **Fixed DAW bypass timing with oversampling:** Added a host-recognised bypass parameter and a dry path delayed by exactly the latency reported for the current oversampling mode. DAW bypass no longer jumps in time and causes comb filtering in parallel-processing workflows.
- **Seamless bypass transition:** The latency-matched dry path is kept primed during normal processing, preventing a silent gap when bypass is engaged.
- **Complete compressor-state reset:** Disabling `COMP IN` now clears envelope and sidechain detector history so stale gain reduction cannot return when compression is re-enabled.
- **Synchronized version display:** CMake, Projucer, and the Help interface report `Version 1.09`.

### 1.08 更新 / What's new in 1.08

#### 中文

- **品牌信息更新：** 插件厂商名称由 `Codex Audio` 更新为 `Qing Audio`，Help 和项目元数据同步调整。
- **动态处理器分类：** VST3 元数据现在声明 `Fx / Dynamics`，使 Cubase、Nuendo 等宿主能够把 DB-5035 归入 Dynamics，而不是 Other。

#### English

- **Brand metadata update:** The plug-in manufacturer is now `Qing Audio`, with matching Help text and project metadata.
- **Dynamics classification:** The VST3 metadata now declares `Fx / Dynamics`, allowing hosts such as Cubase and Nuendo to list DB-5035 under Dynamics instead of Other.

### 1.07 更新 / What's new in 1.07

#### 中文

- **双向 A/B 复制：** 复制按钮会根据当前槽位显示 `A>B` 或 `B>A`；既可以把 A 复制到 B，也可以把 B 复制回 A，并在复制后自动切换到目标槽位。
- **当前槽位提示：** 正在使用的 A 或 B 按钮会以琥珀色高亮和粗体文字显示，Classic 与 Vintage 两种界面都能清楚辨认当前状态。
- **Help 版本布局修正：** 版本号移到标题下方的独立区域，不再被右上角的 Close 按钮遮挡。
- **跨平台发布包：** Windows 提供 x64 VST3；macOS 提供 Apple Silicon VST3、Intel VST3 与同时兼容两种架构的 Universal 2 AU。

#### English

- **Bidirectional A/B copy:** The copy button follows the active slot and displays `A>B` or `B>A`. Either slot can be copied to the other, then the destination becomes active automatically.
- **Clear active-slot feedback:** The active A or B button uses an amber highlight and bold text in both the Classic and Vintage interfaces.
- **Help version layout fix:** The version number now has its own line below the title and can no longer be covered by the Close button.
- **Cross-platform packages:** Windows includes an x64 VST3. macOS includes native Apple Silicon and Intel VST3 builds plus a Universal 2 AU compatible with both architectures.

### 1.06 更新 / What's new in 1.06

#### 中文

- **Vintage VU 瞬态反馈：** 音频线程会保留两次 60 Hz 界面刷新之间出现的最高表值，避免短促音头被后续较安静的音频块覆盖，改善播放位置与表针反馈不一致的观感。
- **保留硬件式指针手感：** 正常播放时继续使用此前依据真实硬件对比确定的 65 ms 上升与 110 ms 回落惯性；本次没有加快或改写这组校准参数。
- **卡顿与模式切换修复：** 界面短暂阻塞后，表针会按真实经过时间追上目标；切换 IN、OUT 或 REDUCTION 时会从新模式的当前读数开始，不再继承上一模式的旧指针位置。
- **版本信息、VST3 与 Logic AU：** Help 界面现在显示插件版本号；GitHub Actions 产物已更新为 1.06，并分别构建 Apple Silicon（arm64）和 Intel（x86_64）的 VST3 与 Logic 兼容 AU。

#### English

- **Vintage VU transient feedback:** The audio thread retains the highest meter value occurring between 60 Hz UI refreshes, so short attacks are not overwritten by a quieter block before the editor reads them.
- **Hardware-style needle feel retained:** Normal playback still uses the previously hardware-referenced 65 ms attack and 110 ms return inertia; this release does not speed up or replace those calibrated values.
- **Stall and mode-switch fixes:** The needle catches up using real elapsed time after a temporary UI stall. Switching between IN, OUT, and REDUCTION starts from the current reading for the new mode instead of inheriting the previous mode's needle position.
- **Version display, VST3, and Logic AU:** Help now shows the plugin version. GitHub Actions artifacts are labeled 1.06 and build separate Apple Silicon (arm64) and Intel (x86_64) packages for both VST3 and the Logic-compatible AU format.

### 1.05 更新 / What's new in 1.05

#### 中文

- **Vintage VU 表模式记忆：** `IN`、`OUT` 与 `REDUCTION` 的最后一次选择会作为本机偏好保存；新建实例、重开编辑器或重启宿主后，都会默认恢复该选择。
- **状态恢复更可靠：** VU 表显示会在插件状态可用后自动同步。与 UI 模式相同，用户最后一次选择优先于旧 DAW 工程中残留的显示状态。
- **原生 macOS 1.05 包：** GitHub Actions 工作流继续分别构建并校验 Apple Silicon（arm64）和 Intel（x86_64）VST3，产物名称已同步为 1.05。

#### English

- **Vintage VU mode memory:** The last selected `IN`, `OUT`, or `REDUCTION` view is saved as a local preference and restored for new instances, editor reopenings, and host restarts.
- **Reliable state restoration:** The editor synchronizes the meter mode once plugin state is available. Like the UI-style preference, the user's latest choice takes precedence over stale display state stored by an older DAW project.
- **Native macOS 1.05 packages:** GitHub Actions continues to build and validate separate Apple Silicon (arm64) and Intel (x86_64) VST3 packages; the artifact names now match version 1.05.

### 1.04 更新 / What's new in 1.04

#### 中文

**1.04 汇集了 1.03 与 1.04 的改进；相较 1.02，重点如下：**

- **Classic / Vintage 双 UI：** 可在右上角一键切换；插件会在下次打开时恢复用户上次选择的界面。
- **Classic 边框修正：** 恢复面板外围应有的视觉边框，避免出现多余的黑色内圈。
- **Vintage 参数提示：** 调整 Threshold、Gain、S/C HPF 或 Blend 时，会暂时显示实时数值；松开后自动隐藏。Ratio 与 Timing 保持硬件面板上的直观刻度，不显示冗余浮层。
- **Vintage VU 表优化：** 表针改为从实时增益衰减驱动，以 60 Hz 更新并采用更灵敏、自然的响应；峰值保持读数独立保留。
- **缩放稳定性：** 修正 Vintage 顶部固定工具条与可缩放面板之间的尺寸计算，避免在不同窗口大小下被裁切，或出现大面积无效黑边。
- **保留 1.02 的兼容性措施：** Help 阅读布局、原有旋钮拖动手感和可选 Classic-only 构建方式均继续保留。

<img width="400" height="226" alt="1 03VU Meter表现 00_00_10--00_00_26" src="https://github.com/user-attachments/assets/cbb0a99d-abc6-451d-96ab-36e886081501" />


#### English

**1.04 includes the 1.03 and 1.04 refinements. Compared with 1.02, it adds:**

- **Classic / Vintage UI switching:** Use the top-right control to switch styles; the plugin restores the user's last selected UI when it reopens.
- **Classic frame correction:** Restores the intended outer panel framing and removes the unwanted black inset border.
- **Vintage parameter feedback:** Threshold, Gain, S/C HPF, and Blend show a temporary live value while being adjusted, then fade away. Ratio and Timing keep their clear hardware-panel scales without redundant overlays.
- **Vintage VU meter refinement:** The needle is driven by real-time gain reduction, refreshed at 60 Hz with a faster, more natural response. The peak-hold readout remains separate.
- **Reliable resizing:** Corrects the geometry between Vintage's fixed top command strip and its scalable panel, preventing clipping and excessive unused black space at different window sizes.
- **1.02 safeguards retained:** The readable Help layout, original knob-drag feel, and optional Classic-only build remain available.
### 1.02 更新 / What's new in 1.02

#### 中文

1.02 是一次以 UI、可用性和跨平台构建为重点的更新。

<img width="1202" height="255" alt="image" src="https://github.com/user-attachments/assets/489f6175-94c9-42a6-a7da-034fa76de2bf" />


- **Classic / Vintage 双 UI：** 右上角可一键切换两套界面；插件会记住上一次选择的 UI 模式。该本地偏好优先于 DAW 工程中旧的实例状态，方便在不同工程之间保持一致的工作方式。
- **保留原有操作手感：** Vintage UI 的视觉设计被整合，但旋钮鼠标拖动速度保持原版；`COMP IN` 在加载工程时继续尊重该工程保存的开关状态，不会被强制打开。
- **窗口与 Help 改进：** 编辑器可正常放大和缩小，并保持界面比例；Vintage UI 打开 Help 时会临时扩展为更大的阅读布局，关闭后恢复正常面板尺寸。
- **可选 Vintage UI：** 维护者可在 CMake 中使用 `-DDB5035_ENABLE_VINTAGE_UI=OFF` 构建仅含 Classic UI 的版本；此模式不会打包 Vintage UI 资源或显示切换按钮，方便在需要时快速回退到纯 Classic 界面。
- **原生 macOS VST3 构建：** 仓库提供手动触发的 **Build macOS VST3** GitHub Actions 工作流，可分别生成 Apple Silicon（arm64）与 Intel（x86_64）原生 VST3 包，并在构建时校验二进制架构。
- **贡献与资源说明：** Vintage UI 的设计和实现基础来自 GitHub 贡献者 [@tangshaozhu](https://github.com/tangshaozhu) 的 PR #3，相关提交历史已保留。Vintage UI 使用的 Open Sans 资源说明见 [`THIRD_PARTY_NOTICES.md`](source-vst3-aax-projucer-ui-fixes-20260614-194248/vst3-juce/THIRD_PARTY_NOTICES.md)。

#### English

Version 1.02 focuses on UI flexibility, usability, and cross-platform builds.

- **Classic / Vintage UI switch:** Use the top-right control to switch between the two interfaces. The plugin remembers the most recently selected UI style; this local preference intentionally takes precedence over old instance state restored by a DAW project.
- **Original interaction behavior retained:** The Vintage visual design is integrated without changing the original knob drag sensitivity. `COMP IN` continues to respect the state saved in each project and is not forced on when a project loads.
- **Resizing and Help improvements:** The editor can now grow and shrink while preserving its intended proportions. Opening Help in Vintage mode temporarily expands the editor into a readable layout and restores the normal panel size when closed.
- **Optional Vintage UI:** Maintainers can build a Classic-only fallback with `-DDB5035_ENABLE_VINTAGE_UI=OFF`. That configuration omits Vintage resources and hides the style switch.
- **Native macOS VST3 builds:** The manual **Build macOS VST3** GitHub Actions workflow creates and validates separate native Apple Silicon (arm64) and Intel (x86_64) VST3 packages.
- **Contribution and resources:** The Vintage UI design and implementation foundation comes from GitHub contributor [@tangshaozhu](https://github.com/tangshaozhu) via PR #3; the contributor history is preserved. See [`THIRD_PARTY_NOTICES.md`](source-vst3-aax-projucer-ui-fixes-20260614-194248/vst3-juce/THIRD_PARTY_NOTICES.md) for the Open Sans resource notice.

### 1.0 版本 / Version 1.0

本项目是一个建模自真实 Rupert Neve 5035 前级话放通道条的音频压缩插件。目前据我了解，市面上似乎没有任何一款音频插件是模仿或建模自这台世界顶尖的设备。

This project is an audio compressor plugin modeled after the compressor section of the real Rupert Neve 5035 Mic Pre / Channel Strip. To the best of my knowledge, there are currently no commercial audio plugins on the market that attempt to emulate or model this world-class piece of hardware.

作为一名从业 15 年的混音师，我在工作的过程中，经常依赖一款经典的 Neve 硬件产品——Rupert Neve 5035 前级话放通道条。这台设备实际上拥有 4 个模块，分别是前级、EQ、压缩和染色模块。我建模的是其中的压缩模块，5035 的压缩模块是一个二极管压缩器。

As a mixing engineer with over 15 years of experience, I have relied heavily on the Rupert Neve 5035 channel strip throughout my work. The hardware consists of four main sections: a microphone preamp, EQ, compressor, and texture/saturation stage. This project specifically models the compressor section, which is based on a diode compressor design.

<img width="4032" height="2272" alt="IMG_20260619_004150" src="https://github.com/user-attachments/assets/5ded82c9-1317-4546-a163-4df52d64fee9" />



与行业内的普遍认知不同，我们通常认为二极管压缩器（例如 33609 等）都具有非常明显的染色特征。而 5035 的二极管压缩却非常特别，它拥有极其通透的听感。如果使用得当，你可以获得一个非常自然且中频突出的人声或乐器声音。它的染色程度会随着压缩量逐渐增加，而在轻微压缩（约 3dB 以内）时，几乎不会产生明显的染色。

Unlike the common perception of diode compressors in the audio industry—such as the famous 33609, which is generally known for its strong coloration—the diode compressor inside the 5035 is quite unique. It sounds remarkably transparent and open. When used properly, it produces a natural sound with a pleasing midrange presence. Its coloration increases progressively with the amount of gain reduction, while at light compression levels (within roughly 3 dB of gain reduction), it remains almost completely transparent.

这个压缩模块非常适合处理人声、贝斯以及打击乐。在录音和混音过程中，我经常使用它的硬件版本。它的原型硬件是我混音工作中的绝对主力设备，尤其是在处理人声时，我几乎一定会使用它的压缩模块。遗憾的是，这台设备价格极其昂贵，我也只拥有一台，因此长期以来只能将它用于单声道素材的处理。

This compressor is exceptionally well suited for vocals, bass, and percussion. I use the original hardware regularly in both recording and mixing sessions. It has become one of the most important tools in my workflow, especially for vocal processing. Unfortunately, the unit is extremely expensive, and I only own a single channel, which limits its use to mono sources.

近年来，随着 AI 技术的兴起，我看到许多同行开始使用 Codex 或 AntiGravity 等工具开发自己的音频插件。这让我对此产生了浓厚兴趣。在与一些有经验的朋友交流之后，我决定使用 Codex 来协助完成这个项目。没错，这个插件完全由 ChatGPT 5.5 在 Codex 环境下完成开发。

In recent years, the rise of AI-assisted development has enabled many audio professionals to build their own plugins using tools such as Codex and AntiGravity. This inspired me to explore plugin development myself. After discussing the process with several experienced colleagues, I decided to use Codex to help create this plugin. Yes—this plugin was developed entirely with the assistance of ChatGPT 5.5 running through Codex.

我初次使用API，由于经验不足，在购买Token时浪费了一些钱。起初用Codex构建一个像模像样的压缩插件，只花了约＄4。但Vibe Coding就像吸毒，起初我只是浅尝一口。。但没想到当你的要求越来越具体、越来越高以后，需要花费的Token就会越来越多，我很后悔没有购买ChatGpt的Pro会员。。在最终完成这个插件时，我一共花费了超过＄220。。

This was my first time using APIs, and due to my lack of experience, I ended up wasting some money buying tokens. At first, building a decent compression plugin with Codex only cost around $4. But Vibe Coding is addictive—at the beginning, I only dabbled in it lightly.but....

I didn’t expect that as my requirements grew more specific and demanding, the token usage would keep skyrocketing. I really regret not subscribing to ChatGPT Pro. By the time I finally finished the plugin, I’d spent over $220 in total.

我的建模思路非常简单：首先让 Codex 根据设备原理构建一个基础版本的插件，然后使用 Plugin Doctor 分析其频率响应、谐波染色和动态特性。接着，我会将插件与硬件之间的测量结果反馈给 Codex，让它不断修正算法，使插件与硬件在 Plugin Doctor 中的测试结果越来越接近。

My modeling approach was relatively straightforward. First, I asked Codex to build an initial implementation based on the known operating principles of the hardware. Then, I analyzed the plugin using Plugin Doctor, measuring frequency response, harmonic coloration, and dynamic behavior. The resulting measurements were repeatedly compared against the hardware, and the differences were fed back into Codex so that the algorithms could be refined iteratively until the plugin's behavior closely matched the original unit.

<img width="1920" height="1032" alt="image" src="https://github.com/user-attachments/assets/34c3a219-e330-42c1-b516-4f9027375fe4" />
<img width="1004" height="785" alt="image" src="https://github.com/user-attachments/assets/7c9b9a2b-bfaa-406c-b783-16536c27e15b" />
<img width="1001" height="782" alt="image" src="https://github.com/user-attachments/assets/2157f389-ecea-40a8-8d90-4dbb22c7b720" />

用 Plugin Doctor 校准，然后让 Codex 不断修正算法的整个过程，前后差不多花了 4 天 3 夜的时间。

The entire process of calibrating the plugin with Plugin Doctor and repeatedly refining the algorithms through Codex took approximately four days and three nights from start to finish.


截至目前，我认为插件与原型硬件的频率响应已经达到了约 99% 的一致性，瞬态表现约为 95%，而染色特征则约达到 50% 的相似度。在建模过程中，我并没有采用能够完全复制硬件染色的方法（因为我的能力有限，无法实现这一点）。相反，我让 Codex 实现了一种经典二极管饱和模型，并通过代码让染色程度随着压缩量增加而逐渐增强，从而近似模拟硬件的工作方式。

At the current stage of development, I estimate that the plugin matches the original hardware's frequency response by approximately 99%, its transient behavior by roughly 95%, and its coloration characteristics by around 50%. During development, I did not have the expertise or resources necessary to perfectly reproduce the hardware's non-linear behavior. Instead, I incorporated a classic diode-style saturation model and programmed the amount of coloration to increase progressively with gain reduction, approximating the behavior of the original unit.

<img width="1240" height="960" alt="image" src="https://github.com/user-attachments/assets/50900477-9e51-48d8-816d-73b5e6755298" />



事实上，我已经在大量音频素材上使用过这个建模插件，并发现它几乎适用于所有场景，包括人声、贝斯、打击乐以及 Mix Bus 等用途。我还将插件分享给了一些同行测试，他们给予了非常积极的反馈。其中甚至有拥有原始硬件的工程师表示，他们几乎无法明显区分插件与硬件之间的声音差异。

In practice, I have used this compressor on a wide variety of audio sources and found it effective in nearly every situation, including vocals, bass, percussion, and mix bus processing. I have also shared the plugin with several professional engineers, who provided overwhelmingly positive feedback. Some of them own the original hardware and reported that they could barely distinguish the plugin from the hardware in blind listening tests.

这台压缩与经典压缩不同的是，它没有 Attack 和 Release 的旋钮，只有一个 Timing 旋钮。这些 Timing 包含 Fast、MF、Med、MS、Slow 以及一个 Auto 模式。用起来有一点像 Fairchild 670/660。不过它同时还提供了一个 Fast 按钮，当你打开它时，Attack 大约会缩短至原来的 92%，而 Release 则大约缩短至原来的 87%。

Unlike most traditional compressors, this unit does not feature separate Attack and Release controls. Instead, it uses a single Timing control, which provides several preset timing modes: Fast, MF, Med, MS, Slow, and Auto. In operation, it is somewhat reminiscent of the classic Fairchild 670/660 approach, where timing characteristics are selected rather than manually adjusted.

In addition, the compressor includes a Fast switch. When engaged, the attack time is reduced to approximately 92% of its original value, while the release time is reduced to approximately 87% of its original value, resulting in a faster and more responsive compression behavior.

<img width="1122" height="478" alt="image" src="https://github.com/user-attachments/assets/13a9f76b-50d3-40ad-8304-1cfb96fb5f09" />


我在 Help 里加入了这台设备不同 Timing 下的真实数值表，供用户自行查询。

I have included a table in the Help section containing the actual timing values of the original hardware under different Timing settings, allowing users to reference them directly.
<img width="1122" height="478" alt="image" src="https://github.com/user-attachments/assets/60428d7c-3642-4852-a66d-bd5b78a6fcd7" />

顺带一提，我最喜欢的人声压缩设置是：Ratio 3:1，Timing 设为 Fast 模式(Fast按钮关闭)。在 Help 文档中，你会发现 Fast Timing 模式下的 Attack 时间快得惊人，仅有 0.17ms。这似乎与传统人声压缩中常见的设置思路并不相同。

As a side note, my favorite vocal compression setting is a 3:1 ratio with the Timing control set to Fast mode(fast switch off). According to the timing chart included in the Help section, the Fast setting has an astonishingly fast attack time of only 0.17 ms. At first glance, this may seem quite different from the conventional compressor settings typically recommended for vocal processing.

不过在得知这些具体数值之前，我一直都是完全依靠耳朵在硬件上寻找最适合的声音，因此才最终形成了这套参数组合。对我而言，这组设置能够将人声压得非常扎实和稳定，同时依然保持自然的听感，并且不会产生那种令人不适的抽吸（pumping）效应。

Interestingly, I arrived at this setting long before I ever knew the actual timing values. My approach was simply to trust my ears and dial in what sounded best on the hardware itself. As a result, this combination became my preferred vocal setting. In my experience, it allows vocals to be compressed very firmly and consistently while still sounding natural and open, without introducing the unpleasant pumping artifacts that are often associated with aggressive compression.



我曾经使用同一段音频素材分别经过硬件和插件处理，并导出波形进行对比分析。结果显示，两者之间的差异非常微小，这一点甚至让我自己都感到惊讶。目前我对这个插件的表现非常满意。虽然我并非职业程序员（尽管过去曾经开发过商业 Kontakt 音色库），但我非常希望更多人能够尝试使用这个插件。

I have also processed identical audio material through both the hardware and the plugin, rendered the outputs, and compared the resulting waveforms. The differences turned out to be surprisingly small. I am genuinely pleased with the current results. Although I am not a professional software developer (despite having written code for commercial Kontakt libraries in the past), I would love for more people to try this plugin and share their experiences.

<img width="1249" height="297" alt="image" src="https://github.com/user-attachments/assets/b2411083-3707-4a1d-8296-b4f552c6ab1d" />


我为插件加入了许多现代商业插件常见的功能，例如 A/B 对比、过采样以及 Undo/Redo 系统。不过最近开始有越来越多用户提出新的功能需求。考虑到个人能力和时间的限制，我认为公开项目源码是一个更好的选择，让其他开发者能够基于源代码继续完善和扩展它。

The plugin already includes many features commonly found in modern commercial audio software, including A/B comparison, oversampling, and full Undo/Redo support. Recently, however, users have started requesting additional features and improvements. Given my limited development resources, I believe that open-sourcing the project is the best path forward, allowing other developers to modify, improve, and expand upon the codebase.

如果你对源代码没有兴趣，只想试用一下这个插件，那么你可以加入我的QQ群692973169。对于来自中国以外地区的朋友们，你需要留言给我并给我一份邮箱，我会抽空发邮件给你。

If you’re not interested in the source code and just want to try the plugin, you can join my QQ group: 692973169.

If you’re located outside China, please leave me a message with your email address, and I’ll send you the plugin by email when I have time.



Enjoy!

视频介绍(Vedio)：
https://www.bilibili.com/video/BV1hfJL62E7E/?spm_id_from=333.1387.homepage.video_card.click&vd_source=755a32d6ff272ad1739298868f2881c9


## 5. 历史版本下载 / Previous release downloads

[全部历史 Release / All previous releases](https://github.com/Ziqing-Gu/DB-5035-Compressor/releases)

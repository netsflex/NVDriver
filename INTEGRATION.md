# integration 测试分支

基线为 lzhoang2801/NVDriver 的 `68caf8da`。以 `git log --first-parent` 查看集成顺序。按逆序回退普通提交，回退 #8 的合并提交使用 `git revert -m 1 3f9f05e`，先撤销依赖它的 #24 适配。

| 上游 PR | 采用范围及回归重点 |
| --- | --- |
| [#16](https://github.com/lzhoang2801/NVDriver/pull/16) · 1edf00b9 | GR 子通道 0 补充 3D shader 和纹理缓存失效，计算引擎沿用子通道 1。单独的 sysmem read 不再要求 SYNC_WAIT。跨队列生产和消费、CPU 写后 GPU 读需分开验证。 |
| [#6](https://github.com/lzhoang2801/NVDriver/pull/6) · 0391b732 | 沿用上游已清理低位的控制台检测。重定位前去除标记，更新物理地址时恢复 bit 0，成功时等 NVKMS 接管，失败时恢复原布局。默认不请求 BAR1 扩容。 |
| [#8](https://github.com/lzhoang2801/NVDriver/pull/8) · fae2f593 | 选取 Metal 4、residency、MSAA、深度缓冲、渲染资源冲突跟踪、IOSurface 子区域及 AIR 图形修复。保留上游 #11、#12、#13、#17、#22 的分段提交、资源管理、计算调度、OpenCL 和 pack/unpack 路径。未移植旧 SWC 显存镜像、整套计算优化及旧缓存版本兼容代码。独立区分着色器缓存和缓冲区对齐。macOS 27 Tensor 接口仅支持主数据平面。 |
| [#24](https://github.com/lzhoang2801/NVDriver/pull/24) · 583e2c89 | 四种渲染阶段按 usage 识别采样，未知、原子、可写和未识别标志保留读写。#8 的反射仍可追加写权限。并行编码器合并时保留访问位。附件、显式 useResource 和 residency 仍可要求写。 |

#8 处理命令缓冲区内的冲突，#16 处理内核跨通道等待后的失效。两者各自保留。需在实机覆盖并行渲染、异步计算、事件分段、MSAA resolve、Chromium 双进程 IOSurface 非阻塞锁及 WindowServer 合成。离线编译无法验证 GPU 顺序。

## 后续移植

- [#19](https://github.com/lzhoang2801/NVDriver/pull/19) 基于 `8d2f6d88`。#23 已有 NVDisplayAttributes、NVDisplayHeadEngine 和 NVDisplayTopology 的 HDR 元数据、VRR 提交及 DDC/CI 事务路径。逐项验证 EDR、颜色转换、外屏亮度和旋转，保留 reconcile 与失败回退，避免覆盖新架构。
- [#25](https://github.com/lzhoang2801/NVDriver/pull/25) 基于 `14a237b1`。保留 #10 的 AppleGVA 注册，核对与 #8 共用的硬件描述和编码器，不恢复已删除的构建脚本。
- [#7](https://github.com/lzhoang2801/NVDriver/pull/7) 基于 `0e81963f`。计算、缓存和资源接口需要重新适配。单独评估 Tensor Core 数值精度，P0 和 TGP 调整保持默认关闭。

## 离线验证

按上游 CI 准备子模块、MacKernelSDK、Rust x86_64-apple-darwin、bindgen、cbindgen 和带 mako、pyyaml 的 Python 环境。在仓库根目录执行以下命令。

```sh
xcodebuild -jobs 1 -alltargets -configuration Release ARCHS=x86_64 ONLY_ACTIVE_ARCH=NO SIGNING_IDENTITY=- CODE_SIGN_IDENTITY=-
tests/check-release.sh
```

可向脚本传入另一份已构建源码根目录。Apple Silicon 执行 x86_64 测试需要 Rosetta。测试从 Metal bundle 加载实际嵌入的编译器，逐个编译 SM75、86、89、120 的十种内置着色器，并对序列化前后的机器码做字节比较。临时签名仅供构建验证，上游 NVDriverAnchor 的信任配置不涵盖这些产物。

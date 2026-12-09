# QClip

轻量级原生 Linux 剪贴板历史管理工具（灵感来自 [QcClip](https://github.com/mosheng1/QcClip)），采用 **C++17 + Qt 5 + SQLite + X11** 构建，专为 **统信 UOS 20（Debian 10 / ARM64 / glibc 2.28）** 优化。

## 特性

- **原生轻量**：直接复用系统 Qt 5，无需 Vulkan / WebView / Electron，常驻内存约 15–30 MB。
- **多类型剪贴板监听**：自动记录文本、富文本、图片（本地缩略图缓存）、文件列表、颜色值（色块预览）、链接。
- **极速检索与分类**：实时关键词搜索，支持「全部 / 文本 / 图片 / 文件 / 收藏」筛选。
- **无感快贴体验**：
  - 全局快捷键呼出（默认 `Alt+V`，可在设置中修改）
  - 支持鼠标点击、`Enter` 粘贴、`Shift+Enter` 纯文本粘贴、`1-9` / `Alt+1-9` 快速粘贴
  - 自动切回原窗口并模拟粘贴；识别终端窗口（如 `deepin-terminal`）时自动改发 `Ctrl+Shift+V`
- **置顶与收藏**：卡片悬停一键置顶、收藏、删除；置顶与收藏条目不受历史上限清理影响。
- **托盘与外观**：原生兼容 DDE 托盘、支持深浅主题切换、窗口固定、开机自启与单实例唤醒。

## 在统信 UOS 20（ARM64）上安装

1. 前往 GitHub **Actions**（或 **Releases**）下载最新构建的 `qclip_*_arm64.deb`。
2. 在终端执行安装：

```bash
sudo dpkg -i qclip_*_arm64.deb
# 若提示缺少系统依赖，执行：
sudo apt-get -f install
```

3. 启动 `qclip`（或在应用菜单搜索 **QClip**），之后即可用 `Alt+V` 随时呼出。

> **说明**：如果当前系统会话为 Wayland，全局快捷键与模拟粘贴依赖 X11 会话（可在终端运行 `echo $XDG_SESSION_TYPE` 确认）。

## 本地 / 容器构建（ARM64 + glibc 2.28）

仓库内置 GitHub Actions 流水线（[`.github/workflows/build-arm64.yml`](.github/workflows/build-arm64.yml)），在原生 ARM64 Runner 上通过 `arm64v8/debian:buster` 容器编译并自动校验产物 `GLIBC <= 2.28`。

如需在本地 Docker 中构建：

```bash
docker run --rm --platform linux/arm64 \
  -v "$(pwd):/src" -w /src \
  arm64v8/debian:buster \
  bash packaging/build-deb.sh
```

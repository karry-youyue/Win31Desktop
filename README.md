# Win31Desktop

Windows 3.1 桌面模拟器 —— Win32 + GDI 全手绘，C++17，单文件源码，单个 exe 运行，不需要任何运行库。

**主体是这份 C++ 程序**（`Win31Desktop.cpp` + `Win31Desktop.exe`）。仓库里的 `web/` 是它的**网页分支**：同一套功能用原生 JS 重写，跑在浏览器里，给没装 Windows 或临时用别人机器时开一下；功能以 C++ 主体为准，分支落后就以主体为参照补齐。网页分支只有一个入口：**karry12321.cc.cd**。

在 Windows 10/11 上还原一套 Windows 3.1 的观感与操作：程序管理器、文件管理器、控制面板、记事本、写字板、画图、计算器、任务列表、Alt+Tab 切换器、拼音输入法、屏保与壁纸、F1 帮助系统、字体管理器、插件与脚本宿主，以及 Win3.1 的组文件（.GRP）二进制读写。

## 下载

到 [Releases](../../releases/latest) 下载最新版本的 `Win31Desktop.exe`，双击即用。运行时会在 `D:\win3.1\` 下建立配置目录（`WIN.INI`、`PM\*.GRP`、`THEMES\`、`PLUGINS\` 等），删除该目录即恢复出厂状态。

## 源码

仓库里只有一个 `Win31Desktop.cpp`，约 3.2 万行，是整个程序的全部源码（unity build 展平版）。开发时按功能拆成多个分片，发布时按顺序拼成一个文件，编译行为完全一致。

编译（ mingw-w64 + WebView2 SDK 头文件）：

```bash
g++ Win31Desktop.cpp -o Win31Desktop.exe -std=c++17 -municode -mwindows \
    -fexec-charset=GBK -I <WebView2 SDK 的 include 目录> \
    -lgdi32 -luser32 -lcomdlg32 -lgdiplus -lcomctl32 -lws2_32 -lwinmm \
    -lole32 -luuid -lurlmon -lshell32 -ladvapi32 -lcrypt32
```

版本资源（图标、VERSIONINFO）由 `.rc` 在构建时编入，仓库不收录该文件；只用上面的命令编译出的 exe 功能完整，仅缺少版本信息与图标。

## 版本

| 版本 | 内容 |
|---|---|
| 3.1.0.118 | 主体版本号对齐网页分支 `web.18`：`.rc` 的 FILEVERSION 与 `hostApi.version` 统一到 3.1.0.118，重编译零警告；网页分支同批发布并把助记符与全键盘可达、GDI/USER 等价计量、系统信息硬件、媒体播放器、录音机、宏条件分支、全局状态表补齐到与主体一致 |
| 3.1.0.117 | 80 项清单第一批：图标自由拖动与网格吸附、关闭全部窗口、菜单首尾回绕、统一输入校验、任务列表增强（状态/估算内存/结束任务）、Alt+Tab 按 MRU、窗口边界校正、菜单状态统一表、Tab 顺序规整、拖放目标注册、程序项属性对话框、会话恢复、窗口操作日志 |

完整变更见 [Releases](../../releases) 页面。

## 已知限制

- 会话恢复只恢复窗口与位置，不恢复文档内容。
- 任务列表里的内存是按窗口面积估的量级，不是真实占用。
- 程序项属性里的快捷键目前只保存，未注册全局热键。
- 没有真机 Windows 3.1 可互测，`.GRP` 只在结构层面与真样本对齐。

## 许可证

未指定许可证，保留所有权利。如需引用请先联系作者。
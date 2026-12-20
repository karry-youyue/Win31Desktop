# Win31Desktop 网页版（单文件移植）

原生 Win32 版（`Win31Desktop.exe`）的网页移植：一个自包含的 `index.html`，零框架、零外部依赖、无后端，
数据全部留在访问者自己的浏览器里。线上版本：https://karry12321.cc.cd/

当前版本 `3.1.0.117-web.17`，协议版本 `2026-12-20.3`，78 个程序 / 8 个程序组。

## 结构

```
web/
  src/            源码分片
    head.html     样式（含 IE6/7/8 条件注释与降级）
    core.js       W.VERSION / W.AGREEMENT、ES3 垫片、存储与命名空间、W.state、W.res
    sched.js      空闲调度器（W.idle / throttle / debounce / cpu）
    fs.js         虚拟盘 C: 与 A:（复制 / 移动 / 查找 / 格式化 / 容量 / 属性 / 回收站配额）
    ui.js         窗口、菜单、对话框、助记符与全键盘导航、拖放、焦点陷阱
    shell.js      终端内核与 W.py
    apps1..2.js   程序管理器、桌面、任务列表、文件管理器、控制面板、回收站、事件日志、帮助
    help2.js      F1 帮助主题
    cp.js         代码页（清单第 29 项）
    apps3..4.js   终端 / PowerShell / C++ / Python / 写字板 / 画笔 / 注册表 / 游戏
    apps5..6.js   系统监视器（旧版）、录音机（旧版）、媒体播放器（旧版）、日历等
    apps7..8.js   拨号网络 / 邮件 / 新闻阅读器（清单第 44、45、46 项，本地协议模拟）
    apps9..11.js  资源编辑器 / 对话框编辑器 / DDE 会话管理器 / 软盘工具 / OLE / 办公组件
    feat17.js     系统监视器（GDI/USER 计量）、系统信息、媒体播放器、录音机、宏记录器
    boot.js       协议门 / 更新公告 / 启动流程
    tail.html     收尾
  tools/
    es3lint.py      旧浏览器兼容检查（禁止 ES5+ 语法）
    st.py           程序清单与启动冒烟测试
    web17check.py   web.17 回归（30 项断言）
  build.py        按顺序拼成单文件 index.html（--test 另出自检页）
```

## 构建

```bash
python build.py --test   # 生成 _test.html（带自检脚本）
python build.py          # 生成 index.html
```

## 约束（CI 会检查）

- **单文件自包含**：不得引用任何外部资源（脚本、样式、字体、图片、URL 字面量）。
  需要联网或依赖第三方服务的功能一律不进这个单文件。
- **不做网络共享**：不提供映射网络驱动器、共享目录、跨用户文件传输等入口（清单第 27 项规定）。
  这不妨碍普通联网功能（邮件、新闻等按本地协议模拟）。
- 代码必须是 ES3 语法（`var`、无箭头函数、无模板字符串、无 `Object.keys`），以兼容 IE6 起的旧浏览器。
- 每次更新都要升级 `W.VERSION`（重弹更新公告）与 `W.AGREEMENT`（旧同意 cookie 失效）。

## web.17 变更

- 清单第 64 项：新增统一状态表 `W.state` 与资源计量 `W.res`（跨阈值只告警一次）。
- 清单第 3 项：菜单助记符可用（`Alt+字母` 直开菜单、下拉项按字母跳转），并做冲突检测与建议字母。
- 清单第 10 项：下拉菜单方向键首尾循环、`Home/End`、`Enter`、`Esc`、`←→` 切相邻菜单；对话框 `Tab` 焦点陷阱与 `Enter/Esc`。
- 清单第 32–33 项：系统监视器改为 DOM/canvas 等价的 GDI/USER 计量 + 折线图 + 阈值可调。
- 清单第 42 项：系统信息补齐硬件探测（逻辑核、内存、GPU、UA-CH、网络、电量）。
- 清单第 60、61、62 项：媒体播放器真解码播放、录音机波形与 WAV 导出、宏记录器可编辑与条件分支。

工作流：`.github/workflows/web-ci.yml`（push 到 main 时构建 + 兼容检查 + 自包含检查 + 无共享护栏 + 产物核对）。

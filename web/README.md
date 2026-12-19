# Win31Desktop 网页版（单文件移植）

原生 Win32 版（`Win31Desktop.exe`）的网页移植：一个自包含的 `index.html`，零框架、零外部依赖、无后端，
数据全部留在访问者自己的浏览器里。线上版本：https://karry12321.cc.cd/

## 结构

```
web/
  src/            源码分片
    head.html     样式（含 IE6/7/8 条件注释与降级）
    core.js       W.VERSION / W.AGREEMENT、ES3 垫片、存储与命名空间
    fs.js         虚拟盘 C: 与 A:（复制 / 移动 / 查找 / 格式化 / 容量）
    ui.js         窗口、菜单、对话框、键盘（F1/F6/Alt+Tab/Alt+F4/粘滞键）
    shell.js      程序管理器、桌面、任务列表、终端内核
    apps1..7.js   文件管理器、记事本、C++、Python、终端、游戏等
    cp.js         代码页（清单第 29 项）
    apps8.js      拨号网络 / 邮件 / 新闻阅读器（清单第 44、45、46 项，本地协议模拟）
    apps9.js      资源编辑器 / 对话框编辑器 / DDE 会话管理器（清单第 49、50、53 项）
    help2.js      F1 帮助主题
    boot.js       协议门 / 更新公告 / 启动流程
    tail.html     收尾
  tools/es3lint.py  旧浏览器兼容检查（禁止 ES5+ 语法）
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
- 代码必须是 ES3 语法（`var`、无箭头函数、无模板字符串、无 `Object.keys`），以兼容 IE6 起的旧浏览器。
- 每次更新都要升级 `W.VERSION`（重弹更新公告）与 `W.AGREEMENT`（旧同意 cookie 失效）。

工作流：`.github/workflows/web-ci.yml`（push 到 main 时构建 + 兼容检查 + 自包含检查 + 无共享护栏 + 产物核对）。

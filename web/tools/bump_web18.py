# -*- coding: utf-8 -*-
"""web.18：与原生 3.1.0.118 同批对齐（版本对照 + 宣传片批次说明）"""
import io, os

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
core = os.path.join(ROOT, "src", "core.js")
boot = os.path.join(ROOT, "src", "boot.js")

s = io.open(core, encoding="utf-8").read()
s = s.replace("W.VERSION      = '3.1.0.117-web.17'", "W.VERSION      = '3.1.0.118-web.18'")
s = s.replace("W.AGREEMENT    = '2026-12-20.3'", "W.AGREEMENT    = '2026-12-20.4'")
io.open(core, "w", encoding="utf-8", newline="\n").write(s)

b = io.open(boot, encoding="utf-8").read()
entry = """  '3.1.0.118-web.18': {
    date: '2026-12-20',
    items: [
      '版本号跟原生对齐（3.1.0.118）：原生 Win31Desktop.exe 先升到 3.1.0.118 并重新编译（零警告），网页版这一版也改成同一批号，避免两边版本号各说各话。',
      '系统信息新增「原生版对照」一行：直接告诉你这一版网页对应的 exe 是 3.1.0.118，功能以原生为准。',
      '本批同步发布新版宣传片（10 分钟、1080p）：覆盖网页版从桌面外壳到各大附件的主要功能，随 GitHub Release 一起挂出。',
      '协议升级到 2026-12-20.4：需要重新勾选用户协议与隐私政策，旧同意 cookie 与公告 cookie 同时失效。'
    ]
  },
"""
b = b.replace("W.CHANGELOG = {\n", "W.CHANGELOG = {\n" + entry, 1)
io.open(boot, "w", encoding="utf-8", newline="\n").write(b)
print("bump ok")

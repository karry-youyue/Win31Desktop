# -*- coding: utf-8 -*-
"""把 src/*.js 拼成单文件 index.html（浏览器一次请求拿全，也方便旧浏览器）"""
import io, os, sys

ROOT = os.path.dirname(os.path.abspath(__file__))
PARTS = [
    ("src/head.html", False),
    ("src/core.js", True),
    ("src/sched.js", True),
    ("src/fs.js", True),
    ("src/ui.js", True),
    ("src/shell.js", True),
    ("src/apps1.js", True),
    ("src/apps2.js", True),
    ("src/help2.js", True),
    ("src/cp.js", True),
    ("src/apps3.js", True),
    ("src/apps4.js", True),
    ("src/apps5.js", True),
    ("src/apps6.js", True),
    ("src/apps7.js", True),
    ("src/apps8.js", True),
    ("src/apps9.js", True),
    ("src/apps10.js", True),
    ("src/apps11.js", True),
    ("src/feat17.js", True),
    ("src/boot.js", True),
    ("src/tail.html", False),
]

def read(p):
    with io.open(os.path.join(ROOT, p), "r", encoding="utf-8") as f:
        return f.read()

out = []
for path, is_js in PARTS:
    text = read(path)
    if is_js:
        out.append("\n/* ===== %s ===== */\n" % os.path.basename(path))
        out.append(text)
        out.append("\n")
    else:
        out.append(text)

html = "".join(out)
dst = os.path.join(ROOT, "index.html")
with io.open(dst, "w", encoding="utf-8", newline="\n") as f:
    f.write(html)

print("OK %s  %d bytes" % (dst, len(html.encode("utf-8"))))

# 测试版：跳过协议门，便于截图核对桌面（不参与部署）
if "--test" in sys.argv:
    inject = '<script type="text/javascript">window.__SKIP_GATE=1;</script>\n<script type="text/javascript">\n' \
             'window.__SCN=function(){\n' \
             '  var h=String(location.hash||"").replace("#","");\n' \
             '  if(h==="multi"){\n' \
             '    var a=W.launch("notepad"); a.el.style.left="20px"; a.el.style.top="60px";\n' \
             '    var b=W.launch("calc"); b.el.style.left="560px"; b.el.style.top="60px";\n' \
             '    var c=W.launch("clock"); c.el.style.left="800px"; c.el.style.top="60px";\n' \
             '    var d=W.launch("mines"); d.el.style.left="20px"; d.el.style.top="440px";\n' \
             '    var e=W.launch("files"); e.el.style.left="560px"; e.el.style.top="360px";\n' \
             '    var f=W.launch("tasklist"); f.el.style.left="1000px"; f.el.style.top="560px";\n' \
             '  }\n' \
             '  if(h==="prog"){ W.launch("progman"); W.openGroup("开发工具",{x:180,y:120}); W.openGroup("系统工具",{x:300,y:280}); }\n' \
             '  if(h==="dev"){\n' \
             '    var a=W.launch("terminal"); a.el.style.left="10px"; a.el.style.top="40px";\n' \
             '    var b=W.launch("pyedit"); b.el.style.left="480px"; b.el.style.top="40px";\n' \
             '    var c=W.launch("cppedit"); c.el.style.left="60px"; c.el.style.top="360px";\n' \
             '  }\n' \
             '  if(h==="tools"){\n' \
             '    var a=W.launch("regedit"); a.el.style.left="10px"; a.el.style.top="40px";\n' \
             '    var b=W.launch("sysmon"); b.el.style.left="500px"; b.el.style.top="40px";\n' \
             '    var c=W.launch("hexedit"); c.el.style.left="40px"; c.el.style.top="380px";\n' \
             '  }\n' \
             '  if(h==="fun"){\n' \
             '    var a=W.launch("solitaire"); a.el.style.left="10px"; a.el.style.top="40px";\n' \
             '    var b=W.launch("paint"); b.el.style.left="520px"; b.el.style.top="40px";\n' \
             '  }\n' \
             '  if(h==="one"){ W.launch("notepad"); }\n' \
             '  if(h.charAt(0)==="g" && h.length>1 && h!=="gate" && h!=="g" ){\n' \
             '    var sets={g1:["write","charmap","calendar","cardfile"],g2:["ie","chat","mplayer","sndrec"],g3:["tetris","snake","reversi","hexedit"],g4:["mycomp","sysinfo","winver","fontview"],g5:["download","ime","printman","fontedit"],g6:["soundscheme","defrag","scandisk","drwatson"],g7:["fontinstall","pluginmgr","scriptplay","pifedit"],g8:["packager","sysconfig","printwiz","volctrl"],g9:["midimap","cdplayer","spy","winspy"],g10:["gamestats","tasklist","trash","log"]};\n' \
             '    var arr=sets[h]||[];\n' \
             '    for(var gi=0;gi<arr.length;gi++){ try{ var gw=W.launch(arr[gi]); if(gw&&gw.el){ gw.el.style.left=(gi%2?650:8)+"px"; gw.el.style.top=(gi>1?450:24)+"px"; gw.el.style.width="620px"; gw.el.style.height="410px"; } }catch(ge){ document.title="ERRSET "+arr[gi]+" "+ge.message; } }\n' \
             '  }\n' \
             '  if(h==="help"){ W.launch("help",{topic:"progman"}); }\n' \
             '  if(h==="helpdev"){ var hw=W.launch("help",{topic:"terminal"}); hw.el.style.width="760px"; hw.el.style.height="560px"; hw.el.style.left="40px"; hw.el.style.top="40px"; }\n' \
             '  if(h==="chg"){ W.showChangelog(true); }\n' \
             '  if(h==="dlog"){ W.launch("trash"); W.launch("log"); W.launch("about"); }\n' \
             '};\n' \
             'window.addEventListener("load",function(){ setTimeout(function(){ try{ window.__SCN(); }catch(e){ document.title="ERR "+e.message; } },400); });\n' \
             '</script>\n'
    # 注意：源码里也有 '</body>'（卡片盒导出 HTML 的字符串），必须插在真正的文档结尾，
    # 用 rfind 而不是第一个匹配，否则脚本会被塞进 JS 字符串里，整页语法错误。
    def before_body(doc, chunk):
        i = doc.rfind('</body>')
        if i < 0:
            return doc + chunk
        return doc[:i] + chunk + doc[i:]

    t = before_body(html, inject)
    try:
        st = read("src/selftest.js")
        t = before_body(t, '<script type="text/javascript">\n' + st + '\n</script>\n')
    except IOError:
        pass
    dst2 = os.path.join(ROOT, "_test.html")
    with io.open(dst2, "w", encoding="utf-8", newline="\n") as f:
        f.write(t)
    print("TEST OK %s" % dst2)
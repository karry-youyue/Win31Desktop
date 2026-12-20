# -*- coding: utf-8 -*-
"""web.16 回归：程序管理器的图标与双击启动"""
import os, subprocess, sys, time, tempfile, random, json
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools"))
import cdp

PORT = 9200 + random.randint(100, 400)
EXE = r"C:\Program Files\Google\Chrome\Application\chrome.exe"
prof = os.path.join(tempfile.gettempdir(), "w16_%d" % random.randint(1000, 9999))
p = subprocess.Popen([EXE, "--headless=new", "--remote-debugging-port=%d" % PORT, "--disable-gpu",
                      "--window-size=1280,860", "--user-data-dir=" + prof, "about:blank"])
time.sleep(1.6)
cdp.PORT = PORT
c, t = cdp.connect("about:blank")
c.call("Page.enable")
c.call("Page.addScriptToEvaluateOnNewDocument", source="window.__SKIP_GATE=1;")
c.call("Page.navigate", url="file:///" + os.path.join(ROOT, "_test.html").replace("\\", "/"))
for _ in range(80):
    time.sleep(0.35)
    try:
        if c.js("typeof W==='object' && !!W.pm"): break
    except Exception:
        pass

FAIL = []
def ok(name, cond, extra=""):
    print(("PASS " if cond else "FAIL ") + name + (("  " + str(extra)) if extra else ""))
    if not cond: FAIL.append(name)

def dbl(x, y):
    for cc in (1, 2):
        for typ in ("mousePressed", "mouseReleased"):
            c.call("Input.dispatchMouseEvent", type=typ, x=x, y=y, button="left", clickCount=cc,
                   buttons=1 if typ == "mousePressed" else 0)
        time.sleep(0.06)

def one(x, y):
    for typ in ("mousePressed", "mouseReleased"):
        c.call("Input.dispatchMouseEvent", type=typ, x=x, y=y, button="left", clickCount=1,
               buttons=1 if typ == "mousePressed" else 0)
    time.sleep(0.15)

def rc(expr):
    return c.js("(function(){var e=%s;if(!e)return null;var r=e.getBoundingClientRect();return [Math.round(r.left+r.width/2),Math.round(r.top+r.height/2)];})()" % expr)

def wins():
    return c.js("JSON.stringify(W.wins.map(function(w){return w.app+':'+w.title}))")

# 1) 桌面双击程序管理器
pt = rc("(function(){var ns=document.querySelectorAll('#desk .dicon');for(var i=0;i<ns.length;i++){if(ns[i].innerText.indexOf('程序管理器')>=0)return ns[i];}return null;})()")
dbl(pt[0], pt[1]); time.sleep(1.0)
ok("PROGMAN_OPEN", "progman" in c.js("JSON.stringify(W.wins.map(function(w){return w.app}))"))

# 2) 组图标有各自的图形
glyphs = c.js("""(function(){var w=W.wins.filter(function(x){return x.app==='progman'})[0];var ns=w.el.querySelectorAll('.dicon');
 var out=[];for(var i=0;i<ns.length;i++){var b=ns[i].querySelector('.box');out.push((b?b.innerText:'')+':'+(ns[i].querySelector('.lbl')||{}).innerText);}return out.join('|')})()""")
ok("GROUP_ICONS", c.js("(function(){var w=W.wins.filter(function(x){return x.app==='progman'})[0];return w.el.querySelectorAll('.dicon').length})()") >= 8, glyphs)
ok("GROUP_ICON_DISTINCT", "组:主群组" in glyphs and "写:附件" in glyphs and "牌:游戏" in glyphs, glyphs)

# 3) 双击组图标 → 组窗口
pt = rc("W.wins.filter(function(x){return x.app==='progman'})[0].el.querySelectorAll('.dicon')[1]")
dbl(pt[0], pt[1]); time.sleep(1.0)
ok("GROUP_WIN_OPEN", "group:" in c.js("JSON.stringify(W.wins.map(function(w){return w.app+':'+w.title}))"), c.js("JSON.stringify(W.wins.map(function(w){return w.app+':'+w.title}))")[:120])

# 4) 单击不重建 DOM（双击能生效的前提）
same = c.js("""(function(){var w=W.wins.filter(function(x){return x.app==='group'})[0];var d=w.el.querySelectorAll('.dicon')[0];
 window.__d=d; d.setAttribute('data-mark','1'); return 1})()""")
pt = rc("window.__d")
one(pt[0], pt[1])
ok("NO_REBUILD_ON_CLICK", c.js("!!(window.__d && window.__d.parentNode && window.__d.getAttribute('data-mark')==='1')"),
   "element kept" if c.js("!!(window.__d && window.__d.parentNode)") else "element replaced")

# 5) 双击程序项 → 真的启动（关键字：时钟）
before = c.js("W.wins.length")
pt = rc("window.__d")
dbl(pt[0], pt[1]); time.sleep(1.2)
after = c.js("W.wins.length")
kind = c.js("JSON.stringify(W.wins.map(function(w){return w.app}))")
ok("ITEM_LAUNCH", after > before, "%d -> %d %s" % (before, after, kind[:120]))

# 6) 拖动仍然写回坐标
moved = c.js("""(function(){var w=W.wins.filter(function(x){return x.app==='group'})[0];var d=w.el.querySelectorAll('.dicon')[2];window.__d2=d;return 1})()""")
pt = rc("window.__d2")
c.call("Input.dispatchMouseEvent", type="mousePressed", x=pt[0], y=pt[1], button="left", clickCount=1, buttons=1)
for k in range(1, 6):
    c.call("Input.dispatchMouseEvent", type="mouseMoved", x=pt[0] + k * 20, y=pt[1] + k * 14, button="left", buttons=1)
    time.sleep(0.04)
c.call("Input.dispatchMouseEvent", type="mouseReleased", x=pt[0] + 100, y=pt[1] + 70, button="left", clickCount=1, buttons=0)
time.sleep(0.6)
ok("DRAG_PERSISTS", c.js("(function(){var g=W.pm.find('附件');var it=g.items[2];return it.x!=null&&it.y!=null&&(it.x>150||it.y>60)})()"),
   c.js("(function(){var g=W.pm.find('附件');var it=g.items[2];return it.name+'@'+it.x+','+it.y})()"))

# 7) 超界坐标被夹回
c.js("(function(){var g=W.pm.groups();for(var i=0;i<g.length;i++)if(g[i].name==='附件'){g[i].items[3].x=9999;g[i].items[3].y=9999;}W.pm.save(g);return 1})()")
c.js("(function(){W.wins.filter(function(x){return x.app==='group'})[0].data.render();return 1})()")
time.sleep(0.4)
ok("CLAMP_OUT_OF_BOUNDS", c.js("(function(){var g=W.pm.find('附件');return g.items[3].x<600&&g.items[3].y<400})()"),
   c.js("(function(){var g=W.pm.find('附件');return g.items[3].x+','+g.items[3].y})()"))

# 8) 组被删掉后打开不空白
c.js("(function(){W.pm.addGroup('临时组');W.openGroup('临时组');return 1})()")
time.sleep(0.5)
c.js("(function(){W.pm.delGroup('临时组');var w=W.wins.filter(function(x){return x.title==='临时组'})[0];w.data.render();return 1})()")
txt = c.js("(function(){var w=W.wins.filter(function(x){return x.title==='临时组'})[0];return w.body.innerText})()")
ok("MISSING_GROUP_HINT", "不存在" in (txt or ""), (txt or "")[:60])

print("RESULT", "PASS" if not FAIL else ("FAIL " + ",".join(FAIL)))
c.close(); p.terminate()
sys.exit(0 if not FAIL else 1)

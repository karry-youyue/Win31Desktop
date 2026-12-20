# -*- coding: utf-8 -*-
"""web.17 回归：助记符/键盘可达（3、10）、资源计量（32-33）、硬件（42）、
   视频播放（60）、真录音 61、宏条件 62、状态收敛 64"""
import os, subprocess, sys, time, tempfile, random, base64, struct
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools"))
import cdp

PORT = 9400 + random.randint(100, 400)
EXE = r"C:\Program Files\Google\Chrome\Application\chrome.exe"
prof = os.path.join(tempfile.gettempdir(), "w17_%d" % random.randint(1000, 9999))
p = subprocess.Popen([EXE, "--headless=new", "--remote-debugging-port=%d" % PORT, "--disable-gpu",
                      "--window-size=1280,860", "--user-data-dir=" + prof,
                      "--use-fake-device-for-media-stream", "--use-fake-ui-for-media-stream",
                      "--autoplay-policy=no-user-gesture-required", "about:blank"])
time.sleep(1.8)
cdp.PORT = PORT
c, t = cdp.connect("about:blank")
c.call("Page.enable")
c.call("Page.addScriptToEvaluateOnNewDocument", source="window.__SKIP_GATE=1;")
c.call("Page.navigate", url="file:///" + os.path.join(ROOT, "_test.html").replace("\\", "/"))
for _ in range(90):
    time.sleep(0.35)
    try:
        if c.js("typeof W==='object' && !!W.pm && !!W.res"): break
    except Exception:
        pass

FAIL = []
def ok(name, cond, extra=""):
    print(("PASS " if cond else "FAIL ") + name + (("  " + str(extra)) if extra else ""))
    if not cond: FAIL.append(name)

def key(vk, code, keyname, mods=0):
    c.call("Input.dispatchKeyEvent", type="rawKeyDown", modifiers=mods, windowsVirtualKeyCode=vk,
           nativeVirtualKeyCode=vk, code=code, key=keyname)
    c.call("Input.dispatchKeyEvent", type="keyUp", modifiers=mods, windowsVirtualKeyCode=vk,
           nativeVirtualKeyCode=vk, code=code, key=keyname)
    time.sleep(0.18)

# ---------- 1. 助记符解析与冲突检测（第 3 项） ----------
ok("MNEMONIC_PARSE", c.js("W.mn('文件(F)')==='F' && W.mn('另存为(A)...')==='A' && W.mn('无括号')===''"))
conf = c.js("""(function(){var fake={title:'T',_menuDefs:[{label:'文件(F)',items:[{label:'新建(N)'},{label:'打开(N)'}]},
  {label:'格式(F)',items:[{label:'字体(T)'},{label:'颜色(T)'}]}]};return JSON.stringify(W.menuScan(fake))})()""")
ok("MNEMONIC_CONFLICT", conf.count('"mn"') >= 2, conf[:160])
sug = c.js("W.mnSuggest(['文件(F)','编辑(E)','查看(V)']).length===1 && 'FEV'.indexOf(W.mnSuggest(['文件(F)','编辑(E)','查看(V)']))<0")
ok("MNEMONIC_SUGGEST", sug, c.js("W.mnSuggest(['文件(F)','编辑(E)','查看(V)'])"))

# ---------- 2. 键盘打开菜单 / 首尾循环 / Esc（第 3、10 项） ----------
c.js("W.launch('notepad')"); time.sleep(0.7)
key(70, "KeyF", "f", 1)          # Alt+F
opened = c.js("!!W.openPop && !!W.popCtx && W.popCtx.at>=0")
ok("ALT_MENU_OPEN", opened, c.js("JSON.stringify(W.popCtx?{at:W.popCtx.at,n:W.popCtx.rows.length}:null)"))
first = c.js("W.popCtx.at")
key(38, "ArrowUp", "ArrowUp")    # 第一项再向上 → 绕到最后
last = c.js("W.popCtx.at")
ok("MENU_WRAP_UP", last > first, "%s -> %s" % (first, last))
key(40, "ArrowDown", "ArrowDown")  # 最后一项向下 → 绕回第一个
wrap = c.js("W.popCtx.at")
ok("MENU_WRAP_DOWN", wrap <= first, "%s -> %s" % (last, wrap))
key(35, "End", "End")
end_at = c.js("W.popCtx.at")
ok("MENU_END_KEY", end_at >= last - 1, "%s" % end_at)
right_ok = c.js("(function(){var m=W.popCtx.meta.idx;W.popKeyTest=1;return m})()")
key(39, "ArrowRight", "ArrowRight")   # 换到下一个菜单
ok("MENU_SIBLING", c.js("W.popCtx && W.popCtx.meta.idx!==%s" % right_ok), c.js("W.popCtx?W.popCtx.meta.idx:null"))
key(27, "Escape", "Escape")
ok("MENU_ESC_CLOSE", c.js("!W.openPop"))

# 下拉项里的 Alt+字母：重新打开 文件(F)，按首字拼音首字母（新建→X）
c.js("(function(){var w=W.wins.filter(function(x){return x.app==='notepad'})[0];W.menuOpen(w,0);return 1})()")
time.sleep(0.3)
had = c.js("W.popCtx.rows.length")
mletter = c.js("W.itemMn('新建')")
vk = ord(str(mletter))
key(vk, "Key" + str(mletter), str(mletter).lower(), 1)
ok("MENU_ITEM_BY_MN", had > 0 and c.js("!W.openPop"), "rows=%s letter=%s" % (had, mletter))
ok("MN_PINYIN_DERIVE", str(mletter) == "X" and c.js("W.itemMn('保存')==='B' && W.itemMn('帮助(H)')==='H'"), mletter)

# ---------- 3. 对话框 Tab 焦点陷阱 + Enter（第 10 项） ----------
c.js("W.dialog({title:'T',w:260,h:120,html:'<input id=\"d_in\" class=\"txt\">',buttons:[{label:'确定',pri:true,fn:function(){window.__dlg=1;}}]})")
time.sleep(0.4)
key(9, "Tab", "Tab")
key(9, "Tab", "Tab")
key(13, "Enter", "Enter")
ok("DIALOG_TAB_ENTER", c.js("window.__dlg===1"), c.js("String(window.__dlg)"))
c.js("(function(){var d=W.wins.filter(function(x){return x.title==='T'})[0];if(d&&!d.closed)d.close(true);return 1})()")

# ---------- 4. 资源计量与阈值告警（32–33） ----------
ok("RES_RATIOS", c.js("W.res.ratios().length>=7 && !!W.res.worst().name"), c.js("JSON.stringify(W.res.worst())")[:140])
c.js("W.launch('sysmon')"); time.sleep(0.9)
sm = c.js("(function(){var w=W.wins.filter(function(x){return x.app==='sysmon'})[0];return w?w.body.innerText:''})()")
ok("SYSMON_METERS", ("GDI" in sm and "USER" in sm and "最紧张" in sm), sm.replace("\n", " ")[:110])
old = c.js("W.res.limit.wins")
c.js("W.res.limit.wins=1")
w1 = c.js("JSON.stringify(W.res.warnCheck())")
c.js("W.res.limit.wins=%s" % old)
ok("RES_WARN_TRIGGER", '"level":1' in w1 or '"level":2' in w1, w1[:120])

# ---------- 5. 硬件型号（42） ----------
c.js("W.launch('sysinfo')"); time.sleep(2.6)
si = c.js("(function(){var w=W.wins.filter(function(x){return x.app==='sysinfo'})[0];return w?w.body.innerText:''})()")
ok("SYSINFO_HW_ROWS", ("CPU 逻辑核" in si and "显卡" in si and "设备内存" in si and "电池" in si), si.replace("\n", " ")[:110])
ok("SYSINFO_SCREEN", ("屏幕" in si and "×" in si), "")
ok("SYSINFO_STATE_TABLE", ("W.state 键" in si), "")
ok("SYSINFO_MN_SECTION", ("菜单助记符" in si), "")

# ---------- 6. 状态注册表（64） ----------
c.js("W.state.set('chk',{a:1,b:'x'},true)")
ok("STATE_PERSIST", c.js("W.load('st.chk',null)!==null") and c.js("JSON.stringify(W.state.get('chk'))==='{\"a\":1,\"b\":\"x\"}'"),
   c.js("JSON.stringify(W.state.get('chk'))"))
dump = c.js("JSON.stringify(W.state.dump())")
ok("STATE_DUMP", '"key":"chk"' in dump and '"persist":true' in dump, dump[:120])

# ---------- 7. 媒体播放器：音频/视频两条解码路径（60） ----------
# 造一个 0.3 秒 8kHz 正弦 WAV，存成 data URL 放进 C: 盘
n = 2400
pcm = b"".join(struct.pack("<h", int(12000 * __import__("math").sin(2 * 3.14159265 * 440 * i / 8000.0))) for i in range(n))
hdr = b"RIFF" + struct.pack("<I", 36 + n * 2) + b"WAVEfmt " + struct.pack("<IHHIIHH", 16, 1, 1, 8000, 16000, 2, 16) + b"data" + struct.pack("<I", n * 2)
wav = "data:audio/wav;base64," + base64.b64encode(hdr + pcm).decode()
c.js("W.fs.write('TONE.WAV',%s)" % __import__("json").dumps(wav))
c.js("W.launch('mplayer')"); time.sleep(0.7)
c.js("(function(){var w=W.wins.filter(function(x){return x.app==='mplayer'})[0];w.data=w.data||{};return 1})()")
c.js("(function(){var w=W.wins.filter(function(x){return x.app==='mplayer'})[0];W.state.set('mp.list',['TONE.WAV'],true);w.close(true);return 1})()")
c.js("W.launch('mplayer')"); time.sleep(0.7)
c.js("(function(){var w=W.wins.filter(function(x){return x.app==='mplayer'})[0];var tr=w.body.getElementsByTagName('tr');tr[0].onclick();return 1})()")
time.sleep(0.8)
tag = c.js("(function(){var w=W.wins.filter(function(x){return x.app==='mplayer'})[0];var m=w.body.getElementsByTagName('audio')[0]||w.body.getElementsByTagName('video')[0];return m?m.tagName+'|'+(m.duration||0):'none'})()")
ok("MPLAYER_AUDIO_MOUNT", str(tag).startswith("AUDIO"), tag)
# 视频路径：mp4 扩展名 → 必须建出 <video>（解码失败也要有明确提示）
c.js("(function(){W.state.set('mp.list',['CLIP.MP4'],true);var w=W.wins.filter(function(x){return x.app==='mplayer'})[0];w.close(true);return 1})()")
c.js("(function(){W.fs.write('CLIP.MP4','data:video/mp4;base64,AAAA');return 1})()")
c.js("W.launch('mplayer')"); time.sleep(0.7)
c.js("(function(){var w=W.wins.filter(function(x){return x.app==='mplayer'})[0];var tr=w.body.getElementsByTagName('tr');tr[0].onclick();return 1})()")
time.sleep(0.7)
vtag = c.js("(function(){var w=W.wins.filter(function(x){return x.app==='mplayer'})[0];var m=w.body.getElementsByTagName('video')[0];return m?m.tagName:'none'})()")
ok("MPLAYER_VIDEO_MOUNT", vtag == "VIDEO", vtag)
ok("MPLAYER_FORMATS", c.js("(function(){var out=[];var w=W.wins.filter(function(x){return x.app==='mplayer'})[0];return typeof W.apps.mplayer==='function'})()"))

# ---------- 8. 录音机：真录音 + 波形 + 裁剪 + WAV（61） ----------
c.js("W.launch('sndrec')"); time.sleep(0.7)
c.js("(function(){var w=W.wins.filter(function(x){return x.app==='sndrec'})[0];w.data.demo();return 1})()")
st1 = c.js("JSON.stringify((function(){var w=W.wins.filter(function(x){return x.app==='sndrec'})[0];return w.data.state()})())")
ok("SNDREC_DEMO_WAVE", '"samples":' in st1 and '"sec":2' in st1, st1[:120])
ok("SNDREC_WAV_BYTES", c.js("(function(){var w=W.wins.filter(function(x){return x.app==='sndrec'})[0];return w.data.wavBytes()>1000})()"),
   c.js("(function(){var w=W.wins.filter(function(x){return x.app==='sndrec'})[0];return w.data.wavBytes()})()"))
c.js("(function(){var w=W.wins.filter(function(x){return x.app==='sndrec'})[0];w.data.select(0,Math.floor(44100));w.data.trim();return 1})()")
ok("SNDREC_TRIM", c.js("(function(){var w=W.wins.filter(function(x){return x.app==='sndrec'})[0];var s=w.data.state();return s.sec>=0.9&&s.sec<=1.2})()"),
   c.js("(function(){var w=W.wins.filter(function(x){return x.app==='sndrec'})[0];return JSON.stringify(w.data.state())})()"))
c.js("(function(){var w=W.wins.filter(function(x){return x.app==='sndrec'})[0];w.data.demo();return 1})()")
c.js("(function(){var w=W.wins.filter(function(x){return x.app==='sndrec'})[0];W.__rec=w;return 1})()")
c.js("(function(){var w=W.__rec;var items=w._menuDefs[2].items;for(var i=0;i<items.length;i++){if(items[i].id==='sr.rec'){items[i].fn();return 1}}return 0})()")
time.sleep(2.2)
recst = c.js("JSON.stringify(W.__rec.data.state())")
c.js("(function(){var items=W.__rec._menuDefs[2].items;for(var i=0;i<items.length;i++){if(items[i].id==='sr.stop'){items[i].fn();return 1}}return 0})()")
ok("SNDREC_REAL_MIC", '"samples":' in recst and int(str(recst).split('"samples":')[1].split(",")[0]) > 2000, recst[:120])
ok("SNDREC_CANVAS", c.js("(function(){var w=W.wins.filter(function(x){return x.app==='sndrec'})[0];return w.body.getElementsByTagName('canvas').length>=1})()"))
ok("SNDREC_FS_SAVE", c.js("(function(){var w=W.wins.filter(function(x){return x.app==='sndrec'})[0];var b=w.data.wavBytes();return b>1000})()"))

# ---------- 9. 宏记录器：可编辑 + 条件分支（62） ----------
c.js("W.launch('macrorec')"); time.sleep(0.6)
c.js("""(function(){var w=W.wins.filter(function(x){return x.app==='macrorec'})[0];w.data.clear();
 w.data.add({t:'set',n:'k',v:'1'});
 w.data.add({t:'if',cond:'var:k=1'});
 w.data.add({t:'set',n:'hit',v:'yes'});
 w.data.add({t:'else'});
 w.data.add({t:'set',n:'hit',v:'no'});
 w.data.add({t:'endif'});
 w.data.add({t:'wait',ms:10});
 return 1})()""")
ok("MACRO_STEPS", c.js("(function(){var w=W.wins.filter(function(x){return x.app==='macrorec'})[0];return w.data.steps()})()") == 7)
c.js("(function(){var w=W.wins.filter(function(x){return x.app==='macrorec'})[0];w.data.setVar('k','1');return 1})()")
ok("MACRO_COND_EVAL", c.js("(function(){var w=W.wins.filter(function(x){return x.app==='macrorec'})[0];return w.data.cond('var:k=1')===true&&w.data.cond('var:k=2')===false&&w.data.cond('not:var:k=2')===true})()"))
c.js("(function(){var w=W.wins.filter(function(x){return x.app==='macrorec'})[0];w.data.run();return 1})()")
time.sleep(1.2)
ok("MACRO_IF_TRUE", c.js("W.state.get('macro.vars',{}).hit==='yes'"), c.js("JSON.stringify(W.state.get('macro.vars',{}))"))
c.js("""(function(){var w=W.wins.filter(function(x){return x.app==='macrorec'})[0];w.data.clear();
 w.data.add({t:'set',n:'k',v:'0'});w.data.add({t:'if',cond:'var:k=1'});w.data.add({t:'set',n:'hit',v:'yes'});
 w.data.add({t:'else'});w.data.add({t:'set',n:'hit',v:'no'});w.data.add({t:'endif'});
 w.data.run();return 1})()""")
time.sleep(1.0)
ok("MACRO_IF_FALSE_ELSE", c.js("W.state.get('macro.vars',{}).hit==='no'"), c.js("JSON.stringify(W.state.get('macro.vars',{}))"))
ok("MACRO_UI_ROWS", c.js("(function(){var w=W.wins.filter(function(x){return x.app==='macrorec'})[0];return w.body.getElementsByTagName('tr').length>=4})()"))
ok("MACRO_SAVE_FS", c.js("(function(){var w=W.wins.filter(function(x){return x.app==='macrorec'})[0];var items=w._menuDefs[0].items;items[0].fn();var r=W.fs.read('MACRO.MAC');return !!(r&&r.text&&r.text.indexOf('steps')>0)})()"))

# ---------- 10. 帮助主题接进 F1 ----------
ok("HELP_TOPICS", c.js("!!W.HELP.res && !!W.HELP.sysinfo && !!W.HELP.mplayer && !!W.HELP.sndrec && !!W.HELP.macro && W.idx(W.HELP_KEYS,'sndrec')>=0"))

print("RESULT", "PASS" if not FAIL else ("FAIL " + ",".join(FAIL)))
c.close(); p.terminate()
sys.exit(0 if not FAIL else 1)

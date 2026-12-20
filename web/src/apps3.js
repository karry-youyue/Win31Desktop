/* ==========================================================================
   Win31Web · apps3.js
   终端 / PowerShell / C++ 编辑器 / Python 编辑器 / C++ 项目
   写字板 / 画图 / 十六进制编辑器 / 字符映射表 / 剪贴板查看器 / SysEdit
   注册表编辑器 / 我的电脑 / 打印管理器 / 字体查看器 / 系统信息 / Windows 版本
   ========================================================================== */

/* ---------------- 剪贴板（程序间共用） ---------------- */
W.clip = (function () {
  var text = '', kind = 'text', files = [];
  return {
    set: function (s) { text = String(s == null ? '' : s); kind = 'text'; files = []; },
    setFiles: function (arr) { files = arr || []; kind = 'files'; },
    get: function () { return text; },
    getFiles: function () { return files; },
    kindOf: function () { return kind; }
  };
})();

/* ---------------- 通用：代码编辑器窗口 ---------------- */
W.codeEditor = function (opts) {
  var win = W.createWin({
    title: opts.title, app: opts.app, w: opts.w || 640, h: opts.h || 460, mem: 120,
    x: opts.x, y: opts.y,
    menu: opts.menu,
    data: { key: opts.file || '' }
  });
  var wrap = W.el('div');
  wrap.style.padding = '4px';
  wrap.style.height = '100%';
  win.body.appendChild(wrap);

  var bar = W.el('div');
  bar.style.marginBottom = '4px';
  wrap.appendChild(bar);

  var ta = W.el('textarea');
  ta.className = 'code';
  ta.style.width = '100%';
  ta.style.height = Math.max(120, (opts.h || 460) - 150) + 'px';
  ta.style.fontFamily = 'Consolas, "Courier New", monospace';
  ta.style.fontSize = '13px';
  ta.spellcheck = false;
  ta.value = opts.text || '';
  wrap.appendChild(ta);

  var out = W.el('div', 'sunken');
  out.style.height = '96px';
  out.style.overflow = 'auto';
  out.style.background = '#000';
  out.style.color = '#c0ffc0';
  out.style.fontFamily = 'Consolas, "Courier New", monospace';
  out.style.fontSize = '12px';
  out.style.padding = '4px';
  out.style.whiteSpace = 'pre';
  out.style.marginTop = '4px';
  wrap.appendChild(out);

  function say(s, cls) {
    var d = W.el('div');
    d.style.color = cls === 'err' ? '#ff9090' : (cls === 'ok' ? '#ffffff' : '#c0ffc0');
    d.innerHTML = W.esc(s).replace(/\n/g, '<br>');
    out.appendChild(d);
    out.scrollTop = out.scrollHeight;
  }
  function clearOut() { out.innerHTML = ''; }

  return { win: win, ta: ta, out: out, say: say, clearOut: clearOut, bar: bar };
};

/* ==================== 终端 ==================== */
W.apps.terminal = function (opts) {
  opts = opts || {};
  var win = W.createWin({
    title: '终端 - ' + (opts.title || 'MS-DOS 提示符'), app: 'terminal', w: 560, h: 380, mem: 96,
    x: opts.x, y: opts.y,
    menu: [
      { label: '文件(F)', items: [{ label: '新建连接…', fn: function () { W.launch('terminal', { multi: true }); } }, { label: '关闭', fn: function () { win.close(); } }] },
      { label: '编辑(E)', items: [{ label: '复制屏幕', fn: function () { W.clip.set(screen.innerText || screen.textContent); W.alert('终端', '屏幕内容已复制到剪贴板。'); } }, { label: '清屏', fn: function () { ctx.clear(); } }] },
      { label: '传输(T)', items: [
        { label: '发送文件到 A:（上传）…', fn: function () { upload(); } },
        { label: '接收文件（下载 TYPE 结果）…', fn: function () { download(); } }
      ] },
      { label: '帮助(H)', items: [{ label: '帮助主题', key: 'F1', fn: function () { W.launch('help', { topic: 'terminal' }); } }] }
    ]
  });

  var wrap = W.el('div');
  wrap.style.background = '#000';
  wrap.style.height = '100%';
  wrap.style.padding = '4px';
  wrap.style.overflow = 'auto';
  wrap.style.fontFamily = 'Consolas, "Courier New", monospace';
  wrap.style.fontSize = '13px';
  wrap.style.color = '#c0c0c0';
  win.body.appendChild(wrap);

  var screen = W.el('div');
  screen.style.whiteSpace = 'pre-wrap';
  screen.style.wordBreak = 'break-all';
  wrap.appendChild(screen);

  var line = W.el('div');
  wrap.appendChild(line);

  var promptSpan = W.el('span');
  promptSpan.style.color = '#c0c0c0';
  line.appendChild(promptSpan);

  var input = W.el('input');
  input.type = 'text';
  input.style.background = '#000';
  input.style.color = '#c0c0c0';
  input.style.border = '0';
  input.style.outline = 'none';
  input.style.fontFamily = 'Consolas, "Courier New", monospace';
  input.style.fontSize = '13px';
  input.style.width = '80%';
  line.appendChild(input);

  var hist = [], hi = -1;

  var ctx = {
    dir: '', drive: 'C', kind: 'cmd',
    print: function (s) {
      if (s === '' || s == null) return;
      var d = W.el('div');
      d.innerHTML = W.esc(s);
      screen.appendChild(d);
      wrap.scrollTop = wrap.scrollHeight;
    },
    clear: function () { screen.innerHTML = ''; },
    exit: function () { win.close(); }
  };
  ctx.print(W.shell.run('ver', ctx));

  function prompt() {
    var p = 'C:\\' + (ctx.dir ? ctx.dir + '\\' : '') + '>';
    promptSpan.innerHTML = W.esc(p);
    input.value = '';
    try { input.focus(); } catch (e) { }
  }
  prompt();

  function exec() {
    var v = input.value;
    ctx.print('C:\\' + (ctx.dir ? ctx.dir + '\\' : '') + '>' + v);
    if (W.trim(v)) { hist.push(v); hi = hist.length; }
    var r = '';
    try { r = W.shell.run(v, ctx); }
    catch (e) { r = '错误：' + (e && e.message ? e.message : String(e)); }
    if (r) ctx.print(r);
    prompt();
  }

  input.onkeydown = function (e) {
    e = e || window.event;
    var k = e.keyCode;
    if (k === 13) { exec(); if (e.preventDefault) e.preventDefault(); return false; }
    if (k === 38 && hist.length) { hi = Math.max(0, hi - 1); input.value = hist[hi]; return false; }
    if (k === 40 && hist.length) { hi = Math.min(hist.length, hi + 1); input.value = hist[hi] || ''; return false; }
    return true;
  };
  wrap.onclick = function () { try { input.focus(); } catch (e) { } };

  function upload() {
    var f = W.el('input');
    f.type = 'file';
    f.style.position = 'absolute';
    f.style.left = '-9999px';
    document.body.appendChild(f);
    f.onchange = function () {
      var file = f.files && f.files[0];
      if (!file) return;
      var rd = new FileReader();
      rd.onload = function () {
        W.fs.writeIn('', file.name.toUpperCase(), String(rd.result), 'A');
        ctx.print('已上传 ' + file.name + ' → A:\\' + file.name.toUpperCase());
      };
      rd.readAsText(file);
    };
    f.click();
  }

  function download() {
    W.prompt('接收文件', '输入要取回的 A: 文件名：', '', function (name) {
      var rec = W.fs.findIn('', String(name).toUpperCase(), 'A');
      if (!rec) { W.alert('接收文件', 'A: 里没有这个文件。'); return; }
      var a = document.createElement('a');
      a.href = 'data:text/plain;charset=utf-8,' + encodeURIComponent(rec.text || '');
      a.download = rec.name;
      a.click();
    });
  }

  win.data.ctx = ctx;
  return win;
};

/* ==================== PowerShell ==================== */
W.apps.pshell = function (opts) {
  opts = opts || {};
  var win = W.createWin({
    title: 'PowerShell', app: 'pshell', w: 620, h: 400, mem: 128,
    x: opts.x, y: opts.y,
    menu: [
      { label: '文件(F)', items: [{ label: '新建窗口', fn: function () { W.launch('pshell', { multi: true }); } }, { label: '关闭', fn: function () { win.close(); } }] },
      { label: '编辑(E)', items: [{ label: '复制屏幕', fn: function () { W.clip.set(screen.innerText || screen.textContent); } }, { label: '清屏', fn: function () { ctx.clear(); } }] },
      { label: '帮助(H)', items: [{ label: 'Get-Help', fn: function () { ctx.print(W.shell.run('Get-Help', ctx)); } }, { label: '帮助主题', key: 'F1', fn: function () { W.launch('help', { topic: 'pshell' }); } }] }
    ]
  });
  var wrap = W.el('div');
  wrap.style.background = '#012456';
  wrap.style.height = '100%';
  wrap.style.padding = '6px';
  wrap.style.overflow = 'auto';
  wrap.style.fontFamily = 'Consolas, "Courier New", monospace';
  wrap.style.fontSize = '13px';
  wrap.style.color = '#eeedf0';
  win.body.appendChild(wrap);

  var screen = W.el('div');
  screen.style.whiteSpace = 'pre-wrap';
  wrap.appendChild(screen);
  var line = W.el('div');
  wrap.appendChild(line);
  var promptSpan = W.el('span');
  promptSpan.innerHTML = 'PS C:\\&gt; ';
  line.appendChild(promptSpan);
  var input = W.el('input');
  input.type = 'text';
  input.style.background = '#012456';
  input.style.color = '#fff';
  input.style.border = '0';
  input.style.outline = 'none';
  input.style.width = '78%';
  input.style.fontFamily = 'Consolas, "Courier New", monospace';
  input.style.fontSize = '13px';
  line.appendChild(input);

  var ctx = {
    dir: '', drive: 'C', kind: 'ps',
    print: function (s) {
      if (!s) return;
      var d = W.el('div');
      d.innerHTML = W.esc(s);
      screen.appendChild(d);
      wrap.scrollTop = wrap.scrollHeight;
    },
    clear: function () { screen.innerHTML = ''; },
    exit: function () { win.close(); }
  };
  ctx.print('Windows PowerShell (Win31 网页版)\n版权所有 (C) 2026。输入 Get-Help 看可用命令。\n');

  function prompt() { input.value = ''; try { input.focus(); } catch (e) { } }
  prompt();

  input.onkeydown = function (e) {
    e = e || window.event;
    if (e.keyCode === 13) {
      var v = input.value;
      ctx.print('PS C:\\' + (ctx.dir ? ctx.dir + '\\' : '') + '> ' + v);
      var r = '';
      try { r = W.shell.run(v, ctx); } catch (er) { r = '错误：' + er.message; }
      if (r) ctx.print(r);
      prompt();
      if (e.preventDefault) e.preventDefault();
      return false;
    }
    return true;
  };
  wrap.onclick = function () { try { input.focus(); } catch (e) { } };
  return win;
};

/* ==================== C++ 编辑器 ==================== */
W.CPP_DEMO = '#include <iostream>\nusing namespace std;\n\nint main() {\n    int sum = 0;\n    for (int i = 1; i <= 10; i++) {\n        sum = sum + i;\n    }\n    cout << "1+2+...+10 = " << sum << endl;\n    return 0;\n}\n';
W.PY_DEMO = '# Python 示例：九九乘法表\nfor i in range(1, 10):\n    line = ""\n    for j in range(1, i + 1):\n        line = line + str(j) + "x" + str(i) + "=" + str(i * j) + "  "\n    print(line)\n';

W.apps.cppedit = function (opts) {
  opts = opts || {};
  var ed = W.codeEditor({
    title: 'C++ 编辑器 - ' + (opts.file || '无标题'), app: 'cppedit', x: opts.x, y: opts.y,
    text: opts.text != null ? opts.text : W.CPP_DEMO,
    menu: [
      {
        label: '文件(F)', items: [
          { label: '新建', fn: function () { ed.ta.value = ''; ed.win.setTitle('C++ 编辑器 - 无标题'); } },
          { label: '打开…', fn: openIt },
          { label: '保存', fn: function () { save(false); } },
          { label: '另存为…', fn: function () { save(true); } },
          '-',
          { label: '关闭', fn: function () { ed.win.close(); } }
        ]
      },
      {
        label: '编译(B)', items: [
          { label: '编译检查', key: 'F7', fn: function () { doCompile(); } },
          { label: '运行', key: 'F5', fn: function () { doRun(); } },
          { label: '编译并运行', key: 'Ctrl+F5', fn: function () { doCompile() && doRun(); } },
          '-',
          { label: '生成 .CPP 到 C: 盘', fn: function () { save(false); } }
        ]
      },
      {
        label: '帮助(H)', items: [
          { label: '编译说明', fn: function () { W.alert('C++ 编译器', '网页版内置 Win31 C++ 子集编译器：支持 int/double/char/bool/string、\ncout/cin、if/else、while、for、函数、数组、注释。\n\n不支持：#include 里的真实库、模板、类、指针。\n真实工程请用桌面版 g++。'); } },
          { label: '帮助主题', key: 'F1', fn: function () { W.launch('help', { topic: 'cppedit' }); } }
        ]
      }
    ]
  });
  var win = ed.win;

  function btn(label, fn) {
    var b = W.el('button', 'btn');
    b.innerHTML = label;
    b.style.marginRight = '4px';
    b.style.height = '22px';
    b.onclick = fn;
    ed.bar.appendChild(b);
  }
  btn('编译检查', function () { doCompile(); });
  btn('运行', function () { doRun(); });
  btn('编译并运行', function () { doCompile() && doRun(); });
  btn('清空输出', function () { ed.clearOut(); });

  var compiled = null;

  function doCompile() {
    ed.clearOut();
    var r = W.cpp.compile(ed.ta.value);
    if (!r.ok) { ed.say(r.err, 'err'); compiled = null; return false; }
    compiled = r.prog;
    var i;
    ed.say('编译成功：' + r.prog.funcs.length + ' 个函数，' + r.prog.globals.length + ' 个全局声明。', 'ok');
    for (i = 0; i < r.warn.length; i++) ed.say(r.warn[i]);
    return true;
  }

  function doRun() {
    if (!compiled && !doCompile()) return;
    ed.say('--- 运行 ---', 'ok');
    var res = W.cpp.runCompiled(compiled, { input: function (p) { return window.prompt(p || '输入：', '') || ''; } });
    if (res.out) ed.say(res.out);
    if (!res.ok) ed.say(res.err, 'err');
    else ed.say('--- 程序结束，返回 0 ---', 'ok');
  }

  function openIt() {
    var files = W.fs.list('C'), names = [], i;
    for (i = 0; i < files.length; i++) if (!files[i].isdir) names.push(files[i].name);
    W.prompt('打开', '文件名（' + (names.join(' ') || '暂无文件') + '）：', names[0] || '', function (n) {
      var rec = W.fs.read(n);
      if (!rec) { W.alert('打开', '找不到文件：' + n); return; }
      ed.ta.value = rec.text;
      win.setTitle('C++ 编辑器 - ' + rec.name);
    });
  }

  function save(ask) {
    var nm = ask ? '' : (win.title.replace('C++ 编辑器 - ', '') || '');
    if (ask || !nm || nm === '无标题') {
      W.prompt('保存', '文件名（.CPP）：', 'MAIN.CPP', function (v) {
        v = W.trim(v).toUpperCase();
        if (!v) return;
        W.fs.write(v, ed.ta.value);
        win.setTitle('C++ 编辑器 - ' + v);
        ed.say('已保存 C:\\' + v, 'ok');
      });
      return;
    }
    W.fs.write(nm, ed.ta.value);
    ed.say('已保存 C:\\' + nm, 'ok');
  }

  W.on(win.body, 'keydown', function (e) {
    e = e || window.event;
    if (e.keyCode === 119) { doCompile(); }
    if (e.keyCode === 116) { doRun(); }
  });
  return win;
};

/* ==================== Python 编辑器 ==================== */
W.apps.pyedit = function (opts) {
  opts = opts || {};
  var ed = W.codeEditor({
    title: 'Python 编辑器 - ' + (opts.file || '无标题'), app: 'pyedit', x: opts.x, y: opts.y,
    text: opts.text != null ? opts.text : W.PY_DEMO,
    menu: [
      {
        label: '文件(F)', items: [
          { label: '新建', fn: function () { ed.ta.value = ''; ed.win.setTitle('Python 编辑器 - 无标题'); } },
          { label: '打开…', fn: openIt },
          { label: '保存', fn: function () { save(false); } },
          { label: '另存为…', fn: function () { save(true); } },
          '-',
          { label: '关闭', fn: function () { ed.win.close(); } }
        ]
      },
      {
        label: '运行(R)', items: [
          { label: '运行', key: 'F5', fn: function () { doRun(); } },
          { label: '语法检查', fn: function () { doCheck(); } },
          '-',
          { label: '清空输出', fn: function () { ed.clearOut(); } }
        ]
      },
      {
        label: '帮助(H)', items: [
          { label: 'Python 子集说明', fn: function () { W.alert('Python 解释器', '网页版内置 Python 3 子集解释器：\n变量、int/float/str/list/dict、if/elif/else、while、for-in、\nrange()、def/return、print/input、len/str/int/float/abs/round/\nmin/max/sum/sorted，以及 .append/.pop/.split/.join/.upper 等方法。\n\n不支持：import 第三方库、类、文件 IO、异常捕获。'); } },
          { label: '帮助主题', key: 'F1', fn: function () { W.launch('help', { topic: 'pyedit' }); } }
        ]
      }
    ]
  });
  var win = ed.win;

  function btn(label, fn) {
    var b = W.el('button', 'btn');
    b.innerHTML = label;
    b.style.marginRight = '4px';
    b.style.height = '22px';
    b.onclick = fn;
    ed.bar.appendChild(b);
  }
  btn('运行 F5', function () { doRun(); });
  btn('语法检查', function () { doCheck(); });
  btn('清空输出', function () { ed.clearOut(); });

  function doRun() {
    ed.clearOut();
    ed.say('>>> 运行 ' + (win.title.replace('Python 编辑器 - ', '')) + ' ...', 'ok');
    var lines = [];
    var res = W.py.run(ed.ta.value, {
      print: function (s) { ed.say(s); },
      input: function (p) { return window.prompt(p || '输入：', '') || ''; }
    });
    if (!res.ok) ed.say(res.err, 'err');
    else ed.say('--- 程序结束 ---', 'ok');
  }

  function doCheck() {
    ed.clearOut();
    var res = W.py.run('#语法检查\n' + ed.ta.value.split('\n').map(function () { return ''; }).join('\n'), { print: function () { } });
    /* 真正的检查：只解析不执行 */
    try {
      var r2 = W.py.run(ed.ta.value, { print: function () { }, input: function () { return ''; } });
      if (r2.ok) ed.say('语法检查通过（已实际执行一遍，若有输出见上）。', 'ok');
      else ed.say(r2.err, 'err');
    } catch (e) { ed.say('语法错误：' + e.message, 'err'); }
  }

  function openIt() {
    var files = W.fs.list('C'), names = [], i;
    for (i = 0; i < files.length; i++) if (!files[i].isdir) names.push(files[i].name);
    W.prompt('打开', '文件名（' + (names.join(' ') || '暂无文件') + '）：', names[0] || '', function (n) {
      var rec = W.fs.read(n);
      if (!rec) { W.alert('打开', '找不到文件：' + n); return; }
      ed.ta.value = rec.text;
      win.setTitle('Python 编辑器 - ' + rec.name);
    });
  }

  function save(ask) {
    var nm = ask ? '' : (win.title.replace('Python 编辑器 - ', '') || '');
    if (ask || !nm || nm === '无标题') {
      W.prompt('保存', '文件名（.PY）：', 'MAIN.PY', function (v) {
        v = W.trim(v).toUpperCase();
        if (!v) return;
        W.fs.write(v, ed.ta.value);
        win.setTitle('Python 编辑器 - ' + v);
        ed.say('已保存 C:\\' + v, 'ok');
      });
      return;
    }
    W.fs.write(nm, ed.ta.value);
    ed.say('已保存 C:\\' + nm, 'ok');
  }

  W.on(win.body, 'keydown', function (e) {
    e = e || window.event;
    if (e.keyCode === 116) doRun();
  });
  return win;
};

/* ==================== C++ 项目 ==================== */
W.apps.cppproj = function (opts) {
  opts = opts || {};
  var proj = W.load('cpp.proj', { name: '', files: [] });
  var win = W.createWin({
    title: 'C++ 项目', app: 'cppproj', w: 560, h: 420, mem: 96,
    x: opts.x, y: opts.y,
    menu: [
      { label: '项目(P)', items: [
        { label: '新建项目…', fn: function () { proj = { name: 'PROJECT.W31P', files: [] }; render(); save(); } },
        { label: '打开项目…', fn: openProj },
        { label: '保存项目', fn: function () { save(); W.alert('C++ 项目', '已保存 ' + (proj.name || 'PROJECT.W31P')); } },
        '-',
        { label: '添加源文件…', fn: addFile },
        { label: '移除选中', fn: removeFile }
      ] },
      { label: '编译(B)', items: [
        { label: '编译', fn: function () { build(false); } },
        { label: '编译并运行', fn: function () { build(true); } }
      ] },
      { label: '帮助(H)', items: [{ label: '帮助主题', key: 'F1', fn: function () { W.launch('help', { topic: 'cppproj' }); } }] }
    ]
  });

  var wrap = W.el('div');
  wrap.style.padding = '6px';
  win.body.appendChild(wrap);
  var title = W.el('div');
  wrap.appendChild(title);
  var list = W.el('div', 'sunken');
  list.style.height = '180px';
  list.style.overflow = 'auto';
  list.style.background = '#fff';
  list.style.marginTop = '6px';
  wrap.appendChild(list);
  var out = W.el('div', 'sunken');
  out.style.height = '120px';
  out.style.overflow = 'auto';
  out.style.background = '#000';
  out.style.color = '#c0ffc0';
  out.style.fontFamily = 'Consolas, monospace';
  out.style.fontSize = '12px';
  out.style.whiteSpace = 'pre';
  out.style.padding = '4px';
  out.style.marginTop = '6px';
  wrap.appendChild(out);

  var sel = -1;

  function say(s, err) {
    var d = W.el('div');
    d.style.color = err ? '#ff9090' : '#c0ffc0';
    d.innerHTML = W.esc(s).replace(/\n/g, '<br>');
    out.appendChild(d);
  }

  function render() {
    title.innerHTML = '项目：<b>' + W.esc(proj.name || '(未保存)') + '</b>（' + proj.files.length + ' 个源文件）';
    var html = '<table class="tlist" cellspacing="0" cellpadding="0" style="width:100%">', i;
    if (!proj.files.length) html += '<tr><td style="padding:8px;color:#606060">项目里还没有源文件，用「项目 → 添加源文件」加进来。</td></tr>';
    for (i = 0; i < proj.files.length; i++) {
      html += '<tr' + (i === sel ? ' class="on"' : '') + ' data-i="' + i + '"><td>' + W.esc(proj.files[i]) + '</td></tr>';
    }
    html += '</table>';
    list.innerHTML = html;
    var trs = list.getElementsByTagName('tr');
    for (i = 0; i < trs.length; i++) {
      (function (tr, idx) {
        tr.onclick = function () { sel = idx; render(); };
      })(trs[i], i);
    }
  }

  function save() {
    if (!proj.name) proj.name = 'PROJECT.W31P';
    W.save('cpp.proj', proj);
    var txt = '# Win31 C++ Project\n' + proj.files.join('\n');
    W.fs.write(proj.name, txt);
  }

  function openProj() {
    W.prompt('打开项目', '项目文件名（.W31P）：', proj.name || 'PROJECT.W31P', function (n) {
      var rec = W.fs.read(n);
      if (!rec) { W.alert('打开项目', '找不到 ' + n); return; }
      var lines = rec.text.split(/\r?\n/), i, files = [];
      for (i = 0; i < lines.length; i++) {
        var s = W.trim(lines[i]);
        if (s && s.charAt(0) !== '#') files.push(s.toUpperCase());
      }
      proj = { name: String(n).toUpperCase(), files: files };
      render(); say('已打开项目 ' + proj.name);
    });
  }

  function addFile() {
    var files = W.fs.list('C'), names = [], i;
    for (i = 0; i < files.length; i++) if (!files[i].isdir && /\.(CPP|CC|C)$/i.test(files[i].name)) names.push(files[i].name);
    if (!names.length) { W.alert('C++ 项目', 'C: 盘没有 .CPP 文件。先用 C++ 编辑器写一个并保存。'); return; }
    W.prompt('添加源文件', '文件名（' + names.join(' ') + '）：', names[0], function (n) {
      n = W.trim(n).toUpperCase();
      if (!n) return;
      if (!W.fs.read(n)) { W.alert('添加源文件', '找不到 ' + n); return; }
      proj.files.push(n);
      render(); save();
    });
  }

  function removeFile() {
    if (sel < 0) { W.alert('C++ 项目', '请先选中一个源文件。'); return; }
    proj.files.splice(sel, 1);
    sel = -1;
    render(); save();
  }

  function build(runIt) {
    out.innerHTML = '';
    if (!proj.files.length) { say('项目里没有源文件。', true); return; }
    var merged = '', i;
    for (i = 0; i < proj.files.length; i++) {
      var rec = W.fs.read(proj.files[i]);
      if (!rec) { say('找不到源文件 ' + proj.files[i], true); return; }
      if (i > 0) merged += '\n';
      merged += rec.text;
    }
    say('正在编译 ' + proj.files.join(' + ') + ' ...');
    var c = W.cpp.compile(merged);
    if (!c.ok) { say(c.err, true); return; }
    say('编译成功，生成 ' + (proj.name || 'PROJECT').replace(/\.W31P$/, '') + '.EXE');
    if (runIt) {
      var res = W.cpp.runCompiled(c.prog, { input: function (p) { return window.prompt(p || '输入：', '') || ''; } });
      if (res.out) say('--- 输出 ---\n' + res.out);
      if (!res.ok) say(res.err, true);
    }
  }

  render();
  return win;
};

/* ==================== 写字板 ==================== */
W.apps.write = function (opts) {
  opts = opts || {};
  var win = W.createWin({
    title: '写字板 - ' + (opts.file || '无标题'), app: 'write', w: 640, h: 460, mem: 128,
    x: opts.x, y: opts.y,
    menu: [
      {
        label: '文件(F)', items: [
          { label: '新建', fn: function () { ta.value = ''; } },
          { label: '打开…', fn: openIt },
          { label: '保存', fn: function () { save(); } },
          { label: '导出 HTML…', fn: function () { exportHtml(); } },
          { label: '导出 RTF…', fn: function () { exportRtf(); } },
          { label: '导入 RTF…', fn: importRtf },
          '-',
          { label: '打印预览', fn: preview },
          { label: '页面设置…', fn: pageSetup },
          { label: '打印…', fn: function () { W.printDoc('写字板', ta.value); } }
        ]
      },
      {
        label: '编辑(E)', items: [
          { label: '剪切', key: 'Ctrl+X', fn: function () { wrapEdit('cut'); } },
          { label: '复制', key: 'Ctrl+C', fn: function () { wrapEdit('copy'); } },
          { label: '粘贴', key: 'Ctrl+V', fn: function () { wrapEdit('paste'); } },
          '-',
          { label: '全选', key: 'Ctrl+A', fn: function () { ta.select(); } }
        ]
      },
      {
        label: '格式(O)', items: [
          { label: '粗体', fn: function () { mark('**'); } },
          { label: '斜体', fn: function () { mark('_'); } },
          { label: '行内代码', fn: function () { mark('`'); } },
          { label: '一级标题', fn: function () { linePrefix('# '); } },
          { label: '项目符号', fn: function () { linePrefix('- '); } },
          '-',
          { label: '字号 / 颜色…', fn: function () { fmt(); } }
        ]
      },
      {
        label: '视图(V)', items: [
          { label: 'Markdown 预览', fn: function () { togglePreview(); } },
          { label: '显示标尺', fn: function () { ruler.style.display = ruler.style.display === 'none' ? 'block' : 'none'; } }
        ]
      },
      { label: '帮助(H)', items: [{ label: '帮助主题', key: 'F1', fn: function () { W.launch('help', { topic: 'write' }); } }] }
    ]
  });

  var box = W.el('div');
  box.style.height = '100%';
  box.style.display = 'block';
  win.body.appendChild(box);

  var ruler = W.el('div');
  ruler.style.height = '16px';
  ruler.style.background = '#c0c0c0';
  ruler.style.borderBottom = '1px solid #808080';
  ruler.style.fontSize = '9px';
  ruler.style.color = '#000';
  ruler.style.paddingLeft = '24px';
  ruler.style.display = 'none';
  ruler.innerHTML = '0&nbsp;&nbsp;&nbsp;&nbsp;1&nbsp;&nbsp;&nbsp;&nbsp;2&nbsp;&nbsp;&nbsp;&nbsp;3&nbsp;&nbsp;&nbsp;&nbsp;4&nbsp;&nbsp;&nbsp;&nbsp;5&nbsp;&nbsp;&nbsp;&nbsp;6&nbsp;&nbsp;&nbsp;&nbsp;7&nbsp;&nbsp;&nbsp;&nbsp;8&nbsp;&nbsp;&nbsp;&nbsp;9&nbsp;&nbsp;&nbsp;&nbsp;10&nbsp;&nbsp;&nbsp;&nbsp;11&nbsp;&nbsp;&nbsp;&nbsp;12&nbsp;cm';
  box.appendChild(ruler);

  var ta = W.el('textarea');
  ta.style.width = '100%';
  ta.style.height = '70%';
  ta.style.fontFamily = '"SimSun", "宋体", serif';
  ta.style.fontSize = '14px';
  ta.value = opts.text || '# 标题\n\n这是一篇写字板文档，支持 **粗体**、_斜体_、`行内代码` 与列表：\n\n- 第一项\n- 第二项\n';
  box.appendChild(ta);

  var pv = W.el('div');
  pv.style.display = 'none';
  pv.style.background = '#fff';
  pv.style.height = '70%';
  pv.style.overflow = 'auto';
  pv.style.padding = '10px 24px';
  pv.style.fontFamily = '"SimSun", "宋体", serif';
  pv.style.fontSize = '14px';
  box.appendChild(pv);

  var st = W.el('div');
  st.style.fontSize = '11px';
  st.style.padding = '3px 6px';
  st.style.background = '#c0c0c0';
  st.innerHTML = '就绪';
  box.appendChild(st);

  function wrapEdit(cmd) {
    try { document.execCommand(cmd, false, null); } catch (e) { }
    if (cmd === 'copy') W.clip.set(ta.value.substring(ta.selectionStart, ta.selectionEnd));
  }
  function mark(m) {
    var a = ta.selectionStart, b = ta.selectionEnd, v = ta.value;
    ta.value = v.substring(0, a) + m + v.substring(a, b) + m + v.substring(b);
    ta.focus();
    ta.selectionStart = a + m.length;
    ta.selectionEnd = b + m.length;
  }
  function linePrefix(p) {
    var a = ta.selectionStart, v = ta.value;
    var ls = v.lastIndexOf('\n', a - 1) + 1;
    ta.value = v.substring(0, ls) + p + v.substring(ls);
    ta.focus();
  }
  function fmt() {
    W.prompt('字号 / 颜色', '输入字号（如 14）与颜色（如 #800000），用逗号分隔：', '14,#000000', function (v) {
      var p = v.split(','), sz = parseInt(p[0], 10) || 14, col = W.trim(p[1] || '#000000');
      ta.style.fontSize = sz + 'px';
      ta.style.color = col;
      pv.style.fontSize = sz + 'px';
      pv.style.color = col;
      st.innerHTML = '字号 ' + sz + 'px，颜色 ' + col;
    });
  }
  function md(src) {
    var s = W.esc(src), lines = s.split('\n'), out = [], i, inCode = false, inList = false;
    for (i = 0; i < lines.length; i++) {
      var L = lines[i];
      if (/^```/.test(L)) { inCode = !inCode; out.push(inCode ? '<pre style="background:#f0f0f0;padding:6px">' : '</pre>'); continue; }
      if (inCode) { out.push(L + '\n'); continue; }
      if (/^### /.test(L)) { out.push('<h4>' + L.substring(4) + '</h4>'); continue; }
      if (/^## /.test(L)) { out.push('<h3>' + L.substring(3) + '</h3>'); continue; }
      if (/^# /.test(L)) { out.push('<h2>' + L.substring(2) + '</h2>'); continue; }
      if (/^&gt; /.test(L)) { out.push('<blockquote style="border-left:3px solid #808080;margin-left:0;padding-left:8px;color:#404040">' + L.substring(5) + '</blockquote>'); continue; }
      if (/^---\s*$/.test(L)) { out.push('<hr>'); continue; }
      if (/^[-*] /.test(L)) {
        if (!inList) { out.push('<ul>'); inList = true; }
        out.push('<li>' + L.substring(2) + '</li>');
        continue;
      }
      if (inList) { out.push('</ul>'); inList = false; }
      if (!W.trim(L)) { out.push('<p></p>'); continue; }
      out.push('<p>' + L + '</p>');
    }
    if (inList) out.push('</ul>');
    var html = out.join('');
    html = html.replace(/\*\*([^*]+)\*\*/g, '<b>$1</b>')
      .replace(/_([^_]+)_/g, '<i>$1</i>')
      .replace(/`([^`]+)`/g, '<code style="background:#e8e8e8">$1</code>');
    return html;
  }
  function togglePreview() {
    if (pv.style.display === 'none') {
      pv.innerHTML = md(ta.value);
      pv.style.display = 'block';
      ta.style.display = 'none';
      st.innerHTML = '预览模式';
    } else {
      pv.style.display = 'none';
      ta.style.display = 'block';
      st.innerHTML = '编辑模式';
    }
  }
  function preview() {
    var d = W.dialog({
      title: '打印预览', w: 520, h: 420,
      html: '<div style="background:#fff;height:300px;overflow:auto;padding:12px;border:1px solid #808080">' + md(ta.value) + '</div>',
      buttons: [{ label: '打印', pri: true, fn: function () { W.printDoc('写字板', ta.value); } }, { label: '关闭' }]
    });
    return d;
  }
  function openIt() {
    var files = W.fs.list('C'), names = [], i;
    for (i = 0; i < files.length; i++) if (!files[i].isdir) names.push(files[i].name);
    W.prompt('打开', '文件名：', names[0] || '', function (n) {
      var rec = W.fs.read(n);
      if (!rec) { W.alert('打开', '找不到 ' + n); return; }
      ta.value = rec.text;
      win.setTitle('写字板 - ' + rec.name);
    });
  }
  function save() {
    W.prompt('保存', '文件名（.WRI / .TXT / .MD）：', 'DOC.WRI', function (v) {
      v = W.trim(v).toUpperCase();
      if (!v) return;
      W.fs.write(v, ta.value);
      win.setTitle('写字板 - ' + v);
      st.innerHTML = '已保存 C:\\' + v;
    });
  }
  function exportHtml() {
    var name = W.trim(win.title.replace('写字板 - ', '')) || 'DOC';
    W.fs.write(name.replace(/\.[A-Z0-9]+$/, '') + '.HTM', md(ta.value));
    st.innerHTML = '已导出 ' + name.replace(/\.[A-Z0-9]+$/, '') + '.HTM';
  }
  /* ---- 清单第 57 项：RTF 子集 —— **粗体** / _斜体_ / `等宽` / 标题字号 ---- */
  function rtfEsc(t) {
    return String(t).replace(/\\/g, '\\\\').replace(/\{/g, '\\{').replace(/\}/g, '\\}');
  }
  function rtfInline(t) {
    var x = rtfEsc(t);
    x = x.replace(/\*\*([^*]+)\*\*/g, '{\\b $1}');
    x = x.replace(/_([^_]+)_/g, '{\\i $1}');
    x = x.replace(/`([^`]+)`/g, '{\\f1 $1}');
    return x;
  }
  function exportRtf() {
    var lines = ta.value.split('\n'), out = ['{\\rtf1\\ansi\\deff0{\\fonttbl{\\f0 SimSun;}{\\f1 Courier New;}}'], i, L, sz;
    for (i = 0; i < lines.length; i++) {
      L = lines[i];
      sz = 28;                                  /* 14pt */
      if (/^### /.test(L)) { sz = 30; L = L.substring(4); }
      else if (/^## /.test(L)) { sz = 34; L = L.substring(3); }
      else if (/^# /.test(L)) { sz = 40; L = L.substring(2); }
      if (/^[-*] /.test(L)) L = '\\u8226? ' + L.substring(2);
      out.push('\\pard\\fs' + sz + (sz > 28 ? '\\b ' : '') + rtfInline(L) + (sz > 28 ? '\\b0' : '') + '\\par');
    }
    out.push('}');
    var nm = W.trim(win.title.replace('写字板 - ', '')).replace(/\.[A-Z0-9]+$/, '');
    if (!nm || nm === '无标题') nm = 'DOC';
    nm = nm.toUpperCase() + '.RTF';
    W.fs.write(nm, out.join('\r\n'));
    st.innerHTML = '已导出 C:\\' + nm + '（' + lines.length + ' 段）';
  }
  function importRtf() {
    var name = 'DOC.RTF', rec = W.fs.read(name);
    if (!rec) {
      var files = W.fs.list('C'), i, rtf = null;
      for (i = 0; i < files.length; i++) if (/\.RTF$/i.test(files[i].name)) { rtf = files[i].name; break; }
      if (!rtf) { W.alert('导入 RTF', 'C: 盘没有 .RTF 文件'); return; }
      rec = W.fs.read(rtf);
      name = rtf;
    }
    var x = rec.text;
    /* 字体表/颜色表允许一层嵌套花括号，先整段去掉 */
    x = x.replace(/\{\\fonttbl(?:[^{}]|\{[^{}]*\})*\}/g, '')
         .replace(/\{\\colortbl(?:[^{}]|\{[^{}]*\})*\}/g, '')
         .replace(/\{\*[^{}]*\}/g, '');
    /* 成组的样式先还原成 Markdown 标记 */
    x = x.replace(/\{\\b ([^{}]*)\}/g, '**$1**')
         .replace(/\{\\i ([^{}]*)\}/g, '_$1_')
         .replace(/\{\\f1 ([^{}]*)\}/g, '`$1`');
    /* 成对开关的写法：\b 文字\b0 */
    x = x.replace(/\\b ([^\\{}]*)\\b0/g, '**$1**')
         .replace(/\\i ([^\\{}]*)\\i0/g, '_$1_')
         .replace(/\\f1 ([^\\{}]*)\\f1/g, '`$1`');
    x = x.replace(/\\u8226\?\s?/g, '- ');
    x = x.replace(/\\par[d]?\s*/g, '\n');
    x = x.replace(/\\\{/g, '{').replace(/\\\}/g, '}').replace(/\\\\/g, '\\');
    x = x.replace(/\\[a-zA-Z]+-?\d* ?/g, '').replace(/[{}]/g, '');
    ta.value = x;
    st.innerHTML = '已导入 C:\\' + name + '（RTF → Markdown 标记）';
  }

  /* ---- 清单第 57 项：真分页打印预览（每页行数可设） ---- */
  function pageLines() {
    var v = parseInt(W.get('write.pageLines', '34'), 10);
    return (isNaN(v) || v < 8) ? 34 : v;
  }
  function pageSetup() {
    W.prompt('页面设置', '每页行数（A4 纵向约 34 行）：', String(pageLines()), function (v) {
      var n = parseInt(v, 10);
      if (isNaN(n) || n < 8 || n > 120) { W.alert('页面设置', '请输入 8～120 之间的行数。'); return; }
      W.set('write.pageLines', String(n));
      st.innerHTML = '每页 ' + n + ' 行';
    });
  }
  function preview() {
    var lines = ta.value.split('\n'), per = pageLines();
    var total = Math.max(1, Math.ceil(lines.length / per)), cur = 0;
    var d = W.dialog({
      title: '打印预览', w: 460, h: 470,
      html: '<div id="__pvw" style="height:340px;overflow:auto;background:#808080;padding:8px;text-align:center"></div>' +
        '<div id="__pgn" style="text-align:center;font-size:11px;padding-top:4px;color:#000"></div>',
      buttons: [
        { label: '上一页', fn: function () { if (cur > 0) { cur--; draw(); } return false; } },
        { label: '下一页', fn: function () { if (cur < total - 1) { cur++; draw(); } return false; } },
        { label: '打印', pri: true, fn: function () { W.printDoc('写字板', ta.value); } },
        { label: '关闭' }
      ]
    });
    function draw() {
      var part = lines.slice(cur * per, (cur + 1) * per).join('\n');
      W.$('__pvw').innerHTML = '<div style="width:300px;height:352px;margin:0 auto;background:#fff;' +
        'border:1px solid #404040;padding:20px 24px;text-align:left;overflow:hidden;' +
        'box-shadow:3px 3px 0 #606060;font-size:12px">' + md(part) + '</div>';
      W.$('__pgn').innerHTML = '第 ' + (cur + 1) + ' / ' + total + ' 页 · 每页 ' + per + ' 行 · 全文 ' + lines.length + ' 行';
    }
    draw();
    d.data.page = function (n) { cur = Math.max(0, Math.min(total - 1, n)); draw(); return cur + 1; };
    d.data.pages = function () { return total; };
    return d;
  }

  W.on(ta, 'keydown', function (e) {
    e = e || window.event;
    if (e.ctrlKey && e.keyCode === 83) { save(); if (e.preventDefault) e.preventDefault(); }
  });
  /* 自测钩子 */
  win.data.rtf = exportRtf;
  win.data.imp = importRtf;
  win.data.pv = preview;
  win.data.doc = function () { return ta.value; };
  win.data.setDoc = function (v) { ta.value = v; };
  win.data.pageLines = pageLines;
  win.data.pages = function () { return Math.max(1, Math.ceil(ta.value.split('\n').length / pageLines())); };
  return win;
};

/* ==================== 画图 ==================== */
W.apps.paint = function (opts) {
  opts = opts || {};
  var win = W.createWin({
    title: '画图 - 无标题', app: 'paint', w: 640, h: 500, mem: 160,
    x: opts.x, y: opts.y,
    menu: [
      { label: '文件(F)', items: [
        { label: '新建', fn: function () { clearAll(); } },
        { label: '打开图片…', fn: openImg },
        { label: '保存为 PNG', fn: savePng },
        { label: '导出为 PNG…', fn: savePng }
      ] },
      { label: '编辑(E)', items: [
        { label: '撤销', key: 'Ctrl+Z', fn: function () { undo(); } },
        { label: '重做', key: 'Ctrl+Y', fn: function () { redo(); } }
      ] },
      { label: '工具(T)', items: [
        { label: '渐变填充（线性）', fn: function () { gradient(false); } },
        { label: '渐变填充（径向）', fn: function () { gradient(true); } },
        { label: '文字字体…', fn: function () { pickFont(); } },
        '-',
        { label: '清空画布', fn: function () { clearAll(); } }
      ] },
      { label: '帮助(H)', items: [{ label: '帮助主题', key: 'F1', fn: function () { W.launch('help', { topic: 'paint' }); } }] }
    ]
  });

  var box = W.el('div');
  box.style.padding = '4px';
  box.style.height = '100%';
  win.body.appendChild(box);

  /* 工具栏 */
  var tools = W.el('div');
  tools.style.marginBottom = '4px';
  box.appendChild(tools);

  var canvas = document.createElement('canvas');
  var hasCanvas = !!(canvas.getContext && canvas.getContext('2d'));
  var W0 = 560, H0 = 360;
  var ctx2 = null;
  if (hasCanvas) {
    canvas.width = W0; canvas.height = H0;
    canvas.style.background = '#fff';
    canvas.style.border = '1px solid #808080';
    canvas.style.cursor = 'crosshair';
    box.appendChild(canvas);
    ctx2 = canvas.getContext('2d');
    ctx2.fillStyle = '#fff';
    ctx2.fillRect(0, 0, W0, H0);
  } else {
    var fallback = W.el('div', 'sunken');
    fallback.style.background = '#fff';
    fallback.style.padding = '10px';
    fallback.innerHTML = '当前浏览器不支持 canvas，画图进入点阵模式（32×24，每格 16px）。';
    box.appendChild(fallback);
  }

  /* 调色板 */
  var pal = ['#000000', '#800000', '#008000', '#808000', '#000080', '#800080', '#008080', '#c0c0c0',
    '#808080', '#ff0000', '#00ff00', '#ffff00', '#0000ff', '#ff00ff', '#00ffff', '#ffffff'];
  var cur = '#000000', tool = 'pencil', size = 1, drawing = false, last = null;

  var palBar = W.el('div');
  palBar.style.marginTop = '4px';
  box.appendChild(palBar);
  for (var i = 0; i < pal.length; i++) {
    (function (c) {
      var sw = W.el('span');
      sw.style.display = 'inline-block';
      sw.style.width = '18px';
      sw.style.height = '18px';
      sw.style.background = c;
      sw.style.border = '1px solid #808080';
      sw.style.marginRight = '2px';
      sw.style.cursor = 'pointer';
      sw.onclick = function () { cur = c; };
      palBar.appendChild(sw);
    })(pal[i]);
  }

  var toolDefs = [['铅笔', 'pencil'], ['画刷', 'brush'], ['直线', 'line'], ['矩形', 'rect'], ['椭圆', 'ellipse'],
    ['填充', 'fill'], ['橡皮', 'eraser'], ['文字', 'text']];
  for (i = 0; i < toolDefs.length; i++) {
    (function (t) {
      var b = W.el('button', 'btn');
      b.innerHTML = t[0];
      b.style.height = '22px';
      b.style.marginRight = '3px';
      b.onclick = function () { tool = t[1]; };
      tools.appendChild(b);
    })(toolDefs[i]);
  }
  var undoStack = [], redoStack = [];

  function snapshot() {
    if (!hasCanvas) return;
    try { undoStack.push(canvas.toDataURL()); } catch (e) { }
    if (undoStack.length > 20) undoStack.shift();
  }
  function restore(url) {
    if (!hasCanvas || !url) return;
    var img = new Image();
    img.onload = function () { ctx2.drawImage(img, 0, 0); };
    img.src = url;
  }
  function undo() {
    if (undoStack.length < 2) return;
    redoStack.push(undoStack.pop());
    restore(undoStack[undoStack.length - 1]);
  }
  function redo() {
    if (!redoStack.length) return;
    var u = redoStack.pop();
    undoStack.push(u);
    restore(u);
  }
  function clearAll() {
    snapshot();
    if (hasCanvas) { ctx2.fillStyle = '#fff'; ctx2.fillRect(0, 0, W0, H0); }
  }
  function gradient(radial) {
    if (!hasCanvas) return;
    snapshot();
    var g = radial ? ctx2.createRadialGradient(W0 / 2, H0 / 2, 10, W0 / 2, H0 / 2, W0 / 2)
      : ctx2.createLinearGradient(0, 0, W0, H0);
    g.addColorStop(0, cur);
    g.addColorStop(1, '#ffffff');
    ctx2.fillStyle = g;
    ctx2.fillRect(0, 0, W0, H0);
  }
  function pickFont() {
    W.prompt('文字字体', '输入 字体,字号,颜色（如 宋体,18,#000000）：', 'SimSun,18,#000000', function (v) {
      fontSpec = v;
    });
  }
  var fontSpec = 'SimSun,18,#000000';

  if (hasCanvas) {
    function pos(e) {
      var p = W.pt(e), r = canvas.getBoundingClientRect ? canvas.getBoundingClientRect() : { left: 0, top: 0 };
      return { x: Math.round(p.x - r.left), y: Math.round(p.y - r.top) };
    }
    W.on(canvas, 'mousedown', function (e) {
      var p = pos(e);
      snapshot();
      drawing = true;
      last = p;
      if (tool === 'fill') {
        ctx2.fillStyle = cur;
        ctx2.fillRect(0, 0, W0, H0);
        drawing = false;
      } else if (tool === 'text') {
        W.prompt('文字', '输入要写的文字：', '', function (t) {
          var spec = fontSpec.split(',');
          ctx2.fillStyle = spec[2] || cur;
          ctx2.font = (parseInt(spec[1], 10) || 18) + 'px ' + (spec[0] || 'SimSun');
          ctx2.fillText(t, p.x, p.y);
        });
        drawing = false;
      } else if (tool === 'pencil') {
        ctx2.fillStyle = cur;
        ctx2.fillRect(p.x, p.y, size, size);
      }
    });
    W.on(canvas, 'mousemove', function (e) {
      if (!drawing) return;
      var p = pos(e);
      ctx2.strokeStyle = (tool === 'eraser') ? '#ffffff' : cur;
      ctx2.lineWidth = (tool === 'brush') ? 6 : (tool === 'eraser' ? 10 : 1);
      ctx2.beginPath();
      if (tool === 'rect') {
        restore(undoStack[undoStack.length - 1]);
        ctx2.strokeRect(last.x, last.y, p.x - last.x, p.y - last.y);
        return;
      }
      if (tool === 'ellipse') {
        restore(undoStack[undoStack.length - 1]);
        ctx2.beginPath();
        ctx2.ellipse ? ctx2.ellipse((last.x + p.x) / 2, (last.y + p.y) / 2, Math.abs(p.x - last.x) / 2, Math.abs(p.y - last.y) / 2, 0, 0, 6.29) : null;
        ctx2.stroke();
        return;
      }
      if (tool === 'line') {
        restore(undoStack[undoStack.length - 1]);
        ctx2.moveTo(last.x, last.y);
        ctx2.lineTo(p.x, p.y);
        ctx2.stroke();
        return;
      }
      ctx2.moveTo(last.x, last.y);
      ctx2.lineTo(p.x, p.y);
      ctx2.stroke();
      last = p;
    });
    W.on(document, 'mouseup', function () { drawing = false; });
  }

  function savePng() {
    if (!hasCanvas) { W.alert('保存', '浏览器不支持 canvas，无法保存图片。'); return; }
    var url = canvas.toDataURL('image/png');
    W.prompt('保存为 PNG', '文件名：', 'PICTURE.PNG', function (v) {
      v = W.trim(v).toUpperCase();
      if (!v) return;
      W.fs.write(v, url);
      win.setTitle('画图 - ' + v);
      W.alert('保存', '已保存 C:\\' + v + '（' + Math.round(url.length / 1024) + ' KB）');
    });
  }
  function openImg() {
    var files = W.fs.list('C'), names = [], i;
    for (i = 0; i < files.length; i++) if (/\.(PNG|BMP|JPG|GIF)$/i.test(files[i].name)) names.push(files[i].name);
    W.prompt('打开图片', '文件名（' + (names.join(' ') || '暂无图片') + '）：', names[0] || '', function (n) {
      var rec = W.fs.read(n);
      if (!rec || !hasCanvas) { W.alert('打开图片', '找不到图片。'); return; }
      var img = new Image();
      img.onload = function () { ctx2.drawImage(img, 0, 0); };
      img.src = rec.text;
    });
  }

  return win;
};

/* ==================== 十六进制编辑器 ==================== */
W.apps.hexedit = function (opts) {
  opts = opts || {};
  var win = W.createWin({
    title: '十六进制编辑器 - ' + (opts.file || ''), app: 'hexedit', w: 620, h: 440, mem: 96,
    x: opts.x, y: opts.y,
    menu: [
      { label: '文件(F)', items: [
        { label: '打开…', fn: openIt },
        { label: '保存', fn: saveIt },
        { label: '另存为…', fn: function () { saveAs(); } }
      ] },
      { label: '帮助(H)', items: [{ label: '帮助主题', key: 'F1', fn: function () { W.launch('help', { topic: 'hexedit' }); } }] }
    ]
  });
  var box = W.el('div');
  box.style.padding = '4px';
  box.style.height = '100%';
  box.style.overflow = 'auto';
  win.body.appendChild(box);

  var bytes = [], name = opts.file || '';

  function load(nm) {
    var rec = W.fs.read(nm);
    if (!rec) { W.alert('十六进制编辑器', '找不到文件 ' + nm); return; }
    name = rec.name;
    win.setTitle('十六进制编辑器 - ' + name);
    var s = rec.text || '', i;
    bytes = [];
    for (i = 0; i < s.length; i++) bytes.push(s.charCodeAt(i) & 0xFF);
    render();
  }

  function hex2(n) { var s = n.toString(16).toUpperCase(); return s.length < 2 ? '0' + s : s; }

  function render() {
    var html = '<table class="hex" cellspacing="0" cellpadding="1" style="font-family:Consolas,monospace;font-size:12px">';
    var i, j;
    for (i = 0; i < bytes.length; i += 16) {
      html += '<tr><td style="color:#000080">' + ('0000000' + i.toString(16).toUpperCase()).slice(-7) + '</td><td>';
      for (j = 0; j < 16; j++) {
        var b = bytes[i + j];
        if (b === undefined) { html += '   '; continue; }
        html += '<span class="hb" data-i="' + (i + j) + '" style="cursor:pointer;padding:0 1px">' + hex2(b) + '</span> ';
      }
      html += '</td><td style="padding-left:8px;color:#008000">';
      for (j = 0; j < 16; j++) {
        var c = bytes[i + j];
        if (c === undefined) break;
        html += (c >= 32 && c < 127) ? String.fromCharCode(c).replace(/</g, '&lt;') : '.';
      }
      html += '</td></tr>';
    }
    html += '</table>';
    if (!bytes.length) html = '<div style="padding:8px;color:#606060">没有打开文件。用「文件 → 打开」选一个。</div>';
    box.innerHTML = html;
    var spans = box.getElementsByTagName('span');
    for (i = 0; i < spans.length; i++) {
      (function (sp) {
        sp.onclick = function () {
          var idx = parseInt(sp.getAttribute('data-i'), 10);
          W.prompt('修改字节', '偏移 ' + idx + ' 的新值（两位十六进制）：', hex2(bytes[idx]), function (v) {
            v = W.trim(v).replace(/^0x/i, '');
            var n = parseInt(v, 16);
            if (isNaN(n) || n < 0 || n > 255) { W.alert('修改字节', '请输入 00-FF。'); return; }
            bytes[idx] = n;
            render();
          });
        };
      })(spans[i]);
    }
  }

  function openIt() {
    var files = W.fs.list('C'), names = [], i;
    for (i = 0; i < files.length; i++) if (!files[i].isdir) names.push(files[i].name);
    W.prompt('打开', '文件名：', names[0] || '', function (n) { load(n); });
  }
  function saveIt() {
    if (!name) { saveAs(); return; }
    var s = '', i;
    for (i = 0; i < bytes.length; i++) s += String.fromCharCode(bytes[i]);
    W.fs.write(name, s);
    W.alert('十六进制编辑器', '已保存 C:\\' + name);
  }
  function saveAs() {
    W.prompt('另存为', '文件名：', name || 'HEX.BIN', function (v) {
      name = W.trim(v).toUpperCase();
      if (!name) return;
      saveIt();
    });
  }

  if (opts.file) load(opts.file);
  else render();
  return win;
};

/* ==================== 字符映射表 ==================== */
W.apps.charmap = function (opts) {
  var win = W.createWin({
    title: '字符映射表', app: 'charmap', w: 460, h: 340, mem: 48,
    x: opts && opts.x, y: opts && opts.y,
    menu: [{ label: '帮助(H)', items: [{ label: '帮助主题', key: 'F1', fn: function () { W.launch('help', { topic: 'charmap' }); } }] }]
  });
  var box = W.el('div');
  box.style.padding = '6px';
  win.body.appendChild(box);

  var chars = '①②③④⑤⑥⑦⑧⑨⑩★☆●○◆◇■□▲▼◎※→←↑↓∑∏√∞≈≠≤≥±×÷§¶†‡•…‰′″€£¥¢©®™°µΩ';
  chars += '，。、；：？！“”‘’（）【】《》〈〉—～·￥';
  chars += '地火水风雷山泽天日月星辰江河湖海松竹梅兰菊荷';
  var cur = '';

  var grid = W.el('div', 'sunken');
  grid.style.background = '#fff';
  grid.style.padding = '4px';
  grid.style.height = '200px';
  grid.style.overflow = 'auto';
  grid.style.lineHeight = '24px';
  box.appendChild(grid);

  var html = '', i;
  for (i = 0; i < chars.length; i++) {
    html += '<span class="cm" data-c="' + chars.charAt(i) + '" style="display:inline-block;width:24px;height:24px;text-align:center;cursor:pointer;border:1px solid #e0e0e0">' + chars.charAt(i) + '</span>';
  }
  grid.innerHTML = html;

  var info = W.el('div');
  info.style.marginTop = '6px';
  info.innerHTML = '选中：<b id="cmSel">（无）</b>　Unicode：<span id="cmCode">-</span>';
  box.appendChild(info);

  var btns = W.el('div');
  btns.style.marginTop = '6px';
  box.appendChild(btns);
  var b1 = W.el('button', 'btn');
  b1.innerHTML = '复制到剪贴板';
  b1.onclick = function () {
    if (!cur) { W.alert('字符映射表', '请先选一个字符。'); return; }
    W.clip.set(cur);
    W.alert('字符映射表', '已复制：' + cur);
  };
  btns.appendChild(b1);

  var spans = grid.getElementsByTagName('span');
  for (i = 0; i < spans.length; i++) {
    (function (sp) {
      sp.onclick = function () {
        cur = sp.getAttribute('data-c');
        W.$('cmSel').innerHTML = W.esc(cur);
        W.$('cmCode').innerHTML = 'U+' + ('0000' + cur.charCodeAt(0).toString(16).toUpperCase()).slice(-4);
      };
    })(spans[i]);
  }
  return win;
};

/* ==================== 剪贴板查看器 ==================== */
W.apps.clipview = function (opts) {
  var win = W.createWin({
    title: '剪贴板查看器', app: 'clipview', w: 420, h: 300, mem: 32,
    x: opts && opts.x, y: opts && opts.y,
    menu: [
      { label: '文件(F)', items: [
        { label: '保存为文件…', fn: function () { W.prompt('保存', '文件名：', 'CLIP.TXT', function (v) { W.fs.write(W.trim(v).toUpperCase(), W.clip.get()); }); } },
        { label: '清空剪贴板', fn: function () { W.clip.set(''); render(); } }
      ] },
      { label: '帮助(H)', items: [{ label: '帮助主题', key: 'F1', fn: function () { W.launch('help', { topic: 'clipview' }); } }] }
    ]
  });
  var box = W.el('div');
  box.style.padding = '6px';
  win.body.appendChild(box);
  var fmt = W.el('div');
  box.appendChild(fmt);
  var view = W.el('div', 'sunken');
  view.style.background = '#fff';
  view.style.height = '170px';
  view.style.overflow = 'auto';
  view.style.padding = '6px';
  view.style.whiteSpace = 'pre-wrap';
  view.style.marginTop = '6px';
  box.appendChild(view);

  function render() {
    var k = W.clip.kindOf();
    if (k === 'files') {
      fmt.innerHTML = '格式：<b>CF_HDROP（文件列表）</b>，共 ' + W.clip.getFiles().length + ' 个文件';
      view.innerHTML = W.esc(W.clip.getFiles().join('\n'));
    } else {
      var t = W.clip.get();
      fmt.innerHTML = '格式：<b>CF_TEXT</b>　' + t.length + ' 个字符';
      view.innerHTML = W.esc(t || '（剪贴板是空的）');
    }
  }
  render();
  return win;
};

/* ==================== SysEdit ==================== */
W.apps.sysedit = function (opts) {
  var win = W.createWin({
    title: 'SysEdit', app: 'sysedit', w: 600, h: 420, mem: 96,
    x: opts && opts.x, y: opts && opts.y,
    menu: [
      { label: '文件(F)', items: [
        { label: '保存', fn: function () { saveAll(); } },
        { label: '重新载入', fn: function () { loadAll(); } },
        { label: '恢复默认', fn: restoreDefault }
      ] },
      { label: '帮助(H)', items: [{ label: '帮助主题', key: 'F1', fn: function () { W.launch('help', { topic: 'sysedit' }); } }] }
    ]
  });
  var box = W.el('div');
  box.style.padding = '4px';
  win.body.appendChild(box);

  var tabs = W.el('div');
  box.appendChild(tabs);
  var ta = W.el('textarea');
  ta.style.width = '100%';
  ta.style.height = '300px';
  ta.style.fontFamily = 'Consolas, monospace';
  ta.style.fontSize = '12px';
  box.appendChild(ta);

  var names = ['WIN.INI', 'SYSTEM.INI', 'AUTOEXEC.BAT', 'CONFIG.SYS'];
  var curFile = names[0], dirty = {};

  for (var i = 0; i < names.length; i++) {
    (function (nm) {
      var b = W.el('button', 'btn');
      b.innerHTML = nm;
      b.style.marginRight = '3px';
      b.style.height = '22px';
      b.onclick = function () { stash(); curFile = nm; loadOne(); };
      tabs.appendChild(b);
    })(names[i]);
  }

  function stash() { dirty[curFile] = ta.value; }
  function loadOne() {
    var rec = W.fs.read(curFile);
    ta.value = dirty[curFile] !== undefined ? dirty[curFile] : (rec ? rec.text : '');
  }
  function loadAll() { dirty = {}; loadOne(); }
  function saveAll() {
    stash();
    for (var k in dirty) if (dirty.hasOwnProperty(k)) W.fs.write(k, dirty[k]);
    W.alert('SysEdit', '已保存：' + curFile + '（切换过的文件一并保存）');
  }
  function restoreDefault() {
    var d = {
      'WIN.INI': '[windows]\r\nload=\r\nrun=\r\nBeep=yes\r\n\r\n[Desktop]\r\nPattern=(None)\r\nWallpaper=(None)\r\n',
      'SYSTEM.INI': '[boot]\r\nshell=progman.exe\r\ndrivers=mmsystem.dll\r\n\r\n[386Enh]\r\nEMMExclude=A000-C7FF\r\n',
      'AUTOEXEC.BAT': '@ECHO OFF\r\nPROMPT $P$G\r\nPATH C:\\WINDOWS;C:\\WINDOWS\\SYSTEM\r\n',
      'CONFIG.SYS': 'DEVICE=C:\\WINDOWS\\HIMEM.SYS\r\nFILES=30\r\nBUFFERS=10\r\n'
    };
    dirty[curFile] = d[curFile] || '';
    ta.value = dirty[curFile];
  }
  loadOne();
  return win;
};

/* ==================== 注册表编辑器 ==================== */
W.apps.regedit = function (opts) {
  var win = W.createWin({
    title: '注册表编辑器', app: 'regedit', w: 600, h: 420, mem: 96,
    x: opts && opts.x, y: opts && opts.y,
    menu: [
      { label: '注册表(R)', items: [
        { label: '新建键…', fn: newKey },
        { label: '新建字符串值…', fn: newVal },
        { label: '删除…', fn: delSel },
        { label: '只读保护（开/关）', fn: toggleRO },
        '-',
        { label: '导出全部 .REG…', fn: function () { exportReg(false); } },
        { label: '导出所选分支…', fn: function () { exportReg(true); } },
        { label: '导入 .REG（合并）…', fn: function () { importReg(false); } },
        { label: '导入 .REG（替换同名键）…', fn: function () { importReg(true); } },
        { label: '搜索…', fn: search }
      ] },
      { label: '帮助(H)', items: [{ label: '帮助主题', key: 'F1', fn: function () { W.launch('help', { topic: 'regedit' }); } }] }
    ]
  });

  var box = W.el('div');
  box.style.padding = '4px';
  box.style.height = '100%';
  win.body.appendChild(box);
  var bar = W.el('div');
  bar.innerHTML = '只读保护：<b id="roState">关</b>';
  box.appendChild(bar);

  var main = W.el('div');
  main.style.marginTop = '4px';
  box.appendChild(main);

  var left = W.el('div', 'sunken');
  left.style.cssFloat = 'left';
  left.style.width = '46%';
  left.style.height = '290px';
  left.style.overflow = 'auto';
  left.style.background = '#fff';
  main.appendChild(left);

  var right = W.el('div', 'sunken');
  right.style.cssFloat = 'right';
  right.style.width = '50%';
  right.style.height = '290px';
  right.style.overflow = 'auto';
  right.style.background = '#fff';
  main.appendChild(right);

  function defs() {
    return {
      'HKEY_CLASSES_ROOT': { '.txt': 'txtfile', '.bmp': 'Paint.Picture', '.exe': 'exefile' },
      'HKEY_CURRENT_USER': {
        'Control Panel': { 'Desktop': { 'Wallpaper': '(None)', 'Pattern': '(None)' }, 'Mouse': { 'DoubleClickSpeed': '500' } },
        'Software': { 'Win31Web': { 'Version': W.VERSION, 'User': W.uid } }
      },
      'HKEY_LOCAL_MACHINE': {
        'Software': { 'Microsoft': { 'Windows': { 'Version': '3.10', 'ProductName': 'Windows 3.1 网页版' } } },
        'Enum': { 'DISPLAY': { 'Default': 'VGA' } }
      }
    };
  }
  var reg = W.load('registry', null) || defs();
  var ro = W.get('reg.ro', '0') === '1';
  var selPath = [], selKey = -1;

  function pathStr() { return selPath.join('\\'); }
  function nodeAt(path) {
    var p = path.split('\\'), n = reg, i;
    for (i = 0; i < p.length; i++) { if (!n || !n[p[i]]) return null; n = n[p[i]]; }
    return n;
  }

  function render() {
    W.$('roState').innerHTML = ro ? '开' : '关';
    var html = '', keys = ['HKEY_CLASSES_ROOT', 'HKEY_CURRENT_USER', 'HKEY_LOCAL_MACHINE'], i;
    for (i = 0; i < keys.length; i++) {
      html += '<div style="padding:2px 0;cursor:pointer" data-path="' + keys[i] + '">▸ ' + keys[i] + '</div>';
      if (selPath[0] === keys[i]) {
        html += subTree(reg[keys[i]], keys[i], 1);
      }
    }
    left.innerHTML = html;
    var ds = left.getElementsByTagName('div');
    for (i = 0; i < ds.length; i++) {
      (function (d) {
        d.onclick = function () {
          selPath = d.getAttribute('data-path').split('\\');
          renderRight();
        };
      })(ds[i]);
    }
    renderRight();
  }

  function subTree(node, base, depth) {
    var html = '', k;
    for (k in node) {
      if (!node.hasOwnProperty(k)) continue;
      var p = base + '\\' + k;
      if (typeof node[k] === 'object') {
        html += '<div style="padding:2px 0 2px ' + (depth * 12) + 'px;cursor:pointer' + (pathStr() === p ? ';background:#000080;color:#fff' : '') + '" data-path="' + p + '">▸ ' + W.esc(k) + '</div>';
        if (pathStr().indexOf(p) === 0) html += subTree(node[k], p, depth + 1);
      } else {
        html += '<div style="padding:2px 0 2px ' + (depth * 12) + 'px;color:#008000" data-path="' + p + '">' + W.esc(k) + ' = ' + W.esc(node[k]) + '</div>';
      }
    }
    return html;
  }

  function renderRight() {
    var n = nodeAt(pathStr()), html = '<div style="padding:4px;background:#c0c0c0">' + W.esc(pathStr() || '(根)') + '</div>';
    html += '<table class="tlist" cellspacing="0" cellpadding="0" style="width:100%">';
    if (n) {
      for (var k in n) {
        if (!n.hasOwnProperty(k)) continue;
        var v = n[k];
        html += '<tr><td style="width:45%">' + W.esc(k) + '</td><td>' + (typeof v === 'object' ? '(键)' : W.esc(v)) + '</td></tr>';
      }
    } else html += '<tr><td style="padding:8px">选择一个键。</td></tr>';
    html += '</table>';
    right.innerHTML = html;
    var trs = right.getElementsByTagName('tr'), i;
    for (i = 0; i < trs.length; i++) {
      (function (tr, idx) {
        tr.onclick = function () {
          selKey = idx;
          var rows = right.getElementsByTagName('tr'), j;
          for (j = 0; j < rows.length; j++) rows[j].className = (j === idx ? 'on' : '');
          if (tr.getElementsByTagName('td').length > 1) {
            var nm = tr.getElementsByTagName('td')[0].innerHTML;
            W.prompt('编辑值', nm + ' 的值：', tr.getElementsByTagName('td')[1].innerHTML, function (v) {
              if (ro) { W.alert('注册表', '只读保护已打开，先关掉再改。'); return; }
              var nn = nodeAt(pathStr());
              if (nn && typeof nn[nm] !== 'object') { nn[nm] = v; W.save('registry', reg); render(); }
            });
          }
        };
      })(trs[i], i);
    }
  }

  function newKey() {
    if (ro) { W.alert('注册表', '只读保护已打开。'); return; }
    W.prompt('新建键', '键名：', 'NewKey', function (v) {
      var n = nodeAt(pathStr() || 'HKEY_CURRENT_USER');
      if (!n) return;
      n[W.trim(v)] = {};
      W.save('registry', reg); render();
    });
  }
  function newVal() {
    if (ro) { W.alert('注册表', '只读保护已打开。'); return; }
    W.prompt('新建字符串值', '值名：', 'NewValue', function (k) {
      W.prompt('新建字符串值', '数据：', '', function (v) {
        var n = nodeAt(pathStr() || 'HKEY_CURRENT_USER');
        if (!n) return;
        n[W.trim(k)] = v;
        W.save('registry', reg); render();
      });
    });
  }
  function delSel() {
    if (ro) { W.alert('注册表', '只读保护已打开。'); return; }
    if (!selPath.length) { W.alert('注册表', '先选择一个键或值。'); return; }
    var parent = nodeAt(selPath.slice(0, selPath.length - 1).join('\\'));
    var nm = selPath[selPath.length - 1];
    W.confirm('删除', '确定删除 ' + pathStr() + ' ？', function () {
      if (parent) delete parent[nm];
      W.save('registry', reg);
      selPath = selPath.slice(0, selPath.length - 1);
      render();
    });
  }
  function toggleRO() { ro = !ro; W.set('reg.ro', ro ? '1' : '0'); render(); }

  /* 清单第 36 项：REGEDIT5 文本，DWORD 用 dword: 前缀，字符串照旧加引号 */
  function regEsc(v) {
    return String(v).replace(/\\/g, '\\\\').replace(/"/g, '\\"');
  }
  function isDword(v) {
    return typeof v === 'string' && /^\d+$/.test(v) && parseInt(v, 10) >= 0 && parseInt(v, 10) <= 4294967295;
  }
  function dwordHex(v) {
    var h = parseInt(v, 10).toString(16).toLowerCase(), i;
    while (h.length < 8) h = '0' + h;
    return h;
  }
  function walkOut(node, base, lines) {
    var k, subs = [], vals = 0;
    lines.push('[' + base + ']');
    for (k in node) {
      if (!node.hasOwnProperty(k)) continue;
      if (typeof node[k] === 'object') { subs.push(k); continue; }
      if (isDword(node[k])) lines.push('"' + regEsc(k) + '"=dword:' + dwordHex(node[k]));
      else lines.push('"' + regEsc(k) + '"="' + regEsc(node[k]) + '"');
      vals++;
    }
    if (!vals) lines.push('@=""');
    lines.push('');
    for (k = 0; k < subs.length; k++) walkOut(node[subs[k]], base + '\\' + subs[k], lines);
  }

  function exportReg(onlySel) {
    var lines = ['Windows Registry Editor Version 5.00', ''];
    var base = onlySel ? pathStr() : '';
    if (onlySel) {
      var n = nodeAt(base);
      if (!n) { W.alert('导出', '先选择一个键。'); return; }
      walkOut(n, base, lines);
    } else {
      var k;
      for (k in reg) if (reg.hasOwnProperty(k)) walkOut(reg[k], k, lines);
    }
    var nm = onlySel ? 'SELECT.REG' : 'EXPORT.REG';
    W.fs.write(nm, lines.join('\r\n'));
    W.fs.touchArc && W.fs.touchArc('C', '', nm);
    var keys = 0, i;
    for (i = 0; i < lines.length; i++) if (lines[i].charAt(0) === '[') keys++;
    W.alert('导出', '已导出 C:\\' + nm + '\n共 ' + keys + ' 个键、' + (lines.length - keys) + ' 行内容（REGEDIT5 格式）。');
  }

  /* 支持：[@Key] 建键、[-Key] 删键、@=默认值、dword:、hex: 跳过并计数 */
  function importReg(replaceKeys) {
    var name = 'EXPORT.REG';
    var rec = W.fs.read(name);
    if (!rec) { W.alert('导入', 'C: 盘没有 EXPORT.REG（可先导出一份再改）。'); return; }
    var raw = rec.text.split(/\r?\n/), i, cur = null, nVal = 0, nKey = 0, nSkip = 0, nDel = 0;
    for (i = 0; i < raw.length; i++) {
      var L = W.trim(raw[i]);
      if (!L || L.charAt(0) === ';') continue;
      if (/^Windows Registry Editor/i.test(L) || /^REGEDIT4$/i.test(L)) continue;
      if (L.charAt(0) === '[') {
        var body = L.substring(1, L.length - 1);
        var del = body.charAt(0) === '-';
        if (del) body = body.substring(1);
        var p2 = body.split('\\'), j;
        cur = reg;
        for (j = 0; j < p2.length; j++) {
          if (del && j === p2.length - 1) { if (cur[p2[j]]) { delete cur[p2[j]]; nDel++; } cur = null; break; }
          if (replaceKeys && j === p2.length - 1) cur[p2[j]] = {};
          if (!cur[p2[j]]) cur[p2[j]] = {};
          cur = cur[p2[j]];
          if (typeof cur !== 'object') { cur = null; break; }
        }
        if (cur && !del) nKey++;
        continue;
      }
      if (!cur || L.indexOf('=') < 0) continue;
      var eq = L.indexOf('=');
      var nm = L.substring(0, eq);
      var val = L.substring(eq + 1);
      if (nm === '@') nm = '(默认)';
      else nm = nm.replace(/^"|"$/g, '').replace(/\\"/g, '"');
      if (/^dword:/i.test(val)) {
        cur[nm] = String(parseInt(val.substring(6), 16));
        nVal++;
      } else if (/^hex/i.test(val)) {
        nSkip++;                      /* 二进制值网页版不落地，只统计 */
      } else {
        cur[nm] = val.replace(/^"|"$/g, '').replace(/\\"/g, '"').replace(/\\\\/g, '\\');
        nVal++;
      }
    }
    W.save('registry', reg);
    render();
    W.alert('导入', '已合并 ' + nKey + ' 个键、写入 ' + nVal + ' 个值' +
      (nDel ? '、删除 ' + nDel + ' 个键' : '') + (nSkip ? '、跳过 ' + nSkip + ' 个二进制值（hex）' : '') + '。');
  }

  function search() {
    W.prompt('搜索', '搜索键名或值：', '', function (q) {
      q = String(q).toLowerCase();
      var hit = [];
      function walk(node, base) {
        for (var k in node) {
          if (!node.hasOwnProperty(k)) continue;
          if (k.toLowerCase().indexOf(q) >= 0) hit.push(base + '\\' + k);
          if (typeof node[k] === 'object') walk(node[k], base + '\\' + k);
        }
      }
      for (var k in reg) if (reg.hasOwnProperty(k)) walk(reg[k], k);
      W.alert('搜索结果', hit.length ? hit.slice(0, 20).join('\n') : '没有找到。');
    });
  }

  render();
  /* 自测钩子：导出/导入/读回 */
  win.data.exp = exportReg;
  win.data.imp = importReg;
  win.data.pick = function (pth) { selPath = String(pth).split('\\'); render(); return pathStr(); };
  win.data.reg = function () { return W.load('registry', {}); };
  return win;
};

/* ==================== 我的电脑 ==================== */
W.apps.mycomp = function (opts) {
  var win = W.createWin({
    title: '我的电脑', app: 'mycomp', w: 360, h: 260, mem: 48,
    x: opts && opts.x, y: opts && opts.y,
    menu: [{ label: '帮助(H)', items: [{ label: '帮助主题', key: 'F1', fn: function () { W.launch('help', { topic: 'mycomp' }); } }] }]
  });
  var box = W.el('div');
  box.style.padding = '14px';
  win.body.appendChild(box);
  var defs = [['C:', '虚拟盘（你的文档）'], ['A:', '软盘 1.44MB']];
  for (var i = 0; i < defs.length; i++) {
    (function (d) {
      var row = W.el('div');
      row.style.marginBottom = '10px';
      row.style.cursor = 'pointer';
      row.innerHTML = '<div class="box" style="width:34px;height:34px;background:#c0c0c0;float:left;margin-right:8px">盘</div>' +
        '<div><b>' + d[0] + '</b><br><span style="color:#404040">' + d[1] + '</span></div>';
      row.onclick = function () { W.launch('files'); };
      box.appendChild(row);
    })(defs[i]);
  }
  return win;
};

/* ==================== 打印管理器 ==================== */
W.printJobs = [];
W.printDoc = function (title, text) {
  var lines = String(text || '').split(/\r?\n/), pages = Math.max(1, Math.ceil(lines.length / 45));
  var job = { id: 'J' + (W.printJobs.length + 1), title: title, pages: pages, state: '等待', time: W.dateStr() };
  W.printJobs.push(job);
  W.alert('打印', '已送入打印队列：' + title + '（' + pages + ' 页）\n打开“打印管理器”可以查看或暂停。');
  var w = null, i;
  for (i = 0; i < W.wins.length; i++) if (W.wins[i].app === 'printman') w = W.wins[i];
  if (w && w.data.render) w.data.render();
};
W.apps.printman = function (opts) {
  var win = W.createWin({
    title: '打印管理器', app: 'printman', w: 520, h: 320, mem: 64,
    x: opts && opts.x, y: opts && opts.y,
    menu: [
      { label: '查看(V)', items: [
        { label: '暂停队列', fn: function () { for (var i = 0; i < W.printJobs.length; i++) if (W.printJobs[i].state === '等待') W.printJobs[i].state = '已暂停'; render(); } },
        { label: '继续队列', fn: function () { for (var i = 0; i < W.printJobs.length; i++) if (W.printJobs[i].state === '已暂停') W.printJobs[i].state = '等待'; render(); } },
        { label: '清除已完成', fn: function () { clearDone(); } }
      ] },
      { label: '帮助(H)', items: [{ label: '帮助主题', key: 'F1', fn: function () { W.launch('help', { topic: 'printman' }); } }] }
    ]
  });
  var box = W.el('div');
  box.style.padding = '4px';
  win.body.appendChild(box);
  var list = W.el('div', 'sunken');
  list.style.background = '#fff';
  list.style.height = '240px';
  list.style.overflow = 'auto';
  box.appendChild(list);

  function clearDone() {
    var out = [], i;
    for (i = 0; i < W.printJobs.length; i++) if (W.printJobs[i].state !== '完成') out.push(W.printJobs[i]);
    W.printJobs = out; render();
  }

  function render() {
    var html = '<table class="tlist" width="100%" cellspacing="0" cellpadding="0">';
    html += '<tr><th align="left">文档</th><th>页数</th><th>状态</th><th>时间</th></tr>';
    var i;
    for (i = 0; i < W.printJobs.length; i++) {
      var j = W.printJobs[i];
      html += '<tr data-i="' + i + '"><td>' + W.esc(j.title) + '</td><td align="center">' + j.pages + '</td><td align="center">' + j.state + '</td><td align="center">' + j.time + '</td></tr>';
    }
    if (!W.printJobs.length) html += '<tr><td colspan="4" style="padding:10px;color:#606060">打印队列是空的。</td></tr>';
    html += '</table>';
    list.innerHTML = html;
    var trs = list.getElementsByTagName('tr');
    for (i = 1; i < trs.length; i++) {
      (function (tr, idx) {
        tr.onclick = function () { printOne(idx); };
      })(trs[i], i);
    }
  }
  function printOne(idx) {
    var j = W.printJobs[idx - 1];
    if (!j) return;
    W.confirm('打印', '文档：' + j.title + '\n页数：' + j.pages + '\n\n现在打印吗？', function () {
      j.state = '完成';
      render();
    });
  }

  win.data.render = render;
  render();
  return win;
};

/* ==================== 字体查看器 ==================== */
W.apps.fontview = function (opts) {
  var win = W.createWin({
    title: '字体查看器', app: 'fontview', w: 480, h: 340, mem: 48,
    x: opts && opts.x, y: opts && opts.y,
    menu: [{ label: '帮助(H)', items: [{ label: '帮助主题', key: 'F1', fn: function () { W.launch('help', { topic: 'fontview' }); } }] }]
  });
  var box = W.el('div');
  box.style.padding = '6px';
  win.body.appendChild(box);
  var fonts = ['SimSun 宋体', 'SimHei 黑体', 'KaiTi 楷体', 'FangSong 仿宋', 'Microsoft YaHei 微软雅黑',
    'Arial', 'Times New Roman', 'Courier New', 'Verdana', 'Georgia'];
  var html = '', i;
  for (i = 0; i < fonts.length; i++) {
    var nm = fonts[i].split(' ')[0];
    html += '<div style="border-bottom:1px solid #d0d0d0;padding:4px 0">' +
      '<div style="font-size:11px;color:#404040">' + W.esc(fonts[i]) + '</div>' +
      '<div style="font-family:\'' + nm + '\';font-size:16px">Windows 3.1 字体预览 ABCabc 123</div></div>';
  }
  box.innerHTML = html;
  return win;
};

/* ==================== 系统信息 ==================== */
W.apps.sysinfo = function (opts) {
  var win = W.createWin({
    title: '系统信息', app: 'sysinfo', w: 500, h: 400, mem: 48,
    x: opts && opts.x, y: opts && opts.y,
    menu: [
      { label: '文件(F)', items: [
        { label: '复制报告', fn: function () { W.clip.set(report()); W.alert('系统信息', '报告已复制到剪贴板。'); } },
        { label: '导出文本…', fn: function () { W.fs.write('SYSINFO.TXT', report()); W.alert('系统信息', '已导出 C:\\SYSINFO.TXT'); } }
      ] },
      { label: '帮助(H)', items: [{ label: '帮助主题', key: 'F1', fn: function () { W.launch('help', { topic: 'sysinfo' }); } }] }
    ]
  });
  var box = W.el('div');
  box.style.padding = '6px';
  win.body.appendChild(box);
  var view = W.el('pre');
  view.style.background = '#fff';
  view.style.border = '1px solid #808080';
  view.style.height = '320px';
  view.style.overflow = 'auto';
  view.style.padding = '6px';
  view.style.fontSize = '12px';
  box.appendChild(view);

  function report() {
    var u = W.fs.usage(), vp = W.viewport();
    var lines = [
      'Windows 3.1 桌面模拟器 · 网页版',
      '版本：' + W.VERSION + '（构建 ' + W.BUILD_DATE + '）',
      '',
      '【系统】',
      '  用户代理：' + (navigator.userAgent || ''),
      '  平台：' + (navigator.platform || ''),
      '  语言：' + (navigator.language || navigator.userLanguage || ''),
      '  屏幕：' + (screen.width || 0) + '×' + (screen.height || 0) + '，可视区 ' + vp.w + '×' + vp.h,
      '  像素比：' + (window.devicePixelRatio || 1),
      '',
      '【存储】',
      '  后端：' + W.store.kind(),
      '  身份：' + W.uid,
      '  文件：' + u.count + ' 个，' + u.bytes + ' 字节',
      '  回收站：' + W.fs.trash().length + ' 项',
      '',
      '【资源】',
      '  窗口：' + W.wins.length + ' 个',
      '  内存估算：' + (function () { var m = 0, i; for (i = 0; i < W.wins.length; i++) m += W.wins[i].memKB || 0; return m; })() + ' KB',
      '  GDI：' + (W.wins.length * 6 + 12) + ' / 1200',
      '  USER：' + (W.wins.length * 3 + 20) + ' / 1200',
      '',
      '【网络】',
      '  局域网共享：已停用（网页版不提供任何网络共享）'
    ];
    return lines.join('\n');
  }
  view.innerHTML = W.esc(report());
  return win;
};

/* ==================== Windows 版本 ==================== */
W.apps.winver = function (opts) {
  var win = W.Win31 ? null : W.createWin({
    title: 'Windows 版本', app: 'winver', w: 400, h: 260, mem: 32, resizable: false,
    x: opts && opts.x, y: opts && opts.y
  });
  var box = W.el('div');
  box.style.padding = '16px';
  box.style.textAlign = 'center';
  box.innerHTML = '<div style="font-size:20px;font-weight:bold;letter-spacing:1px">Windows 3.1</div>' +
    '<div style="margin-top:6px">桌面模拟器 · 网页版</div>' +
    '<div style="margin-top:14px">版本 ' + W.VERSION + '</div>' +
    '<div>构建日期 ' + W.BUILD_DATE + '</div>' +
    '<div style="margin-top:14px;color:#404040">本产品在浏览器里原生实现，<br>不包含任何网络共享功能。</div>' +
    '<div style="margin-top:16px"><button class="btn pri" id="wvOk">确定</button></div>';
  win.body.appendChild(box);
  W.$('wvOk').onclick = function () { win.close(); };
  return win;
};
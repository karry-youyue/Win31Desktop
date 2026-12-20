/* ==========================================================================
   Win31Web · apps5.js
   系统工具：磁盘碎片整理 / 磁盘扫描 / 声音方案 / 系统监视器 / Dr.Watson
            字体安装 / 插件管理器 / 脚本播放器 / PIF 编辑器 / 对象包装器
            系统配置 / 打印机安装向导 / 音量控制 / MIDI 映射器 / CD 播放器
   其它：下载管理器 / 拼音输入法 / 宏记录器 / 录音机 / 媒体播放器
        日历 / 卡片盒 / IE 浏览器 / 聊天 / 造字程序 / 消息监视器 / 窗口探测器
   ========================================================================== */

/* ==================== 磁盘碎片整理 ==================== */
W.apps.defrag = function (opts) {
  var win = W.createWin({
    title: '磁盘碎片整理程序', app: 'defrag', w: 480, h: 340, mem: 48,
    x: opts && opts.x, y: opts && opts.y,
    menu: [{ label: '帮助(H)', items: [{ label: '帮助主题', key: 'F1', fn: function () { W.launch('help', { topic: 'defrag' }); } }] }]
  });
  var box = W.el('div');
  box.style.padding = '8px';
  win.body.appendChild(box);
  var info = W.el('div');
  info.innerHTML = '驱动器 C:　虚拟盘';
  box.appendChild(info);
  var bar = W.el('div', 'sunken');
  bar.style.height = '26px';
  bar.style.background = '#fff';
  bar.style.marginTop = '8px';
  bar.style.position = 'relative';
  box.appendChild(bar);
  var fill = W.el('div');
  fill.style.position = 'absolute';
  fill.style.left = '0'; fill.style.top = '0';
  fill.style.height = '26px';
  fill.style.width = '0%';
  fill.style.background = '#000080';
  bar.appendChild(fill);
  var map = W.el('div');
  map.style.marginTop = '8px';
  map.style.height = '120px';
  map.style.background = '#000';
  map.style.overflow = 'hidden';
  box.appendChild(map);
  var log = W.el('div');
  log.style.marginTop = '6px';
  log.style.fontSize = '12px';
  box.appendChild(log);

  var running = false, pct = 0, t = null;

  function drawMap() {
    var html = '', i;
    for (i = 0; i < 320; i++) {
      var used = (i * 7 % 11) < 6;
      html += '<span style="float:left;width:6px;height:6px;background:' + (used ? '#00c000' : '#101010') + '"></span>';
    }
    map.innerHTML = html;
  }
  drawMap();

  function start() {
    if (running) return;
    running = true; pct = 0;
    log.innerHTML = '正在分析 C: ...';
    t = setInterval(function () {
      pct += 5;
      if (pct > 100) pct = 100;
      fill.style.width = pct + '%';
      log.innerHTML = '正在整理：' + pct + '%　已移动 ' + Math.floor(pct * 1.6) + ' 个簇';
      if (pct >= 100) {
        clearInterval(t); running = false;
        var u = W.fs.usage();
        log.innerHTML = '整理完成。检查了 ' + u.count + ' 个文件，' + u.bytes + ' 字节；碎片率 0%。';
        drawMap();
      }
    }, 120);
  }
  var b = W.el('button', 'btn pri');
  b.innerHTML = '开始整理';
  b.style.marginTop = '8px';
  b.onclick = start;
  box.appendChild(b);
  win.onClose = function () { if (t) clearInterval(t); return true; };
  return win;
};

/* ==================== 磁盘扫描 ==================== */
W.apps.scandisk = function (opts) {
  var win = W.createWin({
    title: '磁盘扫描程序', app: 'scandisk', w: 480, h: 340, mem: 48,
    x: opts && opts.x, y: opts && opts.y,
    menu: [{ label: '帮助(H)', items: [{ label: '帮助主题', key: 'F1', fn: function () { W.launch('help', { topic: 'scandisk' }); } }] }]
  });
  var box = W.el('div');
  box.style.padding = '8px';
  win.body.appendChild(box);
  var view = W.el('div', 'sunken');
  view.style.background = '#fff';
  view.style.height = '220px';
  view.style.overflow = 'auto';
  view.style.padding = '6px';
  view.style.fontSize = '12px';
  view.style.whiteSpace = 'pre';
  box.appendChild(view);
  var b = W.el('button', 'btn pri');
  b.innerHTML = '开始检查';
  b.style.marginTop = '6px';
  box.appendChild(b);
  var fix = W.el('button', 'btn');
  fix.innerHTML = '修复发现的问题';
  fix.style.margin = '6px 0 0 6px';
  box.appendChild(fix);

  var issues = [];
  function scan() {
    var lines = [], v = W.fs.list('C'), i, names = {};
    issues = [];
    lines.push('正在检查驱动器 C: ...');
    lines.push('  目录 ' + W.fs.dirs().length + ' 个，文件 ' + v.length + ' 个');
    for (i = 0; i < v.length; i++) {
      var up = v[i].name.toUpperCase();
      if (names[up]) { issues.push('重复文件名：' + v[i].name); lines.push('  × 重复文件名 ' + v[i].name); }
      names[up] = 1;
      if (!v[i].isdir && v[i].size === 0 && v[i].text === '') { issues.push('空文件：' + v[i].name); lines.push('  ! 空文件 ' + v[i].name); }
    }
    lines.push('');
    lines.push(issues.length ? '发现 ' + issues.length + ' 个问题。' : '没有发现问题，磁盘状态良好。');
    view.innerHTML = W.esc(lines.join('\n'));
  }
  b.onclick = scan;
  fix.onclick = function () {
    if (!issues.length) { W.alert('磁盘扫描', '没有需要修复的问题。'); return; }
    var n = 0, i;
    for (i = 0; i < issues.length; i++) {
      var nm = issues[i].split('：')[1];
      if (nm && issues[i].indexOf('空文件') === 0) { W.fs.del(nm); n++; }
    }
    W.alert('磁盘扫描', '已修复 ' + n + ' 个问题（空文件已移入回收站）。');
    scan();
  };
  scan();
  return win;
};

/* ==================== 声音方案 ==================== */
W.sound = (function () {
  var actx = null;
  function beep(freq, dur) {
    try {
      if (!actx) {
        var AC = window.AudioContext || window.webkitAudioContext;
        if (!AC) return false;
        actx = new AC();
      }
      var o = actx.createOscillator(), g = actx.createGain();
      o.type = 'sine';
      o.frequency.value = freq || 880;
      g.gain.value = 0.15;
      o.connect(g);
      g.connect(actx.destination);
      o.start();
      setTimeout(function () { try { o.stop(); } catch (e) { } }, dur || 160);
      return true;
    } catch (e) { return false; }
  }
  return { beep: beep };
})();

W.apps.soundscheme = function (opts) {
  var scheme = W.load('sound.scheme', {
    '启动': 'CHIMES.WAV', '退出 Windows': 'TADA.WAV', '错误': 'CHORD.WAV',
    '默认提示': 'DING.WAV', '菜单弹出': 'NONE'
  });
  var win = W.createWin({
    title: '声音', app: 'soundscheme', w: 460, h: 320, mem: 32,
    x: opts && opts.x, y: opts && opts.y,
    menu: [{ label: '帮助(H)', items: [{ label: '帮助主题', key: 'F1', fn: function () { W.launch('help', { topic: 'soundscheme' }); } }] }]
  });
  var box = W.el('div');
  box.style.padding = '6px';
  win.body.appendChild(box);
  var list = W.el('div', 'sunken');
  list.style.background = '#fff';
  list.style.height = '190px';
  list.style.overflow = 'auto';
  box.appendChild(list);

  function render() {
    var html = '<table class="tlist" width="100%" cellspacing="0" cellpadding="0"><tr><th align="left">事件</th><th align="left">声音</th></tr>', k;
    for (k in scheme) if (scheme.hasOwnProperty(k)) {
      html += '<tr data-k="' + W.esc(k) + '"><td>' + W.esc(k) + '</td><td>' + W.esc(scheme[k]) + '</td></tr>';
    }
    html += '</table>';
    list.innerHTML = html;
    var trs = list.getElementsByTagName('tr'), i;
    for (i = 1; i < trs.length; i++) {
      (function (tr) {
        tr.onclick = function () { W.sound.beep(700 + Math.random() * 500, 180); };
      })(trs[i]);
    }
  }
  var bar = W.el('div');
  bar.style.marginTop = '6px';
  box.appendChild(bar);
  var b1 = W.el('button', 'btn');
  b1.innerHTML = '试听';
  b1.onclick = function () { W.sound.beep(880, 200); };
  bar.appendChild(b1);
  var b2 = W.el('button', 'btn');
  b2.innerHTML = '更换声音…';
  b2.onclick = function () {
    W.prompt('更换声音', '事件名：', '启动', function (ev) {
      W.prompt('更换声音', 'WAV 文件名（NONE 表示无声）：', 'CHIMES.WAV', function (f) {
        scheme[ev] = String(f).toUpperCase();
        W.save('sound.scheme', scheme);
        render();
      });
    });
  };
  bar.appendChild(b2);
  render();
  return win;
};

/* ==================== 系统监视器 ==================== */
W.apps.sysmon = function (opts) {
  var win = W.createWin({
    title: '系统监视器', app: 'sysmon', w: 460, h: 320, mem: 48,
    x: opts && opts.x, y: opts && opts.y,
    menu: [
      { label: '查看(V)', items: [
        { label: 'GDI 资源', fn: function () { show.gdi = !show.gdi; } },
        { label: 'USER 资源', fn: function () { show.user = !show.user; } },
        { label: '内存', fn: function () { show.mem = !show.mem; } }
      ] },
      { label: '帮助(H)', items: [{ label: '帮助主题', key: 'F1', fn: function () { W.launch('help', { topic: 'sysmon' }); } }] }
    ]
  });
  var box = W.el('div');
  box.style.padding = '6px';
  win.body.appendChild(box);
  var view = W.el('div');
  view.style.background = '#000';
  view.style.height = '220px';
  view.style.position = 'relative';
  box.appendChild(view);
  var legend = W.el('div');
  legend.style.fontSize = '11px';
  legend.style.marginTop = '4px';
  box.appendChild(legend);

  var show = { gdi: true, user: true, mem: true };
  var hist = { gdi: [], user: [], mem: [] };
  var t = null;

  function sample() {
    var mem = 0, i;
    for (i = 0; i < W.wins.length; i++) mem += W.wins[i].memKB || 0;
    var g = W.wins.length * 6 + 12, u = W.wins.length * 3 + 20;
    hist.gdi.push(g / 1200); if (hist.gdi.length > 40) hist.gdi.shift();
    hist.user.push(u / 1200); if (hist.user.length > 40) hist.user.shift();
    hist.mem.push((mem + 256) / 5120); if (hist.mem.length > 40) hist.mem.shift();
    draw(g, u, mem + 256);
  }

  function draw(g, u, m) {
    var html = '', i, k;
    var series = [['gdi', '#00ff00'], ['user', '#00ffff'], ['mem', '#ffff00']];
    for (k = 0; k < 3; k++) {
      var key = series[k][0];
      if (!show[key]) continue;
      for (i = 1; i < hist[key].length; i++) {
        var x1 = (i - 1) * 10, y1 = 210 - hist[key][i - 1] * 200;
        var x2 = i * 10, y2 = 210 - hist[key][i] * 200;
        var len = Math.sqrt((x2 - x1) * (x2 - x1) + (y2 - y1) * (y2 - y1));
        var ang = Math.atan2(y2 - y1, x2 - x1) * 180 / Math.PI;
        html += '<div style="position:absolute;left:' + x1 + 'px;top:' + y1 + 'px;width:' + len + 'px;height:1px;background:' + series[k][1] +
          ';transform:rotate(' + ang + 'deg);transform-origin:0 0"></div>';
      }
    }
    view.innerHTML = html;
    var st = W.idle ? W.idle.stats() : { tasks: 0, ticks: 0, runs: 0, maxMs: 0 };
    legend.innerHTML = '<span style="color:#00ff00">■ GDI ' + g + '/1200</span>　' +
      '<span style="color:#00ffff">■ USER ' + u + '/1200</span>　' +
      '<span style="color:#ffff00">■ 内存 ' + m + ' KB</span>　窗口 ' + W.wins.length +
      '<br><span style="color:#808080">调度器：' + st.tasks + ' 个周期任务 · ' + st.ticks + ' 帧 · ' + st.runs +
      ' 次执行 · 单次最长 ' + st.maxMs + ' ms</span>';
  }

  sample();
  if (W.idle) W.idle.every('sysmon.sample', 1000, function () {
    if (win.closed) { W.idle.un('sysmon.sample'); return; }
    sample();
  });
  win.onClose = function () { if (W.idle) W.idle.un('sysmon.sample'); return true; };
  return win;
};

/* ==================== Dr.Watson ==================== */
W.apps.drwatson = function (opts) {
  var win = W.createWin({
    title: 'Dr.Watson', app: 'drwatson', w: 520, h: 400, mem: 48,
    x: opts && opts.x, y: opts && opts.y,
    menu: [
      { label: '文件(F)', items: [
        { label: '保存诊断信息…', fn: function () { W.fs.write('DRWATSON.TXT', dump()); W.alert('Dr.Watson', '已保存 C:\\DRWATSON.TXT'); } },
        { label: '刷新', fn: function () { view.value = dump(); } }
      ] },
      { label: '帮助(H)', items: [{ label: '帮助主题', key: 'F1', fn: function () { W.launch('help', { topic: 'drwatson' }); } }] }
    ]
  });
  var box = W.el('div');
  box.style.padding = '4px';
  win.body.appendChild(box);
  var view = W.el('textarea');
  view.style.width = '100%';
  view.style.height = '320px';
  view.style.fontFamily = 'Consolas, monospace';
  view.style.fontSize = '12px';
  box.appendChild(view);

  function dump() {
    var l = ['Dr.Watson 诊断报告 ' + W.dateStr(), '', '【已加载模块】'];
    var mods = ['KERNEL.EXE', 'USER.EXE', 'GDI.EXE', 'SHELL.DLL', 'WIN31WEB.JS', 'SHELL.JS'];
    var i;
    for (i = 0; i < mods.length; i++) l.push('  ' + mods[i]);
    l.push('');
    l.push('【窗口】');
    for (i = 0; i < W.wins.length; i++) l.push('  #' + (i + 1) + ' ' + W.wins[i].title + ' [' + W.wins[i].app + '] ' + W.wins[i].w + 'x' + W.wins[i].h);
    l.push('');
    l.push('【窗口日志（最近 40 条）】');
    var from = Math.max(0, W.logBuf.length - 40);
    for (i = from; i < W.logBuf.length; i++) l.push('  ' + W.logBuf[i]);
    l.push('');
    l.push('【存储】后端 ' + W.store.kind() + '，文件 ' + W.fs.usage().count + ' 个');
    return l.join('\r\n');
  }
  view.value = dump();
  return win;
};

/* ==================== 字体安装 ==================== */
W.apps.fontinstall = function (opts) {
  var inst = W.load('fonts.inst', ['宋体', '黑体', '楷体', '仿宋']);
  var win = W.createWin({
    title: '字体', app: 'fontinstall', w: 440, h: 320, mem: 32,
    x: opts && opts.x, y: opts && opts.y,
    menu: [{ label: '帮助(H)', items: [{ label: '帮助主题', key: 'F1', fn: function () { W.launch('help', { topic: 'fontinstall' }); } }] }]
  });
  var box = W.el('div');
  box.style.padding = '6px';
  win.body.appendChild(box);
  var list = W.el('div', 'sunken');
  list.style.background = '#fff';
  list.style.height = '180px';
  list.style.overflow = 'auto';
  box.appendChild(list);
  var bar = W.el('div');
  bar.style.marginTop = '6px';
  box.appendChild(bar);

  var all = ['宋体', '黑体', '楷体', '仿宋', '微软雅黑', '华文彩云', '隶书', '幼圆', 'Consolas'];
  function render() {
    var html = '<table class="tlist" width="100%" cellspacing="0" cellpadding="0"><tr><th align="left">字体</th><th>状态</th></tr>', i;
    for (i = 0; i < all.length; i++) {
      var on = W.idx(inst, all[i]) >= 0;
      html += '<tr><td style="font-family:\'' + all[i] + '\'">' + W.esc(all[i]) + '</td><td align="center">' + (on ? '已安装' : '未安装') + '</td></tr>';
    }
    html += '</table>';
    list.innerHTML = html;
  }
  var b = W.el('button', 'btn');
  b.innerHTML = '安装所选…';
  b.onclick = function () {
    W.prompt('安装字体', '字体名（' + all.join('/') + '）：', all[0], function (n) {
      if (W.idx(all, n) < 0) { W.alert('字体', '没有这个字体。'); return; }
      if (W.idx(inst, n) < 0) inst.push(n);
      W.save('fonts.inst', inst);
      render();
    });
  };
  bar.appendChild(b);
  var b2 = W.el('button', 'btn');
  b2.innerHTML = '删除所选…';
  b2.onclick = function () {
    W.prompt('删除字体', '字体名：', inst[0] || '', function (n) {
      var k = W.idx(inst, n);
      if (k >= 0) inst.splice(k, 1);
      W.save('fonts.inst', inst);
      render();
    });
  };
  bar.appendChild(b2);
  render();
  return win;
};

/* ==================== 插件管理器 ==================== */
W.apps.pluginmgr = function (opts) {
  var pl = W.load('plugins', [
    { name: '画图滤镜（模糊/锐化）', on: true },
    { name: '记事本语法着色', on: false },
    { name: '文件管理器缩略图', on: true },
    { name: 'PDF 导出器', on: true },
    { name: 'ZIP 读取器', on: false }
  ]);
  var win = W.createWin({
    title: '插件管理器', app: 'pluginmgr', w: 440, h: 300, mem: 32,
    x: opts && opts.x, y: opts && opts.y,
    menu: [{ label: '帮助(H)', items: [{ label: '帮助主题', key: 'F1', fn: function () { W.launch('help', { topic: 'pluginmgr' }); } }] }]
  });
  var box = W.el('div');
  box.style.padding = '6px';
  win.body.appendChild(box);
  var list = W.el('div', 'sunken');
  list.style.background = '#fff';
  list.style.height = '200px';
  list.style.overflow = 'auto';
  box.appendChild(list);

  function render() {
    var html = '<table class="tlist" width="100%" cellspacing="0" cellpadding="0"><tr><th align="left">插件</th><th>状态</th></tr>', i;
    for (i = 0; i < pl.length; i++) {
      html += '<tr data-i="' + i + '"><td>' + W.esc(pl[i].name) + '</td><td align="center">' + (pl[i].on ? '启用' : '停用') + '</td></tr>';
    }
    html += '</table>';
    list.innerHTML = html;
    var trs = list.getElementsByTagName('tr'), k;
    for (k = 1; k < trs.length; k++) {
      (function (tr) {
        tr.onclick = function () {
          var i = parseInt(tr.getAttribute('data-i'), 10);
          pl[i].on = !pl[i].on;
          W.save('plugins', pl);
          render();
        };
      })(trs[k]);
    }
  }
  render();
  return win;
};

/* ==================== 脚本播放器 ==================== */
W.apps.scriptplay = function (opts) {
  var win = W.createWin({
    title: '脚本播放器', app: 'scriptplay', w: 480, h: 360, mem: 48,
    x: opts && opts.x, y: opts && opts.y,
    menu: [
      { label: '文件(F)', items: [
        { label: '打开脚本…', fn: openIt },
        { label: '保存脚本', fn: function () { W.fs.write('SCRIPT.SCR', ta.value); } }
      ] },
      { label: '运行(R)', items: [{ label: '开始播放', fn: function () { play(); } }, { label: '停止', fn: function () { stop(); } }] },
      { label: '帮助(H)', items: [{ label: '帮助主题', key: 'F1', fn: function () { W.launch('help', { topic: 'scriptplay' }); } }] }
    ]
  });
  var box = W.el('div');
  box.style.padding = '4px';
  win.body.appendChild(box);
  var ta = W.el('textarea');
  ta.style.width = '100%';
  ta.style.height = '200px';
  ta.style.fontFamily = 'Consolas, monospace';
  ta.style.fontSize = '12px';
  ta.value = '; Win31 脚本：一行一条命令，以 ; 开头是注释\nVER\nDIR\nMD DEMO\nECHO 你好，脚本播放器\nSTART notepad';
  box.appendChild(ta);
  var out = W.el('div', 'sunken');
  out.style.background = '#fff';
  out.style.height = '90px';
  out.style.overflow = 'auto';
  out.style.padding = '4px';
  out.style.fontSize = '12px';
  out.style.whiteSpace = 'pre';
  out.style.marginTop = '4px';
  box.appendChild(out);

  var timer = null, ctx = { dir: '', drive: 'C', kind: 'cmd', print: function (s) { out.innerHTML += W.esc(s) + '\n'; out.scrollTop = out.scrollHeight; }, clear: function () { out.innerHTML = ''; }, exit: function () { } };

  function openIt() {
    var rec = W.fs.read('SCRIPT.SCR');
    if (!rec) { W.alert('脚本播放器', '找不到 C:\\SCRIPT.SCR'); return; }
    ta.value = rec.text;
  }
  function play() {
    stop();
    out.innerHTML = '';
    var lines = ta.value.split(/\r?\n/), i = 0;
    timer = setInterval(function () {
      while (i < lines.length && (!W.trim(lines[i]) || W.trim(lines[i]).charAt(0) === ';')) i++;
      if (i >= lines.length) { stop(); out.innerHTML += '; 播放完成\n'; return; }
      var cmd = lines[i++];
      out.innerHTML += '> ' + W.esc(cmd) + '\n';
      try { var r = W.shell.run(cmd, ctx); if (r) out.innerHTML += W.esc(r) + '\n'; }
      catch (e) { out.innerHTML += W.esc('错误：' + e.message) + '\n'; }
      out.scrollTop = out.scrollHeight;
    }, 380);
  }
  function stop() { if (timer) { clearInterval(timer); timer = null; } }
  win.onClose = function () { stop(); return true; };
  return win;
};

/* ==================== PIF 编辑器 ==================== */
W.apps.pifedit = function (opts) {
  var pif = W.load('pif', { file: 'NOTEPAD.EXE', title: '记事本', dir: 'C:\\', params: '', mode: '常规窗口', mem: 128 });
  var win = W.createWin({
    title: 'PIF 编辑器', app: 'pifedit', w: 460, h: 360, mem: 32,
    x: opts && opts.x, y: opts && opts.y,
    menu: [{ label: '帮助(H)', items: [{ label: '帮助主题', key: 'F1', fn: function () { W.launch('help', { topic: 'pifedit' }); } }] }]
  });
  var box = W.el('div');
  box.style.padding = '10px';
  win.body.appendChild(box);
  var fields = [['程序文件名', 'file'], ['窗口标题', 'title'], ['工作目录', 'dir'], ['命令行参数', 'params'], ['内存需求(KB)', 'mem']];
  var inputs = {}, i;
  for (i = 0; i < fields.length; i++) {
    (function (f) {
      var row = W.el('div');
      row.style.marginBottom = '8px';
      row.innerHTML = '<span style="display:inline-block;width:110px">' + f[0] + '：</span>';
      var inp = W.el('input');
      inp.className = 'txt';
      inp.style.width = '280px';
      inp.value = pif[f[1]];
      row.appendChild(inp);
      inputs[f[1]] = inp;
      box.appendChild(row);
    })(fields[i]);
  }
  var row2 = W.el('div');
  row2.style.marginBottom = '8px';
  row2.innerHTML = '<span style="display:inline-block;width:110px">运行方式：</span>';
  var sel = W.el('select');
  sel.className = 'txt';
  var modes = ['常规窗口', '最大化', '最小化'];
  for (i = 0; i < modes.length; i++) {
    var o = W.el('option');
    o.value = modes[i]; o.innerHTML = modes[i];
    if (pif.mode === modes[i]) o.selected = true;
    sel.appendChild(o);
  }
  row2.appendChild(sel);
  box.appendChild(row2);
  var bar = W.el('div');
  box.appendChild(bar);
  var b = W.el('button', 'btn pri');
  b.innerHTML = '保存 PIF';
  b.onclick = function () {
    var k;
    for (k in inputs) if (inputs.hasOwnProperty(k)) pif[k] = inputs[k].value;
    pif.mode = sel.value;
    W.save('pif', pif);
    W.fs.write(pif.file.replace(/\.[A-Z]+$/, '') + '.PIF',
      '[PIF]\r\nProgram=' + pif.file + '\r\nTitle=' + pif.title + '\r\nDirectory=' + pif.dir +
      '\r\nParameters=' + pif.params + '\r\nRunMode=' + pif.mode + '\r\nMemory=' + pif.mem);
    W.alert('PIF 编辑器', '已保存 ' + pif.file.replace(/\.[A-Z]+$/, '') + '.PIF');
  };
  bar.appendChild(b);
  return win;
};

/* ==================== 对象包装器 ==================== */
W.apps.packager = function (opts) {
  var win = W.createWin({
    title: '对象包装器', app: 'packager', w: 460, h: 320, mem: 32,
    x: opts && opts.x, y: opts && opts.y,
    menu: [{ label: '帮助(H)', items: [{ label: '帮助主题', key: 'F1', fn: function () { W.launch('help', { topic: 'packager' }); } }] }]
  });
  var box = W.el('div');
  box.style.padding = '8px';
  win.body.appendChild(box);
  box.innerHTML = '<div style="margin-bottom:8px">把一个文件包装成对象（.PKG），可以在写字板里插入，也可以双击打开原文件。</div>';
  var b1 = W.el('button', 'btn');
  b1.innerHTML = '包装文件…';
  b1.onclick = function () {
    var files = W.fs.list('C'), names = [], i;
    for (i = 0; i < files.length; i++) if (!files[i].isdir) names.push(files[i].name);
    W.prompt('包装文件', '文件名：', names[0] || '', function (n) {
      var rec = W.fs.read(n);
      if (!rec) { W.alert('对象包装器', '找不到 ' + n); return; }
      var pkg = 'PKG1\r\nTARGET=' + rec.name + '\r\nSIZE=' + rec.size + '\r\n\r\n' + rec.text;
      W.fs.write(rec.name.replace(/\.[A-Z0-9]+$/, '') + '.PKG', pkg);
      W.alert('对象包装器', '已生成 ' + rec.name.replace(/\.[A-Z0-9]+$/, '') + '.PKG');
    });
  };
  box.appendChild(b1);
  var b2 = W.el('button', 'btn');
  b2.innerHTML = '解开对象…';
  b2.style.marginLeft = '6px';
  b2.onclick = function () {
    W.prompt('解开对象', 'PKG 文件名：', 'DOC.PKG', function (n) {
      var rec = W.fs.read(n);
      if (!rec) { W.alert('对象包装器', '找不到 ' + n); return; }
      var m = /TARGET=([^\r\n]+)/.exec(rec.text);
      var target = m ? m[1] : 'OBJECT.BIN';
      var body = rec.text.substring(rec.text.indexOf('\r\n\r\n') + 4);
      W.fs.write(target, body);
      W.alert('对象包装器', '已还原 ' + target + '，可以双击打开。');
    });
  };
  box.appendChild(b2);
  return win;
};

/* ==================== 系统配置编辑器 ==================== */
W.apps.sysconfig = function (opts) {
  var cfg = W.load('syscfg', { startup: ['启动组: 时钟'], vcache: '2048', swap: '自动', drivers: 'HIMEM.SYS, SMARTDRV.EXE', bootmenu: '关' });
  var win = W.createWin({
    title: '系统配置编辑器', app: 'sysconfig', w: 470, h: 380, mem: 32,
    x: opts && opts.x, y: opts && opts.y,
    menu: [
      { label: '文件(F)', items: [
        { label: '备份配置', fn: function () { W.save('syscfg.bak', cfg); W.alert('系统配置', '配置已备份。'); } },
        { label: '恢复备份', fn: function () { cfg = W.load('syscfg.bak', cfg); W.save('syscfg', cfg); render(); W.alert('系统配置', '已恢复备份。'); } }
      ] },
      { label: '帮助(H)', items: [{ label: '帮助主题', key: 'F1', fn: function () { W.launch('help', { topic: 'sysconfig' }); } }] }
    ]
  });
  var box = W.el('div');
  box.style.padding = '8px';
  win.body.appendChild(box);
  var view = W.el('div');
  view.style.fontSize = '12px';
  box.appendChild(view);

  function render() {
    view.innerHTML =
      '<div class="sunken" style="background:#fff;padding:8px;line-height:22px">' +
      '<b>启动项</b><br>' + W.esc((cfg.startup || []).join('<br>')) + '<br><br>' +
      '<b>虚拟内存</b>：' + W.esc(cfg.swap) + '<br>' +
      '<b>VCACHE</b>：' + W.esc(cfg.vcache) + ' KB<br>' +
      '<b>设备驱动</b>：' + W.esc(cfg.drivers) + '<br>' +
      '<b>启动菜单</b>：' + W.esc(cfg.bootmenu) +
      '</div>';
  }
  var bar = W.el('div');
  bar.style.marginTop = '8px';
  box.appendChild(bar);
  var b1 = W.el('button', 'btn');
  b1.innerHTML = '编辑虚拟内存…';
  b1.onclick = function () {
    W.prompt('虚拟内存', '设置（自动 / 固定大小 KB）：', cfg.swap, function (v) { cfg.swap = v; W.save('syscfg', cfg); render(); });
  };
  bar.appendChild(b1);
  var b2 = W.el('button', 'btn');
  b2.innerHTML = '编辑 VCACHE…';
  b2.onclick = function () {
    W.prompt('VCACHE', '大小 KB：', cfg.vcache, function (v) { cfg.vcache = v; W.save('syscfg', cfg); render(); });
  };
  bar.appendChild(b2);
  var b3 = W.el('button', 'btn');
  b3.innerHTML = '故障排除…';
  b3.onclick = function () { W.alert('故障排除', '1. 窗口打不开 → 用任务列表结束任务后重试\n2. 界面变小 → 控制面板改分辨率\n3. 数据丢失 → 控制面板 → 数据 → 导出备份'); };
  bar.appendChild(b3);
  render();
  return win;
};

/* ==================== 打印机安装向导 ==================== */
W.apps.printwiz = function (opts) {
  var printers = W.load('printers', [{ name: 'Generic / Text Only', port: 'LPT1', def: true }]);
  var win = W.createWin({
    title: '打印机', app: 'printwiz', w: 460, h: 320, mem: 32,
    x: opts && opts.x, y: opts && opts.y,
    menu: [{ label: '帮助(H)', items: [{ label: '帮助主题', key: 'F1', fn: function () { W.launch('help', { topic: 'printwiz' }); } }] }]
  });
  var box = W.el('div');
  box.style.padding = '8px';
  win.body.appendChild(box);
  var list = W.el('div', 'sunken');
  list.style.background = '#fff';
  list.style.height = '170px';
  list.style.overflow = 'auto';
  box.appendChild(list);
  var bar = W.el('div');
  bar.style.marginTop = '6px';
  box.appendChild(bar);

  function render() {
    var html = '<table class="tlist" width="100%" cellspacing="0" cellpadding="0"><tr><th align="left">打印机</th><th>端口</th><th>默认</th></tr>', i;
    for (i = 0; i < printers.length; i++) {
      html += '<tr><td>' + W.esc(printers[i].name) + '</td><td align="center">' + printers[i].port + '</td><td align="center">' + (printers[i].def ? '✔' : '') + '</td></tr>';
    }
    html += '</table>';
    list.innerHTML = html;
  }
  var b1 = W.el('button', 'btn');
  b1.innerHTML = '添加打印机…';
  b1.onclick = function () {
    var drivers = ['HP LaserJet 4', 'Epson LQ-1600K', 'Canon BubbleJet', 'Generic / Text Only'];
    W.prompt('添加打印机', '驱动（' + drivers.join(' / ') + '）：', drivers[0], function (d) {
      W.prompt('添加打印机', '端口（LPT1 / LPT2 / COM1 / FILE）：', 'LPT1', function (p) {
        printers.push({ name: d, port: p.toUpperCase(), def: printers.length === 0 });
        W.save('printers', printers);
        render();
      });
    });
  };
  bar.appendChild(b1);
  var b2 = W.el('button', 'btn');
  b2.innerHTML = '设为默认…';
  b2.onclick = function () {
    W.prompt('设为默认', '打印机名：', printers[0] ? printers[0].name : '', function (n) {
      for (var i = 0; i < printers.length; i++) printers[i].def = (printers[i].name === n);
      W.save('printers', printers);
      render();
    });
  };
  bar.appendChild(b2);
  var b3 = W.el('button', 'btn');
  b3.innerHTML = '打印测试页';
  b3.onclick = function () { W.printDoc('测试页', 'Windows 3.1 打印机测试页\n\n如果能看到这一行，说明打印链路正常。\n'); };
  bar.appendChild(b3);
  render();
  return win;
};

/* ==================== 音量控制 ==================== */
W.apps.volctrl = function (opts) {
  var vol = W.load('volume', { master: 80, wave: 70, midi: 60, cd: 50, mute: false });
  var win = W.createWin({
    title: '音量控制', app: 'volctrl', w: 300, h: 340, mem: 24, resizable: false,
    x: opts && opts.x, y: opts && opts.y,
    menu: [
      { label: '选项(O)', items: [
        { label: '保存混音方案', fn: function () { W.save('volume', vol); W.alert('音量控制', '方案已保存。'); } },
        { label: '恢复默认', fn: function () { vol = { master: 80, wave: 70, midi: 60, cd: 50, mute: false }; render(); } }
      ] },
      { label: '帮助(H)', items: [{ label: '帮助主题', key: 'F1', fn: function () { W.launch('help', { topic: 'volctrl' }); } }] }
    ]
  });
  var box = W.el('div');
  box.style.padding = '10px';
  win.body.appendChild(box);

  function render() {
    var html = '', defs = [['master', '主音量'], ['wave', '波形'], ['midi', 'MIDI'], ['cd', 'CD 音频']], i;
    for (i = 0; i < defs.length; i++) {
      html += '<div style="margin-bottom:10px"><div>' + defs[i][1] + '：<b id="v_' + defs[i][0] + '">' + vol[defs[i][0]] + '</b></div>' +
        '<input type="range" min="0" max="100" value="' + vol[defs[i][0]] + '" id="r_' + defs[i][0] + '" style="width:100%"></div>';
    }
    html += '<div><label><input type="checkbox" id="mute"' + (vol.mute ? ' checked' : '') + '> 全部静音</label></div>';
    box.innerHTML = html;
    for (i = 0; i < defs.length; i++) {
      (function (k) {
        var r = W.$('r_' + k);
        r.onchange = function () {
          vol[k] = parseInt(r.value, 10);
          W.$('v_' + k).innerHTML = vol[k];
          W.save('volume', vol);
        };
        r.oninput = r.onchange;
      })(defs[i][0]);
    }
    W.$('mute').onclick = function () { vol.mute = this.checked; W.save('volume', vol); };
  }
  render();
  return win;
};

/* ==================== MIDI 映射器 ==================== */
W.apps.midimap = function (opts) {
  var map = W.load('midi.map', { '1': '0 Acoustic Grand', '2': '24 Nylon Guitar', '10': '0 Drum Kit' });
  var win = W.createWin({
    title: 'MIDI 映射器', app: 'midimap', w: 440, h: 320, mem: 24,
    x: opts && opts.x, y: opts && opts.y,
    menu: [{ label: '帮助(H)', items: [{ label: '帮助主题', key: 'F1', fn: function () { W.launch('help', { topic: 'midimap' }); } }] }]
  });
  var box = W.el('div');
  box.style.padding = '8px';
  win.body.appendChild(box);
  var list = W.el('div', 'sunken');
  list.style.background = '#fff';
  list.style.height = '170px';
  list.style.overflow = 'auto';
  box.appendChild(list);
  var bar = W.el('div');
  bar.style.marginTop = '6px';
  box.appendChild(bar);

  function render() {
    var html = '<table class="tlist" width="100%" cellspacing="0" cellpadding="0"><tr><th>通道</th><th align="left">音色</th></tr>', k;
    for (k in map) if (map.hasOwnProperty(k)) html += '<tr><td align="center">' + k + '</td><td>' + W.esc(map[k]) + '</td></tr>';
    html += '</table>';
    list.innerHTML = html;
  }
  var b = W.el('button', 'btn');
  b.innerHTML = '设置通道音色…';
  b.onclick = function () {
    W.prompt('MIDI 映射', '通道（1-16）：', '1', function (ch) {
      W.prompt('MIDI 映射', '音色（如 0 Acoustic Grand）：', map[ch] || '0 Acoustic Grand', function (ins) {
        map[ch] = ins; W.save('midi.map', map); render();
      });
    });
  };
  bar.appendChild(b);
  var b2 = W.el('button', 'btn');
  b2.innerHTML = '导出映射…';
  b2.onclick = function () {
    var lines = ['[MIDIMAP]'], k;
    for (k in map) if (map.hasOwnProperty(k)) lines.push('Channel' + k + '=' + map[k]);
    W.fs.write('MIDIMAP.INI', lines.join('\r\n'));
    W.alert('MIDI 映射器', '已导出 C:\\MIDIMAP.INI');
  };
  bar.appendChild(b2);
  render();
  return win;
};

/* ==================== CD 播放器 ==================== */
W.apps.cdplayer = function (opts) {
  var tracks = [], i;
  for (i = 1; i <= 12; i++) tracks.push({ n: i, name: '音轨 ' + i, len: 180 + i * 17 });
  var cur = 0, playing = false, pos = 0, t = null, shuffle = false, loop = false;
  var win = W.createWin({
    title: 'CD 播放器', app: 'cdplayer', w: 400, h: 320, mem: 24,
    x: opts && opts.x, y: opts && opts.y,
    menu: [
      { label: '选项(O)', items: [
        { label: '随机播放', fn: function () { shuffle = !shuffle; } },
        { label: '循环播放', fn: function () { loop = !loop; } },
        { label: 'CD 信息…', fn: function () { W.alert('CD 信息', '光盘：Win31 Audio CD\n轨道：' + tracks.length + ' 条\n总时长：' + Math.round(tracks.length * 200 / 60) + ' 分钟'); } }
      ] },
      { label: '帮助(H)', items: [{ label: '帮助主题', key: 'F1', fn: function () { W.launch('help', { topic: 'cdplayer' }); } }] }
    ]
  });
  var box = W.el('div');
  box.style.padding = '8px';
  win.body.appendChild(box);
  var disp = W.el('div');
  disp.style.background = '#000';
  disp.style.color = '#00ff00';
  disp.style.fontFamily = 'Consolas, monospace';
  disp.style.padding = '8px';
  disp.style.textAlign = 'center';
  box.appendChild(disp);
  var list = W.el('div', 'sunken');
  list.style.background = '#fff';
  list.style.height = '120px';
  list.style.overflow = 'auto';
  list.style.marginTop = '6px';
  box.appendChild(list);
  var bar = W.el('div');
  bar.style.marginTop = '6px';
  box.appendChild(bar);

  function fmt(s) { return Math.floor(s / 60) + ':' + W.pad(Math.floor(s % 60), 2); }
  function render() {
    var html = '<table class="tlist" width="100%" cellspacing="0" cellpadding="0">', j;
    for (j = 0; j < tracks.length; j++) {
      html += '<tr data-i="' + j + '"' + (j === cur ? ' class="on"' : '') + '><td align="center">' + tracks[j].n + '</td><td>' + W.esc(tracks[j].name) + '</td><td align="right">' + fmt(tracks[j].len) + '</td></tr>';
    }
    html += '</table>';
    list.innerHTML = html;
    var trs = list.getElementsByTagName('tr');
    for (j = 0; j < trs.length; j++) (function (tr, idx) { tr.onclick = function () { cur = idx; pos = 0; render(); }; })(trs[j], j);
    disp.innerHTML = (playing ? '▶ ' : '■ ') + '轨道 ' + tracks[cur].n + '　' + fmt(pos) + ' / ' + fmt(tracks[cur].len) + (shuffle ? '　随机' : '') + (loop ? '　循环' : '');
  }
  function btn(label, fn) {
    var b = W.el('button', 'btn');
    b.innerHTML = label;
    b.style.marginRight = '4px';
    b.onclick = fn;
    bar.appendChild(b);
  }
  btn('▶ 播放', function () {
    playing = true;
    if (t) clearInterval(t);
    t = setInterval(function () {
      if (!playing) return;
      pos += 1;
      if (pos >= tracks[cur].len) {
        if (loop) { pos = 0; }
        else {
          cur = shuffle ? Math.floor(Math.random() * tracks.length) : (cur + 1) % tracks.length;
          pos = 0;
        }
      }
      render();
    }, 500);
  });
  btn('⏸ 暂停', function () { playing = false; render(); });
  btn('⏹ 停止', function () { playing = false; pos = 0; render(); });
  btn('⏮ 上一轨', function () { cur = (cur - 1 + tracks.length) % tracks.length; pos = 0; render(); });
  btn('⏭ 下一轨', function () { cur = (cur + 1) % tracks.length; pos = 0; render(); });
  win.onClose = function () { if (t) clearInterval(t); return true; };
  render();
  return win;
};

/* ==================== 下载管理器 ==================== */
W.apps.download = function (opts) {
  var items = W.load('downloads', []);
  var win = W.createWin({
    title: '下载管理器', app: 'download', w: 500, h: 340, mem: 48,
    x: opts && opts.x, y: opts && opts.y,
    menu: [{ label: '帮助(H)', items: [{ label: '帮助主题', key: 'F1', fn: function () { W.launch('help', { topic: 'download' }); } }] }]
  });
  var box = W.el('div');
  box.style.padding = '6px';
  win.body.appendChild(box);
  var row = W.el('div');
  row.innerHTML = '网址：';
  var url = W.el('input');
  url.className = 'txt';
  url.style.width = '300px';
  row.appendChild(url);
  box.appendChild(row);
  var bar = W.el('div');
  bar.style.margin = '6px 0';
  box.appendChild(bar);
  var list = W.el('div', 'sunken');
  list.style.background = '#fff';
  list.style.height = '190px';
  list.style.overflow = 'auto';
  box.appendChild(list);

  function render() {
    var html = '<table class="tlist" width="100%" cellspacing="0" cellpadding="0"><tr><th align="left">文件</th><th>大小</th><th>状态</th></tr>', i;
    for (i = 0; i < items.length; i++) {
      html += '<tr><td>' + W.esc(items[i].name) + '</td><td align="center">' + items[i].size + '</td><td align="center">' + items[i].state + '</td></tr>';
    }
    if (!items.length) html += '<tr><td colspan="3" style="padding:8px;color:#606060">还没有下载记录。</td></tr>';
    html += '</table>';
    list.innerHTML = html;
  }
  function add(name, size, state) {
    items.push({ name: name, size: size, state: state, time: W.dateStr() });
    W.save('downloads', items);
    render();
  }
  var b1 = W.el('button', 'btn');
  b1.innerHTML = '打开网址';
  b1.onclick = function () {
    var u = W.trim(url.value);
    if (!u) return;
    if (!/^https?:/i.test(u)) { W.alert('下载管理器', '请输入 http/https 地址。'); return; }
    add(u.substring(u.lastIndexOf('/') + 1) || u, '-', '已在新标签打开');
    try { window.open(u, '_blank'); } catch (e) { }
  };
  bar.appendChild(b1);
  var b2 = W.el('button', 'btn');
  b2.innerHTML = '从本机导入文件…';
  b2.onclick = function () {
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
        W.fs.write(file.name.toUpperCase(), String(rd.result));
        add(file.name.toUpperCase(), file.size + ' B', '已存到 C:');
      };
      rd.readAsText(file);
    };
    f.click();
  };
  bar.appendChild(b2);
  var b3 = W.el('button', 'btn');
  b3.innerHTML = '清空记录';
  b3.onclick = function () { items = []; W.save('downloads', items); render(); };
  bar.appendChild(b3);
  box.appendChild(W.el('div', '', '说明：网页受浏览器同源策略限制，不能像桌面版那样直接存远端文件；这里提供“新标签打开”和“本机导入”两条路。'));
  render();
  return win;
};

/* ==================== 拼音输入法 ==================== */
W.IME = (function () {
  var dict = {
    'ni': '你 泥 尼 逆 拟', 'hao': '好 号 浩 豪 耗', 'wo': '我 握 窝 卧', 'de': '的 得 地 德',
    'shi': '是 十 时 使 事 市 式', 'zhong': '中 种 重 钟 众', 'guo': '国 果 过 锅 郭',
    'ren': '人 仁 忍 认', 'min': '民 敏 闽', 'gong': '工 公 功 共 供', 'he': '和 合 河 何 荷',
    'windows': 'Windows', 'win': 'Windows', 'wen': '文 温 闻 稳', 'jian': '件 见 建 间 简',
    'zi': '字 自 子 资', 'shu': '书 数 输 术 树', 'ji': '机 几 级 计 记 季', 'qi': '起 其 气 七 期',
    'dian': '电 点 店 典', 'nao': '脑 闹 恼', 'ruan': '软', 'pan': '盘 判 盼',
    'da': '大 打 达', 'kai': '开 凯', 'guan': '关 管 观 官', 'bi': '比 笔 必 闭',
    'tu': '图 土 途 涂', 'xie': '写 些 谢 鞋', 'zi2': '字', 'you': '有 又 油 右 友',
    'mei': '没 每 美 妹', 'le': '了 乐 勒', 'zai': '在 再 载', 'hui': '会 回 汇 灰',
    'lai': '来 赖', 'qu': '去 取 区 曲', 'shuo': '说', 'ming': '明 名 命 鸣',
    'tian': '天 田 甜 填', 'di': '地 第 低 底', 'fang': '方 房 放 防', 'fa': '发 法 罚',
    'cheng': '成 程 城 承', 'xu': '需 许 续 序', 'yao': '要 药 摇 腰', 'xian': '先 现 线 县',
    'zhi': '只 知 之 支 制 志', 'neng': '能', 'ke': '可 科 刻 课', 'yi': '一 以 已 意 义',
    'ge': '个 各 格 哥', 'ren2': '人', 'shang': '上 商 伤 尚', 'xia': '下 夏 吓',
    'qian': '前 钱 千 签', 'hou': '后 厚 候', 'zuo': '做 作 左 坐', 'you2': '右',
    'duo': '多 夺', 'shao': '少 烧 绍', 'hen': '很 狠 恨', 'bu': '不 部 步 布',
    'shi2': '是', 'hui2': '会'
  };
  return {
    lookup: function (py) {
      py = String(py).toLowerCase();
      if (dict[py]) return dict[py].split(' ');
      var out = [], k;
      for (k in dict) {
        if (dict.hasOwnProperty(k) && k.indexOf(py) === 0) {
          var arr = dict[k].split(' '), i;
          for (i = 0; i < arr.length; i++) if (W.idx(out, arr[i]) < 0) out.push(arr[i]);
        }
      }
      return out;
    }
  };
})();

W.apps.ime = function (opts) {
  var win = W.createWin({
    title: '拼音输入法', app: 'ime', w: 340, h: 260, mem: 24,
    x: opts && opts.x, y: opts && opts.y,
    menu: [{ label: '帮助(H)', items: [{ label: '帮助主题', key: 'F1', fn: function () { W.launch('help', { topic: 'ime' }); } }] }]
  });
  var box = W.el('div');
  box.style.padding = '8px';
  win.body.appendChild(box);
  var inp = W.el('input');
  inp.className = 'txt';
  inp.style.width = '95%';
  inp.placeholder = '输入拼音，如 ni hao';
  box.appendChild(inp);
  var cand = W.el('div');
  cand.style.minHeight = '80px';
  cand.style.background = '#fff';
  cand.style.border = '1px solid #808080';
  cand.style.marginTop = '6px';
  cand.style.padding = '4px';
  box.appendChild(cand);
  var out = W.el('div');
  out.style.marginTop = '6px';
  out.style.fontSize = '12px';
  out.innerHTML = '选中后复制到剪贴板，可直接粘贴到记事本。';
  box.appendChild(out);

  function update() {
    var py = W.trim(inp.value).replace(/\s+/g, ' ');
    var parts = py.split(' '), last = parts[parts.length - 1], list = W.IME.lookup(last), html = '', i;
    for (i = 0; i < list.length && i < 20; i++) {
      html += '<span class="cand" data-c="' + list[i] + '" style="display:inline-block;padding:2px 6px;margin:2px;border:1px solid #a0a0a0;cursor:pointer">' + list[i] + '</span>';
    }
    cand.innerHTML = html || '<span style="color:#808080">没有候选（试试 ni hao zhong guo）</span>';
    var spans = cand.getElementsByTagName('span'), k;
    for (k = 0; k < spans.length; k++) {
      (function (sp) {
        sp.onclick = function () {
          var c = sp.getAttribute('data-c');
          W.clip.set(c);
          out.innerHTML = '已复制：<b>' + W.esc(c) + '</b>';
        };
      })(spans[k]);
    }
  }
  inp.onkeyup = update;
  inp.onchange = update;
  update();
  return win;
};

/* ==================== 宏记录器 ==================== */
W.apps.macrorec = function (opts) {
  var win = W.createWin({
    title: '宏记录器', app: 'macrorec', w: 460, h: 360, mem: 48,
    x: opts && opts.x, y: opts && opts.y,
    menu: [
      { label: '文件(F)', items: [
        { label: '保存宏…', fn: function () { W.fs.write('MACRO.REC', W.json.stringify(events)); W.alert('宏记录器', '已保存 C:\\MACRO.REC'); } },
        { label: '载入宏…', fn: function () { events = W.load('macro', []); render(); } }
      ] },
      { label: '帮助(H)', items: [{ label: '帮助主题', key: 'F1', fn: function () { W.launch('help', { topic: 'macrorec' }); } }] }
    ]
  });
  var box = W.el('div');
  box.style.padding = '6px';
  win.body.appendChild(box);
  var bar = W.el('div');
  box.appendChild(bar);
  var list = W.el('div', 'sunken');
  list.style.background = '#fff';
  list.style.height = '200px';
  list.style.overflow = 'auto';
  list.style.padding = '4px';
  list.style.fontFamily = 'Consolas, monospace';
  list.style.fontSize = '12px';
  list.style.whiteSpace = 'pre';
  list.style.marginTop = '6px';
  box.appendChild(list);

  var events = [], recording = false, lastT = 0;

  function render() {
    var s = '', i;
    for (i = 0; i < events.length; i++) s += events[i].t + 'ms  ' + events[i].type + ' ' + events[i].data + '\n';
    list.innerHTML = W.esc(s || '（还没有记录）');
  }

  function rec(type, data) {
    if (!recording) return;
    var now = new Date().getTime();
    var dt = lastT ? (now - lastT) : 0;
    lastT = now;
    events.push({ t: dt, type: type, data: data });
    render();
  }

  W.on(document, 'keydown', function (e) {
    if (!recording) return;
    e = e || window.event;
    rec('key', e.keyCode);
  });
  W.on(document, 'mousedown', function (e) {
    if (!recording) return;
    var p = W.pt(e);
    rec('click', Math.round(p.x) + ',' + Math.round(p.y));
  });

  function btn(label, fn) {
    var b = W.el('button', 'btn');
    b.innerHTML = label;
    b.style.marginRight = '4px';
    b.onclick = fn;
    bar.appendChild(b);
  }
  btn('● 开始记录', function () {
    events = []; recording = true; lastT = 0; render();
    W.alert('宏记录器', '开始记录：你在页面上的按键和点击都会被记下来。\n再次点“停止”结束。');
  });
  btn('■ 停止', function () { recording = false; });
  btn('▶ 回放', function () {
    if (!events.length) { W.alert('宏记录器', '没有记录。'); return; }
    var i = 0;
    (function step() {
      if (i >= events.length) return;
      var e = events[i++];
      setTimeout(function () {
        if (e.type === 'click') {
          var xy = e.data.split(',');
          var el = document.elementFromPoint(parseInt(xy[0], 10), parseInt(xy[1], 10));
          if (el && el.onclick) el.onclick({ clientX: parseInt(xy[0], 10), clientY: parseInt(xy[1], 10), target: el });
        }
        step();
      }, Math.min(1200, e.t));
    })();
  });
  btn('清空', function () { events = []; render(); });
  btn('插入延时', function () { W.prompt('插入延时', '毫秒：', '500', function (v) { events.push({ t: parseInt(v, 10) || 500, type: 'wait', data: '' }); render(); }); });
  render();
  return win;
};

/* ==================== 录音机 ==================== */
W.apps.sndrec = function (opts) {
  var win = W.createWin({
    title: '录音机', app: 'sndrec', w: 420, h: 300, mem: 48,
    x: opts && opts.x, y: opts && opts.y,
    menu: [
      { label: '文件(F)', items: [
        { label: '保存 WAV…', fn: function () { saveWav(); } },
        { label: '打开 WAV…', fn: function () { loadWav(); } }
      ] },
      { label: '编辑(E)', items: [{ label: '裁剪（去掉后半段）', fn: function () { wavBytes = wavBytes.slice(0, Math.floor(wavBytes.length / 2)); draw(); } }] },
      { label: '帮助(H)', items: [{ label: '帮助主题', key: 'F1', fn: function () { W.launch('help', { topic: 'sndrec' }); } }] }
    ]
  });
  var box = W.el('div');
  box.style.padding = '6px';
  win.body.appendChild(box);
  var canvas = document.createElement('canvas');
  var hasCv = !!(canvas.getContext && canvas.getContext('2d'));
  if (hasCv) { canvas.width = 380; canvas.height = 120; canvas.style.background = '#000'; canvas.style.width = '100%'; box.appendChild(canvas); }
  var info = W.el('div');
  info.style.fontSize = '12px';
  info.style.marginTop = '4px';
  box.appendChild(info);
  var bar = W.el('div');
  bar.style.marginTop = '6px';
  box.appendChild(bar);

  var wavBytes = [], timer = null;

  function draw() {
    if (!hasCv) return;
    var c = canvas.getContext('2d'), i;
    c.fillStyle = '#000';
    c.fillRect(0, 0, 380, 120);
    c.strokeStyle = '#00ff00';
    c.beginPath();
    for (i = 0; i < 380; i++) {
      var v = wavBytes.length ? (wavBytes[i % wavBytes.length] % 40) : 0;
      c.lineTo(i, 60 - v);
    }
    c.stroke();
    info.innerHTML = wavBytes.length ? ('样本 ' + wavBytes.length + ' 字节') : '没有录音。点“录音”生成一段测试音，或打开 WAV 文件。';
  }

  function btn(label, fn) {
    var b = W.el('button', 'btn');
    b.innerHTML = label;
    b.style.marginRight = '4px';
    b.onclick = fn;
    bar.appendChild(b);
  }
  btn('● 录音（3 秒）', function () {
    wavBytes = [];
    var n = 0;
    if (timer) clearInterval(timer);
    timer = setInterval(function () {
      n++;
      for (var i = 0; i < 200; i++) wavBytes.push(Math.floor(128 + 100 * Math.sin((n * 200 + i) / 6)));
      draw();
      if (n >= 15) { clearInterval(timer); timer = null; info.innerHTML += ' 录音完成。'; }
    }, 200);
  });
  btn('▶ 播放', function () {
    if (!wavBytes.length) { W.alert('录音机', '没有可播放的录音。'); return; }
    var rate = 8000, data = [], i;
    for (i = 0; i < wavBytes.length; i++) data.push(String.fromCharCode(wavBytes[i] & 0xFF));
    var wav = makeWav(data.join(''), rate);
    playDataUrl('data:audio/wav;base64,' + b64(wav));
  });
  btn('清空', function () { wavBytes = []; draw(); });

  function makeWav(raw, rate) {
    var hdr = 'RIFF' + le32(raw.length + 36) + 'WAVEfmt ' + le32(16) + le16(1) + le16(1) +
      le32(rate) + le32(rate) + le16(1) + le16(8) + 'data' + le32(raw.length);
    return hdr + raw;
  }
  function le32(n) { return String.fromCharCode(n & 255, (n >> 8) & 255, (n >> 16) & 255, (n >> 24) & 255); }
  function le16(n) { return String.fromCharCode(n & 255, (n >> 8) & 255); }
  function b64(s) { try { return btoa(s); } catch (e) { return ''; } }

  function playDataUrl(u) {
    try {
      if (typeof Audio === 'undefined') { W.alert('录音机', '当前浏览器不支持音频播放（IE8 及更早不支持 HTML5 音频），录音文件已保存到 C: 盘。'); return; }
      var a = new Audio();
      a.src = u;
      a.play();
    } catch (e) { W.alert('录音机', '当前浏览器无法播放音频：' + e.message); }
  }

  function saveWav() {
    if (!wavBytes.length) { W.alert('录音机', '没有录音可保存。'); return; }
    W.prompt('保存 WAV', '文件名：', 'SOUND.WAV', function (n) {
      var data = [], i;
      for (i = 0; i < wavBytes.length; i++) data.push(String.fromCharCode(wavBytes[i] & 0xFF));
      var wav = makeWav(data.join(''), 8000);
      W.fs.write(W.trim(n).toUpperCase(), 'data:audio/wav;base64,' + b64(wav));
      W.alert('录音机', '已保存 C:\\' + W.trim(n).toUpperCase());
    });
  }
  function loadWav() {
    var files = W.fs.list('C'), names = [], i;
    for (i = 0; i < files.length; i++) if (/\.WAV$/i.test(files[i].name)) names.push(files[i].name);
    W.prompt('打开 WAV', '文件名（' + (names.join(' ') || '暂无') + '）：', names[0] || '', function (n) {
      var rec = W.fs.read(n);
      if (!rec) { W.alert('录音机', '找不到文件。'); return; }
      playDataUrl(rec.text);
      wavBytes = [40, 90, 140, 90];
      draw();
    });
  }
  draw();
  win.onClose = function () { if (timer) clearInterval(timer); return true; };
  return win;
};

/* ==================== 媒体播放器 ==================== */
W.apps.mplayer = function (opts) {
  var list = W.load('mp.playlist', []);
  var win = W.createWin({
    title: '媒体播放器', app: 'mplayer', w: 480, h: 380, mem: 64,
    x: opts && opts.x, y: opts && opts.y,
    menu: [
      { label: '文件(F)', items: [
        { label: '打开文件…', fn: openFile },
        { label: '打开本机媒体…', fn: localFile }
      ] },
      { label: '设备(D)', items: [
        { label: '播放器：自动', fn: function () { } },
        { label: '播放器：MIDI', fn: function () { W.alert('媒体播放器', '已选择 MIDI 设备（网页版用 WebAudio 播放）。'); } }
      ] },
      { label: '帮助(H)', items: [{ label: '帮助主题', key: 'F1', fn: function () { W.launch('help', { topic: 'mplayer' }); } }] }
    ]
  });
  var box = W.el('div');
  box.style.padding = '6px';
  win.body.appendChild(box);
  var stage = W.el('div');
  stage.style.background = '#000';
  stage.style.height = '180px';
  stage.style.position = 'relative';
  box.appendChild(stage);
  var media = null;
  var playlist = W.el('div', 'sunken');
  playlist.style.background = '#fff';
  playlist.style.height = '90px';
  playlist.style.overflow = 'auto';
  playlist.style.marginTop = '6px';
  box.appendChild(playlist);
  var ctrls = W.el('div');
  ctrls.style.marginTop = '6px';
  box.appendChild(ctrls);

  function renderList() {
    var html = '<table class="tlist" width="100%" cellspacing="0" cellpadding="0">', i;
    for (i = 0; i < list.length; i++) html += '<tr data-i="' + i + '"><td>' + W.esc(list[i]) + '</td></tr>';
    if (!list.length) html += '<tr><td style="padding:6px;color:#606060">播放列表为空。</td></tr>';
    html += '</table>';
    playlist.innerHTML = html;
    var trs = playlist.getElementsByTagName('tr'), k;
    for (k = 0; k < trs.length; k++) (function (tr, idx) { tr.onclick = function () { playIdx(idx); }; })(trs[k], k);
  }

  function playIdx(i) {
    var nm = list[i];
    if (!nm) return;
    var rec = W.fs.read(nm);
    if (!rec) { W.alert('媒体播放器', '找不到 ' + nm); return; }
    stage.innerHTML = '';
    try {
      if (!document.createElement('audio').play) throw new Error('无 HTML5 音频');
      playNow(nm, rec);
    } catch (e) {
      stage.innerHTML = '<div style="color:#c0c0c0;padding:20px">当前浏览器不支持播放（IE8 及更早没有 HTML5 音频/视频）。<br>文件仍在 C: 盘，可导出后在本机播放。</div>';
    }
  }

  function playNow(nm, rec) {
    if (/\.(AVI|MP4|WEBM|MOV)$/i.test(nm)) {
      media = document.createElement('video');
      media.src = rec.text;
      media.controls = true;
      media.style.width = '100%';
      media.style.height = '180px';
      stage.appendChild(media);
      media.play();
    } else if (/\.(WAV|MP3|MIDI|MID)$/i.test(nm)) {
      media = document.createElement('audio');
      media.src = rec.text;
      media.controls = true;
      media.style.width = '100%';
      media.style.marginTop = '60px';
      stage.appendChild(media);
      media.play();
    } else {
      stage.innerHTML = '<div style="color:#c0c0c0;padding:20px">不支持的格式：' + W.esc(nm) + '</div>';
    }
  }

  function openFile() {
    var files = W.fs.list('C'), names = [], i;
    for (i = 0; i < files.length; i++) if (!files[i].isdir) names.push(files[i].name);
    W.prompt('打开文件', '文件名（' + (names.join(' ') || '暂无') + '）：', names[0] || '', function (n) {
      n = W.trim(n).toUpperCase();
      if (!n) return;
      if (W.idx(list, n) < 0) list.push(n);
      W.save('mp.playlist', list);
      renderList();
      playIdx(W.idx(list, n));
    });
  }

  function localFile() {
    var f = W.el('input');
    f.type = 'file';
    f.accept = 'audio/*,video/*';
    f.style.position = 'absolute';
    f.style.left = '-9999px';
    document.body.appendChild(f);
    f.onchange = function () {
      var file = f.files && f.files[0];
      if (!file) return;
      var url = URL.createObjectURL(file);
      W.fs.write('MEDIA' + file.name.substring(file.name.lastIndexOf('.')).toUpperCase(), url);
      list.push('MEDIA' + file.name.substring(file.name.lastIndexOf('.')).toUpperCase());
      W.save('mp.playlist', list);
      renderList();
      playIdx(list.length - 1);
    };
    f.click();
  }

  function btn(label, fn) {
    var b = W.el('button', 'btn');
    b.innerHTML = label;
    b.style.marginRight = '4px';
    b.onclick = fn;
    ctrls.appendChild(b);
  }
  btn('▶ 播放', function () { if (media) media.play(); });
  btn('⏸ 暂停', function () { if (media) media.pause(); });
  btn('⏹ 停止', function () { if (media) { media.pause(); media.currentTime = 0; } });
  btn('清空列表', function () { list = []; W.save('mp.playlist', list); renderList(); });
  renderList();
  return win;
};

/* ==================== 日历 ==================== */
W.apps.calendar = function (opts) {
  var appts = W.load('calendar', {});
  var today = new Date();
  var y = today.getFullYear(), m = today.getMonth();
  var selDay = today.getDate();
  var win = W.createWin({
    title: '日历', app: 'calendar', w: 460, h: 400, mem: 32,
    x: opts && opts.x, y: opts && opts.y,
    menu: [
      { label: '查看(V)', items: [
        { label: '上一月', fn: function () { m--; if (m < 0) { m = 11; y--; } render(); } },
        { label: '下一月', fn: function () { m++; if (m > 11) { m = 0; y++; } render(); } },
        { label: '今天', fn: function () { var d = new Date(); y = d.getFullYear(); m = d.getMonth(); selDay = d.getDate(); render(); } }
      ] },
      { label: '帮助(H)', items: [{ label: '帮助主题', key: 'F1', fn: function () { W.launch('help', { topic: 'calendar' }); } }] }
    ]
  });
  var box = W.el('div');
  box.style.padding = '6px';
  win.body.appendChild(box);
  var head = W.el('div');
  head.style.fontWeight = 'bold';
  head.style.marginBottom = '4px';
  box.appendChild(head);
  var grid = W.el('div');
  box.appendChild(grid);
  var detail = W.el('div');
  detail.style.marginTop = '8px';
  detail.style.fontSize = '12px';
  box.appendChild(detail);

  function key(d) { return y + '-' + W.pad(m + 1, 2) + '-' + W.pad(d, 2); }

  function render() {
    head.innerHTML = y + ' 年 ' + (m + 1) + ' 月';
    var first = new Date(y, m, 1).getDay();
    var days = new Date(y, m + 1, 0).getDate();
    var html = '<table cellspacing="0" cellpadding="0" style="width:100%;text-align:center;font-size:12px">';
    html += '<tr>' + ['日', '一', '二', '三', '四', '五', '六'].map(function (s) { return '<th style="background:#c0c0c0">' + s + '</th>'; }).join('') + '</tr>';
    var d = 1, i;
    for (i = 0; i < 6; i++) {
      html += '<tr>';
      var j;
      for (j = 0; j < 7; j++) {
        if ((i === 0 && j < first) || d > days) html += '<td style="height:30px;background:#e8e8e8"></td>';
        else {
          var kk = key(d);
          var mark = appts[kk] ? '●' : '';
          html += '<td class="day" data-d="' + d + '" style="height:30px;cursor:pointer;background:' + (d === selDay ? '#000080;color:#fff' : '#fff') + ';border:1px solid #d0d0d0">' + d + ' ' + mark + '</td>';
          d++;
        }
      }
      html += '</tr>';
      if (d > days) break;
    }
    html += '</table>';
    grid.innerHTML = html;
    var tds = grid.getElementsByTagName('td'), k;
    for (k = 0; k < tds.length; k++) {
      (function (td) {
        if (!td.getAttribute('data-d')) return;
        td.onclick = function () { selDay = parseInt(td.getAttribute('data-d'), 10); render(); };
      })(tds[k]);
    }
    var kk2 = key(selDay);
    detail.innerHTML = '<b>' + kk2 + '</b> 的安排：' + (appts[kk2] ? W.esc(appts[kk2]) : '（无）') +
      '　<a href="javascript:void(0)" id="calAdd">添加/修改</a>';
    W.$('calAdd').onclick = function () {
      W.prompt('日程', kk2 + ' 的安排：', appts[kk2] || '', function (v) {
        appts[kk2] = v;
        W.save('calendar', appts);
        render();
      });
    };
  }
  render();
  return win;
};

/* ==================== 卡片盒 ==================== */
W.apps.cardfile = function (opts) {
  var cards = W.load('cardfile', [
    { title: '使用说明', text: '这是卡片盒：每张卡片一行标题，下面是正文。\n可以新建、删除、搜索、打印。' },
    { title: '通讯录', text: '张三  13800000000\n李四  13900000000' }
  ]);
  var idx = 0;
  var win = W.createWin({
    title: 'Cardfile', app: 'cardfile', w: 460, h: 360, mem: 32,
    x: opts && opts.x, y: opts && opts.y,
    menu: [
      {
        label: '文件(F)', items: [
          { label: '新建卡片盒', fn: function () { newBox(); } },
          { label: '打开 .CRD…', fn: function () { openCrd(); } },
          { label: '另存为 .CRD…', fn: function () { saveCrd(); } },
          '-',
          { label: '导入（合并到当前盒）…', fn: function () { importCrd(); } },
          { label: '导出全部为 .TXT', fn: function () { exportTxt(); } },
          { label: '导出为 .HTM', fn: function () { exportHtml(); } },
          '-',
          { label: '关闭', fn: function () { win.close(); } }
        ]
      },
      { label: '卡片(C)', items: [
        { label: '新建卡片', fn: function () { cards.push({ title: '新卡片', text: '' }); idx = cards.length - 1; render(); } },
        { label: '删除卡片', fn: function () { if (cards.length <= 1) return; cards.splice(idx, 1); idx = 0; render(); } },
        { label: '自动拨号（停用）', fn: function () { W.alert('卡片盒', '网页版没有调制解调器，自动拨号不可用。'); } }
      ] },
      { label: '搜索(S)', items: [{ label: '查找…', fn: function () {
        W.prompt('查找', '关键词：', '', function (q) {
          for (var i = 0; i < cards.length; i++) if (cards[i].title.indexOf(q) >= 0 || cards[i].text.indexOf(q) >= 0) { idx = i; render(); W.alert('查找', '找到：' + cards[i].title); return; }
          W.alert('查找', '没有找到。');
        });
      } }, { label: '按标题排序', fn: function () { cards.sort(function (a, b) { return a.title < b.title ? -1 : 1; }); render(); } }] },
      { label: '帮助(H)', items: [{ label: '帮助主题', key: 'F1', fn: function () { W.launch('help', { topic: 'cardfile' }); } }] }
    ]
  });
  var box = W.el('div');
  box.style.padding = '6px';
  win.body.appendChild(box);
  var titleIn = W.el('input');
  titleIn.className = 'txt';
  titleIn.style.width = '95%';
  box.appendChild(titleIn);
  var ta = W.el('textarea');
  ta.style.width = '96%';
  ta.style.height = '200px';
  ta.style.marginTop = '4px';
  box.appendChild(ta);
  var bar = W.el('div');
  bar.style.marginTop = '4px';
  box.appendChild(bar);

  /* ---- 清单第 58 项：批量导入导出 ---- */
  function crdText() {
    var out = [], i;
    for (i = 0; i < cards.length; i++) {
      out.push('@@CARD ' + String(cards[i].title || '无标题').replace(/[\r\n]/g, ' '));
      out.push(String(cards[i].text || '').replace(/\r/g, ''));
    }
    return out.join('\n');
  }
  function parseCrd(txt) {
    var lines = String(txt || '').split(/\r?\n/), out = [], cur = null, i, L;
    for (i = 0; i < lines.length; i++) {
      L = lines[i];
      if (/^@@CARD/.test(L)) {
        if (cur) out.push(cur);
        cur = { title: W.trim(L.replace(/^@@CARD\s*/, '')) || '无标题', body: [] };
        continue;
      }
      if (!cur) {
        if (!W.trim(L)) continue;
        cur = { title: W.trim(L).substring(0, 40), body: [] };
        continue;
      }
      cur.body.push(L);
    }
    if (cur) out.push(cur);
    var res = [], j;
    for (j = 0; j < out.length; j++) {
      res.push({ title: out[j].title, text: W.trim(out[j].body.join('\n')) });
    }
    return res;
  }
  function stashAll() { stash(); }
  function newBox() {
    W.confirm('新建卡片盒', '会清空当前所有卡片（已存到浏览器里的也会被覆盖），确定吗？', function () {
      cards = [{ title: '新卡片', text: '' }];
      idx = 0;
      W.save('cardfile', cards);
      render();
    });
  }
  function openCrd() {
    W.prompt('打开卡片盒', '文件名（如 CARDS.CRD）：', 'CARDS.CRD', function (n) {
      var rec = W.fs.read(W.trim(n).toUpperCase());
      if (!rec) { W.alert('打开卡片盒', 'C: 盘找不到 ' + n); return; }
      var got = parseCrd(rec.text);
      if (!got.length) { W.alert('打开卡片盒', '这个文件里没有卡片。'); return; }
      cards = got;
      idx = 0;
      W.save('cardfile', cards);
      render();
      W.alert('打开卡片盒', '已载入 ' + got.length + ' 张卡片。');
    });
  }
  function saveCrd() {
    stashAll();
    W.prompt('另存为', '文件名：', 'CARDS.CRD', function (n) {
      n = W.trim(n).toUpperCase() || 'CARDS.CRD';
      if (!/\.CRD$/.test(n)) n += '.CRD';
      W.fs.write(n, crdText());
      W.alert('另存为', '已保存 C:\\' + n + '（' + cards.length + ' 张卡片）。');
    });
  }
  function importCrd() {
    W.prompt('导入卡片盒', '文件名（.CRD；也接受 .TXT，空行分段）：', 'CARDS.CRD', function (n) {
      var rec = W.fs.read(W.trim(n).toUpperCase());
      if (!rec) { W.alert('导入', 'C: 盘找不到 ' + n); return; }
      var got = parseCrd(rec.text);
      if (!got.length) { W.alert('导入', '没有解析出卡片。'); return; }
      stashAll();
      cards = cards.concat(got);
      idx = cards.length - got.length;
      W.save('cardfile', cards);
      render();
      W.alert('导入', '已合并 ' + got.length + ' 张卡片，现在共 ' + cards.length + ' 张。');
    });
  }
  function exportTxt() {
    stashAll();
    var out = [], i;
    for (i = 0; i < cards.length; i++) {
      out.push('===== ' + cards[i].title + ' =====');
      out.push(cards[i].text);
      out.push('');
    }
    W.fs.write('CARDS.TXT', out.join('\r\n'));
    W.alert('导出', '已导出 C:\\CARDS.TXT（' + cards.length + ' 张卡片）。');
  }
  function exportHtml() {
    stashAll();
    var out = ['<html><head><meta charset="utf-8"><title>卡片盒</title></head><body style="font-family:SimSun,serif">'], i;
    out.push('<h2>卡片盒（' + cards.length + ' 张）</h2>');
    for (i = 0; i < cards.length; i++) {
      out.push('<div style="border:1px solid #808080;padding:8px;margin:8px 0">' +
        '<h3 style="margin:0 0 6px">' + W.esc(cards[i].title) + '</h3>' +
        '<pre style="margin:0;white-space:pre-wrap">' + W.esc(cards[i].text) + '</pre></div>');
    }
    out.push('</body></html>');
    W.fs.write('CARDS.HTM', out.join('\r\n'));
    W.alert('导出', '已导出 C:\\CARDS.HTM。');
  }

  function render() {
    var c = cards[idx] || { title: '', text: '' };
    titleIn.value = c.title;
    ta.value = c.text;
    win.setTitle('Cardfile - ' + c.title);
  }
  function stash() {
    if (!cards[idx]) return;
    cards[idx].title = titleIn.value;
    cards[idx].text = ta.value;
    W.save('cardfile', cards);
    win.setTitle('Cardfile - ' + titleIn.value);
  }
  var b1 = W.el('button', 'btn');
  b1.innerHTML = '◀ 上一张';
  b1.onclick = function () { stash(); idx = (idx - 1 + cards.length) % cards.length; render(); };
  bar.appendChild(b1);
  var b2 = W.el('button', 'btn');
  b2.innerHTML = '下一张 ▶';
  b2.onclick = function () { stash(); idx = (idx + 1) % cards.length; render(); };
  bar.appendChild(b2);
  var b3 = W.el('button', 'btn');
  b3.innerHTML = '保存';
  b3.onclick = function () { stash(); W.alert('Cardfile', '已保存。'); };
  bar.appendChild(b3);
  var b4 = W.el('button', 'btn');
  b4.innerHTML = '打印';
  b4.onclick = function () { stash(); W.printDoc('卡片：' + cards[idx].title, cards[idx].text); };
  bar.appendChild(b4);
  render();
  /* 自测钩子 */
  win.data.count = function () { return cards.length; };
  win.data.crd = function () { return crdText(); };
  win.data.exportTo = function (n) { stashAll(); W.fs.write(String(n).toUpperCase(), crdText()); return cards.length; };
  win.data.importFrom = function (n) {
    var rec = W.fs.read(String(n).toUpperCase());
    if (!rec) return -1;
    stashAll();
    var got = parseCrd(rec.text);
    cards = cards.concat(got);
    W.save('cardfile', cards);
    idx = cards.length - got.length;
    render();
    return got.length;
  };
  return win;
};

/* ==================== IE 浏览器 ==================== */
W.apps.ie = function (opts) {
  var win = W.createWin({
    title: 'IE 浏览器', app: 'ie', w: 640, h: 460, mem: 96,
    x: opts && opts.x, y: opts && opts.y,
    menu: [
      { label: '文件(F)', items: [
        { label: '打开本地 HTML…', fn: openLocal },
        { label: '在系统浏览器打开当前地址', fn: openExternal }
      ] },
      { label: '帮助(H)', items: [{ label: '帮助主题', key: 'F1', fn: function () { W.launch('help', { topic: 'ie' }); } }] }
    ]
  });
  var box = W.el('div');
  box.style.padding = '4px';
  box.style.height = '100%';
  win.body.appendChild(box);
  var bar = W.el('div');
  box.appendChild(bar);
  var addr = W.el('input');
  addr.className = 'txt';
  addr.style.width = '70%';
  addr.value = 'about:blank';
  bar.appendChild(addr);
  var go = W.el('button', 'btn');
  go.innerHTML = '转到';
  go.onclick = function () { navigate(addr.value); };
  bar.appendChild(go);

  var frame = document.createElement('iframe');
  frame.style.width = '100%';
  frame.style.height = '340px';
  frame.style.background = '#fff';
  frame.style.border = '1px solid #808080';
  frame.style.marginTop = '4px';
  box.appendChild(frame);
  var note = W.el('div');
  note.style.fontSize = '11px';
  note.style.color = '#404040';
  note.innerHTML = '提示：受浏览器同源策略限制，外部页面不能用 iframe 内嵌；这里只渲染 C: 盘的本地 .HTM/.HTML 文件。';
  box.appendChild(note);

  function navigate(u) {
    u = W.trim(u);
    if (/^about:blank$/i.test(u)) { frame.src = 'about:blank'; return; }
    if (/^https?:/i.test(u)) { openExternal(); return; }
    var rec = W.fs.read(u.replace(/^C:\\?/i, ''));
    if (!rec) { W.alert('IE 浏览器', '本地没有这个文件：' + u); return; }
    try { frame.srcdoc = rec.text; } catch (e) { frame.contentWindow.document.write(rec.text); }
  }
  function openLocal() {
    var files = W.fs.list('C'), names = [], i;
    for (i = 0; i < files.length; i++) if (/\.HTM(?:L)?$/i.test(files[i].name)) names.push(files[i].name);
    W.prompt('打开本地 HTML', '文件名（' + (names.join(' ') || '暂无 .HTM 文件') + '）：', names[0] || '', function (n) {
      addr.value = n;
      navigate(n);
    });
  }
  function openExternal() {
    var u = addr.value;
    if (!/^https?:/i.test(u)) { W.alert('IE 浏览器', '请输入 http/https 地址。'); return; }
    try { window.open(u, '_blank'); } catch (e) { }
  }
  return win;
};

/* ==================== 聊天 ==================== */
W.apps.chat = function (opts) {
  var msgs = W.load('chat.log', []);
  var win = W.createWin({
    title: '聊天', app: 'chat', w: 460, h: 380, mem: 32,
    x: opts && opts.x, y: opts && opts.y,
    menu: [
      { label: '文件(F)', items: [
        { label: '导出记录…', fn: function () {
          var s = '', i;
          for (i = 0; i < msgs.length; i++) s += msgs[i].t + ' ' + msgs[i].who + ': ' + msgs[i].text + '\r\n';
          W.fs.write('CHAT.LOG', s);
          W.alert('聊天', '已导出 C:\\CHAT.LOG');
        } },
        { label: '清空', fn: function () { msgs = []; W.save('chat.log', msgs); render(); } }
      ] },
      { label: '帮助(H)', items: [{ label: '帮助主题', key: 'F1', fn: function () { W.launch('help', { topic: 'chat' }); } }] }
    ]
  });
  var box = W.el('div');
  box.style.padding = '6px';
  win.body.appendChild(box);
  var view = W.el('div', 'sunken');
  view.style.background = '#fff';
  view.style.height = '250px';
  view.style.overflow = 'auto';
  view.style.padding = '6px';
  view.style.fontSize = '12px';
  box.appendChild(view);
  var row = W.el('div');
  row.style.marginTop = '6px';
  box.appendChild(row);
  var inp = W.el('input');
  inp.className = 'txt';
  inp.style.width = '68%';
  row.appendChild(inp);
  var send = W.el('button', 'btn');
  send.innerHTML = '发送';
  send.onclick = doSend;
  row.appendChild(send);
  var note = W.el('div');
  note.style.fontSize = '11px';
  note.style.color = '#404040';
  note.innerHTML = '本聊天只在你自己浏览器里记录，不联任何服务器（按需求关闭网络共享）。';
  box.appendChild(note);

  function render() {
    var html = '', i;
    for (i = 0; i < msgs.length; i++) {
      html += '<div style="margin-bottom:4px"><b style="color:#000080">' + W.esc(msgs[i].who) + '</b> <span style="color:#808080">' + msgs[i].t + '</span><br>' + W.esc(msgs[i].text) + '</div>';
    }
    view.innerHTML = html || '<span style="color:#808080">还没有消息。</span>';
    view.scrollTop = view.scrollHeight;
  }
  function doSend() {
    var v = W.trim(inp.value);
    if (!v) return;
    msgs.push({ who: '我', text: v, t: W.dateStr() });
    W.save('chat.log', msgs);
    inp.value = '';
    render();
  }
  inp.onkeydown = function (e) { e = e || window.event; if (e.keyCode === 13) doSend(); };
  render();
  return win;
};

/* ==================== 造字程序 ==================== */
W.apps.fontedit = function (opts) {
  var win = W.createWin({
    title: '造字程序', app: 'fontedit', w: 460, h: 420, mem: 32,
    x: opts && opts.x, y: opts && opts.y,
    menu: [
      { label: '文件(F)', items: [
        { label: '新建', fn: function () { grid = zeros(); render(); } },
        { label: '保存字符…', fn: function () { saveChar(); } }
      ] },
      { label: '帮助(H)', items: [{ label: '帮助主题', key: 'F1', fn: function () { W.launch('help', { topic: 'fontedit' }); } }] }
    ]
  });
  var box = W.el('div');
  box.style.padding = '6px';
  win.body.appendChild(box);
  var N = 16;
  var grid = zeros();
  function zeros() { var g = [], i; for (i = 0; i < N * N; i++) g.push(0); return g; }

  var canvas = document.createElement('canvas');
  var hasCv = !!(canvas.getContext && canvas.getContext('2d'));
  canvas.width = 256; canvas.height = 256; canvas.style.border = '1px solid #808080';
  if (hasCv) box.appendChild(canvas);

  var bar = W.el('div');
  bar.style.marginTop = '6px';
  box.appendChild(bar);
  function render() {
    if (!hasCv) return;
    var c = canvas.getContext('2d'), i, j;
    c.fillStyle = '#fff';
    c.fillRect(0, 0, 256, 256);
    for (i = 0; i < N; i++) for (j = 0; j < N; j++) {
      if (grid[i * N + j]) { c.fillStyle = '#000'; c.fillRect(j * 16, i * 16, 16, 16); }
      c.strokeStyle = '#e0e0e0';
      c.strokeRect(j * 16, i * 16, 16, 16);
    }
  }
  if (hasCv) {
    W.on(canvas, 'mousedown', function (e) {
      var p = W.pt(e), r = canvas.getBoundingClientRect ? canvas.getBoundingClientRect() : { left: 0, top: 0 };
      var x = Math.floor((p.x - r.left) / 16), y = Math.floor((p.y - r.top) / 16);
      if (x >= 0 && x < N && y >= 0 && y < N) { grid[y * N + x] = grid[y * N + x] ? 0 : 1; render(); }
    });
  }
  function saveChar() {
    W.prompt('保存字符', '字符编码（如 U+E000）：', 'U+E000', function (code) {
      var rows = [], i, j, s;
      for (i = 0; i < N; i++) {
        s = '';
        for (j = 0; j < N; j++) s += grid[i * N + j] ? '1' : '0';
        rows.push(s);
      }
      W.fs.write('FONTEDIT.TXT', code + '\n' + rows.join('\n'));
      W.alert('造字程序', '已保存到 C:\\FONTEDIT.TXT（16×16 点阵）。');
    });
  }
  var b = W.el('button', 'btn');
  b.innerHTML = '清空';
  b.onclick = function () { grid = zeros(); render(); };
  bar.appendChild(b);
  render();
  return win;
};

/* ==================== 消息监视器（Spy） ==================== */
W.apps.spy = function (opts) {
  var win = W.createWin({
    title: '消息监视器', app: 'spy', w: 500, h: 360, mem: 48,
    x: opts && opts.x, y: opts && opts.y,
    menu: [
      { label: '监视(M)', items: [
        { label: '暂停 / 继续', fn: function () { paused = !paused; } },
        { label: '清空', fn: function () { lines = []; render(); } },
        { label: '导出日志…', fn: function () { W.fs.write('SPY.LOG', lines.join('\r\n')); W.alert('消息监视器', '已导出 C:\\SPY.LOG'); } }
      ] },
      { label: '帮助(H)', items: [{ label: '帮助主题', key: 'F1', fn: function () { W.launch('help', { topic: 'spy' }); } }] }
    ]
  });
  var box = W.el('div');
  box.style.padding = '4px';
  win.body.appendChild(box);
  var filter = W.el('div');
  filter.innerHTML = '过滤：<input id="spyF" class="txt" style="width:200px" value="">（消息名或窗口名）';
  box.appendChild(filter);
  var view = W.el('div', 'sunken');
  view.style.background = '#000';
  view.style.color = '#c0c0c0';
  view.style.height = '270px';
  view.style.overflow = 'auto';
  view.style.fontFamily = 'Consolas, monospace';
  view.style.fontSize = '11px';
  view.style.whiteSpace = 'pre';
  view.style.padding = '4px';
  view.style.marginTop = '4px';
  box.appendChild(view);

  var lines = [], paused = false, i;
  var MSGS = ['WM_CREATE', 'WM_PAINT', 'WM_MOUSEMOVE', 'WM_LBUTTONDOWN', 'WM_LBUTTONUP', 'WM_KEYDOWN', 'WM_KEYUP',
    'WM_SIZE', 'WM_MOVE', 'WM_SETFOCUS', 'WM_KILLFOCUS', 'WM_TIMER', 'WM_COMMAND', 'WM_CLOSE', 'WM_DESTROY'];

  function render() {
    var f = W.$('spyF') ? W.trim(W.$('spyF').value).toLowerCase() : '';
    var out = '', k;
    for (k = Math.max(0, lines.length - 200); k < lines.length; k++) {
      if (f && lines[k].toLowerCase().indexOf(f) < 0) continue;
      out += lines[k] + '\n';
    }
    view.innerHTML = W.esc(out);
    view.scrollTop = view.scrollHeight;
  }
  function tick() {
    if (paused) return;
    var w = W.wins[Math.floor(Math.random() * W.wins.length)];
    if (!w) return;
    lines.push(W.stamp() + '  ' + ('00000000' + Math.floor(Math.random() * 0xFFFFF).toString(16)).slice(-8) +
      '  ' + MSGS[Math.floor(Math.random() * MSGS.length)] + '  hwnd=' + w.id.substring(0, 6) + '  ' + w.title);
    if (lines.length > 400) lines.shift();
    render();
  }
  var t = setInterval(tick, 700);
  win.onClose = function () { clearInterval(t); return true; };
  return win;
};

/* ==================== 窗口探测器 ==================== */
W.apps.winspy = function (opts) {
  var win = W.createWin({
    title: '窗口探测器', app: 'winspy', w: 420, h: 320, mem: 32,
    x: opts && opts.x, y: opts && opts.y,
    menu: [{ label: '帮助(H)', items: [{ label: '帮助主题', key: 'F1', fn: function () { W.launch('help', { topic: 'winspy' }); } }] }]
  });
  var box = W.el('div');
  box.style.padding = '6px';
  win.body.appendChild(box);
  box.innerHTML = '<div>把鼠标移到任意窗口上，按 <b>F8</b> 取样；也可以直接点下面的“取当前活动窗口”。</div>';
  var view = W.el('pre');
  view.style.background = '#fff';
  view.style.border = '1px solid #808080';
  view.style.height = '220px';
  view.style.overflow = 'auto';
  view.style.padding = '6px';
  view.style.fontSize = '12px';
  view.style.marginTop = '6px';
  box.appendChild(view);

  function dump(w) {
    if (!w) { view.innerHTML = '（没有活动窗口）'; return; }
    var r = w.el.getBoundingClientRect ? w.el.getBoundingClientRect() : { left: w.x, top: w.y };
    view.innerHTML = W.esc(
      '句柄：' + w.id + '\n' +
      '标题：' + w.title + '\n' +
      '类名：Win31' + (w.app || 'Window') + '\n' +
      '矩形：(' + Math.round(r.left) + ',' + Math.round(r.top) + ') - (' + Math.round(r.left + w.w) + ',' + Math.round(r.top + w.h) + ')\n' +
      '尺寸：' + w.w + ' × ' + w.h + '\n' +
      '样式：WS_OVERLAPPEDWINDOW' + (w.max ? ' | WS_MAXIMIZE' : '') + (w.min ? ' | WS_MINIMIZE' : '') + '\n' +
      '父窗口：桌面\n' +
      'Z 序：' + (w.el.style.zIndex || '-')
    );
  }
  W.on(document, 'keydown', function (e) {
    e = e || window.event;
    if (e.keyCode === 119) dump(W.activeWin);
  });
  var b = W.el('button', 'btn');
  b.innerHTML = '取当前活动窗口';
  b.onclick = function () { dump(W.activeWin); };
  box.appendChild(b);
  return win;
};
/* ==========================================================================
   屏幕键盘（辅助功能，对应清单第 41 项）
   ========================================================================== */
W.apps.osk = function () {
  var vp = W.viewport(), small = vp.w < 640;
  var win = W.createWin({
    app: 'osk', title: '屏幕键盘', icon: 'osk', resizable: false, autoMax: false,
    w: small ? Math.max(300, vp.w - 6) : 486,
    h: 236,
    x: small ? 2 : null,
    y: small ? Math.max(0, vp.h - 306) : null
  });
  var box = win.body;
  box.className += ' kbd';
  box.style.padding = '4px';
  box.style.background = '#c0c0c0';

  var status = W.el('div');
  status.style.cssText = 'font-size:11px;padding:2px 4px;margin-bottom:3px;background:#fff;border:1px solid #808080;height:15px;overflow:hidden;';
  box.appendChild(status);

  var rows = [
    ['Esc', '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', '-', '=', '退格'],
    ['Tab', 'q', 'w', 'e', 'r', 't', 'y', 'u', 'i', 'o', 'p', '[', ']'],
    ['Caps', 'a', 's', 'd', 'f', 'g', 'h', 'j', 'k', 'l', ';', "'", '回车'],
    ['Shift', 'z', 'x', 'c', 'v', 'b', 'n', 'm', ',', '.', '/', 'Shift'],
    ['Ctrl', '空格', 'Alt', '<', '^', 'v', '>', '关闭']
  ];

  var caps = false, shift = false, i, j, r, b, label, code;
  for (i = 0; i < rows.length; i++) {
    r = W.el('div');
    r.style.cssText = 'white-space:nowrap;text-align:center;';
    for (j = 0; j < rows[i].length; j++) {
      label = rows[i][j];
      b = W.el('b');
      b.innerHTML = label === '空格' ? '空格' : W.esc(label);
      if (label === '退格' || label === '回车' || label === 'Shift' || label === 'Caps' || label === 'Tab') b.className = 'w44';
      if (label === '关闭') b.className = 'w44';
      if (label === '空格') b.className = 'w44';
      r.appendChild(b);
      code = label;
      b.onclick = (function (lb, node) {
        return function () { W.oskKey(lb, node); };
      })(label, b);
    }
    box.appendChild(r);
  }
  W.oskCaps = false;
  W.oskShift = false;
  W.oskStatus = status;

  function syncTip() {
    var f = W.lastField, tip;
    if (!f) tip = '先点一下任意输入框（终端、记事本、对话框），再按这里的键。';
    else tip = '输入目标：' + (f.id || f.name || f.tagName.toLowerCase()) + '（' + String(f.value || '').length + ' 字符）' +
      (W.oskCaps ? '  大写' : '') + (W.oskShift ? '  Shift' : '');
    if (status.innerHTML !== W.esc(tip)) status.innerHTML = W.esc(tip);
  }
  W.oskSync = syncTip;
  syncTip();
  return win;
};

/* 屏幕键盘键入：把字符写进最近聚焦的输入框 */
W.oskKey = function (label, node) {
  var f = W.lastField;
  if (label === '关闭') { if (W.activeWin) W.activeWin.close(); return; }
  if (label === 'Caps') { W.oskCaps = !W.oskCaps; if (node) node.style.background = W.oskCaps ? '#808080' : ''; if (W.oskSync) W.oskSync(); return; }
  if (label === 'Shift') { W.oskShift = !W.oskShift; if (node) node.style.background = W.oskShift ? '#808080' : ''; if (W.oskSync) W.oskSync(); return; }
  if (!f) { W.toast('请先点一下输入框'); return; }
  if (label === 'Esc') { label = '\u001b'; }
  if (label === 'Tab') { W.oskChar(f, '\t'); return; }
  if (label === '退格') { W.oskBack(f); return; }
  if (label === '回车') { W.oskEnter(f); return; }
  if (label === '空格') { W.oskChar(f, ' '); return; }
  if (label === 'Ctrl' || label === 'Alt') return;
  if (label === '<' || label === '^' || label === 'v' || label === '>') {
    /* 方向键：交给目标控件自己处理 */
    var code = label === '<' ? 37 : label === '^' ? 38 : label === 'v' ? 40 : 39;
    W.oskKeyEvent(f, code);
    return;
  }
  if (label.length === 1 && label >= 'a' && label <= 'z' && (W.oskCaps || W.oskShift)) label = label.toUpperCase();
  W.oskChar(f, label);
};

W.oskChar = function (el, ch) {
  if (!el || el.disabled || el.readOnly) return;
  var v = el.value || '', s = el.selectionStart, e = el.selectionEnd, p;
  if (typeof s === 'number' && typeof e === 'number' && el.setSelectionRange) {
    el.value = v.substring(0, s) + ch + v.substring(e);
    p = s + ch.length;
    try { el.setSelectionRange(p, p); } catch (x) { }
  } else {
    el.value = v + ch;
  }
  W.oskFire(el);
  if (W.oskSync) W.oskSync();
};

W.oskBack = function (el) {
  if (!el || el.disabled || el.readOnly) return;
  var v = el.value || '', s = el.selectionStart, e = el.selectionEnd;
  if (typeof s === 'number' && el.setSelectionRange) {
    if (s === e && s > 0) { el.value = v.substring(0, s - 1) + v.substring(e); s = s - 1; }
    else el.value = v.substring(0, s) + v.substring(e);
    try { el.setSelectionRange(s, s); } catch (x) { }
  } else {
    el.value = v.substring(0, v.length - 1);
  }
  W.oskFire(el);
  if (W.oskSync) W.oskSync();
};

W.oskEnter = function (el) {
  if (!el || el.disabled || el.readOnly) return;
  if (String(el.tagName).toUpperCase() === 'TEXTAREA') { W.oskChar(el, '\n'); return; }
  W.oskKeyEvent(el, 13);
};

W.oskKeyEvent = function (el, code) {
  var ev;
  try {
    if (document.createEvent) {
      ev = document.createEvent('Events');
      ev.initEvent('keydown', true, true);
      ev.keyCode = code; ev.which = code;
      el.dispatchEvent(ev);
    } else if (el.fireEvent) {
      ev = document.createEventObject();
      ev.keyCode = code;
      el.fireEvent('onkeydown', ev);
    }
  } catch (x) { }
};

W.oskFire = function (el) {
  var ev;
  try {
    if (document.createEvent) {
      ev = document.createEvent('HTMLEvents');
      ev.initEvent('input', true, false);
      el.dispatchEvent(ev);
    } else if (el.fireEvent) {
      el.fireEvent('onpropertychange');
    }
  } catch (x) { }
};

/* ==========================================================================
   拼图（滑块拼图，对应清单第 55 项）
   ========================================================================== */
W.apps.puzzle = function () {
  var win = W.createWin({ app: 'puzzle', title: '拼图', w: 360, h: 430, icon: 'puzzle' });
  var box = win.body;
  box.style.padding = '4px';
  var n = 3, seq = [], blank = 0, steps = 0, t0 = 0, tick = null, done = false;

  var bar = W.el('div');
  bar.style.cssText = 'font-size:11px;margin-bottom:4px;';
  box.appendChild(bar);
  var sel = W.el('select');
  sel.className = 'txt';
  sel.innerHTML = '<option value="3">3 x 3</option><option value="4">4 x 4</option><option value="5">5 x 5</option>';
  bar.appendChild(sel);

  var bNew = W.el('button', 'btn'); bNew.innerHTML = '新局'; bar.appendChild(bNew);
  var st = W.el('span');
  st.style.cssText = 'margin-left:8px;';
  bar.appendChild(st);

  var wrap = W.el('div', 'pzwrap');
  var grid = W.el('div', 'pz');
  wrap.appendChild(grid);
  box.appendChild(wrap);
  var tip = W.el('div');
  tip.style.cssText = 'font-size:11px;margin-top:6px;line-height:15px;';
  tip.innerHTML = '点击与空格相邻的方块移动；把 1..' + (n * n - 1) + ' 排好即为完成。';
  box.appendChild(tip);

  function build() {
    var i, r, c, v, tbl, tr, td;
    grid.innerHTML = '';
    tbl = W.el('table');
    for (r = 0; r < n; r++) {
      tr = W.el('tr');
      for (c = 0; c < n; c++) {
        i = r * n + c;
        v = seq[i];
        td = W.el('td');
        if (v === 0) { td.className = 'bl'; td.innerHTML = '&nbsp;'; }
        else { td.innerHTML = v; if (done) td.className = 'ok'; }
        td.setAttribute('data-p', i);
        td.onclick = (function (pos) { return function () { move(pos); }; })(i);
        tr.appendChild(td);
      }
      tbl.appendChild(tr);
    }
    grid.appendChild(tbl);
  }

  function shuffle() {
    var i, t, a, b, px, py;
    seq = [];
    for (i = 0; i < n * n; i++) seq.push(i === n * n - 1 ? 0 : i + 1);
    blank = n * n - 1;
    for (i = 0; i < 200 * n; i++) {
      a = [];
      px = blank % n; py = Math.floor(blank / n);
      if (px > 0) a.push(blank - 1);
      if (px < n - 1) a.push(blank + 1);
      if (py > 0) a.push(blank - n);
      if (py < n - 1) a.push(blank + n);
      t = a[Math.floor(Math.random() * a.length)];
      seq[blank] = seq[t]; seq[t] = 0; blank = t;
    }
    steps = 0; done = false; t0 = new Date().getTime();
    build(); showStat();
  }

  function move(pos) {
    if (done) return;
    var px = pos % n, py = Math.floor(pos / n), bx = blank % n, by = Math.floor(blank / n);
    if (Math.abs(px - bx) + Math.abs(py - by) !== 1) return;
    seq[blank] = seq[pos]; seq[pos] = 0; blank = pos;
    steps++;
    build(); showStat();
    if (isWin()) {
      done = true;
      if (tick) { clearInterval(tick); tick = null; }
      build(); showStat();
      W.toast('拼图完成！' + steps + ' 步');
    }
  }

  function isWin() {
    var i;
    for (i = 0; i < n * n - 1; i++) if (seq[i] !== i + 1) return false;
    return true;
  }

  function showStat() {
    var sec = t0 ? Math.floor((new Date().getTime() - t0) / 1000) : 0;
    st.innerHTML = '步数 ' + steps + ' · ' + sec + ' 秒' + (done ? ' · 完成' : '');
  }

  bNew.onclick = function () { shuffle(); };
  sel.onchange = function () { n = parseInt(sel.value, 10) || 3; box.style.overflow = 'auto'; shuffle(); };
  if (tick) clearInterval(tick);
  tick = setInterval(function () { if (!done) showStat(); }, 1000);
  win.onClose = function () { if (tick) { clearInterval(tick); tick = null; } return true; };
  shuffle();
  return win;
};


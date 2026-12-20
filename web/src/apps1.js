/* ==========================================================================
   Win31Web · apps1.js
   程序管理器 / 记事本 / 计算器 / 时钟 / 扫雷
   ========================================================================== */
W.apps = {};

/* 程序项图标（用汉字做象形，兼容所有浏览器包括 IE6） */
W.ICONS = {
  progman: { g: '组', c: '#c0c0c0' },
  group:   { g: '窗', c: '#ffff00' },
  dialog:  { g: '话', c: '#c0c0c0' },
  files:   { g: '夹', c: '#ffff00' },
  control: { g: '控', c: '#c0c0c0' },
  notepad: { g: '文', c: '#ffffff' },
  calc:    { g: '算', c: '#c0c0c0' },
  clock:   { g: '时', c: '#ffffff' },
  help:    { g: '?',  c: '#ffffff' },
  about:   { g: 'i',  c: '#ffffff' },
  tasklist:{ g: '≡',  c: '#c0c0c0' },
  mines:   { g: '雷', c: '#c0c0c0' },
  log:     { g: '志', c: '#ffffff' },
  trash:   { g: '删', c: '#c0c0c0' },
  upd:     { g: '告', c: '#ffffff' },
  write:   { g: '写', c: '#ffffff' },
  paint:   { g: '画', c: '#ffffff' },
  terminal:{ g: '终', c: '#ffffff' },
  pshell:  { g: 'PS', c: '#012456' },
  cppedit: { g: 'C+', c: '#ffffff' },
  pyedit:  { g: 'Py', c: '#ffffff' },
  cppproj: { g: '项', c: '#c0c0c0' },
  hexedit: { g: '16', c: '#ffffff' },
  charmap: { g: '字', c: '#ffffff' },
  clipview:{ g: '剪', c: '#ffffff' },
  sysedit: { g: 'Sys', c: '#ffffff' },
  cardfile:{ g: '卡', c: '#ffffff' },
  calendar:{ g: '日', c: '#ffffff' },
  sndrec:  { g: '录', c: '#c0c0c0' },
  mplayer: { g: '媒', c: '#c0c0c0' },
  macrorec:{ g: '宏', c: '#ffffff' },
  ie:      { g: 'e', c: '#ffffff' },
  download:{ g: '下', c: '#ffffff' },
  ime:     { g: '拼', c: '#ffffff' },
  solitaire:{ g: '牌', c: '#ffffff' },
  reversi: { g: '棋', c: '#c0c0c0' },
  tetris:  { g: '方', c: '#c0c0c0' },
  snake:   { g: '蛇', c: '#00c000' },
  gamestats:{ g: '统', c: '#ffffff' },
  regedit: { g: '注', c: '#c0c0c0' },
  defrag:  { g: '整', c: '#c0c0c0' },
  scandisk:{ g: '扫', c: '#c0c0c0' },
  soundscheme:{ g: '音', c: '#c0c0c0' },
  sysmon:  { g: '监', c: '#ffffff' },
  drwatson:{ g: 'Dr', c: '#ffffff' },
  fontinstall:{ g: '字', c: '#c0c0c0' },
  pluginmgr:{ g: '插', c: '#c0c0c0' },
  scriptplay:{ g: '脚', c: '#ffffff' },
  pifedit: { g: 'PIF', c: '#c0c0c0' },
  packager:{ g: '包', c: '#c0c0c0' },
  sysconfig:{ g: '配', c: '#c0c0c0' },
  printwiz:{ g: '印', c: '#c0c0c0' },
  volctrl: { g: '音', c: '#c0c0c0' },
  midimap: { g: 'MI', c: '#c0c0c0' },
  cdplayer:{ g: 'CD', c: '#c0c0c0' },
  printman:{ g: '打', c: '#c0c0c0' },
  fontview:{ g: 'F', c: '#ffffff' },
  sysinfo: { g: '息', c: '#ffffff' },
  winver:  { g: 'W', c: '#ffffff' },
  mycomp:  { g: '电', c: '#c0c0c0' },
  chat:    { g: '聊', c: '#ffffff' },
  spy:     { g: 'Spy', c: '#ffffff' },
  winspy:  { g: '探', c: '#ffffff' },
  fontedit:{ g: '造', c: '#ffffff' },
  osk:     { g: '键', c: '#c0c0c0' },
  puzzle:  { g: '图', c: '#ffffff' }
};

W.iconHTML = function (key, size) {
  var ic = W.ICONS[key] || { g: '?', c: '#c0c0c0' };
  var s = size || 34;
  return '<div class="box" style="width:' + s + 'px;height:' + s + 'px;line-height:' + s + 'px;background:' + ic.c + '">' + ic.g + '</div>';
};

/* ==================== 程序管理器 ==================== */
W.pm = (function () {
  function defs() {
    return [
      {
        name: '主群组', items: [
          { name: '时钟', app: 'clock' },
          { name: '记事本', app: 'notepad' },
          { name: '计算器', app: 'calc' },
          { name: '文件管理器', app: 'files' },
          { name: '任务管理器', app: 'tasklist' },
          { name: '控制面板', app: 'control' },
          { name: '打印管理器', app: 'printman' },
          { name: '字体查看器', app: 'fontview' },
          { name: '系统信息', app: 'sysinfo' },
          { name: 'Windows 版本', app: 'winver' },
          { name: '关于', app: 'about' },
          { name: '我的电脑', app: 'mycomp' }
        ]
      },
      {
        name: '附件', items: [
          { name: '写字板', app: 'write' },
          { name: 'OLE 对象容器', app: 'ole' },
          { name: '画图', app: 'paint' },
          { name: '终端', app: 'terminal' },
          { name: '字符映射表', app: 'charmap' },
          { name: '剪贴板查看器', app: 'clipview' },
          { name: 'SysEdit', app: 'sysedit' },
          { name: 'Cardfile', app: 'cardfile' },
          { name: '日历', app: 'calendar' },
          { name: '录音机', app: 'sndrec' },
          { name: '媒体播放器', app: 'mplayer' },
          { name: '宏录制器', app: 'macrorec' },
          { name: 'IE 浏览器', app: 'ie' },
          { name: '帮助', app: 'help' },
          { name: '十六进制编辑器', app: 'hexedit' },
          { name: '下载管理器', app: 'download' },
          { name: '拼音输入法', app: 'ime' },
          { name: '造字程序', app: 'fontedit' }
        ]
      },
      {
        name: '游戏', items: [
          { name: '纸牌', app: 'solitaire' },
          { name: '扫雷', app: 'mines' },
          { name: '黑白棋', app: 'reversi' },
          { name: '游戏统计', app: 'gamestats' },
          { name: '俄罗斯方块', app: 'tetris' },
          { name: '贪吃蛇', app: 'snake' },
          { name: '拼图', app: 'puzzle' },
          { name: '空当接龙', app: 'freecell' },
          { name: '麻将', app: 'mahjong' },
          { name: '斗地主', app: 'doudizhu' }
        ]
      },
      {
        name: '系统工具', items: [
          { name: '注册表编辑器', app: 'regedit' },
          { name: '磁盘碎片整理', app: 'defrag' },
          { name: '磁盘扫描', app: 'scandisk' },
          { name: '声音方案', app: 'soundscheme' },
          { name: '系统监视器', app: 'sysmon' },
          { name: 'Dr.Watson', app: 'drwatson' },
          { name: '字体安装', app: 'fontinstall' },
          { name: '插件管理器', app: 'pluginmgr' },
          { name: '脚本播放器', app: 'scriptplay' },
          { name: 'PIF 编辑器', app: 'pifedit' },
          { name: '对象包装器', app: 'packager' },
          { name: '系统配置编辑器', app: 'sysconfig' },
          { name: '打印机安装向导', app: 'printwiz' },
          { name: '音量控制', app: 'volctrl' },
          { name: 'MIDI 映射器', app: 'midimap' },
          { name: 'CD 播放器', app: 'cdplayer' },
          { name: '消息监视器', app: 'spy' },
          { name: '窗口探测器', app: 'winspy' },
          { name: '屏幕键盘', app: 'osk' },
          { name: '文件关联', app: 'assoc' },
          { name: '备份与还原', app: 'backup' },
          { name: '软盘工具', app: 'dskflop' },
          { name: '辅助功能', app: 'a11y' },
          { name: 'DDE 会话管理器', app: 'dde' },
          { name: '代码页', app: 'codepage' }
        ]
      },
      {
        name: '开发工具', items: [
          { name: 'PowerShell', app: 'pshell' },
          { name: 'C++ 编辑器', app: 'cppedit' },
          { name: 'C++ 项目', app: 'cppproj' },
          { name: 'Python 编辑器', app: 'pyedit' },
          { name: '资源编辑器', app: 'resedit' },
          { name: '对话框编辑器', app: 'dlgedit' },
          { name: '聊天', app: 'chat' }
        ]
      },
      {
        name: '通讯', items: [
          { name: '拨号网络', app: 'dialup' },
          { name: '邮件', app: 'mail' },
          { name: '新闻阅读器', app: 'news' }
        ]
      },
      {
        name: '启动', items: [
          { name: '时钟', app: 'clock' }
        ]
      },
      {
        name: '系统', items: [
          { name: '回收站', app: 'trash' },
          { name: '窗口日志', app: 'log' },
          { name: '更新公告', app: 'changelog' }
        ]
      }
    ];
  }

  var api = {};
  api.groups = function () {
    var g = W.load('pm.groups', null);
    if (!g || !g.length) { g = defs(); W.save('pm.groups', g); }
    return g;
  };
  api.save = function (g) { W.save('pm.groups', g); };

  api.find = function (name) {
    var g = api.groups(), i;
    for (i = 0; i < g.length; i++) if (g[i].name === name) return g[i];
    return null;
  };

  api.addGroup = function (name) {
    var g = api.groups();
    if (api.find(name)) return false;
    g.push({ name: name, items: [] });
    api.save(g);
    return true;
  };

  api.delGroup = function (name) {
    var g = api.groups(), i;
    for (i = 0; i < g.length; i++) if (g[i].name === name) { g.splice(i, 1); api.save(g); return true; }
    return false;
  };

  api.renameGroup = function (oldN, newN) {
    var g = api.groups(), i;
    for (i = 0; i < g.length; i++) if (g[i].name === oldN) { g[i].name = newN; api.save(g); return true; }
    return false;
  };

  /* 组文件结构版本：升级时把内建组重置为当前定义，保留用户自建组 */
  var PMVER = 2;
  function migrate() {
    var g = api.groups(), d = defs(), out = [], i, j, isBuiltin;
    for (i = 0; i < d.length; i++) out.push({ name: d[i].name, items: d[i].items.slice(0) });
    for (j = 0; j < g.length; j++) {
      isBuiltin = false;
      for (i = 0; i < d.length; i++) if (d[i].name === g[j].name) isBuiltin = true;
      if (!isBuiltin && g[j].items && g[j].items.length) out.push(g[j]);
    }
    api.save(out);
    W.save('pm.ver', PMVER);
    return true;
  }

  /* 老用户的组文件里缺哪些内建程序就补进去（分组顺序和自定义项不动） */
  api.ensure = function () {
    if (W.load('pm.ver', 1) < PMVER) return migrate();
    var g = api.groups(), d = defs(), i, j, changed = false, grp, k;
    for (i = 0; i < d.length; i++) {
      grp = null;
      for (j = 0; j < g.length; j++) if (g[j].name === d[i].name) grp = g[j];
      if (!grp) { grp = { name: d[i].name, items: [] }; g.push(grp); changed = true; }
      for (j = 0; j < d[i].items.length; j++) {
        var found = false;
        for (k = 0; k < grp.items.length; k++) if (grp.items[k].name === d[i].items[j].name) found = true;
        if (!found) { grp.items.push({ name: d[i].items[j].name, app: d[i].items[j].app }); changed = true; }
      }
    }
    if (changed) api.save(g);
    return changed;
  };

  return api;
})();

/* 每个内建组给一个像样的图标，不再一律是黄方块「组」 */
W.pm.ICON = {
  '主群组': 'progman', '附件': 'write', '游戏': 'solitaire',
  '系统工具': 'control', '开发工具': 'cppedit', '通讯': 'chat',
  '启动': 'clock', '系统': 'trash'
};
W.pm.iconOf = function (name) { return W.pm.ICON[name] || 'group'; };

W.apps.progman = function (opts) {
  var win = W.createWin({
    title: '程序管理器', app: 'progman', w: 560, h: 360, mem: 96,
    x: opts && opts.x, y: opts && opts.y,
    menu: [
      {
        label: '文件(F)', items: [
          { label: '新建组…', fn: function () { newGroup(); } },
          { label: '删除组…', fn: function () { delGroup(); } },
          { label: '重命名组…', fn: function () { renGroup(); } },
          '-',
          { label: '新建程序项…', fn: function () { newItem(); } },
          '-',
          { label: '运行…', key: 'Ctrl+R', fn: function () { runDlg(); } },
          '-',
          { label: '退出程序管理器', fn: function () { win.close(); } }
        ]
      },
      {
        label: '选项(O)', items: [
          { label: '自动排列图标', fn: function () { autoArrangeAll(); } },
          { label: '最小化时使用图标', fn: function () { W.alert('选项', '网页版窗口最小化后收进任务列表（Ctrl+Esc 打开）。'); } }
        ]
      },
      {
        label: '窗口(W)', items: [
          { label: '层叠', fn: function () { cascade(); } },
          { label: '平铺', fn: function () { tile(); } },
          { label: '排列图标', fn: function () { autoArrangeAll(); } },
          '-',
          { label: '关闭全部窗口', fn: function () { W.closeAll(); } }
        ]
      },
      {
        label: '帮助(H)', items: [
          { label: '帮助主题', key: 'F1', fn: function () { W.launch('help', { topic: 'progman' }); } },
          { label: '关于程序管理器', fn: function () { W.launch('about'); } }
        ]
      }
    ]
  });

  var box = W.el('div');
  box.style.position = 'relative';
  box.style.height = '100%';
  box.style.padding = '8px';
  win.body.appendChild(box);

  function render() {
    var g = W.pm.groups(), i, html = '';
    box.innerHTML = '';
    var grid = W.el('div');
    grid.style.position = 'relative';
    box.appendChild(grid);
    /* 空白处：先注册（优先级低于后面的组图标），整块 box 都有尺寸 */
    if (W.dnd) {
      W.dnd.target(win, box, function (dd) { return dd.type === 'prog' || dd.type === 'file'; },
        function (dd) {
          if (dd.type === 'prog') { W.dndAddProg('主群组', dd.app, dd.name); return true; }
          W.dndOpenFile(dd.name);
          return true;
        });
    }
    for (i = 0; i < g.length; i++) {
      (function (grp, idx) {
        var d = W.el('div', 'dicon');
        d.style.left = (idx % 5) * 86 + 'px';
        d.style.top = Math.floor(idx / 5) * 74 + 'px';
        d.innerHTML = W.iconHTML(W.pm.iconOf(grp.name), 34) + '<div class="lbl" style="color:#000">' + W.esc(grp.name) + '</div>';
        d.ondblclick = function () { W.openGroup(grp.name); };
        if (W.dnd) {
          W.dnd.target(win, d, function (dd) { return dd.type === 'prog' || dd.type === 'file'; },
            function (dd) {
              if (dd.type === 'prog') { W.dndAddProg(grp.name, dd.app, dd.name); return true; }
              W.dndOpenFile(dd.name);
              return true;
            });
        }
        if (W.ua.touch) {
          var last = 0;
          d.onclick = function () {
            var t = new Date().getTime();
            if (t - last < 400) W.openGroup(grp.name);
            last = t;
          };
        }
        grid.appendChild(d);
      })(g[i], i);
    }
    var tip = W.el('div');
    tip.style.position = 'absolute';
    tip.style.left = '8px';
    tip.style.bottom = '26px';
    tip.style.color = '#404040';
    tip.innerHTML = '双击组图标打开组窗口 · 程序项可在组窗口内拖动并自动对齐网格';
    box.appendChild(tip);
  }

  function newGroup() {
    W.prompt('新建组', '组名称：', '新组', function (v) {
      v = W.trim(v);
      if (!v) return;
      if (!W.pm.addGroup(v)) W.alert('新建组', '该组已存在。');
      render();
    });
  }

  function delGroup() {
    var g = W.pm.groups(), names = [], i;
    for (i = 0; i < g.length; i++) names.push(g[i].name);
    W.prompt('删除组', '输入要删除的组名（' + names.join('、') + '）：', '', function (v) {
      if (!W.pm.delGroup(W.trim(v))) W.alert('删除组', '找不到该组。');
      render();
    });
  }

  function renGroup() {
    W.prompt('重命名组', '原组名：', '', function (a) {
      W.prompt('重命名组', '新组名：', a, function (b) {
        if (!W.pm.renameGroup(W.trim(a), W.trim(b))) W.alert('重命名组', '重命名失败。');
        render();
      });
    });
  }

  function newItem() {
    var g = W.pm.groups(), names = [], i;
    for (i = 0; i < g.length; i++) names.push(g[i].name);
    W.prompt('新建程序项', '放入哪个组？（' + names.join('、') + '）', names[0], function (gn) {
      var grp = W.pm.find(W.trim(gn));
      if (!grp) { W.alert('新建程序项', '找不到该组。'); return; }
      itemProp(null, grp);
    });
  }

  function autoArrangeAll() {
    var g = W.pm.groups(), i, j;
    for (i = 0; i < g.length; i++) {
      for (j = 0; j < g[i].items.length; j++) {
        g[i].items[j].x = (j % 6) * 78;
        g[i].items[j].y = Math.floor(j / 6) * 60;
      }
    }
    W.pm.save(g);
    W.openGroupRefreshAll();
    W.alert('排列图标', '所有组内的程序项已按网格重新排列。');
  }

  function cascade() {
    var i, x = 10, y = 10;
    for (i = 0; i < W.wins.length; i++) {
      var w = W.wins[i];
      if (w.max) w.toggleMax();
      w.el.style.left = x + 'px'; w.el.style.top = y + 'px';
      w.x = x; w.y = y;
      x += 22; y += 22;
    }
  }

  function tile() {
    var vp = W.viewport(), n = W.wins.length, i;
    if (!n) return;
    var cols = Math.ceil(Math.sqrt(n)), rows = Math.ceil(n / cols);
    var tw = Math.floor(vp.w / cols), th = Math.floor(vp.h / rows);
    for (i = 0; i < n; i++) {
      var w = W.wins[i];
      if (w.max) w.toggleMax();
      w.el.style.left = (i % cols) * tw + 'px';
      w.el.style.top = Math.floor(i / cols) * th + 'px';
      w.el.style.width = tw + 'px';
      w.el.style.height = th + 'px';
      w.x = (i % cols) * tw; w.y = Math.floor(i / cols) * th; w.w = tw; w.h = th;
      if (w.onResize) w.onResize(tw, th);
    }
  }

  function runDlg() {
    W.prompt('运行', '键入程序名（notepad / calc / clock / files / control / mines / help）：', '', function (v) {
      v = W.trim(v).toLowerCase().replace(/\.exe$/, '');
      if (!W.apps[v]) { W.alert('运行', '找不到程序：' + v); return; }
      W.launch(v);
    });
  }

  win.data.render = render;
  render();
  return win;
};

/* ---------- 组窗口 ---------- */
W.openGroupWindows = {};

W.openGroup = function (name, opts) {
  opts = opts || {};
  var grp = W.pm.find(name);
  if (!grp) return null;
  if (W.openGroupWindows[name] && !W.openGroupWindows[name].closed) {
    W.openGroupWindows[name].focus();
    return W.openGroupWindows[name];
  }
  var win = W.createWin({
    title: name, app: 'group', w: 490, h: 320, mem: 48,
    x: opts.x, y: opts.y,
    data: { key: name },
    menu: [
      {
        label: '文件(F)', items: [
          { label: '新建程序项…', fn: function () { itemProp(null, W.pm.find(name), win); } },
          { label: '删除程序项…', fn: function () { delItem(win, name); } },
          '-',
          { label: '属性…', fn: function () { pickItem(win, name, function (it) { itemProp(it, W.pm.find(name), win); }); } },
          '-',
          { label: '关闭', fn: function () { win.close(); } }
        ]
      },
      {
        label: '选项(O)', items: [
          { label: '自动排列', fn: function () { arrangeGroup(name, win); } },
          { label: '按名称排序', fn: function () { sortGroup(name, win); } },
          '-',
          { label: '对齐到网格', id: 'grp.snap', fn: function () { toggleSnap(win); } },
          { label: '编辑参考线…', fn: function () { W.launch('help', { topic: 'snap' }); } }
        ]
      },
      {
        label: '帮助(H)', items: [
          { label: '帮助主题', key: 'F1', fn: function () { W.launch('help', { topic: 'progman' }); } }
        ]
      }
    ]
  });

  W.openGroupWindows[name] = win;

  win.menuState = function () {
    return { 'grp.snap': { chk: W.snap.on() } };
  };

  var area = W.el('div');
  area.style.position = 'relative';
  area.style.height = '100%';
  area.style.overflow = 'auto';
  win.body.appendChild(area);

  /* 清单第 11/19 项：组窗口区域接收程序图标与文件 */
  if (W.dnd) {
    W.dnd.target(win, area, function (dd) { return dd.type === 'prog' || dd.type === 'file'; },
      function (dd) {
        if (dd.type === 'prog') { W.dndAddProg(name, dd.app, dd.name); return true; }
        W.dndOpenFile(dd.name);
        return true;
      });
  }

  function toggleSnap() {
    var on = W.snap.toggle();
    W.toast(on ? '已对齐到网格（90×68）' : '已关闭网格对齐，程序项可自由摆放');
    render();
  }

  function render() {
    var g = W.pm.find(name);
    var i, MAXW, MAXH, fixed = false;
    area.innerHTML = '';
    if (!g || !g.items) {
      var emp = W.el('div');
      emp.style.cssText = 'padding:12px;color:#404040;line-height:18px';
      emp.innerHTML = '组「' + W.esc(name) + '」已经不存在了。<br>请从程序管理器重新打开其他的组。';
      area.appendChild(emp);
      return;
    }
    MAXW = Math.max(0, area.clientWidth - 80);
    MAXH = Math.max(0, area.clientHeight - 56);
    for (i = 0; i < g.items.length; i++) {
      (function (it, idx) {
        var d = W.el('div', 'dicon');
        var x = (it.x != null) ? it.x : (idx % 5) * 90;
        var y = (it.y != null) ? it.y : Math.floor(idx / 5) * 68;
        /* 老数据里可能存着拖动测试留下的超界坐标，夹回可视区，免得图标跑到窗口外看不见 */
        if (x > MAXW) x = MAXW;
        if (y > MAXH) y = MAXH;
        if (x < 0) x = 0;
        if (y < 0) y = 0;
        if (it.x !== x || it.y !== y) { it.x = x; it.y = y; fixed = true; }
        d.style.left = x + 'px';
        d.style.top = y + 'px';
        d.innerHTML = W.iconHTML(it.app, 32) + '<div class="lbl" style="color:#000">' + W.esc(it.name) + '</div>';
        d.ondblclick = function () { runItem(it); };
        if (W.dnd && it.app) {
          W.dnd.target(win, d, function (dd) { return dd.type === 'file'; }, function (dd) {
            W.launch(it.app, { key: dd.name, file: dd.name });
            W.toast('用「' + it.name + '」打开 ' + dd.name);
            return true;
          });
        }
        if (W.ua.touch) {
          var last = 0;
          d.onclick = function () {
            var t = new Date().getTime();
            if (t - last < 400) runItem(it);
            last = t;
          };
        }
        /* 拖动 + 网格吸附 + 占位交换 */
        var moved = false;
        W.track(d, {
          start: function (p, e) {
            moved = false;
            if (String(e.type).indexOf('touch') >= 0) return true;
            return true;
          },
          move: function (dx, dy) {
            if (dx !== 0 || dy !== 0) moved = true;
            var nx = Math.max(0, x + dx), ny = Math.max(0, y + dy);
            if (W.snap.on()) {
              nx = Math.round(nx / 90) * 90;
              ny = Math.round(ny / 68) * 68;
              if (W.snap.guide()) W.snap.showGuide(area, nx + 38, ny + 32);
            } else {
              nx = Math.round(nx); ny = Math.round(ny);
            }
            d.style.left = nx + 'px';
            d.style.top = ny + 'px';
          },
          end: function () {
            W.snap.hideGuide(area);
            /* 只是点了一下（没有拖动）：直接返回，不重建 DOM。
               以前每次点击松手都会 render() 重建全部图标，双击的第二次点击
               落在新元素上，浏览器就不再派发 dblclick —— 于是「程序打不开」。 */
            if (!moved) return;
            var nx = parseInt(d.style.left, 10), ny = parseInt(d.style.top, 10);
            var sn = W.snap.on();
            var cellX = sn ? Math.round(nx / 90) * 90 : nx;
            var cellY = sn ? Math.round(ny / 68) * 68 : ny;
            /* W.pm.find 每次返回新解析的副本：必须写回“新鲜”的那份，否则坐标存不进存储 */
            var gg = W.pm.find(name), k, me = -1;
            if (!gg) return;
            for (k = 0; k < gg.items.length; k++) {
              if (gg.items[k] === it) { me = k; break; }
            }
            if (me < 0) {
              for (k = 0; k < gg.items.length; k++) {
                if (gg.items[k].name === it.name && gg.items[k].app === it.app) { me = k; break; }
              }
            }
            if (me < 0) { render(); return; }
            if (sn) {
              for (k = 0; k < gg.items.length; k++) {
                if (k === me) continue;
                var o = gg.items[k];
                var ox = (o.x != null) ? o.x : (k % 5) * 90;
                var oy = (o.y != null) ? o.y : Math.floor(k / 5) * 68;
                if (ox === cellX && oy === cellY) {
                  o.x = x; o.y = y;   /* 交换位置 */
                }
              }
            }
            gg.items[me].x = cellX;
            gg.items[me].y = cellY;
            var all = W.pm.groups(), gi = -1, gj;
            for (gj = 0; gj < all.length; gj++) if (all[gj].name === name) { gi = gj; break; }
            if (gi >= 0) all[gi] = gg;
            W.pm.save(all);          /* 存的是“全部组”数组，不是单个组 */
            render();
          }
        });
        area.appendChild(d);
      })(g.items[i], i);
    }
    var hint = W.el('div');
    hint.style.position = 'absolute';
    hint.style.left = '6px';
    hint.style.bottom = '4px';
    hint.style.color = '#606060';
    hint.innerHTML = g.items.length ? '' : '（空组：文件 → 新建程序项）';
    area.appendChild(hint);
    /* 上面把超界坐标夹回可视区了，这里一次性写回存储 */
    if (fixed) {
      var all = W.pm.groups(), gi = -1, gj;
      for (gj = 0; gj < all.length; gj++) if (all[gj].name === name) { gi = gj; break; }
      if (gi >= 0) { all[gi] = g; W.pm.save(all); }
    }
  }

  function runItem(it) {
    if (!it.app) { W.alert('程序项', '该项没有关联程序。'); return; }
    var w = W.launch(it.app, { runMode: it.runMode || 0 });
    if (w && it.runMode === 2) w.toggleMax();
    if (w && it.runMode === 1) w.minimize();
  }

  win.data.render = render;
  win.onResize = function () { render(); };
  render();
  return win;
};

W.openGroupRefreshAll = function () {
  for (var k in W.openGroupWindows) {
    if (!W.openGroupWindows.hasOwnProperty(k)) continue;
    var w = W.openGroupWindows[k];
    if (w && !w.closed && w.data.render) w.data.render();
  }
};

/* 程序项属性（对应原生第 12 项） */
W.itemProp = function (it, grp, ownerWin) {
  var isNew = !it;
  it = it || { name: '', app: 'notepad', x: 0, y: grp.items.length * 60 % 300, runMode: 0, hotkey: '', cmd: '', dir: '' };
  var appOpts = '', k;
  var list = ['notepad', 'calc', 'clock', 'files', 'control', 'tasklist', 'help', 'about', 'mines', 'log', 'trash', 'progman'];
  for (k = 0; k < list.length; k++) {
    appOpts += '<option value="' + list[k] + '"' + (it.app === list[k] ? ' selected' : '') + '>' + list[k] + '</option>';
  }
  var html =
    '<table cellpadding="2" cellspacing="0" style="width:100%">' +
    '<tr><td style="width:74px">说明：</td><td><input id="ip_name" class="txt" style="width:96%" value="' + W.esc(it.name) + '"></td></tr>' +
    '<tr><td>命令行：</td><td><select id="ip_app" class="txt" style="width:97%">' + appOpts + '</select></td></tr>' +
    '<tr><td>工作目录：</td><td><input id="ip_dir" class="txt" style="width:96%" value="' + W.esc(it.dir || '') + '"></td></tr>' +
    '<tr><td>运行方式：</td><td><select id="ip_mode" class="txt" style="width:97%">' +
    '<option value="0"' + (it.runMode === 0 ? ' selected' : '') + '>常规窗口</option>' +
    '<option value="1"' + (it.runMode === 1 ? ' selected' : '') + '>最小化</option>' +
    '<option value="2"' + (it.runMode === 2 ? ' selected' : '') + '>最大化</option></select></td></tr>' +
    '<tr><td>快捷键：</td><td><input id="ip_hot" class="txt" style="width:96%" value="' + W.esc(it.hotkey || '') + '" placeholder="如 Ctrl+Alt+N"></td></tr>' +
    '</table><div id="ip_err" style="color:#a00;padding-top:4px"></div>';

  W.dialog({
    title: isNew ? '新建程序项' : '程序项属性', w: 360, h: 230, html: html,
    buttons: [
      {
        label: '确定', pri: true, fn: function () {
          var nm = W.trim(W.$('ip_name').value);
          if (!nm) { W.$('ip_err').innerHTML = '说明不能为空。'; return false; }
          var dup = false, i;
          for (i = 0; i < grp.items.length; i++) {
            if (grp.items[i] !== it && grp.items[i].name === nm) dup = true;
          }
          if (dup) { W.$('ip_err').innerHTML = '同一组内已存在同名程序项。'; return false; }
          it.name = nm;
          it.app = W.$('ip_app').value;
          it.dir = W.$('ip_dir').value;
          it.runMode = parseInt(W.$('ip_mode').value, 10);
          it.hotkey = W.$('ip_hot').value;
          if (isNew) grp.items.push(it);
          var g = W.pm.groups(), gi;
          for (gi = 0; gi < g.length; gi++) if (g[gi].name === grp.name) g[gi] = grp;
          W.pm.save(g);
          W.openGroupRefreshAll();
        }
      },
      { label: '取消' }
    ]
  });
};

W.pickItem = function (win, grpName, cb) {
  var grp = W.pm.find(grpName), names = [], i;
  if (!grp || !grp.items.length) { W.alert('程序项', '该组里还没有程序项。'); return; }
  for (i = 0; i < grp.items.length; i++) names.push(grp.items[i].name);
  W.prompt('选择程序项', '输入程序项名称（' + names.join('、') + '）：', names[0], function (v) {
    for (i = 0; i < grp.items.length; i++) if (grp.items[i].name === W.trim(v)) { cb(grp.items[i]); return; }
    W.alert('选择程序项', '找不到该项目。');
  });
};

W.delItem = function (win, grpName) {
  W.pickItem(win, grpName, function (it) {
    var grp = W.pm.find(grpName);
    W.confirm('删除程序项', '确定删除“' + it.name + '”？', function () {
      var i;
      for (i = 0; i < grp.items.length; i++) if (grp.items[i] === it) { grp.items.splice(i, 1); break; }
      var g = W.pm.groups(), gi;
      for (gi = 0; gi < g.length; gi++) if (g[gi].name === grp.name) g[gi] = grp;
      W.pm.save(g);
      W.openGroupRefreshAll();
    });
  });
};

W.arrangeGroup = function (name, win) {
  var grp = W.pm.find(name), i;
  for (i = 0; i < grp.items.length; i++) {
    grp.items[i].x = (i % 6) * 78;
    grp.items[i].y = Math.floor(i / 6) * 60;
  }
  var g = W.pm.groups(), gi;
  for (gi = 0; gi < g.length; gi++) if (g[gi].name === name) g[gi] = grp;
  W.pm.save(g);
  if (win && win.data.render) win.data.render();
};

W.sortGroup = function (name, win) {
  var grp = W.pm.find(name);
  grp.items.sort(function (a, b) { return a.name > b.name ? 1 : (a.name < b.name ? -1 : 0); });
  var g = W.pm.groups(), gi, i;
  for (gi = 0; gi < g.length; gi++) if (g[gi].name === name) g[gi] = grp;
  for (i = 0; i < grp.items.length; i++) { grp.items[i].x = (i % 6) * 78; grp.items[i].y = Math.floor(i / 6) * 60; }
  W.pm.save(g);
  if (win && win.data.render) win.data.render();
};

/* ==================== 记事本 ==================== */
W.apps.notepad = function (opts) {
  opts = opts || {};
  var fileName = opts.key || '';
  var rec = fileName ? W.fs.read(fileName) : null;
  var text = rec ? rec.text : (opts.text || '');
  var dirty = false;

  var win = W.createWin({
    title: (fileName || '无标题') + ' - 记事本',
    app: 'notepad', w: 520, h: 360, mem: 128,
    x: opts.x, y: opts.y, data: { key: fileName },
    onClose: function () {
      if (!dirty) return true;
      W.confirm('记事本', '“' + (fileName || '无标题') + '”已修改，要保存吗？', function () {
        save(function () { win.close(true); });
      });
      return false;
    },
    menu: [
      {
        label: '文件(F)', items: [
          { label: '新建', fn: function () { newFile(); } },
          { label: '打开…', fn: function () { openDlg(); } },
          { label: '保存', key: 'Ctrl+S', id: 'np.save', fn: function () { save(); } },
          { label: '另存为…', fn: function () { saveAs(); } },
          '-',
          { label: '页面设置…', fn: function () { W.alert('页面设置', '网页版不支持打印机，页面设置已省略。'); } },
          '-', { label: '退出', fn: function () { win.close(); } }
        ]
      },
      {
        label: '编辑(E)', items: [
          { label: '撤消', key: 'Ctrl+Z', id: 'np.undo', fn: function () { try { ta.focus(); document.execCommand('undo', false, null); } catch (e) { } } },
          '-',
          { label: '剪切', id: 'np.cut', fn: function () { try { ta.focus(); document.execCommand('cut'); } catch (e) { } } },
          { label: '复制', id: 'np.copy', fn: function () { try { ta.focus(); document.execCommand('copy'); } catch (e) { } } },
          { label: '粘贴', id: 'np.paste', fn: function () { W.alert('粘贴', '请使用系统快捷键 Ctrl+V 粘贴。'); } },
          { label: '删除', id: 'np.del', fn: function () { delSel(); } },
          '-',
          { label: '全选', id: 'np.all', fn: function () { ta.focus(); ta.select(); } },
          { label: '时间/日期', key: 'F5', id: 'np.date', fn: function () { insertDate(); } },
          { label: '自动换行', id: 'np.wrap', fn: function () { wrap = !wrap; ta.wrap = wrap ? 'soft' : 'off'; ta.style.whiteSpace = wrap ? 'pre-wrap' : 'pre'; } }
        ]
      },
      {
        label: '编码(E)', items: [
          { label: '显示文件编码…', fn: function () { showEnc(); } },
          '-',
          { label: '按 GBK（936）重新解码', fn: function () { redecode(936); } },
          { label: '按 Big5（950）重新解码', fn: function () { redecode(950); } },
          { label: '按 Shift_JIS（932）重新解码', fn: function () { redecode(932); } },
          { label: '按 UTF-8（65001）重新解码', fn: function () { redecode(65001); } },
          '-',
          { label: '以 UTF-8 保存', fn: function () { save(); } }
        ]
      },
      {
        label: '搜索(S)', items: [
          { label: '查找…', fn: function () { find(); } },
          { label: '查找下一个', key: 'F3', id: 'np.findnext', fn: function () { findNext(); } }
        ]
      },
      {
        label: '帮助(H)', items: [
          { label: '帮助主题', key: 'F1', fn: function () { W.launch('help', { topic: 'notepad' }); } },
          { label: '关于记事本', fn: function () { W.launch('about'); } }
        ]
      }
    ]
  });

  var ta = W.el('textarea', 'txt');
  ta.style.width = '100%';
  ta.style.height = '100%';
  ta.style.border = '0';
  ta.style.padding = '2px';
  ta.style.fontFamily = '"Courier New",Courier,monospace';
  ta.style.fontSize = '13px';
  ta.style.background = '#fff';
  ta.value = text;
  ta.wrap = 'soft';
  win.body.style.background = '#fff';
  win.body.style.overflow = 'hidden';
  win.body.appendChild(ta);
  var wrap = true;
  /* 清单第 9 项：菜单状态集中给出，ui.js 每次弹菜单时求值 */
  win.menuState = function () {
    var has = (ta.value || '').length > 0;
    var sel = false;
    try { sel = ta.selectionStart !== ta.selectionEnd; } catch (e) { sel = false; }
    return {
      'np.undo': { dis: !dirty },
      'np.cut': { dis: !sel },
      'np.copy': { dis: !sel },
      'np.del': { dis: !sel && !has },
      'np.all': { dis: !has },
      'np.save': { dis: !dirty && !!fileName },
      'np.wrap': { chk: wrap },
      'np.findnext': { dis: !(win.data && win.data.lastFind) }
    };
  };

  ta.onkeydown = function (e) {
    e = e || window.event;
    if (e.ctrlKey && e.keyCode === 83) { W.stop(e); save(); return false; }
    if (e.keyCode === 116) { W.stop(e); insertDate(); return false; }
  };
  ta.oninput = function () { dirty = true; setTitle(); };
  ta.onpropertychange = function () { if (window.event && window.event.propertyName === 'value') { dirty = true; setTitle(); } };

  function setTitle() {
    win.setTitle((fileName || '无标题') + (dirty ? ' *' : '') + ' - 记事本');
  }

  /* 清单第 19 项：文件拖进记事本窗口就直接读进来 */
  if (W.dnd) {
    W.dnd.target(win, win.el, function (dd) { return dd.type === 'file'; }, function (dd) {
      var r = W.fs.read(dd.name);
      if (!r) { W.alert('拖放', '读不到 ' + dd.name); return true; }
      fileName = r.name;
      ta.value = r.text;
      dirty = false;
      win.data.key = fileName;
      setTitle();
      W.toast('已打开 ' + fileName);
      return true;
    });
  }

  function newFile() {
    if (dirty) {
      W.confirm('记事本', '当前内容未保存，继续将丢失修改。继续吗？', function () { reset(); });
      return;
    }
    reset();
  }
  function reset() {
    fileName = ''; ta.value = ''; dirty = false; setTitle();
  }

  function showEnc() {
    if (!fileName) { W.alert('文件编码', '当前是无标题文档，保存后用本机 UTF-8 存储。'); return; }
    var tag = W.cp.tagOf(fileName), bin = W.cp.binOf(fileName), det = '';
    if (bin) det = W.cp.detect(bin).why;
    W.alert('文件编码', '文件：' + fileName +
      '\n虚拟盘存储：Unicode（内部 UTF-8）' +
      (tag ? '\n原始字节记录的代码页：' + W.cp.name(tag) : '\n没有原始字节记录') +
      (det ? '\n探测依据：' + det : '') +
      '\n当前 ANSI 代码页：' + W.cp.name(W.cp.cur()));
  }

  function redecode(cp) {
    if (!fileName) { W.alert('编码', '请先保存或用「另存为」给文件起个名字。'); return; }
    var bin = W.cp.binOf(fileName);
    if (!bin) {
      W.alert('编码', '“' + fileName + '”没有原始字节记录（它本身就是 Unicode 文本），无法按别的代码页重新解释。\n\n可以先用「代码页」程序打开本地文本文件，再把解码结果存进虚拟盘。');
      return;
    }
    var r = W.cp.decode(bin, cp);
    ta.value = r.text;
    ta.style.fontFamily = W.cp.fontStack(cp);
    dirty = true; setTitle();
    W.cp.set(cp);
    W.toast('已按 ' + W.cp.name(cp) + ' 重新解码' + (r.ok ? '' : '（失败，已退回 Latin-1）'));
  }

  function save(cb) {
    if (!fileName) { saveAs(cb); return; }
    W.fs.write(fileName, ta.value);
    if (W.cp) W.cp.dropBin(fileName);
    dirty = false; setTitle();
    if (cb) cb();
  }

  function saveAs(cb) {
    W.prompt('另存为', '文件名（自动大写，如 NOTE.TXT）：', fileName || 'NOTE.TXT', function (v) {
      v = W.trim(v).toUpperCase();
      if (!v) return;
      fileName = v;
      W.fs.write(fileName, ta.value);
      dirty = false;
      win.data.key = fileName;
      setTitle();
      if (cb) cb();
    });
  }

  function openDlg() {
    var list = W.fs.list('C'), i, html = '<div style="max-height:180px;overflow:auto">';
    for (i = 0; i < list.length; i++) {
      html += '<div style="padding:2px 0"><a href="javascript:void(0)" onclick="W.notepadOpen(\'' + W.esc(list[i].name) + '\')">' + W.esc(list[i].name) + '</a>' +
        ' <span style="color:#606060">' + list[i].text.length + ' 字节 · ' + W.esc(list[i].mtime) + '</span></div>';
    }
    html += '</div>';
    W.dialog({ title: '打开', html: html, w: 380, h: 220, buttons: [{ label: '取消' }] });
  }

  W.notepadOpen = function (nm) {
    var r = W.fs.read(nm);
    if (!r) return;
    fileName = r.name; ta.value = r.text; dirty = false; win.data.key = fileName; setTitle();
  };

  function delSel() {
    if (ta.setSelectionRange) {
      var s = ta.selectionStart, e = ta.selectionEnd;
      ta.value = ta.value.substring(0, s) + ta.value.substring(e);
    } else {
      ta.value = '';
    }
    dirty = true; setTitle();
  }

  function insertDate() {
    var d = new Date();
    var s = W.pad(d.getHours(), 2) + ':' + W.pad(d.getMinutes(), 2) + ' ' +
      d.getFullYear() + '-' + W.pad(d.getMonth() + 1, 2) + '-' + W.pad(d.getDate(), 2);
    if (ta.selectionStart != null && ta.setSelectionRange) {
      var a = ta.selectionStart;
      ta.value = ta.value.substring(0, a) + s + ta.value.substring(ta.selectionEnd);
    } else ta.value += s;
    dirty = true; setTitle();
  }

  var lastFind = '';
  function find() {
    W.prompt('查找', '查找内容：', lastFind, function (v) {
      lastFind = v;
      findNext();
    });
  }
  function findNext() {
    if (!lastFind) { find(); return; }
    var idx = ta.value.indexOf(lastFind, (ta.selectionEnd || 0));
    if (idx < 0) idx = ta.value.indexOf(lastFind);
    if (idx < 0) { W.alert('查找', '找不到“' + lastFind + '”。'); return; }
    try { ta.focus(); ta.setSelectionRange(idx, idx + lastFind.length); }
    catch (e) { }
  }

  setTitle();
  setTimeout(function () { try { ta.focus(); } catch (e) { } }, 50);
  return win;
};

/* ==================== 计算器 ==================== */
W.apps.calc = function (opts) {
  var win = W.createWin({
    title: '计算器', app: 'calc', w: 248, h: 268, mem: 32,
    x: opts && opts.x, y: opts && opts.y, resizable: false,
    menu: [
      { label: '编辑(E)', items: [{ label: '复制结果', fn: function () { W.alert('计算器', '结果：' + disp); } }] },
      { label: '查看(V)', items: [{ label: '标准型', fn: function () { } }, { label: '科学型', fn: function () { W.alert('查看', '网页版暂提供标准型。'); } }] },
      { label: '帮助(H)', items: [{ label: '帮助主题', key: 'F1', fn: function () { W.launch('help', { topic: 'calc' }); } }] }
    ]
  });

  var disp = '0', acc = null, op = '', fresh = true;

  var wrap = W.el('div');
  wrap.style.padding = '6px';
  win.body.appendChild(wrap);

  var out = W.el('div', 'sunken');
  out.style.height = '22px';
  out.style.lineHeight = '22px';
  out.style.textAlign = 'right';
  out.style.padding = '2px 4px';
  out.style.marginBottom = '6px';
  out.style.fontFamily = '"Courier New",monospace';
  out.style.fontSize = '15px';
  out.style.overflow = 'hidden';
  out.innerHTML = disp;
  wrap.appendChild(out);

  var keys = [
    ['C', 'CE', '←', '/'],
    ['7', '8', '9', '*'],
    ['4', '5', '6', '-'],
    ['1', '2', '3', '+'],
    ['±', '0', '.', '=']
  ];

  var table = W.el('table');
  table.setAttribute('cellspacing', '2');
  table.setAttribute('cellpadding', '0');
  table.style.width = '100%';
  for (var r = 0; r < keys.length; r++) {
    var tr = W.el('tr');
    for (var c = 0; c < keys[r].length; c++) {
      (function (k) {
        var td = W.el('td');
        var b = W.el('button', 'btn');
        b.innerHTML = k;
        b.style.width = '100%';
        b.style.minWidth = '0';
        b.style.height = '26px';
        if (k === '=' ) b.className = 'btn pri';
        b.onclick = function () { press(k); };
        td.appendChild(b);
        tr.appendChild(td);
      })(keys[r][c]);
    }
    table.appendChild(tr);
  }
  wrap.appendChild(table);

  function show() { out.innerHTML = W.esc(disp); }

  function calc(a, b, o) {
    a = parseFloat(a); b = parseFloat(b);
    if (o === '+') return a + b;
    if (o === '-') return a - b;
    if (o === '*') return a * b;
    if (o === '/') return b === 0 ? 'ERR' : a / b;
    return b;
  }

  function press(k) {
    if (k >= '0' && k <= '9') {
      if (fresh) { disp = k; fresh = false; }
      else disp = (disp === '0' ? '' : disp) + k;
    } else if (k === '.') {
      if (fresh) { disp = '0.'; fresh = false; }
      else if (disp.indexOf('.') < 0) disp += '.';
    } else if (k === 'C') { disp = '0'; acc = null; op = ''; fresh = true; }
    else if (k === 'CE') { disp = '0'; fresh = true; }
    else if (k === '←') { disp = disp.length > 1 ? disp.substring(0, disp.length - 1) : '0'; }
    else if (k === '±') { disp = (disp.charAt(0) === '-') ? disp.substring(1) : '-' + disp; }
    else if (k === '/' || k === '*' || k === '-' || k === '+') {
      if (op && !fresh) { acc = calc(acc, disp, op); disp = String(acc); }
      else acc = parseFloat(disp);
      op = k; fresh = true;
    } else if (k === '=') {
      if (op) { acc = calc(acc, disp, op); disp = String(acc); op = ''; fresh = true; }
    }
    if (String(disp).length > 16) disp = String(parseFloat(disp).toPrecision(12));
    show();
  }

  show();
  return win;
};

/* ==================== 时钟 ==================== */
W.apps.clock = function (opts) {
  var win = W.createWin({
    title: '时钟', app: 'clock', w: 220, h: 200, mem: 24,
    x: opts && opts.x, y: opts && opts.y, resizable: false,
    onClose: function () { if (W.idle) W.idle.un('clock.draw'); return true; },
    menu: [
      { label: '设置(S)', items: [
        { label: '指针式', fn: function () { mode = 0; draw(); } },
        { label: '数字式', fn: function () { mode = 1; draw(); } },
        { label: '设置字体…', fn: function () { W.alert('时钟', '使用系统等宽字体。'); } }
      ] },
      { label: '帮助(H)', items: [{ label: '帮助主题', key: 'F1', fn: function () { W.launch('help', { topic: 'clock' }); } }] }
    ]
  });
  var mode = parseInt(W.get('clock.mode', '0'), 10);
  var face = W.el('div', 'sunken');
  face.style.margin = '10px';
  face.style.height = '92px';
  face.style.lineHeight = '92px';
  face.style.textAlign = 'center';
  face.style.background = '#fff';
  face.style.fontFamily = '"Courier New",monospace';
  face.style.fontSize = '28px';
  win.body.appendChild(face);
  var info = W.el('div');
  info.style.textAlign = 'center';
  info.style.color = '#404040';
  win.body.appendChild(info);

  function draw() {
    var d = new Date();
    var hh = W.pad(d.getHours(), 2), mm = W.pad(d.getMinutes(), 2), ss = W.pad(d.getSeconds(), 2);
    if (mode === 1) { face.innerHTML = hh + ':' + mm; face.style.fontSize = '34px'; }
    else {
      /* 指针式：用字符画模拟表盘 */
      var cx = '·', arr = [];
      face.style.fontSize = '26px';
      face.innerHTML = hh + ':' + mm + ':' + ss;
    }
    info.innerHTML = d.getFullYear() + ' 年 ' + (d.getMonth() + 1) + ' 月 ' + d.getDate() + ' 日 · 星期' + '日一二三四五六'.charAt(d.getDay());
    face.onclick = function () { mode = mode ? 0 : 1; W.set('clock.mode', String(mode)); draw(); };
  }

  draw();
  /* 第 70 项：统一空闲队列，窗口关掉时按 key 注销，不会留一个野定时器 */
  if (W.idle) W.idle.every('clock.draw', 1000, function () {
    if (win.closed) { W.idle.un('clock.draw'); return; }
    draw();
  });
  return win;
};

/* ==================== 扫雷 ==================== */
W.apps.mines = function (opts) {
  var N = 9, MINES = 10;
  var win = W.createWin({
    title: '扫雷', app: 'mines', w: 268, h: 300, mem: 48,
    x: opts && opts.x, y: opts && opts.y, resizable: false,
    menu: [
      { label: '游戏(G)', items: [
        { label: '开局', key: 'F2', fn: function () { reset(); } },
        { label: '初级 9×9 / 10 雷', fn: function () { N = 9; MINES = 10; reset(); resize(); } },
        { label: '中级 12×12 / 22 雷', fn: function () { N = 12; MINES = 22; reset(); resize(); } },
        '-',
        { label: '标记模式（触屏用）', fn: function () { flagMode = !flagMode; bar.innerHTML = flagMode ? '标记模式：开' : '标记模式：关'; } }
      ] },
      { label: '帮助(H)', items: [{ label: '帮助主题', key: 'F1', fn: function () { W.launch('help', { topic: 'mines' }); } }] }
    ]
  });

  var wrap = W.el('div');
  wrap.style.padding = '6px';
  win.body.appendChild(wrap);
  var bar = W.el('div');
  bar.style.padding = '2px 0 6px';
  bar.innerHTML = '标记模式：关';
  wrap.appendChild(bar);
  var grid = W.el('div');
  wrap.appendChild(grid);

  var cells = [], revealed = 0, dead = false, won = false, flagMode = false, t0 = 0, timer = null;

  function reset() {
    cells = []; revealed = 0; dead = false; won = false;
    var i, j;
    for (i = 0; i < N * N; i++) cells.push({ mine: false, open: false, flag: false, n: 0 });
    var placed = 0;
    while (placed < MINES) {
      var k = Math.floor(Math.random() * N * N);
      if (!cells[k].mine) { cells[k].mine = true; placed++; }
    }
    for (i = 0; i < N; i++) for (j = 0; j < N; j++) {
      var c = cells[i * N + j], cnt = 0;
      for (var a = -1; a <= 1; a++) for (var b = -1; b <= 1; b++) {
        var x = i + a, y = j + b;
        if (x < 0 || y < 0 || x >= N || y >= N || (!a && !b)) continue;
        if (cells[x * N + y].mine) cnt++;
      }
      c.n = cnt;
    }
    draw();
    t0 = new Date().getTime();
    if (W.idle) W.idle.every('mines.tick', 1000, function () {
      if (win.closed || dead || won) { W.idle.un('mines.tick'); return; }
      tick();
    });
  }

  function tick() {
    if (dead || won) return;
    bar.innerHTML = (flagMode ? '标记模式：开' : '标记模式：关') + ' · 用时 ' + Math.floor((new Date().getTime() - t0) / 1000) + ' 秒';
  }

  function draw() {
    var html = '<table cellspacing="1" cellpadding="0" style="border:2px solid;border-color:#808080 #fff #fff #808080">';
    for (var i = 0; i < N; i++) {
      html += '<tr>';
      for (var j = 0; j < N; j++) {
        var c = cells[i * N + j];
        var txt = '', bg = '#c0c0c0', bd = 'border:1px solid;border-color:#dfdfdf #808080 #808080 #dfdfdf';
        if (c.open) {
          bg = '#b8b8b8'; bd = 'border:1px solid #b8b8b8';
          txt = c.mine ? '✳' : (c.n ? String(c.n) : '');
        } else if (c.flag) txt = '⚑';
        html += '<td data-i="' + (i * N + j) + '" style="width:22px;height:22px;text-align:center;font:bold 13px Tahoma;background:' + bg + ';' + bd + ';cursor:default">' + txt + '</td>';
      }
      html += '</tr>';
    }
    html += '</table>';
    grid.innerHTML = html;
    var tds = grid.getElementsByTagName('td'), k;
    for (k = 0; k < tds.length; k++) {
      tds[k].onmousedown = function (e) {
        e = e || window.event;
        var i = parseInt(this.getAttribute('data-i'), 10);
        if (e.button === 2 || flagMode) doFlag(i);
        else doOpen(i);
        return false;
      };
      tds[k].oncontextmenu = function (e) {
        var i = parseInt(this.getAttribute('data-i'), 10);
        doFlag(i);
        return false;
      };
    }
  }

  function doFlag(i) {
    if (dead || won) return;
    var c = cells[i];
    if (c.open) return;
    c.flag = !c.flag;
    draw();
  }

  function doOpen(i) {
    if (dead || won) return;
    var c = cells[i];
    if (c.open || c.flag) return;
    if (c.mine) { c.open = true; dead = true; draw(); W.alert('扫雷', '踩到雷了，再来一局？'); return; }
    flood(i);
    draw();
    if (revealed >= N * N - MINES) { won = true; W.alert('扫雷', '恭喜，全部排除！'); }
  }

  function flood(i) {
    var stack = [i];
    while (stack.length) {
      var k = stack.pop();
      var c = cells[k];
      if (c.open || c.flag || c.mine) continue;
      c.open = true; revealed++;
      if (c.n === 0) {
        var row = Math.floor(k / N), col = k % N;
        for (var a = -1; a <= 1; a++) for (var b = -1; b <= 1; b++) {
          var x = row + a, y = col + b;
          if (x < 0 || y < 0 || x >= N || y >= N) continue;
          stack.push(x * N + y);
        }
      }
    }
  }

  function resize() {
    win.el.style.width = (N * 24 + 36) + 'px';
    win.el.style.height = (N * 24 + 96) + 'px';
    win.w = N * 24 + 36; win.h = N * 24 + 96;
  }

  reset();
  return win;
};

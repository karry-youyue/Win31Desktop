/* ==========================================================================
   Win31Web · apps6.js
   web.7 批次：空当接龙（重要游戏补缺）、文件关联编辑、备份与还原
   纯前端，无外部请求；数据只落在本浏览器。
   ========================================================================== */

/* ---------------------------------------------------------------- 空当接龙 */
W.apps.freecell = function (opts) {
  var SNAME = ['♠', '♥', '♦', '♣'], RED = [0, 1, 1, 0], RANK = ['A', '2', '3', '4', '5', '6', '7', '8', '9', '10', 'J', 'Q', 'K'];
  var win = W.createWin({
    title: '空当接龙', app: 'freecell', w: 660, h: 560, mem: 108,
    x: opts && opts.x, y: opts && opts.y,
    menu: [
      { label: '游戏(G)', items: [
        { label: '新一局', key: 'F2', fn: function () { deal(Math.floor(Math.random() * 99999) + 1); } },
        { label: '选局…', fn: function () {
          W.prompt('空当接龙 - 选局', '输入局号（1-99999）：', String(seed), function (v) {
            var n = parseInt(v, 10);
            if (!n || n < 1 || n > 99999) { W.alert('空当接龙', '局号需要在 1 到 99999 之间。'); return; }
            deal(n);
          });
        } },
        { label: '撤销', fn: function () { undo(); } }
      ] },
      { label: '帮助(H)', items: [
        { label: '规则', fn: function () { rules(); } },
        { label: '帮助主题', key: 'F1', fn: function () { W.launch('help', { topic: 'freecell' }); } }
      ] }
    ]
  });

  var box = W.el('div');
  box.style.cssText = 'padding:6px 6px 20px 6px;background:#008000;height:100%;width:100%;position:relative;overflow:hidden;box-sizing:border-box;';
  win.body.appendChild(box);
  win.body.style.overflow = 'hidden';
  var stage = W.el('div');
  stage.style.cssText = 'position:absolute;left:6px;top:6px;right:6px;bottom:20px;overflow:hidden;';
  box.appendChild(stage);
  var status = W.el('div');
  status.style.cssText = 'position:absolute;left:6px;bottom:3px;color:#fff;font-size:11px;white-space:nowrap;';
  box.appendChild(status);

  var CW = 66, CH = 88, GAPX = 8, TOPY = 6, COLY = 104, OFF = 20;
  /* 按窗口宽度算牌尺寸：手机竖屏也能放下 8 列 */
  function metrics() {
    var avail = (win.w || 660) - 16, gap = (win.w || 660) < 560 ? 3 : 8;
    var cw = Math.floor((avail - gap * 7) / 8);
    if (cw > 66) cw = 66;
    if (cw < 34) cw = 34;
    CW = cw; GAPX = gap; CH = Math.round(cw * 1.34);
    OFF = Math.max(12, Math.round(CH * 0.22));
    COLY = Math.max(64, Math.round(CH * 0.92)) + 16;
  }
  var cols = [[], [], [], [], [], [], [], []], free = [null, null, null, null], found = [[], [], [], []];
  var sel = null, hist = [], moves = 0, seed = 1, t0 = 0, won = false;

  function isRed(c) { return RED[c.s] === 1; }

  /* 洗牌：用局号做线性同余，保证同一局号牌序一致 */
  function deal(n) {
    seed = n;
    var deck = [], i, j, r, s;
    for (s = 0; s < 4; s++) for (r = 0; r < 13; r++) deck.push({ s: s, r: r });
    var x = (n * 214013 + 2531011) % 2147483647;
    for (i = deck.length - 1; i > 0; i--) {
      x = (x * 1103515245 + 12345) % 2147483647;
      j = x % (i + 1);
      var t = deck[i]; deck[i] = deck[j]; deck[j] = t;
    }
    cols = [[], [], [], [], [], [], [], []];
    for (i = 0; i < 52; i++) cols[i % 8].push(deck[i]);
    free = [null, null, null, null];
    found = [[], [], [], []];
    sel = null; hist = []; moves = 0; won = false;
    t0 = new Date().getTime();
    render();
  }

  function snap() {
    hist.push({ cols: W.json.parse(W.json.stringify(cols)), free: W.json.parse(W.json.stringify(free)),
      found: W.json.parse(W.json.stringify(found)), moves: moves });
    if (hist.length > 60) hist.shift();
  }
  function undo() {
    if (!hist.length) { W.toast('空当接龙：没有可撤销的走法'); return; }
    var h = hist.pop();
    cols = h.cols; free = h.free; found = h.found; moves = h.moves;
    sel = null; won = false; render();
  }

  function freeCount() { var i, n = 0; for (i = 0; i < 4; i++) if (!free[i]) n++; return n; }
  function emptyCols() { var i, n = 0; for (i = 0; i < 8; i++) if (!cols[i].length) n++; return n; }
  function capacity() { return (freeCount() + 1) * (emptyCols() + 1); }

  /* 从第 ci 列第 idx 张开始，是否构成可整体搬走的花色交替降序序列 */
  function runOK(ci, idx) {
    var a = cols[ci], i;
    for (i = idx; i < a.length - 1; i++) {
      if (a[i].r !== a[i + 1].r + 1) return false;
      if (isRed(a[i]) === isRed(a[i + 1])) return false;
    }
    return true;
  }

  function canToFound(c) {
    var f = found[c.s];
    if (!f.length) return c.r === 0;
    return c.r === f[f.length - 1].r + 1;
  }
  function canToCol(c, ci) {
    var a = cols[ci];
    if (!a.length) return true;
    var top = a[a.length - 1];
    return top.r === c.r + 1 && isRed(top) !== isRed(c);
  }

  function dblToFound(ci, idx) {
    var a = cols[ci], c = a[idx];
    if (idx !== a.length - 1) return false;
    if (!canToFound(c)) return false;
    snap(); a.pop(); found[c.s].push(c); moves++; sel = null; render(); checkWin();
    return true;
  }

  function tryMoveTo(ci) {
    if (!sel) return;
    var from = sel.ci, idx = sel.idx, a = cols[from];
    if (from === ci) { sel = null; render(); return; }
    if (!runOK(from, idx)) { W.toast('空当接龙：只能整体搬动降序且红黑交替的一段'); sel = null; render(); return; }
    var n = a.length - idx;
    if (n > capacity()) { W.toast('空当接龙：空档不够，最多能搬 ' + capacity() + ' 张'); return; }
    if (!canToCol(a[idx], ci)) { W.toast('空当接龙：目标列必须大一点、且颜色相反'); return; }
    snap();
    var part = a.splice(idx, n), i;
    for (i = 0; i < part.length; i++) cols[ci].push(part[i]);
    moves++; sel = null; render(); checkWin();
  }

  function tryMoveToFree(fi) {
    if (!sel) return;
    var a = cols[sel.ci];
    if (sel.idx !== a.length - 1) { W.toast('空当接龙：空档只能放单张'); return; }
    if (free[fi]) { W.toast('空当接龙：这个空档已占用'); return; }
    snap(); free[fi] = a.pop(); moves++; sel = null; render(); checkWin();
  }

  function tryMoveToFound(si) {
    if (!sel) return;
    var a = cols[sel.ci], c = a[sel.idx];
    if (sel.idx !== a.length - 1) { W.toast('空当接龙：翻牌区只能放单张'); return; }
    if (c.s !== si) { W.toast('空当接龙：基牌堆按花色分开放'); return; }
    if (!canToFound(c)) { W.toast('空当接龙：基牌堆要从 A 开始按顺序往上放'); return; }
    snap(); a.pop(); found[si].push(c); moves++; sel = null; render(); checkWin();
  }

  function selFree(fi) {
    if (!free[fi]) return;
    /* 把空档里的牌先放回原列尾部，作为可移动的单张 */
    if (sel && sel.fi === fi) { sel = null; render(); return; }
    sel = { ci: -1, idx: 0, fi: fi };
    render();
  }

  function moveFreeToCol(fi, ci) {
    var c = free[fi];
    if (!c || !canToCol(c, ci)) { W.toast('空当接龙：这一列放不下'); return; }
    snap(); free[fi] = null; cols[ci].push(c); moves++; sel = null; render(); checkWin();
  }
  function moveFreeToFound(fi, si) {
    var c = free[fi];
    if (!c || c.s !== si || !canToFound(c)) { W.toast('空当接龙：放不进这个基牌堆'); return; }
    snap(); free[fi] = null; found[si].push(c); moves++; sel = null; render(); checkWin();
  }
  function freeToFree(fi, ti) {
    if (!free[fi] || free[ti]) return;
    snap(); free[ti] = free[fi]; free[fi] = null; sel = null; render();
  }

  function checkWin() {
    var i, total = 0;
    for (i = 0; i < 4; i++) total += found[i].length;
    if (total === 52 && !won) {
      won = true;
      var st = { won: 0, best: 0 };
      try { st = W.json.parse(W.get('fc.stat', '{}')) || st; } catch (e) {}
      st.won = (st.won || 0) + 1;
      if (!st.best || moves < st.best) st.best = moves;
      try { W.set('fc.stat', W.json.stringify(st)); } catch (e2) {}
      var sec = Math.floor((new Date().getTime() - t0) / 1000);
      W.alert('空当接龙', '恭喜，这一局完成了！\n\n局号：' + seed + '\n步数：' + moves + '\n用时：' + sec + ' 秒');
    }
  }

  function cardHTML(c, x, y, extra) {
    if (!c) return '';
    var col = isRed(c) ? '#c00000' : '#101010';
    var fs = Math.max(8, Math.round(CW * 0.17)), big = Math.max(14, Math.round(CW * 0.4));
    return '<div class="card" style="left:' + x + 'px;top:' + y + 'px;color:' + col + ';width:' + CW + 'px;height:' +
      CH + 'px;' + '" ' + (extra || '') + '>' +
      '<div style="position:absolute;left:2px;top:0;font-size:' + fs + 'px;font-weight:bold;line-height:' + (fs + 2) + 'px">' +
      RANK[c.r] + SNAME[c.s] + '</div>' +
      '<div style="position:absolute;right:2px;top:0;font-size:' + fs + 'px;line-height:' + (fs + 2) + 'px">' + SNAME[c.s] + '</div>' +
      '<div style="position:absolute;left:0;right:0;top:' + Math.round(CH * 0.3) + 'px;text-align:center;font-size:' + big +
      'px;line-height:' + (big + 4) + 'px">' + SNAME[c.s] + '</div></div>';
  }

  function render() {
    metrics();
    var html = '', i, j, a, c;
    /* 空档 */
    for (i = 0; i < 4; i++) {
      html += '<div class="slot" data-free="' + i + '" style="left:' + (i * (CW + GAPX)) + 'px;top:' + TOPY +
        'px;width:' + CW + 'px;height:' + CH + 'px"></div>';
      if (free[i]) html += cardHTML(free[i], i * (CW + GAPX), TOPY, 'data-fcard="' + i + '"');
    }
    /* 基牌堆 */
    for (i = 0; i < 4; i++) {
      var fx = (4 + i) * (CW + GAPX) + Math.round(GAPX * 2);
      html += '<div class="slot" data-found="' + i + '" style="left:' + fx + 'px;top:' + TOPY + 'px;width:' + CW + 'px;height:' + CH + 'px">' +
        '<div style="position:absolute;left:0;right:0;bottom:4px;text-align:center;font-size:22px;color:#d0d0d0">' +
        SNAME[i] + '</div></div>';
      a = found[i];
      if (a.length) html += cardHTML(a[a.length - 1], fx, TOPY, '');
    }
    /* 八列 */
    for (i = 0; i < 8; i++) {
      a = cols[i];
      var cx = i * (CW + GAPX);
      html += '<div class="slot" data-col="' + i + '" style="left:' + cx + 'px;top:' + COLY + 'px;width:' + CW +
        'px;height:' + (CH + Math.max(0, a.length - 1) * OFF) + 'px"></div>';
      for (j = 0; j < a.length; j++) {
        c = a[j];
        var isSel = sel && sel.ci === i && j >= sel.idx;
        html += cardHTML(c, cx, COLY + j * OFF, 'data-card="' + i + ':' + j + '"');
      }
    }
    stage.innerHTML = html;
    /* 选中态：用 outline 画黄框（ES3 下不改 className 结构） */
    var cards = stage.getElementsByTagName('div'), k;
    for (k = 0; k < cards.length; k++) {
      var at = cards[k].getAttribute('data-card');
      if (at && sel && sel.ci >= 0) {
        var pp = at.split(':');
        if (parseInt(pp[0], 10) === sel.ci && parseInt(pp[1], 10) >= sel.idx) cards[k].style.outline = '2px solid #ffff00';
      }
      var fc = cards[k].getAttribute('data-fcard');
      if (fc && sel && sel.fi === parseInt(fc, 10)) cards[k].style.outline = '2px solid #ffff00';
    }
    var sec = Math.floor((new Date().getTime() - t0) / 1000);
    var done = 0;
    for (i = 0; i < 4; i++) done += found[i].length;
    status.innerHTML = '局号 ' + seed + '　步数 ' + moves + '　已归位 ' + done + '/52　空档 ' + freeCount() + '/4　用时 ' +
      Math.floor(sec / 60) + ':' + (sec % 60 < 10 ? '0' : '') + (sec % 60);
  }

  stage.onclick = function (e) {
    e = e || window.event;
    var t = e.target || e.srcElement;
    while (t && t !== stage && !t.getAttribute) t = t.parentNode;
    if (!t || !t.getAttribute) return;
    var dc = t.getAttribute('data-card'), dfc = t.getAttribute('data-fcard'),
        dcol = t.getAttribute('data-col'), dfree = t.getAttribute('data-free'), dfound = t.getAttribute('data-found');
    if (dc) {
      var pp = dc.split(':'), ci = parseInt(pp[0], 10), idx = parseInt(pp[1], 10);
      if (sel && sel.fi !== undefined && sel.fi !== null && sel.ci < 0) { moveFreeToCol(sel.fi, ci); return; }
      if (sel && sel.ci === ci && sel.idx === idx) { sel = null; render(); return; }
      sel = { ci: ci, idx: idx }; render(); return;
    }
    if (dfc) {
      var fi2 = parseInt(dfc, 10);
      if (sel && sel.fi === fi2) { sel = null; render(); return; }
      if (sel && sel.ci >= 0) { tryMoveToFree(fi2); return; }
      selFree(fi2); return;
    }
    if (dcol !== null && dcol !== undefined && dcol !== '') {
      var ci2 = parseInt(dcol, 10);
      if (sel && sel.fi !== undefined && sel.fi !== null && sel.ci < 0) { moveFreeToCol(sel.fi, ci2); return; }
      if (sel) tryMoveTo(ci2);
      return;
    }
    if (dfree !== null && dfree !== undefined && dfree !== '') {
      var fi3 = parseInt(dfree, 10);
      if (sel && sel.fi !== undefined && sel.fi !== null && sel.ci < 0) { freeToFree(sel.fi, fi3); return; }
      if (sel && sel.ci >= 0) tryMoveToFree(fi3);
      return;
    }
    if (dfound !== null && dfound !== undefined && dfound !== '') {
      var si = parseInt(dfound, 10);
      if (sel && sel.fi !== undefined && sel.fi !== null && sel.ci < 0) { moveFreeToFound(sel.fi, si); return; }
      if (sel) tryMoveToFound(si);
      return;
    }
    sel = null; render();
  };

  stage.ondblclick = function (e) {
    e = e || window.event;
    var t = e.target || e.srcElement;
    while (t && t !== stage && !t.getAttribute) t = t.parentNode;
    if (!t || !t.getAttribute) return;
    var dc = t.getAttribute('data-card');
    if (dc) {
      var pp = dc.split(':');
      dblToFound(parseInt(pp[0], 10), parseInt(pp[1], 10));
      return;
    }
    var dfc = t.getAttribute('data-fcard');
    if (dfc) {
      var fi = parseInt(dfc, 10), c = free[fi];
      if (c && canToFound(c)) { snap(); free[fi] = null; found[c.s].push(c); moves++; sel = null; render(); checkWin(); }
    }
  };

  function rules() {
    W.alert('空当接龙 - 规则',
      '目标：把 52 张牌按花色分别移到右上角四个基牌堆，从 A 排到 K。\n\n' +
      '· 左上四个「空档」各放一张牌，随时取出。\n' +
      '· 下方八列只能放降序、且红黑交替的牌段（例如 红 6 上放 黑 5）。\n' +
      '· 一次能搬几张，取决于空档数 × 空列数：可搬 =（空档+1）×（空列+1）张。\n' +
      '· 双击一张牌可直接送进基牌堆。\n' +
      '· 局号相同，牌序就相同，可以互相交流局号。');
  }

  if (win.onResize) win.onResize();
  deal(parseInt(W.get('fc.seed', 0), 10) || (Math.floor(Math.random() * 99999) + 1));
  W.on(win, 'resize', function () { render(); });
  win.data.fcApi = { deal: deal, cols: function () { return cols; }, found: function () { return found; },
    moveTo: tryMoveTo, sel: function (ci, idx) { sel = { ci: ci, idx: idx }; render(); return sel; },
    state: function () { return { seed: seed, moves: moves, done: (function () { var i, n = 0; for (i = 0; i < 4; i++) n += found[i].length; return n; })() }; } };
  return win;
};

/* ------------------------------------------------------------ 文件关联编辑 */
W.assoc = (function () {
  var DEFAULTS = { 'TXT': 'notepad', 'INI': 'sysedit', 'BAT': 'sysedit', 'SYS': 'sysedit', 'WRI': 'write',
    'BMP': 'paint', 'HLP': 'help', 'LOG': 'log', 'CSV': 'sheetview', 'PY': 'pyedit', 'CPP': 'cppedit', 'C': 'cppedit' };
  var LABEL = { notepad: '记事本', write: '写字板', sysedit: 'SysEdit', paint: '画图', hexedit: '十六进制编辑器',
    pyedit: 'Python 编辑器', cppedit: 'C++ 编辑器', help: '帮助', log: '日志', sheetview: '表格查看器',
    terminal: '终端', ie: 'IE 浏览器' };

  function all() {
    var raw = W.get('assoc', ''), m = null, k, out = {};
    if (raw) { try { m = W.json.parse(raw); } catch (e) { m = null; } }
    for (k in DEFAULTS) if (DEFAULTS.hasOwnProperty(k)) out[k] = DEFAULTS[k];
    if (m && typeof m === 'object') for (k in m) if (m.hasOwnProperty(k)) out[k] = m[k];
    return out;
  }
  function save(m) { try { W.set('assoc', W.json.stringify(m)); } catch (e) {} }
  function get(name) {
    var i = String(name).lastIndexOf('.');
    if (i < 0) return '';
    var ext = String(name).substring(i + 1).toUpperCase();
    var m = all();
    return m[ext] || '';
  }
  function set(ext, app) {
    var m = all();
    ext = String(ext).toUpperCase().replace(/^\./, '');
    if (!ext) return false;
    m[ext] = app;
    save(m);
    return true;
  }
  function del(ext) { var m = all(); delete m[ext]; save(m); }
  function reset() { W.del('assoc'); }
  return { all: all, get: get, set: set, del: del, reset: reset, LABEL: LABEL };
})();

W.apps.assoc = function (opts) {
  var win = W.createWin({
    title: '文件关联', app: 'assoc', w: 520, h: 400, mem: 48,
    x: opts && opts.x, y: opts && opts.y,
    menu: [
      { label: '文件(F)', items: [
        { label: '恢复默认关联', fn: function () {
          W.confirm('文件关联', '把所有扩展名恢复成默认程序？自定义的关联会丢失。', function () {
            W.assoc.reset(); render(); W.toast('文件关联：已恢复默认');
          });
        } },
        { label: '关闭', key: 'Alt+F4', fn: function () { win.close(); } }
      ] },
      { label: '帮助(H)', items: [
        { label: '帮助主题', key: 'F1', fn: function () { W.launch('help', { topic: 'assoc' }); } }
      ] }
    ]
  });

  var box = W.el('div');
  box.style.cssText = 'padding:8px;font-size:12px;';
  win.body.appendChild(box);

  var tip = W.el('div');
  tip.style.cssText = 'margin-bottom:6px;color:#000080;';
  tip.innerHTML = '扩展名决定双击文件时用哪个程序打开。双击“程序”一栏可以直接换。';
  box.appendChild(tip);

  var table = W.el('div');
  table.style.cssText = 'border:1px solid #808080;background:#fff;height:220px;overflow:auto;';
  box.appendChild(table);

  var addRow = W.el('div');
  addRow.style.cssText = 'margin-top:8px;';
  addRow.innerHTML = '<span>新扩展名：</span>';
  var inp = W.el('input');
  inp.type = 'text'; inp.value = 'DAT';
  inp.style.cssText = 'width:70px;border:2px solid;border-color:#808080 #fff #fff #808080;padding:1px 3px;font-size:12px;';
  addRow.appendChild(inp);
  addRow.appendChild(document.createTextNode(' → '));
  var selApp = W.el('select');
  selApp.style.cssText = 'font-size:12px;';
  var appIds = ['notepad', 'write', 'sysedit', 'paint', 'hexedit', 'pyedit', 'cppedit', 'help', 'log', 'terminal', 'ie'];
  var i;
  for (i = 0; i < appIds.length; i++) {
    var o = W.el('option');
    o.value = appIds[i];
    o.innerHTML = W.assoc.LABEL[appIds[i]] || appIds[i];
    selApp.appendChild(o);
  }
  addRow.appendChild(selApp);
  var btnAdd = W.el('button', 'btn');
  btnAdd.innerHTML = '添加';
  btnAdd.style.marginLeft = '6px';
  btnAdd.onclick = function () {
    var ext = W.trim(inp.value).toUpperCase().replace(/^\./, '');
    if (!/^[A-Z0-9]{1,8}$/.test(ext)) { W.alert('文件关联', '扩展名只能用字母和数字，1-8 位。'); return; }
    W.assoc.set(ext, selApp.value);
    render();
    W.toast('文件关联：.' + ext + ' 已指向 ' + (W.assoc.LABEL[selApp.value] || selApp.value));
  };
  addRow.appendChild(btnAdd);
  box.appendChild(addRow);

  function render() {
    var m = W.assoc.all(), keys = [], k;
    for (k in m) if (m.hasOwnProperty(k)) keys.push(k);
    keys.sort();
    var html = '<table class="tlist" cellspacing="0" cellpadding="0" style="width:100%">' +
      '<tr><td style="width:90px;font-weight:bold">扩展名</td><td style="font-weight:bold">打开方式</td><td style="width:50px"></td></tr>', j;
    for (j = 0; j < keys.length; j++) {
      html += '<tr data-ext="' + W.esc(keys[j]) + '"><td>.' + W.esc(keys[j]) + '</td><td>' +
        W.esc(W.assoc.LABEL[m[keys[j]]] || m[keys[j]]) + '（' + W.esc(m[keys[j]]) + '）</td>' +
        '<td style="text-align:center"><a href="javascript:void 0" data-del="' + W.esc(keys[j]) + '">删除</a></td></tr>';
    }
    if (!keys.length) html += '<tr><td colspan="3" style="padding:8px;color:#606060">（没有关联）</td></tr>';
    html += '</table>';
    table.innerHTML = html;

    var trs = table.getElementsByTagName('tr'), n;
    for (n = 0; n < trs.length; n++) {
      (function (tr) {
        var ext = tr.getAttribute('data-ext');
        if (!ext) return;
        tr.onclick = function (e) {
          e = e || window.event;
          var t = e.target || e.srcElement;
          if (t && t.getAttribute && t.getAttribute('data-del') === ext) {
            W.assoc.del(ext); render(); return;
          }
          W.prompt('文件关联', '. ' + ext + ' 用哪个程序打开？\n可填：' + appIds.join(' / '), W.assoc.all()[ext], function (v) {
            v = W.trim(v);
            if (!v) return;
            W.assoc.set(ext, v); render();
          });
        };
      })(trs[n]);
    }
  }
  render();
  win.data.assocApi = { render: render, set: W.assoc.set };
  return win;
};

/* ------------------------------------------------------------ 备份与还原 */
W.apps.backup = function (opts) {
  var win = W.createWin({
    title: '备份与还原', app: 'backup', w: 560, h: 470, mem: 56,
    x: opts && opts.x, y: opts && opts.y,
    menu: [
      { label: '文件(F)', items: [
        { label: '导出备份到文件…', fn: function () { exportFile(); } },
        { label: '从备份文本还原', fn: function () { importText(); } },
        { label: '关闭', key: 'Alt+F4', fn: function () { win.close(); } }
      ] },
      { label: '帮助(H)', items: [
        { label: '帮助主题', key: 'F1', fn: function () { W.launch('help', { topic: 'backup' }); } }
      ] }
    ]
  });

  var box = W.el('div');
  box.style.cssText = 'padding:8px;font-size:12px;';
  win.body.appendChild(box);

  var head = W.el('div');
  head.style.cssText = 'border:1px solid #808080;background:#fff;padding:6px;margin-bottom:6px;';
  box.appendChild(head);

  var ta = W.el('textarea');
  ta.style.cssText = 'width:100%;height:180px;font-family:monospace;font-size:11px;border:2px solid;' +
    'border-color:#808080 #fff #fff #808080;box-sizing:border-box;';
  box.appendChild(ta);

  var bar = W.el('div');
  bar.style.cssText = 'margin-top:8px;';
  box.appendChild(bar);

  var msg = W.el('div');
  msg.style.cssText = 'margin-top:6px;color:#000080;min-height:16px;';
  box.appendChild(msg);

  function prefix() { return 'w31.' + W.ns(''); }
  function collect() {
    var out = {}, p = prefix(), i, k, n = 0;
    try {
      for (i = 0; i < localStorage.length; i++) {
        k = localStorage.key(i);
        if (k && k.indexOf(p) === 0) { out[k.substring(p.length)] = localStorage.getItem(k); n++; }
      }
    } catch (e) { msg.innerHTML = '这个浏览器不允许读取本地存储：' + e.message; }
    return { keys: out, count: n };
  }

  function bytes(obj) {
    var s = '', k;
    for (k in obj) if (obj.hasOwnProperty(k)) s += k + obj[k];
    return s.length;
  }

  function refresh() {
    var c = collect(), kb = (bytes(c.keys) / 1024).toFixed(1);
    head.innerHTML = '<b>本机数据概况</b><br>共 ' + c.count + ' 项，约 ' + kb + ' KB，' +
      '版本 ' + W.VERSION + '，协议 ' + W.AGREEMENT + '<br>' +
      '包含：文件与目录、桌面图标位置、程序项与组、窗口会话、记事本/写字板文档、游戏记录、设置项。';
  }

  function exportFile() {
    var c = collect(), pack = { fmt: 'win31web-backup', version: W.VERSION, agreement: W.AGREEMENT,
      date: W.dateStr(), data: c.keys }, txt = W.json.stringify(pack);
    ta.value = txt;
    var name = 'WIN31WEB-BACKUP-' + W.dateStr().replace(/[: ]/g, '-') + '.json';
    var ok = false;
    try {
      var uri = 'data:application/json;charset=utf-8,' + encodeURIComponent(txt);
      var a = W.el('a');
      a.href = uri; a.download = name;
      if (a.download !== undefined) {
        document.body.appendChild(a); a.click(); document.body.removeChild(a); ok = true;
      }
    } catch (e) { ok = false; }
    if (ok) msg.innerHTML = '已导出 ' + name + '（' + Math.round(txt.length / 1024) + ' KB，' + c.count + ' 项）。';
    else msg.innerHTML = '这个浏览器不支持直接下载，备份内容已放在上面的文本框里，请全选复制保存。';
    /* 存档位：这份已经备份过了，把文件上的 A 清掉 */
    var cleared = W.fs.clearArchive ? W.fs.clearArchive() : 0;
    if (cleared) msg.innerHTML += '<br>已清除 ' + cleared + ' 个文件的存档位（A）。';
    W.toast('备份：已生成 ' + c.count + ' 项' + (cleared ? '，清除 ' + cleared + ' 个存档位' : ''));
  }

  function importText() {
    var txt = W.trim(ta.value);
    if (!txt) { W.alert('备份与还原', '请先把备份文本粘贴到下面的文本框里。'); return; }
    var pack;
    try { pack = W.json.parse(txt); } catch (e) { W.alert('备份与还原', '这段文本不是有效的备份（JSON 解析失败）。'); return; }
    if (!pack || pack.fmt !== 'win31web-backup' || !pack.data) { W.alert('备份与还原', '这不是本程序导出的备份文件。'); return; }
    var n = 0, k, p = prefix();
    W.confirm('备份与还原', '用这份备份覆盖本机现有数据？\n\n备份版本：' + pack.version + '\n备份日期：' + pack.date +
      '\n条目数：' + (function () { var i2 = 0; for (k in pack.data) if (pack.data.hasOwnProperty(k)) i2++; return i2; })() +
      '\n\n还原后页面会自动重新载入。', function () {
      for (k in pack.data) {
        if (pack.data.hasOwnProperty(k)) { try { localStorage.setItem(p + k, pack.data[k]); n++; } catch (e2) {} }
      }
      msg.innerHTML = '已还原 ' + n + ' 项，正在重新载入…';
      setTimeout(function () { location.reload(); }, 700);
    });
  }

  function clearAll() {
    W.confirm('备份与还原', '清除本机全部数据？文件、文档、设置都会删掉，且不能撤销。\n建议先导出备份。', function () {
      var p = prefix(), i, k, del = [];
      try { for (i = 0; i < localStorage.length; i++) { k = localStorage.key(i); if (k && k.indexOf(p) === 0) del.push(k); } } catch (e) {}
      for (i = 0; i < del.length; i++) { try { localStorage.removeItem(del[i]); } catch (e3) {} }
      msg.innerHTML = '已清除 ' + del.length + ' 项，正在重新载入…';
      setTimeout(function () { location.reload(); }, 700);
    });
  }

  function mk(label, fn, pri) {
    var b = W.el('button', 'btn' + (pri ? ' pri' : ''));
    b.innerHTML = label;
    b.style.marginRight = '6px';
    b.onclick = fn;
    bar.appendChild(b);
    return b;
  }
  mk('导出备份', exportFile, true);
  mk('从文本还原', importText);
  mk('刷新概况', function () { refresh(); ta.value = ''; msg.innerHTML = ''; });
  mk('清除全部数据', clearAll);

  refresh();
  win.data.backupApi = { refresh: refresh, collect: collect, exportFile: exportFile };
  return win;
};


/* ------------------------------------------------------------- F1 帮助主题 */
(function () {
  function add(k, t, h) {
    if (W.HELP[k]) return;
    W.HELP[k] = { t: t, h: h };
    W.HELP_KEYS.push(k);
  }
  add('freecell', '空当接龙',
    '<h3>空当接龙（FreeCell）</h3><p>和纸牌同一族的单人牌戏，52 张牌全部明牌，理论上每一局都能解开。</p>' +
    '<ul><li>目标：把四种花色分别堆到右上角四个基牌堆，从 A 排到 K。</li>' +
    '<li>左上四个空档各能放一张牌，随时取出。</li>' +
    '<li>下方八列只能放“降序且红黑交替”的牌段，例如黑 7 上放红 6。</li>' +
    '<li>一次能整体搬几张，由空档与空列决定：可搬 = （空档数+1）×（空列数+1）。</li>' +
    '<li>双击牌可直接送进基牌堆；点「游戏 → 选局」输入局号可重开同一副牌。</li></ul>' +
    '<p>步数与用时在窗口底部显示，完成后有提示。</p>');

  add('assoc', '文件关联',
    '<h3>文件关联</h3><p>决定双击某个扩展名的文件时，用哪个程序打开。</p>' +
    '<ul><li>列表里左侧是扩展名，右侧是当前打开方式；点一行可以改。</li>' +
    '<li>下方“新扩展名”可以新增关联，例如把 DAT 指到记事本。</li>' +
    '<li>「文件 → 恢复默认关联」会把自定义项全部清掉。</li>' +
    '<li>关联只影响本浏览器里的双击行为，不改系统注册表。</li></ul>');

  add('backup', '备份与还原',
    '<h3>备份与还原</h3><p>把本浏览器里属于你的全部数据导出成一份 JSON，换机器或清理浏览器前先导一份。</p>' +
    '<ul><li>「导出备份」生成 WIN31WEB-BACKUP-日期.json 并下载；浏览器不支持下载时，内容会留在文本框里可手动复制。</li>' +
    '<li>「从文本还原」：把备份文本粘进文本框，确认后覆盖本机数据并自动重新载入。</li>' +
    '<li>「清除全部数据」删掉本机所有文档、设置与会话，操作不可撤销。</li></ul>' +
    '<p>备份只包含本机数据，不含账号，也没有任何上传。</p>');
})();

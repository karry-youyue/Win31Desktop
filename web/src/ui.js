/* ==========================================================================
   Win31Web · ui.js
   窗口管理器 / 菜单 / 对话框 / 拖拽 / 会话
   ========================================================================== */
W.wins = [];          /* 已打开的窗口 */
W.zTop = 10;
W.activeWin = null;
W.logBuf = [];
W.logOn = (W.get('log.on', '0') === '1');

/* ---------- 窗口操作日志（对应原生第 14 项） ---------- */
W.log = function (evt, detail) {
  var line = W.stamp() + '  ' + evt + (detail ? '  ' + detail : '');
  W.logBuf.push(line);
  if (W.logBuf.length > 500) W.logBuf.shift();
  if (W.logOn && window.console && console.log) console.log('[w31] ' + line);
};

/* ---------- 通用拖拽（鼠标 + 触摸） ---------- */
W.track = function (el, h) {
  var active = false, sx = 0, sy = 0;
  function start(e) {
    if (e.button != null && e.button !== 0 && e.type === 'mousedown') return;
    if (e.touches && e.touches.length > 1) { active = false; return; }
    var p = W.pt(e);
    sx = p.x; sy = p.y;
    if (h.start && h.start(p, e) === false) return;
    active = true;
    if (e.preventDefault) e.preventDefault();
  }
  function move(e) {
    if (!active) return;
    var p = W.pt(e);
    if (h.move) h.move(p.x - sx, p.y - sy, p, e);
    if (e.preventDefault) e.preventDefault();
  }
  function end(e) {
    if (!active) return;
    active = false;
    if (h.end) h.end(e);
  }
  W.on(el, 'mousedown', start);
  W.onTP(el, 'touchstart', start);
  W.on(document, 'mousemove', move);
  W.on(document, 'mouseup', end);
  W.onTP(document, 'touchmove', move);
  W.onTP(document, 'touchend', end);
  W.onTP(document, 'touchcancel', end);
};

/* ---------- 菜单 ---------- */
W.openPop = null;

W.closePop = function () {
  if (W.openPop && W.openPop.parentNode) W.openPop.parentNode.removeChild(W.openPop);
  W.openPop = null;
  var i, s = document.getElementsByTagName('span');
  for (i = 0; i < s.length; i++) if (s[i].className === 'on') s[i].className = '';
};

/* 菜单状态统一表（清单第 9 项）
   各程序提供 win.menuState() → { 'item.id': {dis:1, chk:1} }，每次弹菜单时统一求值，
   不再由每个菜单项各自临时判断。 */
W.menuStateOf = function (win) {
  var out = {}, src = null, k;
  if (!win) return out;
  if (typeof win.menuState === 'function') {
    try { src = win.menuState() || {}; } catch (e) { src = {}; }
  }
  if (src) for (k in src) if (src.hasOwnProperty(k)) out[k] = src[k];
  if (typeof W.menuExtra === 'function') {
    try { src = W.menuExtra(win) || {}; } catch (e2) { src = {}; }
    for (k in src) if (src.hasOwnProperty(k) && !out[k]) out[k] = src[k];
  }
  return out;
};

/* ---------- 助记符（清单第 3、10 项） ----------
   Win3.1 的菜单是「文件(F)」这种写法，括号里就是要按的字母。
   这里统一解析、检测同一层里的重复，并支持 Alt+字母 与方向键循环。 */
W.mn = function (label) {
  var s = String(label || ''), m = s.match(/\(([A-Za-z0-9])\)/);
  return m ? m[1].toUpperCase() : '';
};

/* 去掉括号里的助记符，只留显示文本 */
W.mnText = function (label) { return String(label || '').replace(/\(([A-Za-z0-9])\)/, ''); };

/* 下拉项大多没写 (X)，按首字拼音首字母给一个可用的字母，保证 Alt+字母 真的能用 */
W.pyMap = (function () {
  var s = '帮B 文W 关G 新X 编B 打D 取Q 保B 导D 清Q 查C 删S 确Q 退T 按A 复F 选X 游Y 运Y 开K 重C 另L 设S 刷S 发F 撤C 规G 停T 播B 自Z 全Q 显X 格G 下X 恢H 暂Z 最Z 搜S 磁C 还H 从C 插C 移Y 生S 添T 上S 只Z 难N 存C 属S 页Y 剪J 粘N 时S 标B 工G 检J 程C 立L 项X 视S 渐J 操C 内N 备B 循X 载Z 提T 连L 断D 默M 已Y 会H 建J 请Q 资Z 窗C 层C 平P 排P 对D 以Y 科K 指Z 数S 初C 中Z 制Z 卷J 就J 书S 桌Z 网W 共G 双S 目M 是S 否F 传C 接J 语Y 粗C 斜X 行X 一Y 字Z 注Z 继J 悔H 随S 裁C 今J 卡K 在Z 监J 玩W 拨B 子Z 主Z 地D 收S 反F 预Y 终Z 记J 写X 画H 计J 扫S 纸Z 控K 任R 用Y 代D 探T 硬Y 录L 变B 单D 大D';
  var map = {}, parts = s.split(' '), i;
  for (i = 0; i < parts.length; i++) if (parts[i].length === 2) map[parts[i].charAt(0)] = parts[i].charAt(1);
  /* 几个多音/易混的常用字单独指定 */
  map['重'] = 'C'; map['还'] = 'H'; map['只'] = 'Z'; map['行'] = 'X'; map['长'] = 'C';
  return map;
})();

W.pyInit = function (ch) { return W.pyMap[ch] || ''; };

/* 一个菜单项最终生效的字母：显式 (X) 优先，否则首字拼音首字母 */
W.itemMn = function (label) {
  var m = W.mn(label);
  if (m) return m;
  var t = W.mnText(label);
  return t ? W.pyInit(t.charAt(0)) : '';
};

/* 同一窗口内的冲突：菜单栏之间、同一个下拉内部 */
W.menuScan = function (win) {
  var defs = (win && win._menuDefs) || [], out = [], seen = {}, i, j, m, items, s2, it;
  for (i = 0; i < defs.length; i++) {
    m = W.mn(defs[i].label);
    if (!m) continue;
    if (seen[m]) out.push({ scope: '菜单栏', mn: m, labels: [seen[m], defs[i].label] });
    else seen[m] = defs[i].label;
  }
  for (i = 0; i < defs.length; i++) {
    items = defs[i].items || [];
    s2 = {};
    for (j = 0; j < items.length; j++) {
      it = items[j];
      if (!it || it === '-' || !it.label) continue;
      m = W.mn(it.label);
      if (!m) continue;
      if (s2[m]) out.push({ scope: W.mnText(defs[i].label), mn: m, labels: [s2[m], it.label] });
      else s2[m] = it.label;
    }
  }
  return out;
};

/* 全桌面扫描：把所有窗口的冲突汇总（系统信息页用） */
W.menuConflicts = function () {
  var out = [], i, j, c, list, w, seenK = {};
  for (i = 0; i < W.wins.length; i++) {
    w = W.wins[i];
    if (!w || w.closed || !w._menuDefs) continue;
    list = W.menuScan(w);
    for (j = 0; j < list.length; j++) {
      c = list[j];
      var k = w.title + '|' + c.scope + '|' + c.mn + '|' + c.labels.join('/');
      if (seenK[k]) continue;
      seenK[k] = 1;
      out.push({ win: w.title, scope: c.scope, mn: c.mn, labels: c.labels });
    }
  }
  return out;
};

/* 给一组标签找一个还没用过的字母，用于“修复建议” */
W.mnSuggest = function (labels) {
  var used = {}, i, m, all = 'ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789';
  for (i = 0; i < labels.length; i++) {
    m = W.mn(labels[i]);
    if (m) used[m] = 1;
  }
  for (i = 0; i < all.length; i++) if (!used[all.charAt(i)]) return all.charAt(i);
  return '';
};

W.popup = function (x, y, items, owner, meta) {
  W.closePop();
  var pop = W.el('div', 'pop'), i, stt = W.menuStateOf(owner);
  W.popCtx = { owner: owner || null, rows: [], at: -1, meta: meta || null };
  for (i = 0; i < items.length; i++) {
    var it = items[i];
    if (it === '-' || it === null) { pop.appendChild(W.el('div', 'sep')); continue; }
    var sp = (it.id && stt[it.id]) ? stt[it.id] : null;
    var isDis = !!it.disabled || !!(sp && sp.dis);
    var isChk = !!it.checked || !!(sp && sp.chk);
    var row = W.el('div', 'it' + (isDis ? ' dis' : ''));
    var mn = W.itemMn(it.label);
    var txt = W.mnText(it.label);
    row.innerHTML = '<span class="k">' + W.esc(it.key || '') + '</span>' +
      (isChk ? '<span style="display:inline-block;width:12px">\u2713</span>' : '') + W.esc(txt);
    if (mn) row.title = 'Alt+' + mn;
    row._item = it;
    row._mn = mn;
    row._dis = isDis;
    if (!isDis) {
      row.onmouseover = function () { W.hiItem(this); };
      row.onclick = function (e) {
        var itm = this._item;
        W.closePop();
        if (itm.fn) { try { itm.fn(owner); } catch (err) { W.alert('错误', String(err && err.message || err)); } }
        W.stop(e);
      };
    }
    if (W.popCtx) W.popCtx.rows.push(row);
    pop.appendChild(row);
  }
  pop.style.left = x + 'px';
  pop.style.top = y + 'px';
  document.body.appendChild(pop);
  W.openPop = pop;
  /* 越界修正 */
  var vp = W.viewport();
  var pw = pop.offsetWidth, ph = pop.offsetHeight;
  if (x + pw > vp.w) pop.style.left = Math.max(0, vp.w - pw - 2) + 'px';
  if (y + ph > vp.h) pop.style.top = Math.max(0, vp.h - ph - 2) + 'px';
  return pop;
};

/* 当前下拉里可用行的序号（跳过灰掉的） */
W.popUsable = function () {
  var out = [], i, rows = (W.popCtx && W.popCtx.rows) || [];
  for (i = 0; i < rows.length; i++) if (!rows[i]._dis) out.push(i);
  return out;
};

/* 循环移动高亮：dir=1 下、-1 上 */
W.popMove = function (dir) {
  var use = W.popUsable();
  if (!use.length || !W.popCtx) return;
  var rows = W.popCtx.rows, cur = W.popCtx.at, at = -1, i;
  for (i = 0; i < use.length; i++) if (use[i] === cur) at = i;
  if (at < 0) at = (dir > 0) ? -1 : 0;
  at = (at + dir + use.length) % use.length;   /* 首尾循环 */
  W.hiItem(rows[use[at]]);
};

W.popPick = function () {
  if (!W.popCtx || W.popCtx.at < 0) return false;
  var row = W.popCtx.rows[W.popCtx.at], owner = W.popCtx.owner;
  if (!row || row._dis) return false;
  var it = row._item;
  W.closePop();
  if (it && it.fn) {
    try { it.fn(owner); } catch (e) { W.alert('错误', String(e && e.message || e)); }
  }
  return true;
};

/* Alt+字母：在当前下拉里找同助记符的项 */
W.popByMn = function (ch) {
  var rows = (W.popCtx && W.popCtx.rows) || [], owner = W.popCtx && W.popCtx.owner, i, it;
  for (i = 0; i < rows.length; i++) {
    if (rows[i]._mn === ch && !rows[i]._dis) {
      it = rows[i]._item;
      W.closePop();
      if (it && it.fn) {
        try { it.fn(owner); } catch (e) { W.alert('错误', String(e && e.message || e)); }
      }
      return true;
    }
  }
  return false;
};

W.hiItem = function (row) {
  if (!W.openPop) return;
  var kids = W.openPop.getElementsByTagName('div'), i;
  for (i = 0; i < kids.length; i++) if (kids[i].className.indexOf('it') === 0) kids[i].className = kids[i].className.replace(' hi', '');
  if (row) {
    row.className += ' hi';
    if (W.popCtx) {
      var rows = W.popCtx.rows, k;
      for (k = 0; k < rows.length; k++) if (rows[k] === row) W.popCtx.at = k;
    }
  }
};

/* 打开某个窗口的第 i 个顶层菜单（键盘和鼠标共用） */
W.menuOpen = function (win, i, span) {
  var defs = (win && win._menuDefs) || [];
  var def = defs[i];
  if (!def) return false;
  var el = span || (win.menubar && win.menubar.children[i]);
  var r = el && el.getBoundingClientRect ? el.getBoundingClientRect() : null;
  W.closePop();
  if (el) el.className = 'on';
  var bx = r ? r.left : 0, by = r ? r.bottom : 20;
  W.popup(bx, by, def.items || [], win, { win: win, idx: i, span: el });
  if (W.popCtx) W.popMove(1);   /* 键盘打开时默认高亮第一项 */
  return true;
};

/* 左右切换到相邻顶层菜单（首尾循环） */
W.menuSibling = function (dir) {
  var meta = W.popCtx && W.popCtx.meta;
  if (!meta || !meta.win) return false;
  var n = (meta.win._menuDefs || []).length;
  if (n < 2) return false;
  var i = (meta.idx + dir + n) % n;
  return W.menuOpen(meta.win, i);
};

W.buildMenu = function (win, defs) {
  var bar = win.menubar, i;
  bar.innerHTML = '';
  win._menuDefs = defs;
  for (i = 0; i < defs.length; i++) {
    (function (def, idx) {
      var s = W.el('span', '', W.esc(def.label));
      s.onclick = function (e) {
        W.menuOpen(win, idx, s);
        W.stop(e);
      };
      s.onmouseover = function () { if (W.openPop) W.menuOpen(win, idx, s); };
      bar.appendChild(s);
    })(defs[i], i);
  }
  /* 助记符冲突：记日志 + 一次性提示，具体清单在系统信息里能看 */
  var bad = W.menuScan(win);
  if (bad.length && !win._mnWarned) {
    win._mnWarned = 1;
    var txt = [], k;
    for (k = 0; k < bad.length; k++) txt.push(bad[k].scope + '「' + bad[k].mn + '」' + bad[k].labels.join(' / '));
    W.log('menu', win.title + ' 助记符冲突：' + txt.join('；'));
  }
};

/* 焦点：把焦点放到窗口里第一个可操作元素（清单第 10 项） */
W.focusFirst = function (win) {
  if (!win || win.closed || !win.body) return false;
  var list = win.body.getElementsByTagName('*'), i, t;
  for (i = 0; i < list.length; i++) {
    t = String(list[i].tagName).toUpperCase();
    if (t === 'INPUT' || t === 'SELECT' || t === 'TEXTAREA' || t === 'BUTTON' || t === 'A') {
      try { list[i].focus(); return true; } catch (e) { }
    }
  }
  return false;
};

/* ---------- 老 IE（IE6/7/8）补位 ----------
   这些浏览器不支持 absolute 的 right/bottom，相关元素必须给像素尺寸 */
W.sizeBody = function (win) {
  if (!W.legacy || !win || win.closed || !win.body) return;
  var top = win.menubar ? 38 : 20, i, kids, btns = null, divs, gp = null;
  win.body.style.width = Math.max(0, win.w - 4) + 'px';
  win.body.style.height = Math.max(0, win.h - top - 2) + 'px';
  if (win.tit) {
    kids = win.tit.getElementsByTagName('span');
    for (i = 0; i < kids.length; i++) if (kids[i].className === 'btns') btns = kids[i];
    if (btns) btns.style.left = Math.max(0, win.w - 62) + 'px';
  }
  divs = win.el.getElementsByTagName('div');
  for (i = 0; i < divs.length; i++) if (divs[i].className === 'grip') gp = divs[i];
  if (gp) {
    gp.style.left = Math.max(0, win.w - 16) + 'px';
    gp.style.top = Math.max(0, win.h - 16) + 'px';
  }
};

W.fixBoxes = function () {
  if (!W.legacy) return;
  var vp = W.viewport(), i, e, divs;
  for (i = 0; i < W.legacySized.length; i++) {
    e = W.$(W.legacySized[i]);
    if (e) { e.style.width = vp.w + 'px'; e.style.height = vp.h + 'px'; }
  }
  divs = document.getElementsByTagName('div');
  for (i = 0; i < divs.length; i++) {
    if (divs[i].className === 'mask') { divs[i].style.width = vp.w + 'px'; divs[i].style.height = vp.h + 'px'; }
  }
  if (W.wins) for (i = 0; i < W.wins.length; i++) W.sizeBody(W.wins[i]);
  e = W.$('minbar');
  if (e) {
    e.style.top = Math.max(0, vp.h - 62) + 'px';
    e.style.height = '58px';
  }
};

/* ---------- 窗口 ---------- */
W.winCount = 0;

W.createWin = function (o) {
  o = o || {};
  var vp = W.viewport();
  var w = o.w || 420, h = o.h || 300;
  var autoMax = (vp.w < 640) && w >= 400 && o.autoMax !== false;
  if (autoMax) { w = vp.w - 6; h = vp.h - 6; }
  /* 小屏幕：窗口不得超出可视区 */
  if (w > vp.w - 6) w = Math.max(260, vp.w - 6);
  if (h > vp.h - 24) h = Math.max(160, vp.h - 24);
  var x = (o.x != null) ? o.x : Math.round((vp.w - w) / 2) + (W.winCount % 6) * 12 - 30;
  var y = (o.y != null) ? o.y : Math.round((vp.h - h) / 2.6) + (W.winCount % 6) * 10 - 20;
  if (autoMax) { x = 0; y = 0; }
  if (x + w > vp.w) x = Math.max(0, vp.w - w - 2);
  if (y + h > vp.h) y = Math.max(0, vp.h - h - 2);
  if (x < 0) x = 0;
  if (y < 0) y = 0;
  W.winCount++;

  var el = W.el('div', 'win');
  el.style.width = w + 'px';
  el.style.height = h + 'px';
  el.style.left = Math.max(0, Math.min(x, vp.w - 80)) + 'px';
  el.style.top = Math.max(0, Math.min(y, vp.h - 40)) + 'px';

  var tit = W.el('div', 'tit');
  tit.innerHTML = '<span class="sys">≡</span>' +
    '<span class="btns"><b title="最小化">_</b><b title="最大化">□</b><b title="关闭">×</b></span>' +
    '<span class="ttl">' + W.esc(o.title || '窗口') + '</span>';
  el.appendChild(tit);

  var mb = null;
  if (o.menu && o.menu.length) {
    mb = W.el('div', 'mb');
    el.appendChild(mb);
  }

  var ct = W.el('div', 'ct' + (mb ? '' : ' nomb'));
  el.appendChild(ct);

  var grip = W.el('div', 'grip');
  el.appendChild(grip);

  W.$('wins').appendChild(el);

  var win = {
    id: 'w' + (new Date().getTime()) + '_' + W.winCount,
    app: o.app || '',
    title: o.title || '窗口',
    el: el, tit: tit, menubar: mb, body: ct,
    x: parseInt(el.style.left, 10), y: parseInt(el.style.top, 10),
    w: w, h: h, min: false, max: !!autoMax, closed: false,
    _restoreRect: autoMax ? { x: 8, y: 60, w: Math.min(420, vp.w - 16), h: Math.min(320, vp.h - 90) } : null,
    memKB: o.mem || 64,
    onClose: o.onClose || null,
    onResize: o.onResize || null,
    data: o.data || {},
    act: 0                       /* 活动点数：任务列表按它分摊主线程占用 */
  };
  W.wins.push(win);

  /* 清单第 5 项：窗口内的鼠标/键盘动作计入本窗口 */
  W.on(el, 'mousedown', function () { win.act++; });
  W.on(el, 'keydown', function () { win.act++; });
  W.on(el, 'touchstart', function () { win.act++; });

  /* 标题按钮 */
  var btns = tit.getElementsByTagName('b');
  btns[0].onclick = function (e) { win.minimize(); W.stop(e); };
  btns[1].onclick = function (e) { win.toggleMax(); W.stop(e); };
  btns[2].onclick = function (e) { win.close(); W.stop(e); };

  /* 系统菜单 */
  tit.getElementsByTagName('span')[0].onclick = function (e) {
    var p = W.pt(e);
    W.popup(p.x, p.y, [
      { label: '还原(R)', fn: function () { win.restore(); } },
      { label: '移动(M)', fn: function () { } },
      { label: '大小(S)', fn: function () { } },
      { label: '最小化(N)', fn: function () { win.minimize(); } },
      { label: '最大化(X)', fn: function () { win.toggleMax(); } },
      '-',
      { label: '关闭(C)', key: 'Alt+F4', fn: function () { win.close(); } }
    ], win);
    W.stop(e);
  };

  /* 拖动 */
  W.track(tit, {
    start: function (p, e) {
      var t = W.target(e);
      if (t && (t.tagName === 'B' || (t.className || '').indexOf('sys') >= 0)) return false;
      win.focus();
      if (win.max) return false;
      var base = { x: win.x, y: win.y };
      win._dragBase = base;
      return true;
    },
    move: function (dx, dy) {
      var vp = W.viewport();
      var nx = win._dragBase.x + dx, ny = win._dragBase.y + dy;
      var maxX = vp.w - 60, maxY = vp.h - 24;
      win.el.style.left = Math.max(-win.w + 80, Math.min(nx, maxX)) + 'px';
      win.el.style.top = Math.max(0, Math.min(ny, maxY)) + 'px';
      win.x = parseInt(win.el.style.left, 10);
      win.y = parseInt(win.el.style.top, 10);
    },
    end: function () { W.log('move', win.title + ' -> ' + win.x + ',' + win.y); }
  });

  /* 缩放 */
  if (o.resizable !== false) {
    W.track(grip, {
      start: function () { win.focus(); if (win.max) return false; win._rs = { w: win.w, h: win.h }; return true; },
      move: function (dx, dy) {
        var vp = W.viewport();
        var nw = Math.max(200, Math.min(win._rs.w + dx, vp.w - win.x - 2));
        var nh = Math.max(120, Math.min(win._rs.h + dy, vp.h - win.y - 2));
        win.el.style.width = nw + 'px';
        win.el.style.height = nh + 'px';
        win.w = nw; win.h = nh;
        W.sizeBody(win);
        if (win.onResize) win.onResize(nw, nh);
      },
      end: function () { W.log('resize', win.title + ' -> ' + win.w + 'x' + win.h); }
    });
  } else {
    grip.style.display = 'none';
  }

  /* 激活 */
  el.onmousedown = function () { win.focus(); };
  el.ontouchstart = function () { win.focus(); };

  win.focus = function () {
    if (win.closed) return;
    W.zTop++;
    el.style.zIndex = W.zTop;
    var i;
    for (i = 0; i < W.wins.length; i++) {
      if (W.wins[i].el.className.indexOf('act') > 0) W.wins[i].el.className = 'win';
    }
    el.className = 'win act';
    W.activeWin = win;
    if (W.focusable) W.focusable(el);
    if (W.onFocusChange) W.onFocusChange(win);
  };

  win.setTitle = function (t) {
    win.title = t;
    var sp = tit.getElementsByTagName('span'), i;
    for (i = 0; i < sp.length; i++) if (sp[i].className === 'ttl') sp[i].innerHTML = W.esc(t);
  };

  win.minimize = function () {
    if (win.min) return;
    win.min = true;
    el.style.display = 'none';
    W.log('minimize', win.title);
    W.renderMinBar();
    if (W.onWinChange) W.onWinChange(win);
  };

  win.restoreFromMin = function () {
    if (!win.min) return;
    win.min = false;
    el.style.display = '';
    win.focus();
    W.log('restore', win.title);
    W.renderMinBar();
    if (W.onWinChange) W.onWinChange(win);
  };

  win.toggleMax = function () {
    var vp = W.viewport();
    if (win.max) {
      var r = win._restoreRect;
      win.max = false;
      el.style.left = r.x + 'px'; el.style.top = r.y + 'px';
      el.style.width = r.w + 'px'; el.style.height = r.h + 'px';
      win.x = r.x; win.y = r.y; win.w = r.w; win.h = r.h;
    } else {
      win._restoreRect = { x: win.x, y: win.y, w: win.w, h: win.h };
      win.max = true;
      el.style.left = '0px'; el.style.top = '0px';
      el.style.width = vp.w + 'px'; el.style.height = vp.h + 'px';
      win.x = 0; win.y = 0; win.w = vp.w; win.h = vp.h;
    }
    if (win.onResize) win.onResize(win.w, win.h);
    W.sizeBody(win);
    W.log(win.max ? 'maximize' : 'unmaximize', win.title);
    if (W.onWinChange) W.onWinChange(win);
  };

  win.restore = function () {
    if (win.min) win.restoreFromMin();
    else if (win.max) win.toggleMax();
    win.focus();
  };

  win.close = function (force) {
    if (win.closed) return true;
    if (!force && win.onClose) {
      var r = win.onClose(win);
      if (r === false) return false;
    }
    win.closed = true;
    if (el.parentNode) el.parentNode.removeChild(el);
    var i;
    for (i = 0; i < W.wins.length; i++) if (W.wins[i] === win) { W.wins.splice(i, 1); break; }
    W.log('destroy', win.title);
    W.renderMinBar();
    if (W.onWinChange) W.onWinChange(win);
    return true;
  };

  win.setMenu = function (defs) { if (mb) W.buildMenu(win, defs); };

  if (o.menu && o.menu.length) W.buildMenu(win, o.menu);
  W.sizeBody(win);
  win.focus();
  W.log('create', win.title + ' ' + w + 'x' + h);
  if (W.onWinChange) W.onWinChange(win);
  return win;
};

/* ---------- 关闭全部窗口（对应原生第 2 项） ---------- */
W.closeAll = function (skipConfirm) {
  var list = W.wins.slice(0), i, failed = [];
  if (!skipConfirm && list.length) {
    W.confirm('关闭全部窗口', '将关闭当前 ' + list.length + ' 个窗口，未保存的内容会提示你。继续吗？', function () {
      doClose();
    });
    return;
  }
  doClose();

  function doClose() {
    for (i = list.length - 1; i >= 0; i--) {
      try { if (!list[i].close()) failed.push(list[i].title); }
      catch (e) { failed.push(list[i].title); }
    }
    if (failed.length) W.alert('关闭全部', '以下窗口未能关闭：\n' + failed.join('\n'));
    if (W.onWinChange) W.onWinChange(null);
  }
};

/* ---------- 对话框 ---------- */
W.dlgCount = 0;

W.dialog = function (o) {
  var vp = W.viewport();
  var w = o.w || 320;
  var d = W.createWin({
    title: o.title || '对话框',
    w: w,
    h: o.h || 160,
    x: o.x != null ? o.x : Math.round((vp.w - w) / 2),
    y: o.y != null ? o.y : Math.round(vp.h / 3.4),
    resizable: false,
    app: o.app || 'dialog',
    mem: 16
  });
  d.el.style.zIndex = ++W.zTop + 500;
  var box = W.el('div');
  box.style.padding = '10px 12px';
  box.innerHTML = '<div style="line-height:19px;margin-bottom:10px">' + (o.html || '') + '</div>';
  var bar = W.el('div');
  bar.style.textAlign = 'right';
  bar.style.paddingTop = '4px';
  var btns = o.buttons || [{ label: '确定' }];
  for (var i = 0; i < btns.length; i++) {
    (function (b) {
      var btn = W.el('button', 'btn' + (b.pri ? ' pri' : ''));
      btn.innerHTML = W.esc(b.label);
      btn.onclick = function () {
        var keep = false;
        if (b.fn) keep = b.fn(d) === false;
        if (!keep && b.keep !== true) d.close(true);
      };
      bar.appendChild(btn);
      if (b.pri) setTimeout(function () { try { btn.focus(); } catch (e) { } }, 30);
    })(btns[i]);
  }
  box.appendChild(bar);
  d.body.appendChild(box);
  d.body.style.background = '#c0c0c0';
  d._btns = [];
  var bs = bar.getElementsByTagName('button'), bi;
  for (bi = 0; bi < bs.length; bi++) d._btns.push(bs[bi]);
  /* 对话框键盘：Tab 在按钮/输入框之间循环，Enter 走默认按钮，Esc 关掉（第 10 项） */
  d.el.onkeydown = function (ev) {
    ev = ev || window.event;
    var kk = ev.keyCode;
    if (kk === 27) { try { d.close(true); } catch (e1) { } W.stop(ev); return false; }
    if (kk === 13) {
      var ae = document.activeElement, isBtn = false, n2;
      for (n2 = 0; n2 < d._btns.length; n2++) if (d._btns[n2] === ae) isBtn = true;
      if (isBtn) { try { ae.click(); } catch (e2) { } W.stop(ev); return false; }
      for (n2 = 0; n2 < d._btns.length; n2++) {
        if (String(d._btns[n2].className).indexOf('pri') >= 0) { try { d._btns[n2].click(); } catch (e3) { } break; }
      }
      W.stop(ev); return false;
    }
    if (kk === 9) {
      var list = [], ii, kids = d.body.getElementsByTagName('*'), tn;
      for (ii = 0; ii < kids.length; ii++) {
        tn = String(kids[ii].tagName).toUpperCase();
        if (tn === 'BUTTON' || tn === 'INPUT' || tn === 'SELECT' || tn === 'TEXTAREA') list.push(kids[ii]);
      }
      if (!list.length) return true;
      var cur = -1, m2;
      for (m2 = 0; m2 < list.length; m2++) if (list[m2] === document.activeElement) cur = m2;
      var nx = ev.shiftKey ? (cur <= 0 ? list.length - 1 : cur - 1) : (cur >= list.length - 1 ? 0 : cur + 1);
      try { list[nx].focus(); } catch (e4) { }
      W.stop(ev); return false;
    }
    return true;
  };
  d.focus();
  return d;
};

W.alert = function (title, msg) {
  W.dialog({ title: title, html: W.esc(msg).replace(/\n/g, '<br>'), w: 320, buttons: [{ label: '确定', pri: true }] });
};

W.confirm = function (title, msg, onOk) {
  W.dialog({
    title: title, html: W.esc(msg).replace(/\n/g, '<br>'), w: 340,
    buttons: [
      { label: '确定', pri: true, fn: function () { if (onOk) onOk(); } },
      { label: '取消' }
    ]
  });
};

W.prompt = function (title, label, dft, onOk) {
  var d = W.dialog({
    title: title,
    html: W.esc(label) + '<br><input id="__pi" class="txt" style="width:96%;margin-top:6px" value="' + W.esc(dft || '') + '">',
    w: 340,
    buttons: [
      {
        label: '确定', pri: true, fn: function () {
          var v = W.$('__pi').value;
          if (onOk) onOk(v);
        }
      },
      { label: '取消' }
    ]
  });
  setTimeout(function () { try { W.$('__pi').focus(); } catch (e) { } }, 40);
  return d;
};

/* ---------- 会话保存 / 恢复（对应原生第 13 项） ---------- */
W.sessionSave = function () {
  var arr = [], i;
  for (i = 0; i < W.wins.length; i++) {
    var w = W.wins[i];
    if (!w.app || w.app === 'dialog') continue;
    arr.push({ app: w.app, x: w.x, y: w.y, w: w.w, h: w.h, max: w.max ? 1 : 0, data: w.data && w.data.key ? w.data.key : '' });
  }
  W.save('session', arr);
};

W.sessionRestore = function (openFn) {
  var arr = W.load('session', []);
  if (!arr || !arr.length) return 0;
  var i, n = 0;
  for (i = 0; i < arr.length; i++) {
    var a = arr[i];
    try {
      var vp = W.viewport();
      /* 恢复前做边界校正，避免窗口跑到屏幕外（多显示器/分辨率变化） */
      if (a.w > vp.w - 8) a.w = Math.max(260, vp.w - 8);
      if (a.h > vp.h - 24) a.h = Math.max(160, vp.h - 24);
      if (a.x > vp.w - 120) a.x = Math.max(0, vp.w - a.w - 8);
      if (a.y > vp.h - 60) a.y = Math.max(0, vp.h - a.h - 8);
      if (a.x < 0) a.x = 0;
      if (a.y < 0) a.y = 0;
      (openFn || W.launch)(a.app, { x: a.x, y: a.y, w: a.w, h: a.h, silent: true, key: a.data });
      n++;
    } catch (e) { }
  }
  return n;
};

/* 窗口尺寸变化时校正 */
W.on(window, 'resize', function () {
  var vp = W.viewport(), i;
  for (i = 0; i < W.wins.length; i++) {
    var w = W.wins[i];
    if (w.max) {
      w.el.style.width = vp.w + 'px';
      w.el.style.height = vp.h + 'px';
      w.w = vp.w; w.h = vp.h;
      if (w.onResize) w.onResize(w.w, w.h);
    } else {
      if (w.x > vp.w - 60) w.el.style.left = Math.max(0, vp.w - 120) + 'px';
      if (w.y > vp.h - 40) w.el.style.top = Math.max(0, vp.h - 60) + 'px';
      w.x = parseInt(w.el.style.left, 10) || 0;
      w.y = parseInt(w.el.style.top, 10) || 0;
    }
  }
  W.fixBoxes();
});

/* 点空白关闭菜单 */
W.on(document, 'mousedown', function (e) {
  var t = W.target(e);
  while (t) {
    if (t.className && (String(t.className).indexOf('pop') >= 0 || String(t.className).indexOf('mb') >= 0)) return;
    t = t.parentNode;
  }
  W.closePop();
});

/* 全局快捷键 */
W.latchAlt = 0; W.latchCtrl = 0; W.latchShift = 0;
W.on(document, 'keydown', function (e) {
  e = e || window.event;
  var k = e.keyCode;
  /* 粘滞键：按一下修饰键即锁定，下一个普通键吃完后释放 */
  if (W.sticky && (k === 16 || k === 17 || k === 18)) {
    if (k === 16) W.latchShift = !W.latchShift;
    if (k === 17) W.latchCtrl = !W.latchCtrl;
    if (k === 18) W.latchAlt = !W.latchAlt;
    W.stop(e);
    W.toast('粘滞键：' + (k === 16 ? 'Shift' : k === 17 ? 'Ctrl' : 'Alt') + ' ' +
      ((k === 16 ? W.latchShift : k === 17 ? W.latchCtrl : W.latchAlt) ? '已锁定' : '已取消'));
    return;
  }
  var sAlt = e.altKey || W.latchAlt, sCtrl = e.ctrlKey || W.latchCtrl, sShift = e.shiftKey || W.latchShift;
  function clearLatch() { W.latchAlt = 0; W.latchCtrl = 0; W.latchShift = 0; }
  if (k !== 16 && k !== 17 && k !== 18) setTimeout(clearLatch, 0);

  /* ---------- 下拉菜单的键盘操作（第 3、10 项） ---------- */
  if (W.openPop) {
    if (k === 40 || k === 38) { W.popMove(k === 40 ? 1 : -1); W.stop(e); return; }   /* ↓ ↑ 首尾循环 */
    if (k === 36 || k === 35) {                                                        /* Home / End */
      var us = W.popUsable();
      if (us.length) W.hiItem(W.popCtx.rows[k === 36 ? us[0] : us[us.length - 1]]);
      W.stop(e); return;
    }
    if (k === 13) { if (W.popPick()) W.stop(e); return; }                              /* Enter 执行 */
    if (k === 39 || k === 37) {                                                        /* → ← 换菜单 */
      if (W.menuSibling(k === 39 ? 1 : -1)) W.stop(e);
      return;
    }
    if (k === 27) { W.closePop(); W.stop(e); return; }                                 /* Esc 关闭 */
  }

  /* ---------- Alt+字母：打开顶层菜单 / 触发下拉项 ---------- */
  if (sAlt && !sCtrl && ((k >= 65 && k <= 90) || (k >= 48 && k <= 57))) {
    var ch = String.fromCharCode(k).toUpperCase();
    if (W.openPop && W.popByMn(ch)) { W.stop(e); return; }
    var aw = W.activeWin;
    if (aw && aw._menuDefs) {
      var di, dm;
      for (di = 0; di < aw._menuDefs.length; di++) {
        dm = W.mn(aw._menuDefs[di].label);
        if (dm === ch) { W.menuOpen(aw, di); W.stop(e); return; }
      }
    }
  }

  /* ---------- Tab：焦点已不在具体控件上时，送进窗口第一个可操作元素 ---------- */
  if (k === 9 && !sAlt && !sCtrl) {
    var w0 = W.activeWin, ae = document.activeElement;
    if (w0 && !w0.closed && (ae === document.body || ae === w0.el || !ae)) {
      if (W.focusFirst(w0)) { W.stop(e); return; }
    }
  }

  if (k === 27) { W.closePop(); }
  if (k === 115 && !sAlt) { /* F1 */
    W.stop(e);
    W.launch('help');
  }
  if (sCtrl && k === 27) { /* Ctrl+Esc 任务列表 */
    W.stop(e);
    W.launch('tasklist');
  }
  if (sAlt && k === 115) { /* Alt+F4 关闭活动窗口 */
    W.stop(e);
    if (W.activeWin) W.activeWin.close();
  }
  if (k === 117) { /* F6：按 z 序轮换窗口（含最小化窗口） */
    W.stop(e);
    W.cycleWin();
  }
  if (sAlt && (k === 9 || k === 192)) { /* Alt+Tab（部分输入法下为 192） */
    W.stop(e);
    W.cycleWin();
  }
});
/* ---------- 视口变化后重新贴合（软键盘 / 转屏 / 地址栏收起） ---------- */
W.refit = function () {
  var vp = W.viewport(), vh = W.vvh(), i, w, nw, nh;
  for (i = 0; i < W.wins.length; i++) {
    w = W.wins[i];
    if (w.closed || w.min) continue;
    if (w.max) {
      nw = vp.w; nh = Math.max(160, vh - 2);
      w.el.style.left = '0px'; w.el.style.top = '0px';
      w.el.style.width = nw + 'px'; w.el.style.height = nh + 'px';
      w.x = 0; w.y = 0; w.w = nw; w.h = nh;
      if (w.onResize) w.onResize(nw, nh);
      W.sizeBody(w);
      continue;
    }
    if (w.w > vp.w - 4) { w.w = Math.max(200, vp.w - 4); w.el.style.width = w.w + 'px'; if (w.onResize) w.onResize(w.w, w.h); }
    if (w.h > vh - 8) { w.h = Math.max(140, vh - 8); w.el.style.height = w.h + 'px'; if (w.onResize) w.onResize(w.w, w.h); }
    if (w.x + w.w > vp.w) { w.x = Math.max(0, vp.w - w.w - 2); w.el.style.left = w.x + 'px'; }
    if (w.y + w.h > vh) { w.y = Math.max(0, vh - w.h - 2); w.el.style.top = w.y + 'px'; }
    if (w.y < 0) { w.y = 0; w.el.style.top = '0px'; }
    W.sizeBody(w);
  }
  W.fixBoxes();
};

/* 焦点落到输入框时，把它顶到软键盘上方 */
W.ensureFocusVisible = function () {
  var a = document.activeElement, t;
  if (!a || !a.tagName) return;
  t = String(a.tagName).toUpperCase();
  if (t !== 'INPUT' && t !== 'TEXTAREA' && t !== 'SELECT') return;
  var box = a, guard = 0;
  while (box && box.nodeType === 1 && guard++ < 14) {
    if (box.className && String(box.className).indexOf('win') === 0) break;
    box = box.parentNode;
  }
  if (!box || !box.className) return;
  var i, win = null;
  for (i = 0; i < W.wins.length; i++) if (W.wins[i].el === box) win = W.wins[i];
  if (!win || win.closed || win.min) return;
  var r = a.getBoundingClientRect ? a.getBoundingClientRect() : null;
  if (!r) return;
  var vh = W.vvh(), need = r.bottom - (vh - 46);
  if (need > 0 && !win.max) {
    var ny = Math.max(0, win.y - need - 6);
    win.el.style.top = ny + 'px';
    win.y = ny;
  }
  try { if (a.scrollIntoView) a.scrollIntoView(false); } catch (e) { }
};

W.on(window, 'orientationchange', function () { setTimeout(W.refit, 350); });
W.on(document, 'focusin', function () {
  var a = document.activeElement;
  if (a && a.tagName) {
    var t = String(a.tagName).toUpperCase();
    if (t === 'INPUT' || t === 'TEXTAREA') { W.lastField = a; if (W.oskSync) W.oskSync(); }
  }
  setTimeout(W.ensureFocusVisible, 280);
});
if (window.visualViewport) W.on(window.visualViewport, 'resize', function () { W.refit(); });
W.on(window, 'resize', function () { W.refit(); });

/* ---------- 轻提示（Alt+Tab 切换等） ---------- */
W.toastTimer = null;
W.toast = function (text, ms) {
  var t = W.$('__toast');
  if (!t) {
    t = W.el('div');
    t.id = '__toast';
    t.style.cssText = 'position:absolute;left:50%;top:8px;margin-left:-150px;width:300px;text-align:center;' +
      'background:#ffffe1;border:1px solid #000;padding:4px 6px;font-size:12px;z-index:30000;';
    document.body.appendChild(t);
  }
  t.innerHTML = W.esc(text);
  t.style.display = 'block';
  if (W.toastTimer) clearTimeout(W.toastTimer);
  W.toastTimer = setTimeout(function () { t.style.display = 'none'; }, ms || 1100);
};

/* ---------- Alt+Tab：按最近使用顺序切换窗口 ---------- */
W.cycleWin = function () {
  var list = [], i, w;
  for (i = 0; i < W.wins.length; i++) {
    w = W.wins[i];
    if (!w.closed) list.push(w);
  }
  if (!list.length) return;
  list.sort(function (a, b) { return (parseInt(b.el.style.zIndex, 10) || 0) - (parseInt(a.el.style.zIndex, 10) || 0); });
  var target = list.length > 1 ? list[1] : list[0];
  if (target.min) target.restoreFromMin(); else target.focus();
  W.toast('Alt+Tab：' + target.title);
};

/* ---------- 最小化窗口的桌面图标（Win3.1 行为） ---------- */
W.renderMinBar = function () {
  var bar = W.$('minbar');
  if (!bar) return;
  var html = '', i, w, ic;
  for (i = 0; i < W.wins.length; i++) {
    w = W.wins[i];
    if (w.closed || !w.min) continue;
    ic = W.ICONS[w.app] || { g: '窗', c: '#c0c0c0' };
    html += '<div class="mico" data-i="' + i + '" title="' + W.esc(w.title) + '">' +
      '<div class="box" style="background:' + ic.c + '">' + ic.g + '</div>' +
      '<div class="lbl">' + W.esc(w.title) + '</div></div>';
  }
  bar.innerHTML = html;
  bar.style.display = html ? 'block' : 'none';
  var items = bar.getElementsByTagName('div'), k;
  for (k = 0; k < items.length; k++) {
    if (items[k].className !== 'mico') continue;
    items[k].onclick = (function (idx) {
      return function () {
        var t = W.wins[idx];
        if (t && !t.closed) t.restoreFromMin();
      };
    })(parseInt(items[k].getAttribute('data-i'), 10));
  }
};



/* ---------- 键盘可达性（清单第 10 项）：可点元素进 Tab 序、Enter 触发 ---------- */
W.focusable = function (root) {
  if (!root) return;
  var els = root.getElementsByTagName('*'), i, el;
  for (i = 0; i < els.length; i++) {
    el = els[i];
    if (el.__fz) continue;
    if (el.onclick || el.getAttribute('data-d') || el.getAttribute('data-n') ||
        el.getAttribute('data-ext') || el.getAttribute('data-card')) {
      el.__fz = 1;
      if (!el.getAttribute('tabindex')) el.setAttribute('tabindex', '0');
      el.onkeydown = function (ev) {
        ev = ev || window.event;
        var kk = ev.keyCode;
        if (kk === 13 || kk === 32) {
          if (ev.preventDefault) ev.preventDefault();
          ev.cancelBubble = true;
          try { this.onclick({ target: this, srcElement: this, clientX: 0, clientY: 0 }); } catch (x) {}
        }
      };
    }
  }
};
W.on(document, 'focusin', function (e) {
  var t = (e && (e.target || e.srcElement)) || null;
  if (!t) return;
  var p = t.parentNode, n = 0;
  while (p && n < 50) { if (p.className && String(p.className).indexOf('win') === 0) { W.focusWin(p); } p = p.parentNode; n++; }
});
W.focusWin = function (el) {
  var i, w;
  for (i = 0; i < W.wins.length; i++) {
    w = W.wins[i];
    if (w.el === el) { if (W.activeWin !== w) { w.focus && w.focus(); } return; }
  }
};

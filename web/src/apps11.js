/* ==================================================== apps11.js · 拖放层
   清单第 11 项：桌面图标拖进程序管理器 / 组窗口 → 生成程序项
   清单第 19 项：文件从文件管理器拖到程序项 / 程序窗口 → 用对应程序打开
   自写的一套轻量拖放：不依赖 HTML5 drag&drop（IE6 没有），用 pt/rect 命中测试。 */

W.dnd = (function () {
  var cur = null, ptr = { x: 0, y: 0 }, hi = null, targets = [], consumed = false;

  function prune() {
    var out = [], i;
    for (i = 0; i < targets.length; i++) {
      var t = targets[i];
      if (t.win && t.win.closed) continue;
      if (!t.el || !t.el.parentNode) continue;
      out.push(t);
    }
    targets = out;
  }

  function over() {
    if (!cur) return null;
    prune();
    for (var i = targets.length - 1; i >= 0; i--) {
      var t = targets[i], r;
      if (t.accept && !t.accept(cur)) continue;
      r = t.el.getBoundingClientRect ? t.el.getBoundingClientRect() : null;
      if (!r) continue;
      if (ptr.x >= r.left && ptr.x <= r.right && ptr.y >= r.top && ptr.y <= r.bottom) return t;
    }
    return null;
  }

  function paint() {
    var t = over();
    if (hi && hi !== t && hi.el) { hi.el.style.outline = hi._outline || ''; }
    if (t && hi !== t) { t._outline = t.el.style.outline || ''; t.el.style.outline = '2px dashed #000080'; }
    hi = t;
  }

  function pt(e) {
    var p = W.pt(e);
    ptr.x = p.x; ptr.y = p.y;
    return p;
  }

  /* 第 71 项：mousemove 每帧能来好几次，高亮重绘按 16ms 合并一次 */
  var paintThrottled = W.throttle ? W.throttle(paint, 16) : paint;

  W.on(document, 'mousemove', function (e) { pt(e); if (cur) paintThrottled(); });
  W.on(document, 'mouseup', function () { if (cur) W.dnd.finish(); });

  var api = {
    /* 由拖动源调用：登记载荷 */
    begin: function (data) {
      cur = data;
      consumed = false;
      return true;
    },
    /* 解除高亮并真正投放；返回是否被某个目标接收 */
    finish: function () {
      var t = over(), ok = false, c = cur;
      if (hi && hi.el) { hi.el.style.outline = hi._outline || ''; }
      hi = null;
      cur = null;
      if (t && c) {
        try { ok = (t.drop(c) === true); } catch (e) { ok = false; }
      }
      consumed = !!ok;
      return ok;
    },
    cancel: function () {
      if (hi && hi.el) hi.el.style.outline = hi._outline || '';
      hi = null; cur = null; consumed = false;
    },
    active: function () { return !!cur; },
    payload: function () { return cur; },
    /* 测试/自动化用：直接指定指针位置 */
    at: function (x, y) { ptr.x = x; ptr.y = y; if (cur) paint(); return 1; },   /* 拖动源自己算好坐标时立刻重绘 */
    /* 注册投放目标：accept(data)→bool，drop(data)→true 表示已处理 */
    target: function (win, el, accept, drop) {
      targets.push({ win: win, el: el, accept: accept, drop: drop });
      return targets.length;
    },
    count: function () { prune(); return targets.length; },
    /* 调试：当前落点命中的目标元素 class、指针坐标 */
    hit: function () {
      var t = over();
      if (!t) return 'none';
      var r = t.el.getBoundingClientRect ? t.el.getBoundingClientRect() : null;
      return t.el.tagName + '#' + (t.el.className || '-') + (r ? '@' + Math.round(r.left) + ',' + Math.round(r.top) + ',' + Math.round(r.width) + 'x' + Math.round(r.height) : '');
    },
    ptr: function () { return ptr.x + ',' + ptr.y; },
    /* 调试：列出当前所有投放目标（含是否覆盖落点、能否接收） */
    dump: function () {
      prune();
      var out = [], i, t2, r2;
      for (i = 0; i < targets.length; i++) {
        t2 = targets[i];
        r2 = t2.el.getBoundingClientRect ? t2.el.getBoundingClientRect() : null;
        out.push(t2.el.tagName + '#' + (t2.el.className || '-') +
          (r2 ? '@' + Math.round(r2.left) + ',' + Math.round(r2.top) + ',' + Math.round(r2.width) + 'x' + Math.round(r2.height) : '') +
          ' over=' + (r2 && cur && ptr.x >= r2.left && ptr.x <= r2.right && ptr.y >= r2.top && ptr.y <= r2.bottom ? 1 : 0) +
          ' acc=' + (cur && t2.accept ? (t2.accept(cur) ? 1 : 0) : '?'));
      }
      return out.join(' ; ');
    }
  };
  return api;
})();

/* ---------- 投放动作 ---------- */
W.dndAddProg = function (groupName, app, name) {
  var g = W.pm.groups(), i, grp = null, grpName = groupName;
  for (i = 0; i < g.length; i++) if (g[i].name === groupName) grp = g[i];
  if (!grp) { grp = { name: grpName, items: [] }; g.push(grp); }
  function taken(n) {
    var j;
    for (j = 0; j < grp.items.length; j++) if (grp.items[j].name === n) return true;
    return false;
  }
  var nm = name || app, base = nm, k = 2;
  while (taken(nm)) { nm = base + ' (' + (k++) + ')'; }
  grp.items.push({
    name: nm, app: app,
    x: (grp.items.length % 5) * 90, y: Math.floor(grp.items.length / 5) * 68
  });
  W.pm.save(g);
  W.openGroupRefreshAll();
  if (W.openGroupWindows[grpName] && W.openGroupWindows[grpName].data.render) W.openGroupWindows[grpName].data.render();
  W.toast('已把「' + nm + '」放进组「' + grpName + '」');
  return nm;
};

W.dndOpenFile = function (name) {
  var app = W.assoc ? W.assoc.get(name) : '';
  if (!app) {
    var i = String(name).lastIndexOf('.');
    var ext = i < 0 ? '（无扩展名）' : '.' + String(name).substring(i + 1).toUpperCase();
    W.alert('拖放', '“' + name + '”的类型 ' + ext + ' 还没有关联程序。\n' +
      '可以到「系统工具 → 文件关联」里给它指定一个程序，再拖一次。');
    return false;
  }
  W.launch(app, { key: name, file: name });
  W.toast('用 ' + (W.assoc.LABEL[app] || app) + ' 打开 ' + name);
  return true;
};

/* 统一给"窗口整体"当一个文件投放目标：拖到普通窗口上也按关联打开 */
W.dndFileTarget = function (win, handler) {
  if (!W.dnd) return 0;
  return W.dnd.target(win, win.el, function (d) { return d.type === 'file'; }, function (d) {
    if (handler) return handler(d.name) === true ? true : true;
    return W.dndOpenFile(d.name);
  });
};

/* ------------------------------------------------------------- F1 帮助 */
(function () {
  function reg(k, t, h) {
    if (W.HELP[k]) return;
    W.HELP[k] = { t: t, h: h };
    W.HELP_KEYS.push(k);
  }
  reg('dnd', '拖放',
    '<h3>拖放（清单第 11、19 项）</h3>' +
    '<p>网页版自己实现的一套拖放，不依赖 HTML5 drag&drop，所以 IE6 起的旧浏览器也能用。</p>' +
    '<ul><li><b>桌面图标 → 程序管理器</b>：把桌面图标拖到程序管理器窗口里的某个组图标上，就直接在那个组里生成同名的程序项；' +
    '拖到窗口空白处则放进「主群组」。松手时如果落点没有目标，图标还是照常挪位置。</li>' +
    '<li><b>桌面图标 → 组窗口</b>：拖进已打开的组窗口任意位置，同样生成程序项。</li>' +
    '<li><b>文件 → 程序项</b>：从文件管理器把文件行拖到组窗口里的程序项上，用该程序打开这个文件（记事本、写字板、画图、十六进制编辑器等都会收到文件名）。</li>' +
    '<li><b>文件 → 程序管理器 / 组窗口空白处</b>：按「文件关联」里的设置挑程序打开；没关联会提示你去设置。</li>' +
    '<li><b>文件 → 普通窗口</b>：拖到记事本这样的窗口里也按关联打开。</li>' +
    '<li>拖动过程中，可接收的目标会有蓝色虚线框提示。</li></ul>');
})();

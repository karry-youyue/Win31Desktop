/* ==========================================================================
   Win31Web · core.js
   存储 / Cookie / 工具函数 / 版本常量
   纯 ES3 语法，IE6 可解析；不做任何网络请求。
   ========================================================================== */
var W = {};
W.VERSION      = '3.1.0.117-web.15';      /* 程序版本：改它会让“更新公告”重新弹出 */
W.AGREEMENT    = '2026-12-20.1';         /* 协议版本：改它会让所有 cookie 失效、必须重新同意 */
W.BUILD_DATE   = '2026-12-20';

/* ---------- ES3 环境补丁（IE6 起可用；现代浏览器自带，不会覆盖） ---------- */
if (!Array.prototype.indexOf) {
  Array.prototype.indexOf = function (v, from) {
    var i = from || 0;
    for (; i < this.length; i++) if (this[i] === v) return i;
    return -1;
  };
}
if (!Array.prototype.forEach) {
  Array.prototype.forEach = function (fn, ctx) {
    for (var i = 0; i < this.length; i++) fn.call(ctx, this[i], i, this);
  };
}
if (!Array.prototype.map) {
  Array.prototype.map = function (fn, ctx) {
    var o = [];
    for (var i = 0; i < this.length; i++) o.push(fn.call(ctx, this[i], i, this));
    return o;
  };
}
if (!Array.prototype.filter) {
  Array.prototype.filter = function (fn, ctx) {
    var o = [];
    for (var i = 0; i < this.length; i++) if (fn.call(ctx, this[i], i, this)) o.push(this[i]);
    return o;
  };
}
if (!String.prototype.trim) {
  String.prototype.trim = function () { return this.replace(/^[\s\u00a0]+|[\s\u00a0]+$/g, ''); };
}
if (!Object.keys) {
  Object.keys = function (o) {
    var out = [], k;
    for (k in o) if (o.hasOwnProperty(k)) out.push(k);
    return out;
  };
}
if (!Array.isArray) {
  Array.isArray = function (a) { return Object.prototype.toString.call(a) === '[object Array]'; };
}
if (!Array.prototype.some) {
  Array.prototype.some = function (fn, ctx) {
    for (var i = 0; i < this.length; i++) if (fn.call(ctx, this[i], i, this)) return true;
    return false;
  };
}
if (!Array.prototype.every) {
  Array.prototype.every = function (fn, ctx) {
    for (var i = 0; i < this.length; i++) if (!fn.call(ctx, this[i], i, this)) return false;
    return true;
  };
}
if (!Array.prototype.reduce) {
  Array.prototype.reduce = function (fn, init) {
    var i = 0, acc = init;
    if (arguments.length < 2) { acc = this[0]; i = 1; }
    for (; i < this.length; i++) acc = fn(acc, this[i], i, this);
    return acc;
  };
}
if (!Function.prototype.bind) {
  Function.prototype.bind = function (self) {
    var fn = this, pre = [];
    for (var i = 1; i < arguments.length; i++) pre.push(arguments[i]);
    return function () {
      var a = pre.slice(0), j;
      for (j = 0; j < arguments.length; j++) a.push(arguments[j]);
      return fn.apply(self, a);
    };
  };
}
if (!Date.now) { Date.now = function () { return new Date().getTime(); }; }

/* ---------- 基础工具 ---------- */
W.$ = function (id) { return document.getElementById(id); };

W.on = function (el, ev, fn) {
  if (!el) return;
  if (el.addEventListener) el.addEventListener(ev, fn, false);
  else if (el.attachEvent) el.attachEvent('on' + ev, fn);
  else el['on' + ev] = fn;
};

/* 触摸事件默认 passive，拖动时必须能拦掉页面滚动，所以单独走非 passive 绑定 */
W.onTP = function (el, ev, fn) {
  if (!el) return;
  if (el.addEventListener) {
    try { el.addEventListener(ev, fn, { passive: false }); }
    catch (e) { el.addEventListener(ev, fn, false); }
  } else if (el.attachEvent) el.attachEvent('on' + ev, fn);
  else el['on' + ev] = fn;
};

/* 软键盘弹出后真正可见的高度（iOS/Android 都是 visualViewport 准） */
W.vvh = function () {
  var vv = window.visualViewport;
  if (vv && vv.height) return Math.round(vv.height);
  var de = document.documentElement;
  return (de && de.clientHeight) || window.innerHeight || 600;
};

W.stop = function (e) {
  e = e || window.event;
  if (!e) return e;
  if (e.preventDefault) e.preventDefault();
  if (e.stopPropagation) e.stopPropagation();
  e.cancelBubble = true;
  e.returnValue = false;
  return e;
};

W.target = function (e) {
  e = e || window.event;
  var t = e.target || e.srcElement;
  while (t && t.nodeType !== 1) t = t.parentNode;
  return t;
};

/* 取事件坐标（鼠标 + 触摸统一） */
W.pt = function (e) {
  e = e || window.event;
  if (e.touches && e.touches.length) return { x: e.touches[0].clientX, y: e.touches[0].clientY };
  if (e.changedTouches && e.changedTouches.length) return { x: e.changedTouches[0].clientX, y: e.changedTouches[0].clientY };
  return { x: e.clientX, y: e.clientY };
};

W.el = function (tag, cls, html) {
  var d = document.createElement(tag);
  if (cls) d.className = cls;
  if (html != null) d.innerHTML = html;
  return d;
};

W.esc = function (s) {
  s = String(s == null ? '' : s);
  return s.replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;').replace(/"/g, '&quot;');
};

W.trim = function (s) {
  s = String(s == null ? '' : s);
  return s.replace(/^\s+|\s+$/g, '');
};

W.pad = function (n, w) {
  var s = String(n);
  while (s.length < w) s = '0' + s;
  return s;
};

W.now = function () { return new Date(); };

W.stamp = function (d) {
  d = d || new Date();
  return W.pad(d.getHours(), 2) + ':' + W.pad(d.getMinutes(), 2) + ':' + W.pad(d.getSeconds(), 2) + '.' + W.pad(d.getMilliseconds(), 3);
};

W.dateStr = function (d) {
  d = d || new Date();
  return d.getFullYear() + '-' + W.pad(d.getMonth() + 1, 2) + '-' + W.pad(d.getDate(), 2) + ' ' +
         W.pad(d.getHours(), 2) + ':' + W.pad(d.getMinutes(), 2);
};

W.viewport = function () {
  var w, h, de = document.documentElement;
  /* 优先用文档可视区（不含滚动条），避免 innerWidth 在部分浏览器里偏大 */
  if (de && de.clientWidth) { w = de.clientWidth; h = de.clientHeight; }
  else if (window.innerWidth) { w = window.innerWidth; h = window.innerHeight; }
  else { w = document.body.clientWidth; h = document.body.clientHeight; }
  return { w: w, h: h };
};

/* ---------- 存储：localStorage → IE userData → cookie ---------- */
W.store = (function () {
  var backend = 'cookie', udNode = null, mem = {};

  function tryLocal() {
    try {
      if (!window.localStorage) return false;
      localStorage.setItem('w31.probe', '1');
      localStorage.removeItem('w31.probe');
      return true;
    } catch (e) { return false; }
  }

  function initUD() {
    if (udNode) return true;
    try {
      var d = document.createElement('div');
      d.style.display = 'none';
      d.style.behavior = 'url(#default#userData)';
      document.body.appendChild(d);
      d.load('w31store');
      udNode = d;
      return true;
    } catch (e) { return false; }
  }

  function cookieGet(k) {
    var all = document.cookie ? document.cookie.split(';') : [];
    for (var i = 0; i < all.length; i++) {
      var p = all[i];
      while (p.charAt(0) === ' ') p = p.substring(1);
      if (p.indexOf(k + '=') === 0) return decodeURIComponent(p.substring(k.length + 1));
    }
    return null;
  }
  function cookieSet(k, v) {
    var d = new Date();
    d.setTime(d.getTime() + 365 * 24 * 3600 * 1000);
    document.cookie = k + '=' + encodeURIComponent(v) + ';expires=' + d.toUTCString() + ';path=/;SameSite=Lax';
  }
  function cookieDel(k) {
    document.cookie = k + '=;expires=Thu, 01 Jan 1970 00:00:00 GMT;path=/';
  }

  if (tryLocal()) backend = 'local';
  else if (initUD()) backend = 'ud';

  return {
    kind: function () { return backend; },
    get: function (k) {
      k = 'w31.' + k;
      try {
        if (backend === 'local') return localStorage.getItem(k);
        if (backend === 'ud') { return udNode.getAttribute(k); }
      } catch (e) { }
      if (mem[k] !== undefined) return mem[k];
      return cookieGet(k);
    },
    set: function (k, v) {
      k = 'w31.' + k;
      try {
        if (backend === 'local') { localStorage.setItem(k, v); return true; }
        if (backend === 'ud') { udNode.setAttribute(k, v); udNode.save('w31store'); return true; }
      } catch (e) { }
      mem[k] = v;
      cookieSet(k, v);
      return true;
    },
    del: function (k) {
      k = 'w31.' + k;
      try {
        if (backend === 'local') { localStorage.removeItem(k); return; }
        if (backend === 'ud') { udNode.removeAttribute(k); udNode.save('w31store'); return; }
      } catch (e) { }
      delete mem[k];
      cookieDel(k);
    },
    all: function (prefix) {
      var out = [], i, key;
      prefix = 'w31.' + (prefix || '');
      try {
        if (backend === 'local') {
          for (i = 0; i < localStorage.length; i++) {
            key = localStorage.key(i);
            if (key && key.indexOf(prefix) === 0) out.push(key);
          }
          return out;
        }
        if (backend === 'ud') {
          var attr = udNode.XMLDocument ? udNode.XMLDocument.documentElement.attributes : null;
          if (attr) for (i = 0; i < attr.length; i++) if (attr[i].name.indexOf(prefix) === 0) out.push(attr[i].name);
          return out;
        }
      } catch (e) { }
      var all = document.cookie ? document.cookie.split(';') : [];
      for (i = 0; i < all.length; i++) {
        key = W.trim(all[i]).split('=')[0];
        if (key.indexOf(prefix) === 0) out.push(key);
      }
      return out;
    }
  };
})();

/* ---------- 用户身份：每个浏览器一个 uid，互不干扰 ---------- */
W.uid = (function () {
  var k = 'uid', v = W.store.get(k);
  if (!v) {
    v = 'u' + (new Date().getTime()).toString(36) + Math.floor(Math.random() * 1e6).toString(36);
    W.store.set(k, v);
  }
  return v;
})();

/* 当前用户命名空间：所有持久化数据都带这个前缀 */
W.ns = function (k) { return W.uid + '.' + k; };

W.get = function (k, dft) {
  var v = W.store.get(W.ns(k));
  if (v === null || v === undefined || v === '') return dft;
  return v;
};
W.set = function (k, v) { W.store.set(W.ns(k), v); };
W.del = function (k) { W.store.del(W.ns(k)); };

/* ---------- 轻量 JSON（IE6 没有 JSON 对象） ---------- */
W.json = {
  stringify: function (o) {
    var t, i, k, v, out = [];
    if (o === null || o === undefined) return 'null';
    t = typeof o;
    if (t === 'number') return isFinite(o) ? String(o) : 'null';
    if (t === 'boolean') return String(o);
    if (t === 'string') {
      return '"' + o.replace(/\\/g, '\\\\').replace(/"/g, '\\"')
        .replace(/\n/g, '\\n').replace(/\r/g, '\\r').replace(/\t/g, '\\t') + '"';
    }
    if (t === 'object') {
      if (o instanceof Array || (o.splice && o.length != null && !o.nodeName)) {
        for (i = 0; i < o.length; i++) out.push(W.json.stringify(o[i]));
        return '[' + out.join(',') + ']';
      }
      for (k in o) {
        if (!o.hasOwnProperty(k)) continue;
        v = o[k];
        if (typeof v === 'function' || v === undefined) continue;
        out.push(W.json.stringify(k) + ':' + W.json.stringify(v));
      }
      return '{' + out.join(',') + '}';
    }
    return 'null';
  },
  parse: function (s) {
    if (!s) return null;
    if (window.JSON && window.JSON.parse) { try { return JSON.parse(s); } catch (e) { } }
    try { return eval('(' + s + ')'); } catch (e2) { return null; }
  }
};

/* 清单第 74 项：写盘不原子、损坏无法恢复 → 写完回读校验，再留一份上一版快照 */
W.storeFails = [];
W.load = function (k, dft) {
  var s = W.get(k, null);
  if (s) {
    var v = W.json.parse(s);
    if (v !== null) return v;
  }
  /* 主份解析不出来：退回上一版快照，并把它写回主份自愈 */
  var prev = W.get(k + '.__prev', null);
  if (prev) {
    var v2 = W.json.parse(prev);
    if (v2 !== null) {
      try { W.set(k, prev); } catch (e0) { }
      W.storeFails.push({ t: W.dateStr(), k: k, why: '主份损坏，已回退上一版' });
      return v2;
    }
  }
  return s ? dft : dft;
};
W.save = function (k, v) {
  var s = W.json.stringify(v);
  var prev = W.get(k, null);
  try {
    if (prev !== null && prev !== undefined) W.set(k + '.__prev', prev);
    W.set(k, s);
    if (W.get(k, null) !== s) throw new Error('verify-failed');
    W.storeWrites = (W.storeWrites || 0) + 1;
    return true;
  } catch (e) {
    try { if (prev !== null && prev !== undefined) W.set(k, prev); } catch (e2) { }
    W.storeFails.push({ t: W.dateStr(), k: k, why: String(e && e.message || e) });
    if (W.storeFails.length > 40) W.storeFails.shift();
    return false;
  }
};
/* 存储体检：后端、键数、占用字节、失败记录（系统信息/任务列表用） */
W.storeUsage = function () {
  var keys = W.store.all(''), i, bytes = 0, v;
  for (i = 0; i < keys.length; i++) {
    v = W.store.get(keys[i].replace(/^w31\./, ''));
    if (v) bytes += v.length;
  }
  return { backend: W.store.kind(), keys: keys.length, bytes: bytes, fails: W.storeFails.length };
};

/* ---------- 浏览器判定 ---------- */
W.ua = (function () {
  var s = navigator.userAgent || '';
  var ie = /MSIE (\d+)/.test(s) ? parseInt(RegExp.$1, 10) : 0;
  if (!ie && /Trident\//.test(s)) ie = /rv:(\d+)/.test(s) ? parseInt(RegExp.$1, 10) : 11;
  return {
    ie: ie,
    ios: /iPad|iPhone|iPod/.test(s),
    android: /Android/.test(s),
    firefox: /Firefox\//.test(s),
    edge: /Edg(e|A|iOS)?\//.test(s),
    safari: /Safari\//.test(s) && !/Chrome|CriOS|Edg/.test(s),
    touch: ('ontouchstart' in window) || (navigator.maxTouchPoints > 0),
    mobile: /Mobile|Android|iPhone|iPad|iPod|Windows Phone/.test(s)
  };
})();

/* IE6/7/8：没有 right/bottom 定位、没有 addEventListener、没有 canvas —— 布局改由脚本定位 */
W.legacy = (function () {
  var c = ' ' + (document.documentElement.className || '') + ' ';
  return / (lt9|ie6|ie7|ie8) /.test(c);
})();

/* 这些元素用 right/bottom 铺满，老 IE 里要显式给像素尺寸 */
W.legacySized = ['desk', 'wallpaper', 'icons', 'wins'];
W.noCanvas = (function () {
  try {
    var c = document.createElement('canvas');
    return !(c.getContext && c.getContext('2d'));
  } catch (e) { return true; }
})();

/* ---------- cookie 直读（协议 / 公告用，跨设备可清） ---------- */
W.cookie = {
  get: function (k) {
    var all = document.cookie ? document.cookie.split(';') : [];
    for (var i = 0; i < all.length; i++) {
      var p = W.trim(all[i]);
      if (p.indexOf(k + '=') === 0) return decodeURIComponent(p.substring(k.length + 1));
    }
    return '';
  },
  set: function (k, v, days) {
    var d = new Date();
    d.setTime(d.getTime() + (days || 365) * 24 * 3600 * 1000);
    document.cookie = k + '=' + encodeURIComponent(v) + ';expires=' + d.toUTCString() + ';path=/;SameSite=Lax';
  },
  del: function (k) { document.cookie = k + '=;expires=Thu, 01 Jan 1970 00:00:00 GMT;path=/'; }
};

/* ---------- 全局脚本错误转储（清单第 77 项） ---------- */
W.errLog = [];
window.onerror = function (msg, url, line, col, err) {
  var rec = { t: W.dateStr(), msg: String(msg), at: String(url || '').replace(/^.*\//, ''), line: line || 0 };
  W.errLog.push(rec);
  if (W.errLog.length > 50) W.errLog.shift();
  try {
    var all = W.get('errlog', []);
    all.push(rec);
    while (all.length > 30) all.shift();
    W.set('errlog', all);
  } catch (e) {}
  try {
    if (W.toast && !W.__errToast) { W.__errToast = 1; W.toast('脚本错误已记录：' + rec.msg); }
  } catch (e2) {}
  return true;
};

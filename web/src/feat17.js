/* ==================================================== feat17.js · web.17
   清单第 3、10、32–33、42、60、61、62、64 项
   - 32–33：资源计量与告警（系统监视器重写）
   - 42：系统信息补硬件型号（UA-CH / WebGL / 屏幕 / 内存 / 网络 / 电池）
   - 60：媒体播放器支持视频解码（<video> + 本地文件 + 进度/音量/播放列表）
   - 61：录音机真录音（getUserMedia + 波形 + 选区裁剪 + WAV 导出）
   - 62：宏记录器可编辑步骤 + if/else/endif 条件分支
   - 64：以上状态全部登记到 W.state，可在系统信息里体检
   ==================================================== */

/* ---------- 通用小工具 ---------- */
W.dl = function (name, blob, textUrl) {
  /* 触发下载：优先 Blob，老浏览器退回 data URL */
  try {
    var a = document.createElement('a');
    if (a.download === undefined) throw new Error('no download');
    var url = (blob && window.URL && URL.createObjectURL) ? URL.createObjectURL(blob) : textUrl;
    a.href = url;
    a.download = name;
    document.body.appendChild(a);
    a.click();
    document.body.removeChild(a);
    if (blob && URL.revokeObjectURL) setTimeout(function () { try { URL.revokeObjectURL(url); } catch (e) { } }, 4000);
    return true;
  } catch (e) {
    try { window.open(textUrl, '_blank'); return true; } catch (e2) { return false; }
  }
};

W.bytes = function (n) {
  if (n < 1024) return n + ' B';
  if (n < 1024 * 1024) return (n / 1024).toFixed(1) + ' KB';
  return (n / 1048576).toFixed(2) + ' MB';
};

W.dur = function (sec) {
  sec = Math.max(0, Math.round(sec || 0));
  var m = Math.floor(sec / 60), s = sec % 60;
  return (m < 10 ? '0' : '') + m + ':' + (s < 10 ? '0' : '') + s;
};

/* ============================================================ 系统监视器（32–33） */
W.apps.sysmon = function (opts) {
  var view = W.state.get('sysmon.show', { gdi: 1, user: 1, mem: 1 });
  var lim = W.res.limit;
  var win = W.createWin({
    title: '系统监视器', app: 'sysmon', w: 540, h: 430, mem: 48,
    x: opts && opts.x, y: opts && opts.y,
    menu: [
      {
        label: '查看(V)', items: [
          { label: 'GDI 资源', id: 'sm.gdi', fn: function () { view.gdi = view.gdi ? 0 : 1; W.state.set('sysmon.show', view); } },
          { label: 'USER 资源', id: 'sm.user', fn: function () { view.user = view.user ? 0 : 1; W.state.set('sysmon.show', view); } },
          { label: '内存估算', id: 'sm.mem', fn: function () { view.mem = view.mem ? 0 : 1; W.state.set('sysmon.show', view); } },
          '-',
          { label: '资源阈值…', fn: function () { editLimit(); } }
        ]
      },
      {
        label: '选项(O)', items: [
          { label: '立即采样', fn: function () { sample(); } },
          { label: '清空历史', fn: function () { hist = { gdi: [], user: [], mem: [] }; sample(); } }
        ]
      },
      { label: '帮助(H)', items: [{ label: '资源上限说明', key: 'F1', fn: function () { W.launch('help', { topic: 'res' }); } }] }
    ]
  });

  win.menuState = function () {
    return { 'sm.gdi': { chk: view.gdi }, 'sm.user': { chk: view.user }, 'sm.mem': { chk: view.mem } };
  };

  var CHART = 150;
  var box = W.el('div');
  box.style.padding = '6px';
  win.body.appendChild(box);
  win.body.style.overflow = 'auto';
  var view_el = W.el('div');
  view_el.style.background = '#000';
  view_el.style.height = CHART + 'px';
  view_el.style.position = 'relative';
  view_el.style.overflow = 'hidden';
  box.appendChild(view_el);
  var meters = W.el('div');
  meters.style.marginTop = '6px';
  meters.style.fontSize = '11px';
  meters.style.lineHeight = '15px';
  box.appendChild(meters);
  var legend = W.el('div');
  legend.style.fontSize = '11px';
  legend.style.marginTop = '4px';
  legend.style.color = '#404040';
  box.appendChild(legend);

  var hist = { gdi: [], user: [], mem: [] };
  var CW0 = 500;

  function memKB() {
    var m = 0, i;
    for (i = 0; i < W.wins.length; i++) if (W.wins[i] && !W.wins[i].closed) m += W.wins[i].memKB || 0;
    return m + 256;
  }

  function sample() {
    var r = W.res.ratios(), i, worstP = { gdi: 0, user: 0 };
    for (i = 0; i < r.length; i++) {
      if (r[i].group === 'GDI' && r[i].p > worstP.gdi) worstP.gdi = r[i].p;
      if (r[i].group === 'USER' && r[i].p > worstP.user) worstP.user = r[i].p;
    }
    var mem = memKB();
    hist.gdi.push(Math.min(1, worstP.gdi)); if (hist.gdi.length > 34) hist.gdi.shift();
    hist.user.push(Math.min(1, worstP.user)); if (hist.user.length > 34) hist.user.shift();
    hist.mem.push(Math.min(1, mem / 5120)); if (hist.mem.length > 34) hist.mem.shift();
    draw(r, mem);
    var w = W.res.warnCheck();
    if (w) win.focus();
  }

  function draw(r, mem) {
    var html = '', i, k, series = [['gdi', '#00ff00'], ['user', '#00ffff'], ['mem', '#ffff00']];
    var base = CHART - 4, amp = CHART - 10, stepX = Math.max(8, Math.round((CW0 - 4) / 34));
    for (k = 0; k < 3; k++) {
      var key = series[k][0];
      if (!view[key]) continue;
      for (i = 1; i < hist[key].length; i++) {
        var x1 = (i - 1) * stepX, y1 = base - hist[key][i - 1] * amp;
        var x2 = i * stepX, y2 = base - hist[key][i] * amp;
        var len = Math.sqrt((x2 - x1) * (x2 - x1) + (y2 - y1) * (y2 - y1));
        var ang = Math.atan2(y2 - y1, x2 - x1) * 180 / Math.PI;
        html += '<div style="position:absolute;left:' + x1 + 'px;top:' + y1 + 'px;width:' + len +
          'px;height:1px;background:' + series[k][1] + ';transform:rotate(' + ang +
          'deg);transform-origin:0 0;-webkit-transform:rotate(' + ang + 'deg)"></div>';
      }
    }
    /* 80% / 95% 两条参考线 */
    html += '<div style="position:absolute;left:0;top:' + (base - 0.8 * amp) + 'px;width:100%;height:1px;background:#804000"></div>';
    html += '<div style="position:absolute;left:0;top:' + (base - 0.95 * amp) + 'px;width:100%;height:1px;background:#800000"></div>';
    html += '<div style="position:absolute;left:0;top:' + base + 'px;width:100%;height:1px;background:#406040"></div>';
    view_el.innerHTML = html;

    function color(p) { return W.res.level(p) === 2 ? '#ff4040' : (W.res.level(p) === 1 ? '#ffd000' : '#e0e0e0'); }
    function bar(p) {
      var pc = Math.max(1, Math.min(100, Math.round(p * 100)));
      return '<span style="display:inline-block;width:70px;height:9px;background:#808080;vertical-align:middle">' +
        '<span style="display:block;width:' + pc + '%;height:9px;background:' + color(p) + '"></span></span>';
    }
    var m2 = '', i2, rg = { GDI: [], USER: [] };
    for (i2 = 0; i2 < r.length; i2++) rg[r[i2].group].push(r[i2]);
    m2 += '<b style="color:#008000">GDI 等价（绘制对象）</b><br>';
    for (i2 = 0; i2 < rg.GDI.length; i2++) {
      m2 += '&nbsp;&nbsp;' + rg.GDI[i2].name + ' ' + rg.GDI[i2].used + '/' + rg.GDI[i2].max + ' ' + bar(rg.GDI[i2].p) + '<br>';
    }
    m2 += '<b style="color:#008080">USER 等价（窗口与输入对象）</b><br>';
    for (i2 = 0; i2 < rg.USER.length; i2++) {
      m2 += '&nbsp;&nbsp;' + rg.USER[i2].name + ' ' + rg.USER[i2].used + '/' + rg.USER[i2].max + ' ' + bar(rg.USER[i2].p) + '<br>';
    }
    var worst = W.res.worst();
    m2 += '<span style="color:#000">内存估算 ' + mem + ' KB（参考线按 5 MB 满格）· 窗口 ' + W.wins.length + '</span><br>';
    m2 += '<span style="color:' + (W.res.level(worst.p) ? '#a00000' : '#404040') + '">最紧张：' + (worst.name ? (worst.group + '/' + worst.name + ' ' + Math.round(worst.p * 100) + '%') : '—') +
      '（≥80% 黄、≥95% 红）</span>';
    meters.innerHTML = m2;
    var st = W.idle ? W.idle.stats() : { tasks: 0, ticks: 0, runs: 0, maxMs: 0 };
    legend.innerHTML = '调度器：' + st.tasks + ' 个周期任务 · ' + st.ticks + ' 帧 · ' + st.runs + ' 次执行 · 单次最长 ' + st.maxMs + ' ms';
  }

  function editLimit() {
    var keys = ['domNodes', 'canvases', 'images', 'wins', 'menuItems', 'icons', 'timers'], i, html = '';
    for (i = 0; i < keys.length; i++) {
      html += '<tr><td>' + keys[i] + '</td><td><input class="txt" id="lim_' + keys[i] + '" style="width:80px" value="' + W.res.limit[keys[i]] + '"></td></tr>';
    }
    W.dialog({
      title: '资源阈值', w: 300, h: 300,
      html: '<div style="font-size:12px;margin-bottom:6px">超过 80% 变黄、95% 变红并提示。留空则恢复默认。</div><table cellpadding="2">' + html + '</table>',
      buttons: [
        {
          label: '确定', pri: true, fn: function () {
            var j, v;
            for (j = 0; j < keys.length; j++) {
              v = parseInt(W.$('lim_' + keys[j]).value, 10);
              if (v > 0) lim[keys[j]] = v;
            }
            W.save('res.limit', lim);
            sample();
          }
        },
        { label: '默认', fn: function () { W.res.reset(); sample(); } },
        { label: '取消' }
      ]
    });
  }

  sample();
  if (W.idle) W.idle.every('sysmon.sample', 1000, function () {
    if (win.closed) { W.idle.un('sysmon.sample'); return; }
    sample();
  });
  win.onClose = function () { if (W.idle) W.idle.un('sysmon.sample'); return true; };
  win.data = { render: function () { sample(); } };
  return win;
};

/* ============================================================ 系统信息（42） */
W.apps.sysinfo = function (opts) {
  var win = W.createWin({
    title: '系统信息', app: 'sysinfo', w: 560, h: 430, mem: 64,
    x: opts && opts.x, y: opts && opts.y,
    menu: [
      {
        label: '文件(F)', items: [
          { label: '刷新', key: 'F5', fn: function () { render(); } },
          { label: '保存为 SYSINFO.TXT…', fn: function () { W.fs.write('SYSINFO.TXT', plain()); W.alert('系统信息', '已保存 C:\\SYSINFO.TXT'); } }
        ]
      },
      {
        label: '硬件(H)', items: [
          { label: '检测硬件型号…', fn: function () { probeHardware(function () { render(); }); } }
        ]
      },
      { label: '帮助(H)', items: [{ label: '帮助主题', key: 'F1', fn: function () { W.launch('help', { topic: 'sysinfo' }); } }] }
    ]
  });
  var box = W.el('div');
  box.style.padding = '6px';
  win.body.appendChild(box);
  win.body.style.overflow = 'auto';
  var body = W.el('div');
  body.style.fontSize = '12px';
  body.style.lineHeight = '17px';
  box.appendChild(body);

  var hw = W.state.get('sysinfo.hw', null);

  function row(k, v, hint) {
    return '<tr><td style="width:120px;color:#404040;vertical-align:top">' + W.esc(k) + '</td><td>' +
      W.esc(String(v == null || v === '' ? '（未获取）' : v)) + (hint ? '<span style="color:#808080"> ' + W.esc(hint) + '</span>' : '') + '</td></tr>';
  }

  function gpuName() {
    try {
      var c = document.createElement('canvas');
      var gl = c.getContext('webgl') || c.getContext('experimental-webgl');
      if (!gl) return '';
      var ext = gl.getExtension('WEBGL_debug_renderer_info');
      if (!ext) return gl.getParameter(gl.VERSION) || '';
      return gl.getParameter(ext.UNMASKED_RENDERER_WEBGL) || '';
    } catch (e) { return ''; }
  }

  /* 硬件探测：UA-CH 高熵值 + 屏幕 + WebGL + 网络 + 电池（都能失败，逐项兜底） */
  function probeHardware(cb) {
    var info = hw || {};
    hw = info;                       /* 让 render() 立刻看到同一份对象 */
    info.screen = (window.screen ? (screen.width + '×' + screen.height + '（可用 ' + screen.availWidth + '×' + screen.availHeight + '）') : '');
    info.colorDepth = (window.screen ? screen.colorDepth + ' 位' : '');
    info.dpr = window.devicePixelRatio || 1;
    info.cores = navigator.hardwareConcurrency || '';
    info.devMem = navigator.deviceMemory || '';
    info.touchPoints = navigator.maxTouchPoints || 0;
    info.language = navigator.language || '';
    info.tz = (function () { try { return Intl.DateTimeFormat().resolvedOptions().timeZone; } catch (e) { return ''; } })();
    info.gpu = gpuName();
    if (navigator.connection) {
      info.net = [navigator.connection.effectiveType, navigator.connection.downlink ? navigator.connection.downlink + ' Mb/s' : '',
        navigator.connection.rtt != null ? navigator.connection.rtt + ' ms' : ''].join(' / ').replace(/^ \/ | \/ $/g, '');
    } else info.net = '';
    info.uaModel = info.uaModel || '';

    var done = false;
    function finish() {
      if (done) return;
      done = true;
      W.state.set('sysinfo.hw', info, true);
      if (cb) cb();
    }
    /* 5 秒兜底：某些浏览器 getHighEntropyValues 会一直挂着 */
    var timer = setTimeout(finish, 5000);

    try {
      if (navigator.userAgentData && navigator.userAgentData.getHighEntropyValues) {
        navigator.userAgentData.getHighEntropyValues(['model', 'platform', 'platformVersion', 'architecture', 'bitness', 'uaFullVersion'])
          .then(function (v) {
            info.uaPlatform = v.platform || '';
            info.uaPlatformVer = v.platformVersion || '';
            info.uaModel = v.model || '';
            info.uaArch = (v.architecture || '') + (v.bitness ? '/' + v.bitness + ' 位' : '');
            info.uaFull = v.uaFullVersion || '';
            clearTimeout(timer); finish();
          })['catch'](function () { clearTimeout(timer); finish(); });
      } else {
        clearTimeout(timer); finish();
      }
      if (navigator.getBattery) {
        navigator.getBattery().then(function (b) {
          info.battery = Math.round(b.level * 100) + '%' + (b.charging ? '（充电中）' : '');
          W.state.set('sysinfo.hw', info, true);
          if (win && !win.closed && win.data && win.data.render) win.data.render();
        })['catch'](function () { });
      }
    } catch (e) {
      clearTimeout(timer); finish();
    }
  }

  function render() {
    var su = W.storeUsage(), st = W.state.dump(), i, stBytes = 0, conflicts = W.menuConflicts();
    for (i = 0; i < st.length; i++) stBytes += st[i].bytes;
    var groups = W.pm.groups(), items = 0;
    for (i = 0; i < groups.length; i++) items += (groups[i].items || []).length;

    var h = '<table cellpadding="1" cellspacing="0" style="width:100%">';
    h += '<tr><td colspan="2" style="padding-top:2px"><b>版本</b></td></tr>';
    h += row('程序版本', W.VERSION);
    h += row('构建日期', W.BUILD_DATE);
    h += row('原生版对照', 'Win31Desktop.exe 3.1.0.118', '同一批次发布，功能以原生为准');
    h += row('协议版本', W.AGREEMENT);
    h += row('用户标识', W.uid);

    h += '<tr><td colspan="2" style="padding-top:6px"><b>浏览器与屏幕</b></td></tr>';
    h += row('UA', navigator.userAgent);
    h += row('屏幕', hw && hw.screen, hw && hw.colorDepth ? ('色深 ' + hw.colorDepth + ' · DPR ' + hw.dpr) : '');
    h += row('视口', W.viewport().w + '×' + W.viewport().h + '（可视 ' + W.vvh() + '）');
    h += row('语言 / 时区', (hw && hw.language) || navigator.language, hw && hw.tz);
    h += row('触摸点数', hw && hw.touchPoints != null ? hw.touchPoints : (W.ua.touch ? '支持' : 0));

    h += '<tr><td colspan="2" style="padding-top:6px"><b>硬件</b>' +
      '<span style="color:#000080;cursor:pointer" id="hwprobe"> [重新检测]</span></td></tr>';
    h += row('CPU 逻辑核', hw && hw.cores, hw && hw.cores ? '' : '浏览器未开放');
    h += row('设备内存', hw && hw.devMem ? (hw.devMem + ' GB（粗略）') : '', 'navigator.deviceMemory');
    h += row('设备型号', hw && (hw.uaModel || ''), hw && hw.uaModel ? '' : '仅 Chromium/Android 提供');
    h += row('平台版本', hw && (hw.uaPlatform || hw.uaPlatformVer) ? ((hw.uaPlatform || '') + ' ' + (hw.uaPlatformVer || '')) : '');
    h += row('架构 / 位数', hw && hw.uaArch);
    h += row('显卡', hw && hw.gpu, hw && hw.gpu ? '' : 'WebGL 被禁用');
    h += row('网络', hw && hw.net);
    h += row('电池', hw && hw.battery);

    h += '<tr><td colspan="2" style="padding-top:6px"><b>资源（32–33 项等价计量）</b></td></tr>';
    var rr = W.res.ratios(), j, worst = W.res.worst();
    for (j = 0; j < rr.length; j++) {
      h += row(rr[j].group + '/' + rr[j].name, rr[j].used + ' / ' + rr[j].max + '（' + Math.round(rr[j].p * 100) + '%）');
    }
    h += row('最紧张', worst.name ? (worst.group + '/' + worst.name + ' ' + Math.round(worst.p * 100) + '%' + (W.res.level(worst.p) === 2 ? ' 告急' : (W.res.level(worst.p) === 1 ? ' 偏高' : ''))) : '—');

    h += '<tr><td colspan="2" style="padding-top:6px"><b>程序与组</b></td></tr>';
    h += row('组 / 程序项', groups.length + ' 组 / ' + items + ' 项');
    h += row('已打开窗口', W.wins.length + '（' + (W.activeWin ? W.activeWin.title : '无活动窗口') + '）');
    h += row('内置程序', (function () { var n = 0, k; for (k in W.apps) if (W.apps.hasOwnProperty(k)) n++; return n; })() + ' 个');

    h += '<tr><td colspan="2" style="padding-top:6px"><b>存储与状态（64 项）</b></td></tr>';
    h += row('存储后端', su.backend, '键 ' + su.keys + ' 个 · 约 ' + W.bytes(su.bytes));
    h += row('写入失败', su.fails + ' 次', W.storeFails.length ? W.storeFails[W.storeFails.length - 1].why : '');
    h += row('W.state 键', st.length + ' 个 / ' + W.bytes(stBytes), '统一状态注册表');
    for (j = 0; j < st.length && j < 12; j++) {
      h += row('  · ' + st[j].key, st[j].type + ' · ' + W.bytes(st[j].bytes) + (st[j].persist ? ' · 已写盘' : ''));
    }

    h += '<tr><td colspan="2" style="padding-top:6px"><b>菜单助记符（第 3 项）</b></td></tr>';
    if (!conflicts.length) h += row('冲突', '无');
    else {
      for (j = 0; j < conflicts.length; j++) {
        var c = conflicts[j];
        h += row(c.win + ' / ' + c.scope, 'Alt+' + c.mn + ' 重复：' + c.labels.join(' 与 '), '建议改成 ' + W.mnSuggest(c.labels));
      }
    }
    h += '</table>';
    h += '<div style="margin-top:8px;color:#606060">提示：Chrome/Edge 的 Alt+字母 与浏览器自己菜单冲突时，按一下 Alt 先解锁再按字母。</div>';
    body.innerHTML = h;
    var p2 = W.$('hwprobe');
    if (p2) p2.onclick = function () { probeHardware(function () { render(); }); };
  }

  function plain() {
    var t = body.innerText || '';
    return W.dateStr() + ' 系统信息\r\n' + t.replace(/\u00a0/g, ' ');
  }

  win.data = { render: render };
  render();
  if (!hw) probeHardware(function () { if (!win.closed) render(); });
  return win;
};

/* ============================================================ 媒体播放器（60） */
W.apps.mplayer = function (opts) {
  var list = W.state.get('mp.list', W.load('mp.playlist', []));
  var vol = W.state.get('mp.vol', 0.8);
  var win = W.createWin({
    title: '媒体播放器', app: 'mplayer', w: 520, h: 420, mem: 64,
    x: opts && opts.x, y: opts && opts.y,
    menu: [
      {
        label: '文件(F)', items: [
          { label: '打开本机媒体…', fn: function () { pickLocal(); } },
          { label: '从 C: 盘添加…', fn: function () { addFromFs(); } },
          '-',
          { label: '清空播放列表', fn: function () { list = []; saveList(); renderList(); } }
        ]
      },
      {
        label: '播放(P)', items: [
          { label: '播放 / 暂停', key: 'Space', fn: function () { toggle(); } },
          { label: '停止', fn: function () { stop(); } },
          { label: '上一个', fn: function () { step(-1); } },
          { label: '下一个', fn: function () { step(1); } },
          '-',
          { label: '循环播放', id: 'mp.loop', fn: function () { loop = !loop; W.state.set('mp.loop', loop); } }
        ]
      },
      {
        label: '设备(D)', items: [
          { label: '视频：自动（<video>）', fn: function () { W.alert('媒体播放器', '视频走浏览器原生 <video> 解码，能解 H.264/VP8/VP9/AV1（取决于浏览器）。\n不支持的编码会明确提示，不会黑屏。'); } },
          { label: '格式支持检测…', fn: function () { probeFormats(); } }
        ]
      },
      { label: '帮助(H)', items: [{ label: '帮助主题', key: 'F1', fn: function () { W.launch('help', { topic: 'mplayer' }); } }] }
    ]
  });

  var loop = W.state.get('mp.loop', false);
  win.menuState = function () { return { 'mp.loop': { chk: loop } }; };

  var box = W.el('div');
  box.style.padding = '6px';
  win.body.appendChild(box);
  win.body.style.overflow = 'auto';
  var stage = W.el('div');
  stage.style.background = '#000';
  stage.style.height = '200px';
  stage.style.position = 'relative';
  stage.style.overflow = 'hidden';
  box.appendChild(stage);
  var hint = W.el('div');
  hint.style.cssText = 'position:absolute;left:0;top:0;right:0;bottom:0;color:#c0c0c0;padding:16px;font-size:12px;line-height:18px';
  hint.innerHTML = '把音频/视频放进来：文件 → 打开本机媒体…<br>支持 mp4 / webm / ogv / mp3 / wav / ogg / m4a（浏览器能解的都能放）';
  stage.appendChild(hint);

  var bar = W.el('div');
  bar.style.marginTop = '6px';
  box.appendChild(bar);
  var seek = W.el('div');
  seek.style.cssText = 'margin-top:6px;height:16px;background:#c0c0c0;border:2px solid;border-color:#808080 #dfdfdf #dfdfdf #808080;position:relative;cursor:pointer';
  box.appendChild(seek);
  var seekBar = W.el('div');
  seekBar.style.cssText = 'position:absolute;left:0;top:0;bottom:0;width:0;background:#000080';
  seek.appendChild(seekBar);
  var timeLbl = W.el('div');
  timeLbl.style.cssText = 'font-size:11px;color:#404040;margin-top:2px';
  box.appendChild(timeLbl);

  var playlist = W.el('div', 'sunken');
  playlist.style.cssText = 'background:#fff;height:80px;overflow:auto;margin-top:6px';
  box.appendChild(playlist);

  var media = null, cur = -1, timer = null;

  function saveList() { W.state.set('mp.list', list, true); W.save('mp.playlist', list); }

  function renderList() {
    var html = '<table class="tlist" width="100%" cellspacing="0" cellpadding="0">', i;
    for (i = 0; i < list.length; i++) {
      html += '<tr data-i="' + i + '"' + (i === cur ? ' style="background:#000080;color:#fff"' : '') + '><td>' + W.esc(list[i]) + '</td></tr>';
    }
    if (!list.length) html += '<tr><td style="padding:6px;color:#606060">播放列表为空。</td></tr>';
    playlist.innerHTML = html + '</table>';
    var trs = playlist.getElementsByTagName('tr'), k;
    for (k = 0; k < trs.length; k++) {
      (function (tr, idx) { tr.onclick = function () { playAt(idx); }; })(trs[k], k);
    }
  }

  function kindOf(nm) {
    return /\.(MP4|WEBM|OGV|MOV|M4V|AVI|MKV)$/i.test(nm) ? 'video' : (/\.(MP3|WAV|OGG|M4A|AAC|FLAC|MID|MIDI)$/i.test(nm) ? 'audio' : '');
  }

  function canPlay(nm) {
    var el = document.createElement(kindOf(nm) === 'video' ? 'video' : 'audio');
    var mime = { MP4: 'video/mp4', WEBM: 'video/webm', OGV: 'video/ogg', MP3: 'audio/mpeg', WAV: 'audio/wav', OGG: 'audio/ogg', M4A: 'audio/mp4' }[String(nm).replace(/^.*\./, '').toUpperCase()] || '';
    if (!el.canPlayType) return 'maybe';
    if (!mime) return 'maybe';
    return el.canPlayType(mime) || '';
  }

  function playAt(i) {
    var nm = list[i];
    if (!nm) return;
    var rec = W.fs.read(nm);
    if (!rec) { W.alert('媒体播放器', '找不到 ' + nm + '（可能只在列表里，没有实际文件）。\n用「打开本机媒体…」选一个本地文件。'); return; }
    cur = i;
    W.state.set('mp.cur', nm);
    renderList();
    mount(nm, rec.text || rec.data || '');
  }

  function mount(nm, src) {
    if (!src) { hint.innerHTML = '这个文件没有内容。'; return; }
    var kind = kindOf(nm);
    hint.style.display = 'none';
    stage.innerHTML = '';
    if (!kind) { hint.style.display = 'block'; hint.innerHTML = '不支持的扩展名：' + W.esc(nm); return; }
    try {
      media = document.createElement(kind);
    } catch (e) { media = null; }
    if (!media || media.canPlayType === undefined) {
      hint.style.display = 'block';
      hint.innerHTML = '当前浏览器不支持 HTML5 视频/音频（IE8 及更早）。文件仍在 C: 盘，可导出到本机播放。';
      return;
    }
    media.src = src;
    media.volume = vol;
    media.style.width = '100%';
    media.style.height = kind === 'video' ? '200px' : '60px';
    if (kind === 'audio') media.style.marginTop = '70px';
    stage.appendChild(media);
    if (kind === 'audio') {
      var cap = W.el('div');
      cap.style.cssText = 'position:absolute;left:0;right:0;bottom:10px;text-align:center;color:#c0c0c0;font-size:11px';
      cap.innerHTML = '\u97f3\u9891\uff1a' + W.esc(nm);
      stage.appendChild(cap);
    }
    media.onerror = function () {
      hint.style.display = 'block';
      hint.innerHTML = '这个文件解不开（编码不被浏览器支持）。<br>mp4 建议用 H.264 + AAC；webm 用 VP8/VP9 + Opus。';
    };
    media.onended = function () { if (loop) { try { media.play(); } catch (e) { } } else step(1); };
    try { media.play(); } catch (e2) { }
    tick();
  }

  function tick() {
    if (timer) clearInterval(timer);
    timer = setInterval(function () {
      if (!media) return;
      var d = media.duration || 0, c = media.currentTime || 0;
      seekBar.style.width = (d ? Math.round(c / d * 100) : 0) + '%';
      timeLbl.innerHTML = W.dur(c) + ' / ' + (d && isFinite(d) ? W.dur(d) : '—') + '　音量 ' + Math.round(vol * 100) + '%' + (cur >= 0 ? ('　正在放：' + W.esc(list[cur] || '')) : '');
    }, 250);
  }

  function toggle() {
    if (!media) { if (list.length) playAt(cur >= 0 ? cur : 0); return; }
    if (media.paused) { try { media.play(); } catch (e) { } } else media.pause();
  }
  function stop() { if (media) { try { media.pause(); media.currentTime = 0; } catch (e) { } } }
  function step(d) {
    if (!list.length) return;
    var n = cur < 0 ? 0 : cur + d;
    if (n < 0) n = list.length - 1;
    if (n >= list.length) n = 0;
    playAt(n);
  }

  seek.onclick = function (e) {
    if (!media) return;
    var r = seek.getBoundingClientRect();
    var p = (W.pt(e).x - r.left) / Math.max(1, r.width);
    try { if (media.duration) media.currentTime = Math.max(0, Math.min(1, p)) * media.duration; } catch (e2) { }
  };

  function pickLocal() {
    var f = W.el('input');
    f.type = 'file';
    f.accept = 'audio/*,video/*';
    f.style.cssText = 'position:absolute;left:-9999px';
    document.body.appendChild(f);
    f.onchange = function () {
      var file = f.files && f.files[0];
      document.body.removeChild(f);
      if (!file) return;
      var ext = file.name.substring(file.name.lastIndexOf('.')).toUpperCase();
      var nm = 'MEDIA' + ext;
      var url = (window.URL && URL.createObjectURL) ? URL.createObjectURL(file) : '';
      if (!url) { W.alert('媒体播放器', '浏览器不支持 URL.createObjectURL，无法播放本地大文件。'); return; }
      W.fs.write(nm, url);
      if (W.idx(list, nm) < 0) list.push(nm);
      saveList();
      cur = W.idx(list, nm);
      W.state.set('mp.cur', nm);
      renderList();
      mount(nm, url);
      W.toast('已加入并开始播放：' + file.name);
    };
    f.click();
  }

  function addFromFs() {
    var files = W.fs.list('C'), names = [], i;
    for (i = 0; i < files.length; i++) if (!files[i].isdir && kindOf(files[i].name)) names.push(files[i].name);
    W.prompt('从 C: 盘添加', '文件名（' + (names.join(' ') || '暂无媒体文件') + '）：', names[0] || '', function (v) {
      v = W.trim(v).toUpperCase();
      if (!v) return;
      if (W.idx(list, v) < 0) list.push(v);
      saveList();
      renderList();
      playAt(W.idx(list, v));
    });
  }

  function probeFormats() {
    var nm = ['a.mp4', 'a.webm', 'a.ogv', 'a.mp3', 'a.wav', 'a.ogg', 'a.m4a'], out = [], i, r;
    for (i = 0; i < nm.length; i++) {
      r = canPlay(nm[i]);
      out.push(nm[i].substring(2) + '：' + (r === 'probably' ? '可以' : (r === 'maybe' ? '可能可以' : '不支持')));
    }
    W.alert('格式支持', out.join('\n'));
  }

  function btn(label, fn, title) {
    var b = W.el('button', 'btn');
    b.innerHTML = label;
    b.title = title || label;
    b.style.cssText = 'margin:0 4px 3px 0;display:inline-block';
    b.onclick = fn;
    bar.appendChild(b);
  }
  bar.style.cssText = 'margin-top:6px;white-space:normal';
  btn('▶ 播放', toggle, '播放 / 暂停（Space）');
  btn('⏸', function () { if (media) media.pause(); }, '暂停');
  btn('⏹', stop, '停止');
  btn('⏮', function () { step(-1); }, '上一个');
  btn('⏭', function () { step(1); }, '下一个');
  btn('音－', function () { vol = Math.max(0, vol - 0.1); if (media) media.volume = vol; W.state.set('mp.vol', vol, true); }, '音量－');
  btn('音＋', function () { vol = Math.min(1, vol + 0.1); if (media) media.volume = vol; W.state.set('mp.vol', vol, true); }, '音量＋');

  renderList();
  tick();
  win.onClose = function () { if (timer) clearInterval(timer); if (media) { try { media.pause(); } catch (e) { } } return true; };
  return win;
};

/* ============================================================ 录音机（61）
   真录音：getUserMedia → AudioContext → 采样 → 波形 → 选区裁剪 → 16bit PCM WAV 导出。
   没有麦克风权限时退化为“生成测试音”，并明确告知原因。 */
W.apps.sndrec = function (opts) {
  var win = W.createWin({
    title: '录音机', app: 'sndrec', w: 520, h: 255, mem: 48,
    x: opts && opts.x, y: opts && opts.y,
    menu: [
      {
        label: '文件(F)', items: [
          { label: '导出 WAV…', fn: function () { exportWav(); } },
          { label: '保存到 C: 盘', fn: function () { saveToFs(); } },
          '-',
          { label: '关闭', fn: function () { win.close(); } }
        ]
      },
      {
        label: '编辑(E)', items: [
          { label: '全选', fn: function () { sel = { a: 0, b: samples.length }; draw(); } },
          { label: '删除选区', fn: function () { trim('del'); } },
          { label: '只保留选区', fn: function () { trim('keep'); } },
          '-',
          { label: '撤销上一次编辑', fn: function () { undo(); } }
        ]
      },
      {
        label: '录音(R)', items: [
          { label: '开始录音', id: 'sr.rec', fn: function () { startRec(); } },
          { label: '停止', id: 'sr.stop', fn: function () { stopRec(); } },
          { label: '播放', id: 'sr.play', fn: function () { play(); } },
          '-',
          { label: '生成测试音（无麦克风时）', fn: function () { demo(); } }
        ]
      },
      { label: '帮助(H)', items: [{ label: '帮助主题', key: 'F1', fn: function () { W.launch('help', { topic: 'sndrec' }); } }] }
    ]
  });

  var rec = false, playing = false, locked = false;
  win.menuState = function () {
    return {
      'sr.rec': { dis: rec }, 'sr.stop': { dis: !rec },
      'sr.play': { dis: rec || !samples.length }
    };
  };

  var box = W.el('div');
  box.style.padding = '6px';
  win.body.appendChild(box);
  var info = W.el('div');
  info.style.cssText = 'font-size:11px;color:#404040;margin-bottom:4px';
  box.appendChild(info);

  var CW = 480, CH = 110;
  var cvs = null, ctx = null, wave = W.el('div');
  wave.style.cssText = 'position:relative;background:#008080;border:2px solid;border-color:#808080 #dfdfdf #dfdfdf #808080;height:' + (CH + 2) + 'px';
  box.appendChild(wave);
  if (!W.noCanvas) {
    cvs = document.createElement('canvas');
    cvs.width = CW; cvs.height = CH;
    cvs.style.cssText = 'display:block;width:100%;height:' + CH + 'px';
    wave.appendChild(cvs);
    try { ctx = cvs.getContext('2d'); } catch (e) { ctx = null; }
  }
  if (!ctx) {
    /* 没有 canvas（IE8-）：用行内 DIV 画粗波形 */
    wave.innerHTML = '';
    var bars = W.el('div');
    bars.style.cssText = 'position:absolute;left:0;top:0;right:0;bottom:0';
    wave.appendChild(bars);
    cvs = null;
  }

  var barsEl = null;
  if (!ctx) barsEl = wave.firstChild;
  var selLine = W.el('div');
  selLine.style.cssText = 'position:absolute;top:0;bottom:0;background:rgba(255,255,255,0.35);display:none';
  wave.appendChild(selLine);

  var samples = [];      /* 已录的 Float32 分块会被拼成一根 */
  var cur = new Float32Array(0);
  var sel = { a: -1, b: -1 };
  var undoBuf = null;
  var audio = null, micStream = null, proc = null, srcNode = null;
  var RATE = 44100;

  function setInfo(t, warn) {
    info.innerHTML = t;
    info.style.color = warn ? '#a00000' : '#404040';
  }

  function total() { return cur.length; }
  function durSec() { return cur.length / RATE; }

  function draw() {
    var n = cur.length, i, px, mn, mx, v, w = CW, h = CH, mid = h / 2;
    if (ctx) {
      ctx.fillStyle = '#008080';
      ctx.fillRect(0, 0, w, h);
      ctx.strokeStyle = '#00c0c0';
      ctx.beginPath(); ctx.moveTo(0, mid); ctx.lineTo(w, mid); ctx.stroke();
      var want = Math.min(w, n);
      for (px = 0; px < want; px++) {
        var from = Math.floor(px * n / want), to = Math.max(from + 1, Math.floor((px + 1) * n / want));
        mn = 1; mx = -1;
        for (i = from; i < to && i < n; i++) { v = cur[i]; if (v < mn) mn = v; if (v > mx) mx = v; }
        if (mn > mx) { mn = 0; mx = 0; }
        ctx.strokeStyle = '#e0ffff';
        ctx.beginPath();
        ctx.moveTo(px + 0.5, mid - mx * (mid - 2));
        ctx.lineTo(px + 0.5, mid - mn * (mid - 2) + 1);
        ctx.stroke();
      }
      /* 选区 */
      if (sel.a >= 0 && sel.b > sel.a && n) {
        var x1 = sel.a / n * w, x2 = sel.b / n * w;
        ctx.fillStyle = 'rgba(255,255,255,0.28)';
        ctx.fillRect(x1, 0, Math.max(1, x2 - x1), h);
        ctx.strokeStyle = '#ffff00';
        ctx.beginPath(); ctx.moveTo(x1, 0); ctx.lineTo(x1, h); ctx.stroke();
        ctx.beginPath(); ctx.moveTo(x2, 0); ctx.lineTo(x2, h); ctx.stroke();
      }
    } else if (barsEl) {
      var cols = 60, html = '', c, from2, to2, peak, lvl;
      for (c = 0; c < cols; c++) {
        from2 = Math.floor(c * n / cols); to2 = Math.floor((c + 1) * n / cols);
        peak = 0;
        for (i = from2; i < to2; i++) if (Math.abs(cur[i]) > peak) peak = Math.abs(cur[i]);
        lvl = Math.round(peak * 100);
        html += '<div style="position:absolute;left:' + (c * 100 / cols) + '%;top:0;width:1%;height:100%;background:#e0ffff;opacity:' + (0.15 + lvl / 130) + '"></div>';
      }
      barsEl.innerHTML = html;
    }
    if (sel.a >= 0 && sel.b > sel.a && n && ctx === null && selLine) {
      selLine.style.display = 'block';
      selLine.style.left = (sel.a / n * 100) + '%';
      selLine.style.width = ((sel.b - sel.a) / n * 100) + '%';
    } else if (selLine) selLine.style.display = 'none';

    setInfo('采样率 ' + RATE + ' Hz · 单声道 · 时长 ' + W.dur(durSec()) + ' · 样本 ' + n +
      (sel.a >= 0 && sel.b > sel.a ? ('　选区 ' + W.dur(sel.a / RATE) + '–' + W.dur(sel.b / RATE)) : '') +
      (rec ? '　<b style="color:#a00000">● 正在录音…</b>' : ''));
  }

  /* ---- 选区：在波形上拖 ---- */
  function waveX(e) {
    var r = wave.getBoundingClientRect();
    var p = (W.pt(e).x - r.left) / Math.max(1, r.width);
    return Math.max(0, Math.min(1, p)) * cur.length;
  }
  var dragging = false;
  wave.onmousedown = function (e) {
    if (!cur.length) return;
    dragging = true;
    sel.a = Math.round(waveX(e));
    sel.b = sel.a;
    draw();
    W.stop(e);
  };
  wave.onmousemove = function (e) {
    if (!dragging) return;
    var x = Math.round(waveX(e));
    if (x < sel.a) { sel.b = sel.a; sel.a = x; } else sel.b = x;
    draw();
  };
  document.addEventListener ? document.addEventListener('mouseup', function () { dragging = false; }, false)
    : document.attachEvent('onmouseup', function () { dragging = false; });

  /* ---- 录音 ---- */
  function startRec() {
    if (rec) return;
    var AC = window.AudioContext || window.webkitAudioContext;
    if (!navigator.mediaDevices || !navigator.mediaDevices.getUserMedia || !AC) {
      setInfo('这个浏览器不支持麦克风采集（需要 getUserMedia + Web Audio）。可以先用「生成测试音」验证波形与导出。', true);
      return;
    }
    setInfo('正在请求麦克风权限…');
    navigator.mediaDevices.getUserMedia({ audio: true }).then(function (stream) {
      micStream = stream;
      audio = new AC();
      RATE = audio.sampleRate || 44100;
      srcNode = audio.createMediaStreamSource(stream);
      proc = audio.createScriptProcessor(4096, 1, 1);
      cur = new Float32Array(0);
      sel = { a: -1, b: -1 };
      proc.onaudioprocess = function (ev) {
        if (!rec) return;
        var d = ev.inputBuffer.getChannelData(0), i, out = new Float32Array(d.length);
        for (i = 0; i < d.length; i++) out[i] = d[i];
        var merged = new Float32Array(cur.length + out.length), k;
        for (k = 0; k < cur.length; k++) merged[k] = cur[k];
        for (k = 0; k < out.length; k++) merged[cur.length + k] = out[k];
        cur = merged;
        if (cur.length > RATE * 300) { stopRec(); W.alert('录音机', '单段最长 5 分钟，已自动停止。'); }
      };
      srcNode.connect(proc);
      proc.connect(audio.destination);
      rec = true;
      setInfo('● 开始录音…（点「停止」结束）', true);
      draw();
      tickDraw();
    })['catch'](function (err) {
      setInfo('麦克风不可用：' + (err && err.message ? err.message : '权限被拒绝') +
        '。可以直接用「生成测试音」，或者用「文件 → 导出 WAV」导出已有内容。', true);
    });
  }

  var drawTimer = null;
  function tickDraw() {
    if (drawTimer) clearInterval(drawTimer);
    drawTimer = setInterval(function () {
      if (!rec && !playing) { clearInterval(drawTimer); drawTimer = null; }
      draw();
    }, 120);
  }

  function stopRec() {
    rec = false;
    try { if (proc) { proc.disconnect(); proc.onaudioprocess = null; } } catch (e) { }
    try { if (srcNode) srcNode.disconnect(); } catch (e2) { }
    try { if (micStream && micStream.getTracks) { var t = micStream.getTracks(); for (var i = 0; i < t.length; i++) t[i].stop(); } } catch (e3) { }
    proc = null; srcNode = null; micStream = null;
    draw();
  }

  /* ---- 播放 ---- */
  function play() {
    if (!cur.length) return;
    var AC = window.AudioContext || window.webkitAudioContext;
    if (!AC) { setInfo('浏览器不支持 Web Audio 播放，可直接导出 WAV 后用媒体播放器。', true); return; }
    if (!audio) audio = new AC();
    if (audio.state === 'suspended' && audio.resume) audio.resume();
    var a = sel.a >= 0 && sel.b > sel.a ? sel.a : 0;
    var b = sel.a >= 0 && sel.b > sel.a ? sel.b : cur.length;
    var buf = audio.createBuffer(1, Math.max(1, b - a), RATE), ch = buf.getChannelData(0), i;
    for (i = a; i < b; i++) ch[i - a] = cur[i];
    var src = audio.createBufferSource();
    src.buffer = buf;
    src.connect(audio.destination);
    playing = true;
    setInfo('播放中… ' + W.dur((b - a) / RATE));
    tickDraw();
    src.onended = function () { playing = false; draw(); };
    src.start(0);
  }

  /* ---- 编辑 ---- */
  function trim(mode) {
    if (!cur.length) return;
    if (sel.a < 0 || sel.b <= sel.a) { W.alert('录音机', '先在波形上拖出一段（或用编辑 → 全选）。'); return; }
    undoBuf = cur.slice(0);
    var a = sel.a, b = sel.b, i, out;
    if (mode === 'del') {
      out = new Float32Array(cur.length - (b - a));
      for (i = 0; i < a; i++) out[i] = cur[i];
      for (i = b; i < cur.length; i++) out[i - (b - a)] = cur[i];
    } else {
      out = new Float32Array(b - a);
      for (i = a; i < b; i++) out[i - a] = cur[i];
    }
    cur = out;
    sel = { a: -1, b: -1 };
    draw();
    W.toast(mode === 'del' ? '已删除选区' : '已保留选区');
  }

  function undo() {
    if (!undoBuf) { W.toast('没有可撤销的编辑'); return; }
    cur = undoBuf; undoBuf = null; sel = { a: -1, b: -1 }; draw();
  }

  /* ---- 测试音（没有麦克风时也能验证全链路） ---- */
  function demo() {
    undoBuf = cur.slice(0);
    var n = RATE * 2, i, t, v;
    cur = new Float32Array(n);
    for (i = 0; i < n; i++) {
      t = i / RATE;
      v = Math.sin(2 * Math.PI * 440 * t) * 0.3 * Math.exp(-1.2 * (t % 0.5));
      if (t > 1) v = v * 0.5 + Math.sin(2 * Math.PI * 660 * t) * 0.2;
      cur[i] = v;
    }
    sel = { a: -1, b: -1 };
    draw();
    W.toast('已生成 2 秒测试音（440Hz 衰减 + 660Hz）');
  }

  /* ---- WAV 导出（16bit PCM 单声道） ---- */
  function wavBlob() {
    var n = cur.length, i, v, buf = new ArrayBuffer(44 + n * 2), dv = new DataView(buf);
    function ws(off, s) { for (var k = 0; k < s.length; k++) dv.setUint8(off + k, s.charCodeAt(k)); }
    ws(0, 'RIFF'); dv.setUint32(4, 36 + n * 2, true); ws(8, 'WAVE');
    ws(12, 'fmt '); dv.setUint32(16, 16, true); dv.setUint16(20, 1, true); dv.setUint16(22, 1, true);
    dv.setUint32(24, RATE, true); dv.setUint32(28, RATE * 2, true); dv.setUint16(32, 2, true); dv.setUint16(34, 16, true);
    ws(36, 'data'); dv.setUint32(40, n * 2, true);
    for (i = 0; i < n; i++) {
      v = cur[i];
      v = v < -1 ? -1 : (v > 1 ? 1 : v);
      dv.setInt16(44 + i * 2, v < 0 ? v * 0x8000 : v * 0x7fff, true);
    }
    if (!window.Blob || !window.DataView) return null;
    return new Blob([buf], { type: 'audio/wav' });
  }

  function toBase64(blob, cb) {
    var fr = new FileReader();
    fr.onload = function () { cb(String(fr.result)); };
    fr.readAsDataURL(blob);
  }

  function exportWav() {
    if (!cur.length) { W.alert('录音机', '还没有录音。'); return; }
    var b = wavBlob();
    if (!b) { W.alert('录音机', '浏览器不支持 Blob/DataView，无法导出 WAV。'); return; }
    toBase64(b, function (url) { W.dl('REC.WAV', b, url); W.toast('已导出 REC.WAV（' + W.bytes(b.size) + '）'); });
  }

  function saveToFs() {
    if (!cur.length) { W.alert('录音机', '还没有录音。'); return; }
    var b = wavBlob();
    if (!b) { W.alert('录音机', '无法生成 WAV。'); return; }
    toBase64(b, function (url) {
      W.fs.write('REC.WAV', url);
      W.toast('已存到 C:\\REC.WAV，媒体播放器可以直接播');
    });
  }

  win.data = {
    state: function () {
      return {
        samples: cur.length, rate: RATE, sec: +durSec().toFixed(2),
        sel: [sel.a, sel.b], recording: rec, bytes: cur.length ? cur.length * 2 + 44 : 0
      };
    },
    demo: demo, trim: function () { sel = { a: 0, b: Math.floor(cur.length / 2) }; trim('keep'); },
    select: function (a, b) { sel = { a: a, b: b }; draw(); },
    wavBytes: function () { var b = wavBlob(); return b ? b.size : 0; },
    draw: draw
  };

  draw();
  setInfo('点「录音」开始。麦克风权限被拒时可以用「生成测试音」，波形、选区裁剪、WAV 导出全部可用。');
  win.onClose = function () { stopRec(); if (drawTimer) clearInterval(drawTimer); try { if (audio && audio.close) audio.close(); } catch (e) { } return true; };
  return win;
};

/* ============================================================ 宏记录器（62）
   在原来的「记 key/click + 回放」之上补齐：
   - 步骤可编辑（上移/下移/改/删/插）
   - if / else / endif 条件块，条件支持 win: file: app: var: not:
   - 变量表（set），可在条件里比较
   - 步骤与变量登记进 W.state，关窗不丢 */
W.apps.macrorec = function (opts) {
  var steps = W.state.get('macro.steps', W.load('macro.steps', []));
  var vars = W.state.get('macro.vars', {});
  var win = W.createWin({
    title: '宏记录器', app: 'macrorec', w: 560, h: 400, mem: 64,
    x: opts && opts.x, y: opts && opts.y,
    menu: [
      {
        label: '文件(F)', items: [
          { label: '保存宏…', fn: function () { saveMacro(); } },
          { label: '载入宏…', fn: function () { loadMacro(); } },
          '-',
          { label: '清空', fn: function () { if (W.confirm('宏记录器', '清空所有步骤？')) { steps = []; persist(); render(); } } }
        ]
      },
      {
        label: '编辑(E)', items: [
          { label: '添加步骤…', fn: function () { addStep(); } },
          { label: '添加条件块（if/else/endif）', fn: function () { addIf(); } },
          { label: '变量表…', fn: function () { editVars(); } }
        ]
      },
      {
        label: '运行(R)', items: [
          { label: '开始录制', id: 'mr.rec', fn: function () { startRec(); } },
          { label: '停止录制', id: 'mr.stoprec', fn: function () { stopRec(); } },
          { label: '运行宏', id: 'mr.run', fn: function () { runAll(); } },
          { label: '单步执行', fn: function () { runOne(); } },
          { label: '停止运行', fn: function () { stopped = true; } }
        ]
      },
      { label: '帮助(H)', items: [{ label: '帮助主题', key: 'F1', fn: function () { W.launch('help', { topic: 'macro' }); } }] }
    ]
  });

  var rec = false, running = false, stopped = false, at = -1, recOff = 0;
  win.menuState = function () {
    return { 'mr.rec': { dis: rec }, 'mr.stoprec': { dis: !rec }, 'mr.run': { dis: rec || !steps.length } };
  };

  var box = W.el('div');
  box.style.padding = '6px';
  win.body.appendChild(box);
  var toolbar = W.el('div');
  toolbar.style.marginBottom = '4px';
  box.appendChild(toolbar);
  var listBox = W.el('div', 'sunken');
  listBox.style.cssText = 'background:#fff;height:200px;overflow:auto';
  box.appendChild(listBox);
  var log = W.el('div');
  log.style.cssText = 'font-size:11px;color:#404040;margin-top:4px;height:40px;overflow:auto';
  box.appendChild(log);

  function say(t) { log.innerHTML = t + '<br>' + log.innerHTML.substring(0, 400); }

  function persist() {
    W.state.set('macro.steps', steps, true);
    W.state.set('macro.vars', vars, true);
    W.save('macro.steps', steps);
  }

  function desc(s) {
    switch (s.t) {
      case 'click': return '点击 (' + s.x + ', ' + s.y + ')';
      case 'key': return '按键 ' + s.k + (s.label ? '（' + s.label + '）' : '');
      case 'text': return '输入文字 "' + s.v + '"';
      case 'wait': return '等待 ' + s.ms + ' ms';
      case 'set': return '变量 ' + s.n + ' = ' + s.v;
      case 'if': return '如果 ' + s.cond;
      case 'else': return '否则';
      case 'endif': return '结束如果';
      case 'run': return '启动程序 ' + s.app;
      case 'note': return '注释 ' + s.v;
      default: return s.t;
    }
  }

  function render() {
    var h = '<table class="tlist" width="100%" cellspacing="0" cellpadding="0">', i;
    for (i = 0; i < steps.length; i++) {
      var s = steps[i], ind = 0, j;
      for (j = 0; j < i; j++) {
        if (steps[j].t === 'if') ind++;
        if (steps[j].t === 'endif') ind--;
      }
      if (s.t === 'else' || s.t === 'endif') ind = Math.max(0, ind - (s.t === 'endif' ? 1 : 0));
      var pad = '';
      for (j = 0; j < ind; j++) pad += '&nbsp;&nbsp;&nbsp;';
      h += '<tr data-i="' + i + '"' + (i === at ? ' style="background:#000080;color:#fff"' : '') + '>' +
        '<td style="width:34px;text-align:right">' + (i + 1) + '.</td>' +
        '<td>' + pad + W.esc(desc(s)) + '</td>' +
        '<td style="width:150px;text-align:right;white-space:nowrap">' +
        '<span class="lnk" data-a="up">↑</span> <span class="lnk" data-a="down">↓</span> ' +
        '<span class="lnk" data-a="edit">改</span> <span class="lnk" data-a="del">删</span> ' +
        '<span class="lnk" data-a="run">▶</span></td></tr>';
    }
    if (!steps.length) h += '<tr><td style="padding:6px;color:#606060">还没有步骤。点「开始录制」记下鼠标键盘，或「添加步骤」手工搭。</td></tr>';
    h += '</table>';
    listBox.innerHTML = h;
    var spans = listBox.getElementsByTagName('span'), k;
    for (k = 0; k < spans.length; k++) {
      (function (sp) {
        if (sp.className !== 'lnk') return;
        sp.style.cssText = 'cursor:pointer;text-decoration:underline;color:inherit';
        sp.onclick = function (e) {
          var tr = sp.parentNode.parentNode;
          var i = parseInt(tr.getAttribute('data-i'), 10), a = sp.getAttribute('data-a');
          if (a === 'up' && i > 0) { var t = steps[i - 1]; steps[i - 1] = steps[i]; steps[i] = t; }
          else if (a === 'down' && i < steps.length - 1) { var t2 = steps[i + 1]; steps[i + 1] = steps[i]; steps[i] = t2; }
          else if (a === 'del') { steps.splice(i, 1); }
          else if (a === 'edit') { editStep(i); W.stop(e); return; }
          else if (a === 'run') { at = i; runFrom(i, true); W.stop(e); return; }
          persist(); render();
          W.stop(e);
        };
      })(spans[k]);
    }
    renderToolbar();
  }

  function btn(label, fn, dis) {
    var b = W.el('button', 'btn');
    b.innerHTML = label;
    b.style.marginRight = '4px';
    if (dis) b.disabled = true;
    b.onclick = fn;
    toolbar.appendChild(b);
    return b;
  }
  function renderToolbar() {
    toolbar.innerHTML = '';
    btn(rec ? '■ 停止录制' : '● 开始录制', function () { rec ? stopRec() : startRec(); });
    btn('▶ 运行', function () { runAll(); }, !steps.length);
    btn('＋ 步骤', function () { addStep(); });
    btn('＋ 条件块', function () { addIf(); });
    btn('变量表', function () { editVars(); });
    btn('保存', function () { saveMacro(); });
    btn('载入', function () { loadMacro(); });
  }

  /* ---------- 录制 ---------- */
  function startRec() {
    if (rec) return;
    rec = true; recOff = Date.now();
    say('开始录制（本窗口内的点击不会被记录）');
    renderToolbar();
    document.addEventListener('mousedown', onDocDown, true);
    document.addEventListener('keydown', onDocKey, true);
  }
  function stopRec() {
    if (!rec) return;
    rec = false;
    document.removeEventListener('mousedown', onDocDown, true);
    document.removeEventListener('keydown', onDocKey, true);
    persist(); render();
    say('录制结束，共 ' + steps.length + ' 步');
  }
  function onDocDown(e) {
    if (!rec) return;
    var t = e.target;
    while (t && t !== document) {
      if (t === win.el) return;                     /* 不记自己在宏窗口里的操作 */
      t = t.parentNode;
    }
    var p = W.pt(e);
    var last = steps[steps.length - 1];
    steps.push({ t: 'click', x: Math.round(p.x), y: Math.round(p.y) });
    if (W.fs && W.fs.__lastClick) steps[steps.length - 1].note = W.fs.__lastClick;
    at = steps.length - 1;
    persist(); render();
  }
  function onDocKey(e) {
    if (!rec) return;
    var k = e.keyCode;
    if (k === 27 || k === 123) return;
    var last = steps[steps.length - 1];
    var nm = {};
    nm[13] = 'Enter'; nm[9] = 'Tab'; nm[27] = 'Esc'; nm[32] = 'Space'; nm[8] = 'Backspace'; nm[46] = 'Del';
    var lbl = nm[k] || (e.key && e.key.length === 1 ? e.key : '');
    if (last && last.t === 'key' && last.k === k && !lbl) return;
    steps.push({ t: 'key', k: k, label: String(lbl) });
    at = steps.length - 1;
    persist(); render();
  }

  /* ---------- 编辑 ---------- */
  function addStep() {
    var s = { t: 'wait', ms: 300 };
    steps.push(s);
    at = steps.length - 1;
    persist(); render();
    editStep(at);
  }
  function addIf() {
    steps.push({ t: 'if', cond: 'win:' });
    at = steps.length - 1;
    persist(); render();
    editStep(at);
  }

  function editStep(i) {
    var s = steps[i];
    if (!s) return;
    var html = '', fields = [];
    function field(id, label, val, hint) {
      fields.push(id);
      return '<tr><td style="width:90px">' + label + '</td><td><input class="txt" id="' + id + '" value="' + W.esc(String(val == null ? '' : val)) + '" style="width:100%">' +
        (hint ? '<div style="color:#606060;font-size:11px">' + hint + '</div>' : '') + '</td></tr>';
    }
    if (s.t === 'click') {
      html = field('e_x', 'X', s.x) + field('e_y', 'Y', s.y);
    } else if (s.t === 'key') {
      html = field('e_k', '键码', s.k) + field('e_lbl', '标签', s.label || '');
    } else if (s.t === 'text') {
      html = field('e_v', '文字', s.v);
    } else if (s.t === 'wait') {
      html = field('e_ms', '毫秒', s.ms);
    } else if (s.t === 'set') {
      html = field('e_n', '变量名', s.n) + field('e_v', '值', s.v);
    } else if (s.t === 'if') {
      html = field('e_c', '条件', s.cond, '写法：win:标题片段 / file:文件名 / app:程序名 / var:名字=值；前面加 not: 取反');
    } else if (s.t === 'run') {
      html = field('e_a', '程序名', s.app, '例如 notepad、terminal、mplayer');
    } else if (s.t === 'note') {
      html = field('e_v', '注释', s.v);
    } else {
      html = '<div style="font-size:12px">这类步骤没有可改的参数。</div>';
    }
    W.dialog({
      title: '第 ' + (i + 1) + ' 步 · ' + s.t, w: 340, h: 190,
      html: '<table cellpadding="3" style="width:100%;font-size:12px">' + html + '</table>',
      buttons: [
        {
          label: '确定', pri: true, fn: function () {
            function val(id, d) { var el = W.$(id); return el ? el.value : d; }
            if (s.t === 'click') { s.x = parseInt(val('e_x', s.x), 10) || 0; s.y = parseInt(val('e_y', s.y), 10) || 0; }
            else if (s.t === 'key') { s.k = parseInt(val('e_k', s.k), 10) || 0; s.label = val('e_lbl', ''); }
            else if (s.t === 'wait') { s.ms = Math.max(0, parseInt(val('e_ms', s.ms), 10) || 0); }
            else if (s.t === 'set') { s.n = W.trim(val('e_n', '')); s.v = val('e_v', ''); }
            else if (s.t === 'if') { s.cond = W.trim(val('e_c', '')); }
            else if (s.t === 'run') { s.app = W.trim(val('e_a', '')); }
            else if (s.t === 'text' || s.t === 'note') { s.v = val('e_v', ''); }
            persist(); render();
          }
        },
        { label: '删除', fn: function () { steps.splice(i, 1); persist(); render(); } },
        { label: '取消' }
      ]
    });
  }

  function editVars() {
    var keys = [], k, html = '', i;
    for (k in vars) if (vars.hasOwnProperty(k)) keys.push(k);
    for (i = 0; i < keys.length; i++) {
      html += '<tr><td><input class="txt" id="v_n' + i + '" value="' + W.esc(keys[i]) + '" style="width:90px"></td>' +
        '<td><input class="txt" id="v_v' + i + '" value="' + W.esc(String(vars[keys[i]])) + '" style="width:100px"></td></tr>';
    }
    html += '<tr><td><input class="txt" id="v_nn" placeholder="新变量" style="width:90px"></td>' +
      '<td><input class="txt" id="v_nv" style="width:100px"></td></tr>';
    W.dialog({
      title: '变量表', w: 300, h: 220,
      html: '<div style="font-size:12px;margin-bottom:4px">宏里的条件可以写 var:名字=值</div><table cellpadding="2">' + html + '</table>',
      buttons: [{
        label: '确定', pri: true, fn: function () {
          vars = {};
          var j, n, v;
          for (j = 0; j < keys.length; j++) {
            n = W.$(('v_n' + j)) ? W.$(('v_n' + j)).value : '';
            v = W.$(('v_v' + j)) ? W.$(('v_v' + j)).value : '';
            if (W.trim(n)) vars[W.trim(n)] = v;
          }
          n = W.$('v_nn') ? W.$('v_nn').value : '';
          v = W.$('v_nv') ? W.$('v_nv').value : '';
          if (W.trim(n)) vars[W.trim(n)] = v;
          persist();
        }
      }, { label: '取消' }]
    });
  }

  /* ---------- 条件求值 ---------- */
  function evalCond(c) {
    c = W.trim(c || '');
    if (!c) return true;
    var neg = false;
    if (c.indexOf('not:') === 0) { neg = true; c = c.substring(4); }
    var r = false, i, p;
    if (c.indexOf('win:') === 0) {
      p = c.substring(4).toUpperCase();
      for (i = 0; i < W.wins.length; i++) if (!W.wins[i].closed && String(W.wins[i].title).toUpperCase().indexOf(p) >= 0) { r = true; break; }
    } else if (c.indexOf('file:') === 0) {
      r = !!W.fs.read(W.trim(c.substring(5)));
    } else if (c.indexOf('app:') === 0) {
      p = W.trim(c.substring(4)).toLowerCase();
      for (i = 0; i < W.wins.length; i++) if (!W.wins[i].closed && W.wins[i].app === p) { r = true; break; }
    } else if (c.indexOf('var:') === 0) {
      var kv = c.substring(4).split('=');
      var nm = W.trim(kv[0]), want = kv.length > 1 ? W.trim(kv.slice(1).join('=')) : '';
      var have = vars.hasOwnProperty(nm) ? String(vars[nm]) : '';
      r = (want === '') ? !!have : (have === want);
    } else if (c === 'always' || c === '1') {
      r = true;
    } else if (c === 'never' || c === '0') {
      r = false;
    } else {
      say('未知条件：' + c);
      r = false;
    }
    return neg ? !r : r;
  }

  /* ---------- 执行 ---------- */
  function execOne(s) {
    switch (s.t) {
      case 'click':
        try {
          var el = document.elementFromPoint(s.x, s.y);
          if (el) {
            if (el.click) el.click();
            var ev = document.createEvent ? document.createEvent('MouseEvents') : null;
            if (ev) {
              ev.initMouseEvent('mousedown', true, true, window, 1, s.x, s.y, s.x, s.y, false, false, false, false, 0, null);
              el.dispatchEvent(ev);
            }
          }
        } catch (e) { say('点击失败：' + e.message); }
        break;
      case 'key':
        try {
          var ae = document.activeElement || document.body;
          var kd = document.createEvent('KeyboardEvent');
          try { kd.initKeyboardEvent('keydown', true, true, window, s.k, 0, '', false, '', ''); }
          catch (e2) { kd.initEvent('keydown', true, true); kd.keyCode = s.k; }
          ae.dispatchEvent(kd);
        } catch (e3) { say('按键失败：' + e3.message); }
        break;
      case 'text':
        try {
          var a2 = document.activeElement;
          if (a2 && (a2.tagName === 'INPUT' || a2.tagName === 'TEXTAREA')) a2.value = s.v;
        } catch (e4) { }
        break;
      case 'set':
        vars[s.n] = s.v;
        persist();
        break;
      case 'run':
        if (W.apps[s.app]) { try { W.launch(s.app); } catch (e5) { say('启动失败 ' + s.app); } }
        else say('没有程序：' + s.app);
        break;
    }
  }

  /* 从 i 开始的解释器：if 假就跳到 else/endif；遇到 else 跳到 endif */
  function runFrom(start, single) {
    if (running) { W.toast('宏正在运行'); return; }
    running = true; stopped = false;
    var i = start || 0;
    function next() {
      if (stopped) { running = false; say('已停止'); render(); return; }
      var guard = 0;
      while (i < steps.length) {
        var s = steps[i];
        at = i; render();
        if (s.t === 'if') {
          if (!evalCond(s.cond)) {
            var depth = 1, j = i + 1, hitElse = -1;
            while (j < steps.length && depth > 0) {
              if (steps[j].t === 'if') depth++;
              else if (steps[j].t === 'endif') depth--;
              else if (steps[j].t === 'else' && depth === 1 && hitElse < 0) hitElse = j;
              j++;
            }
            /* 条件为假：跳到 else 后面执行 else 分支，没有 else 就跳到 endif 之后 */
            i = (hitElse >= 0) ? (hitElse + 1) : j;
            continue;
          }
        } else if (s.t === 'else') {
          var d2 = 1, k = i + 1;
          while (k < steps.length && d2 > 0) {
            if (steps[k].t === 'if') d2++;
            else if (steps[k].t === 'endif') d2--;
            k++;
          }
          i = k;
          continue;
        } else if (s.t === 'endif') {
          /* 什么都不做 */
        } else if (s.t === 'wait') {
          i++;
          setTimeout(next, Math.max(10, s.ms));
          return;
        } else {
          execOne(s);
        }
        i++;
        if (single) break;
        if (++guard > 500) break;
      }
      running = false;
      at = -1;
      say('宏执行完毕');
      render();
    }
    next();
  }
  function runAll() { if (!steps.length) { W.alert('宏记录器', '没有步骤。'); return; } runFrom(0, false); }
  function runOne() { runFrom(at >= 0 ? at : 0, true); }

  /* ---------- 存取 ---------- */
  function saveMacro() {
    var txt = W.json.stringify({ v: 2, vars: vars, steps: steps });
    W.fs.write('MACRO.MAC', txt);
    W.alert('宏记录器', '已保存 C:\\MACRO.MAC（' + steps.length + ' 步）');
  }
  function loadMacro() {
    var rec = W.fs.read('MACRO.MAC');
    if (!rec || !rec.text) { W.alert('宏记录器', 'C: 盘没有 MACRO.MAC。'); return; }
    var o;
    try { o = JSON.parse(rec.text); } catch (e) { W.alert('宏记录器', '文件不是合法的宏。'); return; }
    steps = o.steps || [];
    vars = o.vars || {};
    at = -1;
    persist(); render();
    say('已载入 ' + steps.length + ' 步');
  }

  render();
  win.data = {
    steps: function () { return steps.length; },
    dump: function () { var i, o = []; for (i = 0; i < steps.length; i++) o.push(desc(steps[i])); return o.join('\n'); },
    add: function (s) { steps.push(s); persist(); render(); return steps.length; },
    cond: function (c) { return evalCond(c); },
    vars: function () { return vars; },
    setVar: function (n, v) { vars[n] = v; persist(); },
    run: function () { runAll(); },
    clear: function () { steps = []; persist(); render(); },
    render: function () { render(); }
  };
  win.onClose = function () { if (rec) stopRec(); stopped = true; return true; };
  return win;
};



/* ============================================================ F1 帮助主题 */
W.HELP['res'] = {
  t: '资源与告警',
  h: '<h3>GDI / USER 的等价计量</h3><p>Windows 3.1 里 GDI 堆管画笔、位图、窗口 DC，USER 堆管窗口、菜单、图标。网页里没有句柄，系统监视器换成能真实测量的对象：</p>' +
     '<ul><li><b>GDI</b>：DOM 节点数、canvas 数、img 数（绘制对象）。</li>' +
     '<li><b>USER</b>：窗口数、菜单项数、桌面图标数、调度器周期任务数。</li></ul>' +
     '<p>超过上限的 80% 进度条变黄并提示一次，95% 变红再提示一次。阈值可在「查看 → 资源阈值」里改，改完写进你的用户配置。</p>' +
     '<p>采样走 W.idle 的空闲队列，窗口关掉就自动注销，不会留下野定时器。</p>'
};
W.HELP['sysinfo'] = {
  t: '系统信息',
  h: '<h3>系统信息</h3><p>分四块：版本、浏览器与屏幕、硬件、资源与状态。</p>' +
     '<ul><li>硬件型号来自浏览器能开放的最高精度：<b>UA-CH</b>（Chromium 才有 model/平台版本/架构）、<b>WebGL</b> 的 UNMASKED_RENDERER 拿显卡名、<b>deviceMemory</b> 拿内存档位、<b>hardwareConcurrency</b> 拿核数。</li>' +
     '<li>Firefox/Safari 不提供 UA-CH，对应行显示「（未获取）」，这是隐私限制，不是读取失败。</li>' +
     '<li>「菜单助记符」一节列出所有窗口里 Alt+字母 的重复，并给出可用字母建议。</li>' +
     '<li>「W.state 键」列出所有登记到统一状态表的键、类型、字节数和是否写盘。</li></ul>'
};
W.HELP['mplayer'] = {
  t: '媒体播放器',
  h: '<h3>媒体播放器</h3><p>音频和视频都走浏览器原生解码：<code>audio</code> 和 <code>video</code> 元素。</p>' +
     '<ul><li>「文件 → 打开本机媒体」直接选你电脑上的文件，不经过服务器。</li>' +
     '<li>能不能放取决于浏览器：Chrome/Edge 能解 H.264+AAC 的 mp4、VP8/VP9 的 webm；Firefox 对 H.264 视系统而定。</li>' +
     '<li>编码不支持时会明确提示，不会只给黑屏。</li>' +
     '<li>播放列表、音量、循环开关都记在 W.state 里，下次打开还在。</li>' +
     '<li>录音机存的 <code>C:\\REC.WAV</code> 可以直接在这里播。</li></ul>'
};
W.HELP['sndrec'] = {
  t: '录音机',
  h: '<h3>录音机</h3><p>真录音：麦克风 → Web Audio 采样 → 波形 → 选区裁剪 → 导出 16 位 PCM WAV。</p>' +
     '<ul><li>第一次录音浏览器会问麦克风权限；拒绝后本窗口会说明原因，并可以改用「生成测试音」验证波形/裁剪/导出。</li>' +
     '<li>在波形上<b>按住拖动</b>选择范围，黄色竖线是选区边界。</li>' +
     '<li>编辑 → 删除选区 / 只保留选区 / 撤销上一次编辑。</li>' +
     '<li>文件 → 导出 WAV 存到本机；文件 → 保存到 C: 盘会写成 <code>REC.WAV</code>，媒体播放器能直接播。</li>' +
     '<li>单段最长 5 分钟，到点自动停止，避免把内存吃满。</li></ul>'
};
W.HELP['macro'] = {
  t: '宏记录器',
  h: '<h3>宏记录器</h3><p>记录鼠标点击和按键，回放时可带条件分支。</p>' +
     '<ul><li>每步都能上移、下移、改、删；双击「改」出参数对话框。</li>' +
     '<li>条件块写法：<code>if</code> / <code>else</code> / <code>endif</code>，条件支持 ' +
     '<code>win:标题片段</code>、<code>file:文件名</code>、<code>app:程序名</code>、<code>var:名字=值</code>，前面加 <code>not:</code> 取反。</li>' +
     '<li><code>set</code> 步骤给变量赋值，「变量表」可以批量改。</li>' +
     '<li>「保存」写到 <code>C:\\MACRO.MAC</code>（JSON），「载入」读回来；步骤本身也自动存在 W.state 里，关窗不丢。</li>' +
     '<li>录制时宏窗口自己的点击不算，避免自己记自己。</li></ul>'
};
(function () {
  var add = ['res', 'sysinfo', 'mplayer', 'sndrec', 'macro'], i;
  W.HELP_KEYS = W.HELP_KEYS || [];
  for (i = 0; i < add.length; i++) if (W.idx(W.HELP_KEYS, add[i]) < 0) W.HELP_KEYS.push(add[i]);
})();

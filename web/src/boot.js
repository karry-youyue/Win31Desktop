/* ==========================================================================
   Win31Web · boot.js
   桌面图标 / 壁纸 / 协议门 / 更新公告 / 启动流程 / 程序启动器
   ========================================================================== */

/* ---------- 启动器 ---------- */
W.launch = function (name, opts) {
  opts = opts || {};
  if (name === 'group') { return W.openGroup(opts.key || opts.title || '主群组'); }
  var fn = W.apps[name];
  if (!fn) { W.alert('程序', '找不到程序：' + name); return null; }
  /* 单实例程序 */
  var single = {
    progman: 1, tasklist: 1, control: 1, help: 1, about: 1, log: 1, trash: 1, clock: 1,
    files: 1, write: 1, paint: 1, sysedit: 1, regedit: 1, printman: 1, fontview: 1,
    sysinfo: 1, winver: 1, mycomp: 1, sysmon: 1, sysconfig: 1, printwiz: 1, volctrl: 1,
    midimap: 1, cdplayer: 1, calendar: 1, cardfile: 1, ie: 1, ime: 1, download: 1,
    gamestats: 1, soundscheme: 1, fontinstall: 1, pluginmgr: 1, macrorec: 1, spy: 1,
    winspy: 1, defrag: 1, scandisk: 1, drwatson: 1, chat: 1, cppproj: 1
  };
  var i;
  if (!opts.multi) {
    for (i = 0; i < W.wins.length; i++) {
      if (W.wins[i].app === name && single[name]) {
        W.wins[i].restore();
        return W.wins[i];
      }
    }
  }
  var w;
  try {
    w = fn(opts);
  } catch (e) {
    var msg = '程序“' + name + '”在当前浏览器里启动失败：' + (e && e.message ? e.message : e) +
      '。\n如果这是 IE6/7/8 或很旧的浏览器，请升级到 IE11 / Edge / Chrome / Firefox / Safari 再试。';
    if (window.console && console.error) console.error(e);
    W.alert('程序错误', msg);
    return null;
  }
  if (w && w.el && W.focusable) { try { W.focusable(w.el); } catch (e2) {} }
  if (w && !opts.silent) W.sessionSave();
  return w;
};

/* ---------- 壁纸 ---------- */
W.applyWallpaper = function () {
  var color = W.get('wall.color', '#008080');
  var pat = W.get('wall.pattern', 'none');
  var el = W.$('desk');
  el.style.background = color;
  if (pat === 'dots') {
    el.style.backgroundImage = 'radial-gradient(#ffffff 1px, transparent 1px)';
    el.style.backgroundSize = '8px 8px';
  } else if (pat === 'lines') {
    el.style.backgroundImage = 'repeating-linear-gradient(45deg, rgba(255,255,255,.08) 0 1px, transparent 1px 6px)';
    el.style.backgroundSize = 'auto';
  } else if (pat === 'grid') {
    el.style.backgroundImage = 'linear-gradient(rgba(255,255,255,.10) 1px, transparent 1px), linear-gradient(90deg, rgba(255,255,255,.10) 1px, transparent 1px)';
    el.style.backgroundSize = '16px 16px';
  } else {
    el.style.backgroundImage = 'none';
  }
};

/* ---------- 桌面图标 ---------- */
W.desktopIcons = [
  { key: 'progman', name: '程序管理器' },
  { key: 'mycomp', name: '我的电脑' },
  { key: 'files', name: '文件管理器' },
  { key: 'notepad', name: '记事本' },
  { key: 'write', name: '写字板' },
  { key: 'paint', name: '画图' },
  { key: 'terminal', name: '终端' },
  { key: 'pshell', name: 'PowerShell' },
  { key: 'cppedit', name: 'C++ 编辑器' },
  { key: 'pyedit', name: 'Python 编辑器' },
  { key: 'calc', name: '计算器' },
  { key: 'mines', name: '扫雷' },
  { key: 'solitaire', name: '纸牌' },
  { key: 'trash', name: '回收站' },
  { key: 'control', name: '控制面板' },
  { key: 'help', name: '帮助' }
];

/* 清单第 1 项：网格对齐与拖动参考线（桌面图标 / 组窗口程序项共用） */
W.snap = {
  on: function () { return W.get('desk.snap', '1') !== '0'; },
  guide: function () { return W.get('desk.guide', '1') !== '0'; },
  set: function (o) {
    if (o && o.on != null) W.set('desk.snap', o.on ? '1' : '0');
    if (o && o.guide != null) W.set('desk.guide', o.guide ? '1' : '0');
  },
  toggle: function () { this.set({ on: !this.on() }); return this.on(); }
};

/* 参考线：两条 1px 蓝色虚线，跟着拖动中的图标走 */
W.snap.guides = function (host) {
  if (!host) return null;
  var g = host.__guides;
  if (g && g.v && g.v.parentNode === host) return g;
  var v = W.el('div'), h = W.el('div');
  var base = 'position:absolute;display:none;pointer-events:none;z-index:9;';
  v.style.cssText = base + 'top:0;bottom:0;width:0;border-left:1px dashed #000080;';
  h.style.cssText = base + 'left:0;right:0;height:0;border-top:1px dashed #000080;';
  host.appendChild(v);
  host.appendChild(h);
  host.__guides = { v: v, h: h };
  return host.__guides;
};
W.snap.showGuide = function (host, x, y) {
  var g = W.snap.guides(host);
  if (!g) return;
  g.v.style.left = x + 'px'; g.v.style.display = 'block';
  g.h.style.top = y + 'px'; g.h.style.display = 'block';
};
W.snap.hideGuide = function (host) {
  var g = host && host.__guides;
  if (!g) return;
  g.v.style.display = 'none';
  g.h.style.display = 'none';
};

W.renderDesktopIcons = function () {
  var box = W.$('icons'), i;
  box.innerHTML = '';
  var pos = W.load('desk.pos2', {});
  var vp0 = W.viewport();
  var step = vp0.w < 640 ? 78 : 74;
  var maxRows = Math.max(3, Math.floor((vp0.h - 40) / step));
  for (i = 0; i < W.desktopIcons.length; i++) {
    (function (ic, idx) {
      var d = W.el('div', 'dicon');
      var col = Math.floor(idx / maxRows), row = idx % maxRows;
      var p = pos[ic.key] || { x: 12 + col * 82, y: 12 + row * step };
      d.style.left = p.x + 'px';
      d.style.top = p.y + 'px';
      d.innerHTML = W.iconHTML(ic.key, 34) + '<div class="lbl">' + W.esc(ic.name) + '</div>';
      box.appendChild(d);

      var lastTap = 0;
      d.onclick = function () {
        var t = new Date().getTime();
        var dbl = parseInt(W.get('dbl', '400'), 10) || 400;
        if (t - lastTap < dbl) {
          W.launch(ic.key);
          d.className = 'dicon';
        } else {
          d.className = 'dicon sel';
        }
        lastTap = t;
      };
      d.ondblclick = function () { W.launch(ic.key); d.className = 'dicon'; };

      W.track(d, {
        start: function () {
          /* 清单第 11 项：拖到程序管理器/组窗口就生成程序项 */
          if (W.dnd) W.dnd.begin({ type: 'prog', app: ic.key, name: ic.name });
          return true;
        },
        move: function (dx, dy) {
          var vp = W.viewport();
          var nx = Math.max(0, Math.min(p.x + dx, vp.w - 76));
          var ny = Math.max(0, Math.min(p.y + dy, vp.h - 70));
          if (W.snap.on()) {
            nx = Math.round(nx / 6) * 6;
            ny = Math.round(ny / 6) * 6;
            if (W.snap.guide()) W.snap.showGuide(box, nx + 38, ny + 26);
          } else {
            nx = Math.round(nx);
            ny = Math.round(ny);
          }
          d.style.left = nx + 'px';
          d.style.top = ny + 'px';
          /* 图标跟手，用图标中心当投放指针（触摸/老浏览器也不依赖 mousemove） */
          if (W.dnd) W.dnd.at(nx + 38, ny + 26);
        },
        end: function () {
          W.snap.hideGuide(box);
          if (W.dnd && W.dnd.finish()) {
            /* 被目标接收：图标回到原位，不落盘 */
            d.style.left = p.x + 'px';
            d.style.top = p.y + 'px';
            return;
          }
          var nx = parseInt(d.style.left, 10), ny = parseInt(d.style.top, 10);
          if (W.snap.on()) { nx = Math.round(nx / 6) * 6; ny = Math.round(ny / 6) * 6; }
          d.style.left = nx + 'px';
          d.style.top = ny + 'px';
          var pp = W.load('desk.pos2', {});
          pp[ic.key] = { x: nx, y: ny };
          W.save('desk.pos2', pp);
        }
      });
    })(W.desktopIcons[i], i);
  }
};

/* ---------- 协议门 ---------- */
W.AGREEMENT_TEXT =
  '<p><b>Windows 3.1 桌面 · 网页版 用户协议</b></p>' +
  '<p>1. 本网站是一个在浏览器中运行的操作系统界面复刻项目，用于学习、演示与怀旧体验，不提供任何商业服务，也不代表 Microsoft 公司或 Windows 产品的官方版本。</p>' +
  '<p>2. 你可以自由使用本站提供的桌面环境，包括程序管理器、记事本、计算器、时钟、扫雷、文件管理器等功能。</p>' +
  '<p>3. 你在本站创建的文档、分组、窗口布局等数据，全部保存在你自己的浏览器本地存储中。清除浏览器数据会一并删除，本站无法帮你找回。</p>' +
  '<p>4. 本站不提供文件上传、网络共享、网络驱动器映射、多人协同编辑等能力，请勿尝试用本站在用户之间传输文件。</p>' +
  '<p>5. 请勿利用本站从事任何违法活动。因使用本站产生的任何直接或间接损失，由使用者自行承担。</p>' +
  '<p>6. 本站可能随时更新功能与界面；更新后旧版本的同意记录会失效，需要重新阅读并同意本协议。</p>';

W.PRIVACY_TEXT =
  '<p><b>隐私政策</b></p>' +
  '<p>1. 我们收集什么：<b>不收集</b>。本站没有后端服务器、没有数据库、没有统计脚本、没有第三方广告或分析代码。</p>' +
  '<p>2. 数据存在哪里：你创建的文档、程序组、窗口位置、桌面图标位置、外观设置，全部存放在你浏览器的 localStorage（IE 下为 userData，兜底为 cookie）中，不会离开你的设备。</p>' +
  '<p>3. Cookie 用途：仅用于记录两件事——你是否已同意本协议（w31_agree），以及你是否已确认当前版本的更新公告（w31_seen）。两者都带版本号，版本变化即失效。</p>' +
  '<p>4. 多人使用：每个浏览器会生成一个随机本机身份（uid），不同身份的数据彼此隔离；同一台设备换浏览器或清除数据，相当于换了另一台电脑。</p>' +
  '<p>5. 第三方：本站不加载任何第三方资源（无 CDN、无字体外链、无埋点），断网也能打开。</p>' +
  '<p>6. 你的权利：控制面板 → 数据管理，可以随时导出全部本地数据，或一键清除全部数据与同意记录。</p>';

W.showAgreement = function (force) {
  if (W.$('__mask')) return;
  var mask = W.el('div', 'mask');
  mask.id = '__mask';
  mask.innerHTML =
    '<div class="dlg">' +
    '<div class="hd">使用前请阅读并同意</div>' +
    '<div class="bd">' +
    '<div style="margin-bottom:6px">欢迎使用 <b>Windows 3.1 桌面 · 网页版</b>（' + W.VERSION + '）。进入桌面前，请阅读并同意以下两份文件：</div>' +
    '<div class="txt" id="__agtxt">' + W.AGREEMENT_TEXT + '<hr>' + W.PRIVACY_TEXT + '</div>' +
    '<div style="margin-top:8px">' +
    '<label><input type="checkbox" id="__ag1"> 我已阅读并同意《用户协议》</label><br>' +
    '<label><input type="checkbox" id="__ag2"> 我已阅读并同意《隐私政策》</label>' +
    '</div>' +
    '<div id="__agerr" style="color:#a00000;height:16px;padding-top:4px"></div>' +
    '</div>' +
    '<div class="ft">' +
    '<button class="btn" id="__agok">同意并进入</button>' +
    '<button class="btn" id="__agcancel">不同意</button>' +
    '</div></div>';
  document.body.appendChild(mask);
  W.fixBoxes();

  W.$('__agok').onclick = function () {
    if (!W.$('__ag1').checked || !W.$('__ag2').checked) {
      W.$('__agerr').innerHTML = '请同时勾选两份文件后再继续。';
      return;
    }
    W.cookie.set('w31_agree', W.AGREEMENT, 365);
    if (mask.parentNode) mask.parentNode.removeChild(mask);
    if (!force) W.afterAgree();
  };
  W.$('__agcancel').onclick = function () {
    W.$('__agerr').innerHTML = '未同意协议，无法进入桌面。你可以关闭本页面。';
  };
  return mask;
};

/* ---------- 更新公告 ---------- */
W.CHANGELOG = {
  '3.1.0.118-web.18': {
    date: '2026-12-20',
    items: [
      '版本号跟原生对齐（3.1.0.118）：原生 Win31Desktop.exe 先升到 3.1.0.118 并重新编译（零警告），网页版这一版也改成同一批号，避免两边版本号各说各话。',
      '系统信息新增「原生版对照」一行：直接告诉你这一版网页对应的 exe 是 3.1.0.118，功能以原生为准。',
      '本批同步发布新版宣传片（10 分钟、1080p）：覆盖网页版从桌面外壳到各大附件的主要功能，随 GitHub Release 一起挂出。',
      '协议升级到 2026-12-20.4：需要重新勾选用户协议与隐私政策，旧同意 cookie 与公告 cookie 同时失效。'
    ]
  },
  '3.1.0.117-web.17': {
    date: '2026-12-20',
    items: [
      '菜单助记符真的能用了（清单第 3 项）：Alt+字母 直接打开对应菜单；下拉打开后按字母跳项——标签里写了 (X) 的就用那个字母，没写的按首字拼音首字母（新建→X、保存→B、帮助→H），鼠标停在项上会显示 Alt+几。',
      '助记符冲突检测（第 3 项）：同一个菜单栏或同一个下拉里两个项撞了字母，会写进事件日志，并在「系统信息 → 菜单助记符」里列出冲突对和建议的可用字母。',
      '下拉菜单全键盘（第 3、10 项）：↑↓ 首尾循环、Home/End 跳首尾、Enter 执行、Esc 关闭、←→ 直接切换到左右相邻的菜单，不用先关再开。',
      '对话框键盘可达（第 10 项）：Tab/Shift+Tab 在输入框和按钮之间循环（不会跑出对话框）、Enter 走默认按钮、Esc 取消；焦点不在控件上时按 Tab 会送进窗口第一个可操作元素。',
      'GDI/USER 资源计量（第 32–33 项）：网页里没有句柄，系统监视器改成量化真实成本——GDI 折算 DOM 节点/canvas/图片，USER 折算窗口/菜单项/桌面图标/周期任务，配 80%/95% 两条参考线，跨阈值时只提示一次，阈值可自己改。',
      '系统信息补硬件型号（第 42 项）：CPU 逻辑核、设备内存档位、UA-CH 的设备型号/平台版本/架构位数、WebGL 拿到的显卡名、屏幕分辨率与色深/DPR、网络类型与带宽、电池电量；浏览器不给的项明确写「（未获取）」而不是留空。',
      '媒体播放器能放视频了（第 60 项）：音频和视频都走浏览器原生解码，可以选本机文件、有进度条/音量/上下曲/自动下一曲/循环；编码不支持时给明确提示，不再黑屏；录音机存的 REC.WAV 直接能播。',
      '录音机改成真录音（第 61 项）：麦克风采集 → 实时波形 → 在波形上拖出选区 → 删除选区/只保留选区/撤销 → 导出 16 位 PCM WAV，也能存到 C: 盘给媒体播放器。没有麦克风权限时可以生成测试音，全链路照样能验证。',
      '宏记录器可编辑、带条件（第 62 项）：每个步骤能上移下移改删、单步执行；支持 if/else/endif 条件块，条件写 win:标题 / file:文件名 / app:程序名 / var:名字=值，前面加 not: 取反；变量表可批量改，宏能存成 C:\\MACRO.MAC。',
      '全局状态收敛（第 64 项）：新增 W.state 统一状态表，播放列表、音量、录音参数、宏步骤、监视器开关都登记在里面，可选写盘；系统信息里能看到每个键的类型、字节数和是否落盘。',
      'F1 帮助新增五个主题：资源与告警、系统信息、媒体播放器、录音机、宏记录器，都挂在帮助索引里。',
      '协议升级到 2026-12-20.3：需要重新勾选用户协议与隐私政策，旧同意 cookie 与公告 cookie 同时失效。'
    ]
  },
  '3.1.0.117-web.16': {
    date: '2026-12-20',
    items: [
      '修「程序管理器里的程序点不开」：以前组窗口里每点一下图标，松手时都会整体重建一遍图标（拖动落位后要写回坐标），于是双击的第二次点击落在新元素上，浏览器不再派发 dblclick，双击就没反应。现在只有真的拖动过才写回并重排，单纯点击不再重建 DOM，双击照常启动程序。',
      '修「程序管理器里没有图标」：组图标不再是清一色的黄方块「组」，每个内建组有自己的图标——主群组=组、附件=写、游戏=牌、系统工具=控、开发工具=C+、通讯=聊、启动=时、系统=删，一眼能分清。',
      '组窗口图标不会再跑到看不见的地方：老数据里拖动测试留下的超界坐标会被夹回窗口可视范围（并在夹回时一次性写回存储），窗口缩小后也会重新收拢；窗口重新变大时再按原坐标铺开。',
      '组窗口打开后如果那个组已经被删除，不再显示一片空白，而是提示「组已经不存在了」，不让空白窗口当成程序管理器坏了。',
      '顺手去掉一次多余的存储写入：以前单击图标也会把整份组数据存一遍，现在只在坐标真的变了才存。',
      '协议升级到 2026-12-20.2：需要重新勾选用户协议与隐私政策，旧同意 cookie 与公告 cookie 同时失效。'
    ]
  },
  '3.1.0.117-web.15': {
    date: '2026-12-20',
    items: [
      '清单第 5 项：任务列表能看到 CPU 了——先量主线程占用（空闲队列任务执行时间 + 掉帧补偿，250ms 一次心跳），再按每个窗口收到的鼠标/键盘动作比例分摊到行；底部一行给出窗口数、总内存、主线程总占用与存储占用，表格每秒自动刷新。',
      '清单第 36 项：注册表编辑器导出改成 Windows 官方 REGEDIT5 文本（纯数字值导成 dword:000001f4，其余带引号字符串），新增「导出所选分支」只导左侧选中的子树；导入支持 [键] 建键、[-键] 删键、@= 默认值、dword: 数值，hex 二进制值跳过并报数量，还能选「替换同名键」。',
      '清单第 57 项：写字板 RTF 子集——导出把 **粗体** 变 {\\b}、_斜体_ 变 {\\i}、`等宽` 变 {\\f1}，标题用更大字号（\\fs40/34/30）；导入会把这些样式还原成 Markdown 标记。打印预览改成真按页分页（每页行数可设，默认 34 行），一页一张纸，可上一页/下一页翻。修了一个把整段样式组误删的正则 bug（{\\* 被当成“零个或多个反斜杠”）。',
      '清单第 58 项：卡片盒可以批量搬了——「另存为 .CRD」导出成 @@CARD 标题 + 正文的可读文本，「打开 .CRD」整体替换、「导入（合并）」追加到现有卡片后面，另可导出全部为 .TXT 与 .HTM。',
      '清单第 74 项：写盘不再“写完就不管”——每次保存立刻回读校验，不一致就回滚并记错误日志；保存前把旧值留成 <键>.__prev 快照，主份损坏时读取自动回退并自愈；任务列表底部可看存储占用。',
      'F1 帮助新增/重写四个主题：写字板（RTF 与分页）、卡片盒（.CRD 批量）、注册表编辑器（.REG 格式）、存储与数据安全；任务列表帮助补了 CPU 估算口径。',
      '协议升级到 2026-12-20.1：需要重新勾选用户协议与隐私政策，旧同意 cookie 与公告 cookie 同时失效。'
    ]
  },
  '3.1.0.117-web.14': {
    date: '2026-12-20',
    items: [
      '清单第 70 项：新增统一的空闲调度器 W.idle——时钟、扫雷计时、系统监视器采样这些周期活都挂在同一条队列上（every/after/un/stats），每帧最多花 10ms，没有到期任务就直接睡到下一个到期点，不再各开一个 setInterval 空转。系统监视器底部会显示「调度器：N 个周期任务 · M 帧 · K 次执行 · 单次最长 x ms」。',
      '清单第 18 项：文件属性真正可改——文件管理器「文件 → 属性」现在是真对话框，可勾选 只读 / 隐藏 / 存档，属性串按 R-A、RHA 这样显示；只读文件禁止写入、改名和删除（删除会先提示），改动内容会自动置存档位 A。',
      '清单第 18 项：文件管理器「查看 → 显示隐藏文件」可以开关隐藏文件（H），状态记在本地，下次打开保持。',
      '清单第 1 项：桌面图标和组窗口里的程序项可以对齐网格（控制面板 → 显示 → 拖动时对齐到网格），并可选「拖动时显示参考线」——拖动那条会显示两条蓝色虚线辅助对齐。',
      '清单第 20 项：回收站有容量上限（默认 64 KB，可在「选项 → 设置容量上限…」改），显示占用条；超出上限自动清掉最旧的项目，也可以手动「立即按上限清理」。备份导出成功后会清掉所有文件的存档位。',
      '清单第 71 项：鼠标拖动与自绘拖动都改用节流重绘（W.throttle，约 16ms 一帧），拖窗口、拖图标不再每个 mousemove 全量重画；W.debounce 也一并备好给后续用。',
      'F1 帮助新增四个主题：文件属性与只读、回收站容量上限、网格对齐与参考线、空闲队列与节流；文件管理器帮助补了属性与隐藏文件一句。',
      '协议升级到 2026-12-19.12：需要重新勾选用户协议与隐私政策，旧同意 cookie 与公告 cookie 同时失效。'
    ]
  },
  '3.1.0.117-web.13': {
    date: '2026-12-19',
    items: [
      '清单第 11 项：桌面图标可以拖到程序管理器——拖到某个组图标上就在那个组里生成同名程序项（重名自动加 (2)），拖到窗口空白处进「主群组」；拖进已打开的组窗口任意位置也一样。松手时若落点没有可接收的目标，图标照常挪位置，不会误建程序项。',
      '清单第 19 项：文件可以从文件管理器拖出去——拖到组窗口里的程序项上，用这个程序打开该文件；拖到程序管理器/组窗口空白处，按「文件关联」挑程序打开（没关联会提示去设置）；拖进记事本窗口则直接读入内容。',
      '拖放层是自己写的（`W.dnd`，命中测试 + 蓝色虚线高亮），不依赖 HTML5 drag&drop，所以 IE6 起的旧浏览器、触摸屏都能用；文件行按下即登记载荷，普通单击不受影响。',
      'F1 帮助新增「拖放」主题，讲清每种投放组合的结果。',
      '协议升级到 2026-12-19.11：需要重新勾选用户协议与隐私政策，旧同意 cookie 与公告 cookie 同时失效。'
    ]
  },
  '3.1.0.117-web.12': {
    date: '2026-12-19',
    items: [
      '清单第 4 项：新增统一输入校验框架——必填、长度、数字/整数、区间、IP、子网掩码（高位连续校验）、邮箱、文件名（非法字符/结尾点空格/长度）、卷标、十六进制，单字段与整表两种用法；不合格的输入框会红框高亮并就地给出原因，不再各对话框自己写一套判断。拨号网络的 TCP/IP 配置、文件管理器的新建/重命名、软盘工具的卷标都已改走这套框架。',
      '清单第 9 项：新增菜单状态统一表——菜单项只要写 id，程序用 win.menuState() 一处声明「禁用/勾选」，每次弹菜单统一求值。记事本（撤消、剪切、复制、删除、全选、保存、自动换行√、查找下一个）和文件管理器（打开、复制、移动、删除、重命名、属性、双窗格√、目录树√、显示字节数√、格式化 A:）已接入，灰色项点不动。',
      '清单第 26 项：新增「软盘工具」（系统工具组）——卷标与格式化（快速/完全）、容量占用条、整盘快照与还原（代替双软驱对拷）、制作启动盘（写入 COMMAND.COM/CONFIG.SYS/AUTOEXEC.BAT）、导出镜像到 C:\\A.IMG、检查磁盘（空文件/超长名字等）。',
      '清单第 52 项：新增「OLE 对象容器」（附件组，结构模拟）——复合文档里可插入文本/位图/卡片对象，每个对象标注提供它的服务器（记事本/画图/卡片盒）；双击就地激活编辑，完成后写回对象，取消则丢弃；位图对象用 8×8 格子逐点翻转；文档保存为 C:\\对象.OLE（JSON 文本），可从 C: 里挑 .OLE 重新打开。',
      '两个新程序都进了程序管理器对应组，F1 帮助新增「软盘工具」「OLE 对象容器」两个主题。',
      '协议升级到 2026-12-19.10：需要重新勾选用户协议与隐私政策，旧同意 cookie 与公告 cookie 同时失效。'
    ]
  },
  '3.1.0.117-web.11': {
    date: '2026-12-19',
    items: [
      '清单第 49 项：新增「资源编辑器」（开发工具组）——16×16 / 32×32 画布配 16 色调色板，左键画右键擦，可填充、清空、反色；字符串表按 ID 增删改；版本信息可填公司/产品/版本/版权/说明；一键导出成标准资源脚本 C:\\RESOURCE.RC（图标按调色板索引逐行十六进制写出），也能直接查看文本。',
      '清单第 50 项：新增「对话框编辑器」（开发工具组）——七种控件（按钮/静态文本/编辑框/复选框/单选/列表框/组合框）点一下就上画布，按住可拖动，右侧改 ID、标题、坐标和尺寸；Tab 顺序用 ↑↓ 调整，对应原生里的 WS_TABSTOP 次序；「预览」生成真能点的对话框；资源定义按 DIALOG/STYLE/BEGIN…END 格式生成，可存成 C:\\DIALOG.RC。',
      '清单第 53 项：新增「DDE 会话管理器」（系统工具组）——按「服务名 + 话题」建会话（同一组合不可重复），请求数据支持 SYSTEM 话题下的主题名、项目数、日期、窗口数、C 盘文件数，发送数据把项目名与值写进会话数据表；可断开、重连，全部操作留时间戳日志。纯本机模拟，不连任何进程或网络。',
      '三个新程序都已挂进程序管理器并归入对应组，说明也写进了 F1 帮助（资源编辑器 / 对话框编辑器 / DDE 会话管理器）。',
      '协议升级到 2026-12-19.9：需要重新勾选用户协议与隐私政策，旧同意 cookie 与公告 cookie 同时失效。'
    ]
  },
  '3.1.0.117-web.10': {
    date: '2026-12-19',
    items: [
      '清单第 44 项：新增「拨号网络」（新建的「通讯」组）——电话簿可增删改（名称/号码/用户名/密码），双击即拨；拨号过程走检测拨号音→拨号→验证用户名密码→登录网络四步，成功后显示链路速率、本机 IP 与在线时长；支持断开、重拨、TCP/IP 配置（DHCP 或手工 IP/掩码/网关/DNS，带格式校验）、连接日志（可清空）。',
      '清单第 45 项：新增「邮件」——收件箱/发件箱/已发送/已删除四个文件夹，写邮件支持地址簿挑选、从虚拟盘选附件、存为草稿；「发送/接收」在本机内投递（发给本机地址会收到副本或回执），规则按发件人或主题关键字自动归档，删除先进回收再删才彻底消失。',
      '清单第 46 项：新增「新闻阅读器」——五个模拟新闻组带未读计数，「下载头条」把文章取进本地缓存，回复类文章按线程缩进显示，点开即标记已读，支持只显示未读、全部标记已读、清除本地缓存。',
      '修正：「代码页」程序项原先没有挂进程序管理器，现在已加入「系统工具」组；新增「通讯」组统一放拨号网络、邮件、新闻阅读器（新增程序一律进组，符合你的要求）。',
      '这三个程序都是**本地协议模拟**：数据存在你这台浏览器里，不连接任何服务器，也不提供任何文件共享或驱动器映射。',
      '三个新主题已写进 F1 帮助（拨号网络 / 邮件 / 新闻阅读器）。',
      'CI 调整：原先把「禁止一切联网调用」当作硬约束是理解错了——你只是要求不做网络共享。现在流水线的守护改成两条：单文件必须自包含（不引外部资源）、不得出现网络共享与驱动器映射入口；ES3 兼容检查照旧。',
      '协议升级到 2026-12-19.8：需要重新勾选用户协议与隐私政策，旧同意 cookie 与公告 cookie 同时失效。'
    ]
  },
  '3.1.0.117-web.9': {
    date: '2026-12-19',
    items: [
      '清单第 29 项：新增「代码页」（系统工具）——可切换 437 / 936(GBK) / 950(Big5) / 932(Shift_JIS) / 1252 / 65001(UTF-8)；打开本地文本文件时先看 BOM、再验证 UTF-8 合法性、最后按高位字节分布猜 Big5 或 GBK，并把判断依据写在提示条里。',
      '代码页程序支持按任意代码页即时重新解码、按 16 字节一行看十六进制转储、把解码结果存进 A: 或 C: 盘（原始字节与代码页标记一并记住）。',
      '记事本新增「编码」菜单：显示文件编码来源、按 GBK / Big5 / Shift_JIS / UTF-8 重新解码（只对带原始字节记录的文件有效）、以 UTF-8 保存。',
      '字体回退：选 932 / 950 时自动换用带日文、繁体字形的字体栈，缺字形时交给系统 CJK 字体，尽量不出现方块。',
      '清单第 79 项：把网页版源码（web/ 目录）纳入 GitHub 仓库，并加 web-ci 工作流——每次 push 自动构建单文件、跑 ES3 旧浏览器兼容检查、执行零网络护栏（构建产物里一旦出现任何联网调用或外部链接就判失败）并归档构建产物。',
      '帮助里新增「代码页」主题，讲清楚代码页是什么、猜测依据怎么看、什么时候需要手动改。',
      '协议升级到 2026-12-19.7：需要重新勾选用户协议与隐私政策，旧同意 cookie 与公告 cookie 同时失效。',
      '仍然没有任何网络共享能力：代码页只读本机文件、不上传；单文件内依然零网络调用。'
    ]
  },
  '3.1.0.117-web.8': {
    date: '2026-12-19',
    items: [
      '新增「麻将」（游戏组，清单第 54 项）：144 张 4 层堆叠，点两张相同的牌即可消，压住下面的牌和两侧被夹的牌不能点；每一局都预先算好一条完整解法，“提示”永远按解法给，跟着提示走一定能清空；另有重开一局、剩余张数、计时。',
      '新增「斗地主」（游戏组，清单外追加）：54 张一副、三人一桌，叫地主（底牌 3 张归地主，20 张起手）；牌型识别单张/对子/三张/三带一/三带二/顺子/连对/飞机/炸弹/王炸，只有能压过上家才允许出；农民互相配合让牌、地主全力压，支持提示与不出；一局打完显示名次，可再来一局。',
      '清单第 41 项：新增「辅助功能」（系统工具）——高对比配色（黑底黄字、亮边框，适合弱视或强光）与粘滞键（按一下 Shift/Ctrl/Alt 锁住，再按下一个键等效组合键，如 Alt 再 F4）。设置会被记住，随时可一键恢复默认。',
      '手机适配补齐：麻将牌与斗地主手牌按窗口宽度自动缩放（竖屏 390 宽也能一屏放下 20 张手牌或整副麻将版式），不再出现横向溢出。',
      '修掉一个键盘冲突：粘滞键打开时按 Alt 再按 F4，原先会同时触发 F1 帮助，现在 F1 只在没按 Alt 时生效。',
      '两个新游戏的规则说明已写进 F1 帮助（麻将 / 斗地主 / 辅助功能三个新主题）。',
      '协议升级到 2026-12-19.6：需要重新勾选用户协议与隐私政策，旧同意 cookie 与公告 cookie 同时失效。',
      '仍然没有任何网络共享能力：无网络驱动器映射、无共享目录、无跨用户文件传输，数据全部只留在这台浏览器里。'
    ]
  },
  '3.1.0.117-web.7': {
    date: '2026-12-19',
    items: [
      '清单第 56 项：新增「空当接龙」（游戏组），52 张全明牌、八列 + 四个空档 + 四个基牌堆，支持整段搬牌（按空档与空列算可搬张数）、双击送基牌堆、撤销、选局号复现同一副牌，底部显示步数/归位/用时。',
      '清单第 28 项：新增「文件关联」（系统工具），扩展名 → 程序映射可增删改，文件管理器双击文件按关联打开，识别不了时给出提示（原先是固定用记事本打开）。',
      '清单第 25 项：新增「备份与还原」（系统工具），一键把本机全部数据导出成 WIN31WEB-BACKUP-日期.json，可从备份文本还原，也可清除全部数据；导出内容不含账号、不上传。',
      '清单第 10 项（第一批）：F6 按最近使用顺序轮换窗口；窗口内可点元素自动进入 Tab 序，Tab 键巡览、Enter/空格触发，焦点框用虚线标出，桌面图标同样可 Tab 到。',
      '清单第 77 项：全局脚本错误转储，任何脚本异常都会记录时间、消息、文件与行号（保留最近 30 条），不会静默白屏。',
      '三个新程序的用法说明已写进 F1 帮助（空当接龙 / 文件关联 / 备份与还原）。',
      '协议升级到 2026-12-19.5：需要重新勾选用户协议与隐私政策，旧同意 cookie 与公告 cookie 同时失效。',
      '仍然没有任何网络共享能力：无网络驱动器映射、无共享目录、无跨用户文件传输。'
    ]
  },
  '3.1.0.117-web.6': {
    date: '2026-12-19',
    items: [
      '文件管理器重写为双窗格 + 目录树（清单第 15、16 项）：左右两个窗格各自有路径、选择与「上一级」，目录树从「我的电脑 → C: / A: → 子目录」逐级展开，点击即定位，窄屏自动退回单窗格。',
      '清单第 22 项：新增「复制到另一窗格 / 移动到另一窗格」，带进度条对话框（可取消），完成后落盘并提示；目标已有同名文件时弹确认框，显示双方大小与修改时间，选「覆盖」会真正用新内容替换。',
      '清单第 21 项：新增「查找」（F3），可按名称通配符（* ?）、内容关键字、当前目录或含子目录查找，结果列表双击即定位并打开，状态栏给出命中数量。',
      '清单第 24 项：「磁盘空间」对话框，列出 C:（2 MB）与 A:（1.44 MB）的已用/可用字节与文件、目录数；文件管理器状态栏也常显当前磁盘用量。',
      '新增「新建文件夹」「格式化 A: 软盘」「三种排序（名称 / 大小 / 时间）」与「双窗格 / 目录树」开关，菜单按文件、磁盘、查看、帮助重新组织。',
      '文件管理器用法已整段重写进 F1 帮助（双窗格、复制移动与冲突、F3 查找、磁盘空间、数据只存在本机）。',
      '协议已升级到 2026-12-19.4：需要重新勾选用户协议与隐私政策，旧同意 cookie 与公告 cookie 同时失效。',
      '仍然没有任何网络共享能力：网络驱动器映射与共享目录只保留入口，点了会提示已停用；无共享代码搬入。'
    ]
  },
  '3.1.0.117-web.5': {
    date: '2026-12-19',
    items: [
      '窗口清单第 8 项：最小化窗口变成桌面左下角的小图标（Win3.1 行为），点一下即还原，图标按程序图标绘制。',
      '窗口清单第 6 项：Alt+Tab 按最近使用顺序切换窗口（含已最小化的窗口），切换时左上角给出提示。',
      '窗口清单第 41 项：新增「屏幕键盘」（系统工具组），点键即可往最近聚焦的输入框打字，含 Caps/Shift/退格/回车/方向键，手机与键盘故障时可用。',
      '窗口清单第 55 项：新增「拼图」（游戏组），滑块拼图 3×3 / 4×4 / 5×5，随机合法打乱保证可解，显示步数与用时，完成后提示。',
      '两个新程序的用法说明已写进 F1 帮助（「屏幕键盘」「拼图」两个主题）。',
      '协议已升级到 2026-12-19.3：需要重新勾选用户协议与隐私政策；旧的同意 cookie 与公告 cookie 同时失效。',
      '仍然没有任何网络共享能力：无网络驱动器映射、无共享目录、无跨用户文件传输。'
    ]
  },  '3.1.0.117-web.1': {
    date: '2026-12-12',
    items: [
      '网页版首发：程序管理器、记事本、计算器、时钟、扫雷、文件管理器、回收站、控制面板、任务列表、帮助等 12 个程序。',
      '协议门与更新公告：勾选用户协议与隐私政策后写入带版本号的 cookie。',
      '多人隔离：每个浏览器一个本机身份，数据互不影响。'
    ]
  },
  '3.1.0.117-web.2': {
    date: '2026-12-13',
    items: [
      '程序管理器补齐为原生 6 组 + 系统组：主群组 12 项、附件 17 项、游戏 6 项、系统工具 18 项、开发工具 5 项、启动 1 项、系统 3 项，共 62 个程序项。',
      '新增终端（COMMAND.COM）：DIR/CD/MD/RD/DEL/COPY/MOVE/REN/TYPE/FIND/TREE/MEM/CHKDSK/FORMAT A:/CLS/VER/DATE/TIME/SET/ECHO/START/EXIT，支持 A: 软盘与 C: 目录树。',
      '新增 PowerShell：Get-ChildItem/Set-Location/Get-Content/Remove-Item/New-Item 等 cmdlet，兼容 ls/cd/cat/rm/mkdir/cp/mv/cls 别名，管道与多语句。',
      '新增 C++ 编辑器与 C++ 项目：内置子集编译器（int/double/char/bool/string、if/while/for、函数、数组、cout/cin、#include），F7 编译检查、F5 运行，.W31P 多文件项目合并编译。',
      '新增 Python 编辑器：内置解释器（变量、if/elif、while、for-in/range、def/return、list/dict、字符串与列表/字典常用方法、常用内建函数），报错带行号。',
      '新增写字板：Markdown 编辑与预览、导出 HTML/RTF、导入 RTF、打印预览、标尺。',
      '新增画图：canvas 绘图，16 色、铅笔/画刷/直线/矩形/椭圆/填充/橡皮/文字、撤销重做、渐变、导出 PNG。',
      '新增十六进制编辑器：16 字节/行、改字节、保存；新增字符映射表；新增剪贴板查看器；新增 SysEdit（WIN.INI/SYSTEM.INI/AUTOEXEC.BAT/CONFIG.SYS）。',
      '新增游戏：纸牌（Klondike，点击选中再点目标，基牌/牌堆/七列/步数/胜利统计）、黑白棋（8×8、三档难度、悔棋、角权重 AI）、俄罗斯方块（10×20、7 种方块、消行计分、等级加速、P 暂停）、贪吃蛇（30×20）、游戏统计。',
      '新增系统工具：注册表编辑器（树/新建/删除/只读保护/导出导入 REGEDIT4/搜索）、磁盘碎片整理、磁盘扫描、声音方案、系统监视器（折线图）、Dr.Watson、字体安装、插件管理器、脚本播放器、PIF 编辑器、对象包装器、系统配置编辑器、打印机安装向导。',
      '新增多媒体与通讯：音量控制、MIDI 映射器、CD 播放器、录音机（生成 WAV）、媒体播放器、宏录制器、下载管理器（只做新标签打开与本机导入）、拼音输入法、聊天（仅本地记录）。',
      '新增办公附件：日历（日程）、Cardfile（卡片盒）、造字程序（16×16 点阵）、IE 浏览器（渲染 C: 本地 HTML，不联网）、打印管理器、字体查看器、系统信息（报告可导出）、Windows 版本、我的电脑。',
      '新增调试工具：消息监视器（Spy）、窗口探测器。',
      '程序管理器：老版本保存的组文件自动补齐缺失的内建程序项（自定义项与位置不动）；组窗口按网格自适应排列。',
      '桌面图标扩到 16 个并支持多列；小屏 ≡ 启动器补齐终端/PowerShell/C++/Python/写字板/画图/纸牌等入口。',
      '版本升级后旧同意 cookie 失效，需要重新勾选用户协议与隐私政策。',
      '网络共享能力继续保持移除：无网络驱动器映射、无共享目录、无跨用户文件传输；下载管理器与 IE 只操作本机虚拟盘。'
    ]
  },
  '3.1.0.117-web.3': {
    date: '2026-12-19',
    items: [
      '手机与平板适配（第二阶段）：窗口标题栏支持单指拖动，双指缩放不再被误当作拖动。',
      '软键盘遮挡修复：输入框获得焦点时窗口自动上移，窗口高度跟随可视区域收缩（iPhone Safari 地址栏伸缩、横竖屏切换都会重排）。',
      '触摸手势细节：窗口内容区惯性滚动、按钮与图标禁止双击缩放、触控点击响应更跟手；手机竖屏 640px 以下标题栏与按钮尺寸放大，便于点按。',
      'C++ 编辑器内置示例（for 循环带 int 声明）此前编译报“缺少 ;”，现已修正，示例直接编译并运行得到 1+2+...+10 = 55。',
      '程序管理器老存档迁移：之前用过旧版本的浏览器，附件组不会再重复堆叠程序项，内建组自动恢复为标准 62 项。',
      '桌面图标位置存档键更换，升级后“程序管理器”“我的电脑”等图标不会再互相重叠。',
      '协议版本升级：同意 cookie 失效，需要重新勾选《用户协议》与《隐私政策》。',
      '网络共享能力依旧不提供：本次更新仍无网络驱动器、无共享目录、无跨用户文件传输。'
    ]
  },
  '3.1.0.117-web.4': {
    date: '2026-12-19',
    items: [
      '浏览器兼容（第三阶段）：IE6 起可打开，IE8 及更早自动切到“老 IE 布局”——桌面、窗口、对话框改用脚本定位（这些版本不支持 right/bottom），页面结构与主程序不再错位。',
      '补齐 ES3 环境垫片：Function.bind、Date.now、Array.isArray/reduce/some/every 等，老浏览器里不再因为缺函数直接白屏。',
      '老 IE 视觉降级：纸牌背面图案、牌位虚线、圆角阴影在 IE8 及更早自动换成纯色，不再出现白块或黑边。',
      '程序启动加兜底：任何程序在老浏览器里启动失败，会弹出说明窗口（提示升级浏览器），不再静默失败或整页卡死。',
      '画图、字符映射、系统监视器在缺少 canvas 的浏览器里给出文字说明；录音机与媒体播放器在没有 HTML5 音频时提示文件仍在 C: 盘。',
      '新增浏览器能力探测（W.ua / W.legacy / W.noCanvas）：Safari、Firefox、Edge、Chrome、IE11 各自走对应分支。',
      'IE11 起强制标准模式（X-UA-Compatible），避免掉进兼容视图导致样式错乱。',
      '协议版本升级：同意 cookie 失效，需要重新勾选《用户协议》与《隐私政策》。'
    ]
  }
};

W.showChangelog = function (force) {
  var c = W.CHANGELOG[W.VERSION];
  if (!c && !force) return;
  c = c || { date: W.BUILD_DATE, items: ['本次更新内容未登记。'] };
  var mask = W.el('div', 'mask');
  mask.id = '__mask2';
  var li = '', i;
  for (i = 0; i < c.items.length; i++) li += '<li style="margin:3px 0;line-height:18px">' + W.esc(c.items[i]) + '</li>';
  mask.innerHTML =
    '<div class="dlg" style="margin-top:-215px">' +
    '<div class="hd">更新公告 · 版本 ' + W.VERSION + '</div>' +
    '<div class="bd">' +
    '<div style="margin-bottom:6px;color:#404040">发布日期：' + c.date + '　共 ' + c.items.length + ' 项变更</div>' +
    '<div class="txt" style="height:200px"><ul style="margin:0 0 0 16px;padding:0">' + li + '</ul></div>' +
    '<div style="margin-top:8px;color:#404040">确认后本版本不再提示，下个版本会再次弹出。</div>' +
    '</div>' +
    '<div class="ft">' +
    '<button class="btn pri" id="__clok">我知道了</button>' +
    '</div></div>';
  document.body.appendChild(mask);
  W.fixBoxes();
  W.$('__clok').onclick = function () {
    W.cookie.set('w31_seen', W.VERSION, 365);
    if (mask.parentNode) mask.parentNode.removeChild(mask);
  };
};

/* ---------- 启动流程 ---------- */
W.afterAgree = function () {
  if (W.cookie.get('w31_seen') !== W.VERSION) W.showChangelog(false);
};

W.boot = function () {
  /* IE6 标记（条件注释加类） */
  if (W.ua.ie && W.ua.ie <= 6) document.body.className += ' ie6';

  try { W.pm.ensure(); } catch (e) { }

  if (W.a11y) W.a11y.apply();
  W.applyWallpaper();
  W.renderDesktopIcons();

  /* 桌面双击空白处 = 打开程序管理器？保持 Win3.1 行为：不响应 */
  W.$('launcher').onclick = function (e) {
    var p = W.pt(e);
    W.popup(Math.max(4, p.x - 150), Math.max(4, p.y - 400), [
      { label: '程序管理器', fn: function () { W.launch('progman'); } },
      { label: '文件管理器', fn: function () { W.launch('files'); } },
      '-',
      { label: '终端', fn: function () { W.launch('terminal'); } },
      { label: 'PowerShell', fn: function () { W.launch('pshell'); } },
      { label: 'C++ 编辑器', fn: function () { W.launch('cppedit'); } },
      { label: 'Python 编辑器', fn: function () { W.launch('pyedit'); } },
      '-',
      { label: '记事本', fn: function () { W.launch('notepad'); } },
      { label: '写字板', fn: function () { W.launch('write'); } },
      { label: '画图', fn: function () { W.launch('paint'); } },
      { label: '计算器', fn: function () { W.launch('calc'); } },
      { label: '时钟', fn: function () { W.launch('clock'); } },
      '-',
      { label: '扫雷', fn: function () { W.launch('mines'); } },
      { label: '纸牌', fn: function () { W.launch('solitaire'); } },
      '-',
      { label: '控制面板', fn: function () { W.launch('control'); } },
      { label: '任务列表', fn: function () { W.launch('tasklist'); } },
      { label: '帮助', fn: function () { W.launch('help'); } }
    ], null);
    W.stop(e);
  };

  /* 程序项自定义快捷键 */
  W.bindHotkeys();

  if (window.__SKIP_GATE === 1) { W.startDesktop(); return; }
  if (W.cookie.get('w31_agree') !== W.AGREEMENT) {
    W.showAgreement(false);
    return;
  }
  W.afterAgree();
  W.startDesktop();
};

/* 打开桌面：恢复会话 + 首次启动打开程序管理器 */
W.startDesktop = function () {
  var n = 0;
  W.fixBoxes();
  try { n = W.sessionRestore(); } catch (e) { n = 0; }
  if (!n) {
    var first = W.get('booted', '');
    W.set('booted', '1');
    if (W.viewport().w < 640) return;   /* 手机端先显示桌面图标，通过 ≡ 启动器打开程序 */
    setTimeout(function () {
      W.launch('progman');
      if (!first) {
        setTimeout(function () {
          var g = W.pm.groups();
          var target = null, i;
          for (i = 0; i < g.length; i++) if (g[i].name === '附件') target = g[i].name;
          if (!target && g.length) target = g[0].name;
          if (target) {
            var pw = null, i2;
            for (i2 = 0; i2 < W.wins.length; i2++) if (W.wins[i2].app === 'progman') pw = W.wins[i2];
            var gx = pw ? Math.min(pw.x + 170, W.viewport().w - 470) : 160;
            var gy = pw ? Math.min(pw.y + 150, W.viewport().h - 300) : 160;
            W.openGroup(target, { x: Math.max(0, gx), y: Math.max(0, gy) });
          }
        }, 150);
      }
    }, 60);
  }
  W.log('boot', 'version=' + W.VERSION + ' uid=' + W.uid + ' store=' + W.store.kind());
};

/* 自定义快捷键绑定（程序项属性里的“快捷键”） */
W.bindHotkeys = function () {
  var groups = W.pm.groups(), i, j;
  for (i = 0; i < groups.length; i++) {
    for (j = 0; j < groups[i].items.length; j++) {
      var it = groups[i].items[j];
      if (!it.hotkey) continue;
      W.hotkeyMap[W.normKey(it.hotkey)] = it.app;
    }
  }
};

W.hotkeyMap = {};
W.normKey = function (s) {
  s = String(s).toLowerCase().replace(/\s+/g, '');
  return s.replace(/control/g, 'ctrl');
};

W.on(document, 'keydown', function (e) {
  e = e || window.event;
  var parts = [];
  if (e.ctrlKey) parts.push('ctrl');
  if (e.altKey) parts.push('alt');
  if (e.shiftKey) parts.push('shift');
  var k = e.keyCode, name = '';
  if (k >= 65 && k <= 90) name = String.fromCharCode(k + 32);
  else if (k >= 48 && k <= 57) name = String.fromCharCode(k);
  else if (k >= 112 && k <= 123) name = 'f' + (k - 111);
  if (!name) return;
  parts.push(name);
  var combo = parts.join('+');
  if (W.hotkeyMap[combo]) {
    W.stop(e);
    W.launch(W.hotkeyMap[combo]);
  }
});

/* ---------- 启动 ---------- */
W.on(window, 'load', function () {
  try { W.boot(); }
  catch (err) {
    var d = document.createElement('div');
    d.style.cssText = 'position:absolute;left:10px;top:10px;background:#fff;border:2px solid #000;padding:10px;font:12px sans-serif;z-index:99999;max-width:90%';
    d.innerHTML = '<b>启动失败</b><br>' + String(err && err.message || err) + '<br><br>请刷新页面重试。';
    document.body.appendChild(d);
  }
});

/* 页面卸载前保存会话 */
W.on(window, 'beforeunload', function () {
  try { W.sessionSave(); } catch (e) { }
});

/* 桌面图标也进 Tab 序（第 10 项） */
(function () {
  var ic = document.getElementById('icons');
  if (ic && W.focusable) { W.focusable(ic); }
})();

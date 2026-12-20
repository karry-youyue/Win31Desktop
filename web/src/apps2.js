/* ==========================================================================
   Win31Web · apps2.js
   任务列表 / 帮助(F1) / 关于 / 控制面板 / 文件管理器 / 回收站 / 窗口日志
   ========================================================================== */
W.winObservers = [];
W.onWinChange = function () {
  for (var i = 0; i < W.winObservers.length; i++) {
    try { W.winObservers[i](); } catch (e) { }
  }
};

/* ==================== 任务列表 ==================== */
W.apps.tasklist = function (opts) {
  var win = W.createWin({
    title: '任务列表', app: 'tasklist', w: 400, h: 300, mem: 32,
    x: opts && opts.x, y: opts && opts.y,
    menu: [
      { label: '文件(F)', items: [{ label: '关闭', fn: function () { win.close(); } }] },
      { label: '帮助(H)', items: [{ label: '帮助主题', key: 'F1', fn: function () { W.launch('help', { topic: 'tasklist' }); } }] }
    ]
  });

  var wrap = W.el('div');
  wrap.style.padding = '4px';
  win.body.appendChild(wrap);

  var head = W.el('div');
  head.style.cssText = 'font-size:11px;padding:2px 4px;background:#c0c0c0;border:1px solid #808080;border-bottom:0';
  head.innerHTML = '<span style="display:inline-block;width:24px"></span>' +
    '<span style="display:inline-block;width:38%">任务</span>' +
    '<span style="display:inline-block;width:16%">状态</span>' +
    '<span style="display:inline-block;width:14%;text-align:right">CPU</span>' +
    '<span style="display:inline-block;width:16%;text-align:right">内存</span>';
  wrap.appendChild(head);

  var listBox = W.el('div', 'sunken');
  listBox.style.height = '132px';
  listBox.style.overflow = 'auto';
  listBox.style.background = '#fff';
  wrap.appendChild(listBox);

  var foot = W.el('div');
  foot.style.cssText = 'font-size:11px;padding:3px 4px;color:#000';
  wrap.appendChild(foot);

  var btns = W.el('div');
  btns.style.paddingTop = '6px';
  wrap.appendChild(btns);

  var selIdx = -1;
  var btnDefs = [
    ['切换到', function () { act(0); }],
    ['结束任务', function () { act(1); }],
    ['刷新', function () { render(); }],
    ['窗口日志', function () { W.launch('log'); }]
  ];
  for (var i = 0; i < btnDefs.length; i++) {
    (function (d) {
      var b = W.el('button', 'btn');
      b.innerHTML = d[0];
      b.style.marginRight = '4px';
      b.style.height = '22px';
      b.onclick = d[1];
      btns.appendChild(b);
    })(btnDefs[i]);
  }

  function list() {
    var out = [], k;
    for (k = 0; k < W.wins.length; k++) if (W.wins[k] !== win) out.push(W.wins[k]);
    return out;
  }

  function render() {
    var arr = list(), i, html = '<table class="tlist" cellspacing="0" cellpadding="0" style="width:100%">';
    /* CPU 分摊：全局占用 × 本窗口活动点数占比（活动点数由 ui.js 在窗口内 mousedown/keydown 时累加） */
    var load = (W.cpu ? W.cpu.load() : 0), totalAct = 0, memSum = 0, mine = 0;
    for (i = 0; i < arr.length; i++) { totalAct += (arr[i].act || 0); memSum += (arr[i].memKB || 0); }
    for (i = 0; i < arr.length; i++) {
      var w = arr[i];
      var ic = W.ICONS[w.app] || { g: '?' };
      var state = w.min ? '最小化' : (w.max ? '最大化' : '常规');
      var share = totalAct ? ((w.act || 0) / totalAct) : 0;
      if (w === win) mine = share;
      var cpu = totalAct ? Math.round(load * share) : 0;
      html += '<tr' + (i === selIdx ? ' class="on"' : '') + ' data-i="' + i + '">' +
        '<td style="width:24px;text-align:center">' + ic.g + '</td>' +
        '<td>' + W.esc(w.title) + '</td>' +
        '<td style="width:60px">' + state + '</td>' +
        '<td style="width:44px;text-align:right">' + cpu + '%</td>' +
        '<td style="width:56px;text-align:right">' + (w.memKB || 0) + ' KB</td></tr>';
    }
    if (!arr.length) html += '<tr><td style="padding:10px;color:#606060">当前没有打开的窗口。</td></tr>';
    html += '</table>';
    listBox.innerHTML = html;

    var su = W.storeUsage ? W.storeUsage() : { keys: 0, bytes: 0, backend: '?' };
    foot.innerHTML = '共 <b>' + arr.length + '</b> 个窗口 · 总内存 <b>' + memSum + ' KB</b> · ' +
      '主线程占用 <b>' + load + '%</b>（本窗口 ' + Math.round(mine * 100) + '%）· ' +
      '存储 <b>' + (su.bytes / 1024).toFixed(1) + ' KB</b> / ' + su.keys + ' 项';
    var trs = listBox.getElementsByTagName('tr');
    for (i = 0; i < trs.length; i++) {
      (function (tr, idx) {
        tr.onclick = function () {
          selIdx = idx;
          render();
        };
        tr.ondblclick = function () {
          selIdx = idx;
          act(0);
        };
      })(trs[i], i);
    }
  }

  function act(which) {
    var arr = list();
    if (selIdx < 0 || selIdx >= arr.length) { W.alert('任务列表', '请先选择一个窗口。'); return; }
    var w = arr[selIdx];
    if (which === 0) {
      if (w.min) w.restoreFromMin();
      w.focus();
    } else {
      w.close();
      selIdx = -1;
    }
    render();
  }

  W.winObservers.push(render);
  /* 每秒称一次 CPU 与内存，关窗就注销这个周期任务 */
  W.idle.every('tasklist.' + win.id, 1000, render);
  win.onClose = function () {
    W.idle.un('tasklist.' + win.id);
    var i;
    for (i = 0; i < W.winObservers.length; i++) {
      if (W.winObservers[i] === render) { W.winObservers.splice(i, 1); break; }
    }
    return true;
  };
  render();
  /* 自测钩子 */
  win.data.render = render;
  win.data.cpuOf = function () { return W.cpu ? W.cpu.stats() : null; };
  win.data.memSum = function () {
    var a = list(), i, m = 0;
    for (i = 0; i < a.length; i++) m += (a[i].memKB || 0);
    return m;
  };
  return win;
};

/* ==================== 帮助（F1） ==================== */
W.HELP = {
  'desktop': {
    t: '桌面与窗口',
    h: '<h3>桌面</h3><p>开机即为 Windows 3.1 的青色桌面，双击桌面图标启动程序；右上角的程序图标区域可以拖动，位置会记住。</p>' +
       '<p>窗口支持：拖动标题栏移动、拖右下角缩放、<b>_</b> 最小化、<b>□</b> 最大化、<b>×</b> 关闭。点击窗口任意处激活并置顶。</p>' +
       '<ul><li>最小化后窗口进入“任务列表”，按 <b>Ctrl+Esc</b> 可以随时呼出。</li>' +
       '<li><b>Alt+F4</b> 关闭当前窗口，<b>F1</b> 打开本帮助。</li>' +
       '<li>关闭全部窗口：程序管理器 → 窗口 → 关闭全部窗口。</li></ul>'
  },
  'progman': {
    t: '程序管理器',
    h: '<h3>程序管理器</h3><p>桌面上的程序都归在“组”里，组图标双击即打开组窗口。</p>' +
       '<ul><li>程序项可以在组窗口里<b>自由拖动</b>，松开时自动吸附到 78×60 的网格，并记住位置；如果目标格已有图标，两者会交换位置。</li>' +
       '<li>选项 → 自动排列：所有组的图标按网格重排。</li>' +
       '<li>文件 → 新建程序项：可设置说明、命令行、工作目录、<b>运行方式</b>（常规/最小化/最大化）和快捷键。</li>' +
       '<li>窗口 → 层叠 / 平铺 / 排列图标 / 关闭全部窗口。</li></ul>' +
       '<p>新增的程序都会出现在程序管理器的组里，说明也会同步写进本帮助。</p>'
  },
  'notepad': {
    t: '记事本',
    h: '<h3>记事本</h3><p>纯文本编辑，文件保存在你自己的浏览器里（不上传服务器）。</p>' +
       '<ul><li>文件 → 打开 / 保存 / 另存为；<b>Ctrl+S</b> 快速保存。</li>' +
       '<li>编辑 → 时间/日期（F5）在光标处插入时间。</li>' +
       '<li>搜索 → 查找 / 查找下一个（F3）。</li>' +
       '<li>有未保存修改时标题会带 <b>*</b>，关闭时会询问。</li></ul>' +
       '<p>不同浏览器、不同设备各有一份自己的文件，互不影响。</p>'
  },
  'calc': {
    t: '计算器',
    h: '<h3>计算器</h3><p>标准型四则运算：数字键输入，+ − × ÷ 运算，= 得出结果。</p>' +
       '<ul><li><b>C</b> 清除全部，<b>CE</b> 清除当前输入，<b>←</b> 退格。</li>' +
       '<li><b>±</b> 切换正负号。</li></ul>'
  },
  'clock': {
    t: '时钟',
    h: '<h3>时钟</h3><p>显示当前时间与日期，每秒刷新。点击时钟面板可在数字式与指针式之间切换，选择会被记住。</p>'
  },
  'mines': {
    t: '扫雷',
    h: '<h3>扫雷</h3><p>左键翻开方块，右键（触屏可打开“标记模式”）插旗。翻开全部非雷格即获胜。</p>' +
       '<ul><li>游戏 → 开局（F2）重开，可切换初级 9×9/10 雷、中级 12×12/22 雷。</li>' +
       '<li>触屏设备建议打开“标记模式”，此时点按即插旗。</li></ul>'
  },
  'files': {
    t: '文件管理器',
    h: '<h3>窗口布局</h3><p>左边是目录树（我的电脑 → C: 本机文档 / A: 软盘区 → 子目录），中间和右边是窗格。' +
      '点「查看 → 双窗格」可以并排开两个窗格，点某个窗格的标题条区域把它设为活动窗格。</p>' +
      '<h3>常用操作</h3><ul>' +
      '<li>双击目录进入，点窗格右上角「上一级」返回；双击文本文件用记事本打开。</li>' +
      '<li>文件 → 新建文本 / 新建文件夹 / 删除（进回收站）/ 重命名 / 属性。</li>' +
      '<li><b>复制到另一窗格 / 移动到另一窗格</b>：先开双窗格，源窗格选中文件，目标窗格切到目标目录，再执行。' +
      '会显示进度条；目标目录有同名文件时会问「是（覆盖）/ 否（跳过）/ 取消」。</li>' +
      '<li><b>查找（F3）</b>：可按名称通配（*.*、*.TXT、A?C.*）或文件内容关键字搜索；范围可选当前驱动器或所有驱动器，' +
      '可勾选「含子目录」；结果双击直接定位并打开。</li>' +
      '<li><b>磁盘 → 磁盘空间</b>：显示 C:（虚拟 2 MB）与 A:（虚拟 1.44 MB）的已用/剩余、文件数与目录数。</li>' +
      '<li>磁盘 → 格式化 A:：清空虚拟软盘区（不影响本机磁盘）。</li>' +
      '<li><b>属性（R/H/A）</b>：只读保护、隐藏文件、存档位，详见「文件属性与只读」主题；' +
      '「查看 → 显示隐藏文件」控制 H 文件是否出现在列表里。</li></ul>' +
      '<h3>数据位置与安全</h3><p>所有文件存在你自己的浏览器本地存储里，按本机身份隔离：刷新不丢，换浏览器就看不到。' +
      '显示的大小与时间来自网页记录，不是真实磁盘信息。</p>' +
      '<p><b>本网页版不提供网络共享、网络驱动器映射</b>：菜单里的「网络驱动器…/共享目录…」点击只会给出停用说明。</p>'
  },
  'attr': {
    t: '文件属性与只读',
    h: '<h3>三个属性位</h3><p>文件管理器里「文件 → 属性…」会打开属性对话框，除了名称/位置/大小/时间，还能改三个属性位，' +
      '和 DOS 的 ATTRIB 一一对应：</p><ul>' +
      '<li><b>R 只读</b>：置位后不能写、不能改名、不能删除、也不能被复制覆盖。记事本保存到只读文件会失败并提示；' +
      '要改就先回属性对话框取消 R。</li>' +
      '<li><b>H 隐藏</b>：置位后默认不在文件列表里出现。要看它，勾「查看 → 显示隐藏文件」（状态按用户记住）。</li>' +
      '<li><b>A 存档</b>：内容一改动就自动置位；备份程序导出成功后会清掉 A，用来表示“这份已经备份过了”。</li></ul>' +
      '<h3>列表里的写法</h3><p>属性对话框顶部会显示 <b>R-H-A</b> 这样的三位串，置位的位显示字母，没置位显示横线。' +
      '隐藏文件被显示出来时，列表照常可见但属性串里带 H。</p>'
  },
  'trash': {
    t: '回收站',
    h: '<h3>回收站</h3><p>被删除的文件先进入回收站，可以“还原”回文件管理器，也可以“清空”。清空后不可恢复。</p>' +
      '<h3>容量上限</h3><p>回收站有容量上限，默认 64 KB，窗口顶部有占用条。删除后一旦超出上限，' +
      '<b>会自动从最旧的项目开始清掉</b>（先入先出），不需要你手动清空。</p>' +
      '<ul><li>「选项 → 设置容量上限…」改上限（单位 KB，最小 4 KB）；改小会立刻触发一次清理。</li>' +
      '<li>「选项 → 立即按上限清理」手动跑一次，没超上限会告诉你无需清理。</li>' +
      '<li>只读文件不能进回收站，先在属性里取消 R。</li></ul>'
  },
  'snap': {
    t: '网格对齐与参考线',
    h: '<h3>网格对齐</h3><p>桌面图标和组窗口里的程序项拖动时默认对齐网格：桌面按 6 像素、组窗口按 90×68 的格子。' +
      '对齐后位置会记住，刷新/重开窗口都在原处。</p>' +
      '<ul><li>组窗口：「选项 → 对齐到网格」带 ✓ 表示开启；关掉后程序项可以停在任意位置，也不会再做位置交换。</li>' +
      '<li>桌面图标：控制面板 →「显示」页最下面的两个勾选框，「拖动时对齐到网格」「拖动时显示参考线」，点「应用排列设置」生效。</li></ul>' +
      '<h3>参考线</h3><p>开启参考线后，拖动时会出现一条竖直、一条水平的蓝色虚线，交点就是松手后图标左上角（桌面）' +
      '或格子左上角（组窗口）要落的位置，方便对齐成一列或一行。松手后参考线自动消失。</p>'
  },
  'sched': {
    t: '空闲队列与节流',
    h: '<h3>为什么有这个东西</h3><p>每个程序自己开 setInterval，窗口关掉忘了 clear 就会一直在后台跑，多个程序一起跑还会互相抢时间。' +
      '网页版改成一个统一下的调度器 <b>W.idle</b>：所有周期任务按 key 登记，关窗口时 un(key) 注销即可。</p>' +
      '<h3>怎么调度</h3><ul>' +
      '<li>每帧只跑“到期”的任务，一帧最多花 10 ms，超预算的留到下一帧，不卡界面。</li>' +
      '<li>没有任务到期时用 setTimeout 睡到下一个到期点，不空转。</li>' +
      '<li>单个任务抛异常只记在这个任务上，不会把整个调度器带死。</li></ul>' +
      '<h3>节流与防抖</h3><p><b>W.throttle(fn, ms)</b> 把高频调用合并成每 ms 最多一次（首调立即执行），' +
      '拖放高亮、拖动重绘都走它；<b>W.debounce(fn, ms)</b> 是停止调用 ms 后才执行，适合落盘和搜索。</p>' +
      '<h3>在哪看</h3><p>系统监视器窗口底部会显示「调度器：N 个周期任务 · M 帧 · K 次执行 · 单次最长 x ms」，' +
      '数字不正常就说明有任务在超时。</p>'
  },
  'control': {
    t: '控制面板',
    h: '<h3>控制面板</h3><p>可以改桌面配色与壁纸、查看日期时间、重新阅读用户协议与隐私政策、导出或清除本机数据。</p>' +
       '<ul><li>“数据管理”里可以导出全部本地数据为一段文本，或一键清除（含协议 cookie）。</li>' +
       '<li>“切换用户”会生成一个新的本机身份，相当于换一台电脑，用来体验多用户互不干扰。</li></ul>'
  },
  'tasklist': {
    t: '任务列表',
    h: '<h3>任务列表</h3><p>列出当前所有窗口的图标、标题、状态、<b>CPU 占用</b>和估算内存。选中后可“切换到”（还原并置顶）或“结束任务”（关闭）。</p>' +
       '<p><b>CPU</b> 是估算值：先量当前主线程占用（空闲队列任务的执行时间 + 掉帧补偿），再按“本窗口收到的鼠标/键盘动作占全部窗口的比例”分摊到每行；底部一行给出窗口数、总内存、主线程总占用与存储占用。</p>' +
       '<p>表格每秒自动刷新一次（挂在统一空闲队列上，关窗即停）。快捷键 <b>Ctrl+Esc</b> 呼出。</p>'
  },
  'write': {
    t: '写字板',
    h: '<h3>写字板</h3><p>正文用 Markdown 写：<b>**粗体**</b>、<i>_斜体_</i>、<code>`等宽`</code>、<code># 标题</code>、<code>- 列表</code>。' +
       '「视图 → Markdown 预览」可看排版效果。</p>' +
       '<ul><li><b>导出 / 导入 RTF</b>：导出把粗体变 <code>\\b</code>、斜体变 <code>\\i</code>、等宽变 <code>\\f1</code>，标题用更大字号（<code>\\fs40/34/30</code>），' +
       '导入会把 RTF 里的这些样式还原成 Markdown 标记，中文按 SimSun 处理。</li>' +
       '<li><b>打印预览</b>：按「每页行数」真分页，一页一张纸的样子，可上一页/下一页翻；' +
       '「文件 → 页面设置…」改每页行数（默认 34 行）。</li>' +
       '<li><b>导出 HTML</b> 生成 C: 盘 .HTM，可用 IE 浏览器打开。</li></ul>'
  },
  'cardfile': {
    t: '卡片盒',
    h: '<h3>卡片盒</h3><p>每张卡片一个标题 + 一段正文，保存在浏览器里。</p>' +
       '<ul><li><b>文件 → 另存为 .CRD</b>：导出成文本格式，每张卡片以 <code>@@CARD 标题</code> 开头，正文跟在后面，可以直接用记事本改。</li>' +
       '<li><b>文件 → 打开 .CRD</b>：整体替换当前卡片盒；<b>导入（合并）</b>：把文件里的卡片追加到现有卡片后面。</li>' +
       '<li>还能「导出全部为 .TXT」（<code>===== 标题 =====</code> 分隔）与「导出为 .HTM」。</li>' +
       '<li>搜索、按标题排序、打印在「搜索」菜单里。</li></ul>'
  },
  'regedit': {
    t: '注册表编辑器',
    h: '<h3>注册表编辑器</h3><p>虚拟注册表，三个根：HKEY_CLASSES_ROOT / HKEY_CURRENT_USER / HKEY_LOCAL_MACHINE。左树右值，点值可直接改。</p>' +
       '<ul><li><b>导出全部 .REG</b>：写成 <code>Windows Registry Editor Version 5.00</code> 格式，纯数字值导成 <code>dword:000001f4</code>，其余导成带引号的字符串，每层键一个 <code>[路径]</code> 段。</li>' +
       '<li><b>导出所选分支</b>：只导出左侧选中的那个键及其子键（<code>SELECT.REG</code>）。</li>' +
       '<li><b>导入</b>：支持 <code>[键]</code> 建键、<code>[-键]</code> 删键、<code>@=</code> 默认值、<code>dword:</code> 数值；' +
       '<code>hex:</code> 二进制值网页版不落地，会跳过并在结果里报数量。「替换同名键」会先把该键清空再写。</li>' +
       '<li>只读保护打开后所有写入被拒绝，导出不受影响。</li></ul>'
  },
  'storage': {
    t: '存储与数据安全',
    h: '<h3>存储与数据安全</h3><p>所有数据都留在你自己的浏览器里（localStorage；老 IE 用 userData，再退到 cookie），按用户 uid 分命名空间，不上传任何服务器。</p>' +
       '<ul><li><b>写盘校验</b>：每次保存都会立刻回读，写进去的和读出来的不一致就判定失败，自动回滚到上一版，并记进错误日志（窗口日志里能看到）。</li>' +
       '<li><b>上一版快照</b>：每个键保存前会把旧值留在 <code>&lt;键&gt;.__prev</code>，主份损坏时读取会自动回退并自愈。</li>' +
       '<li><b>体积查看</b>：任务列表底部显示存储占用（KB）与项数；控制面板 → 数据管理可以导出/清理。</li></ul>'
  },
  'log': {
    t: '窗口日志',
    h: '<h3>窗口日志</h3><p>记录窗口的创建、销毁、激活、移动、缩放、最小化等事件，用于排查焦点与任务列表问题。</p>' +
       '<p>可以开关（只影响浏览器控制台输出）、清空、把日志复制出来。</p>'
  },
  'legal': {
    t: '协议与隐私',
    h: '<h3>用户协议与隐私政策</h3><p>首次访问必须勾选同意两项协议才能进入桌面；同意状态保存在 cookie 中，并带协议版本号。</p>' +
       '<p><b>每次更新（协议版本变化）都会让旧 cookie 失效</b>，需要重新勾选同意。更新公告同理：每个版本只弹一次，同意后不再打扰，下个版本再弹。</p>' +
       '<p>本程序不收集、不上传任何个人数据；所有文件、设置都存在你自己的浏览器本地存储中。</p>'
  },
  'shortcut': {
    t: '快捷键',
    h: '<h3>快捷键</h3><ul>' +
       '<li><b>F1</b> 帮助　<b>Ctrl+Esc</b> 任务列表　<b>Alt+F4</b> 关闭窗口</li>' +
       '<li><b>Ctrl+S</b> 记事本保存　<b>F5</b> 插入时间　<b>F3</b> 查找下一个</li>' +
       '<li>菜单内：↑↓ 选择、←→ 切换菜单、Enter 执行、Esc 关闭</li></ul>'
  },
  'browser': {
    t: '浏览器支持',
    h: '<h3>浏览器支持</h3><p>本程序用 ES3 语法与表格/DOM 布局实现，刻意避开现代框架，以便在旧浏览器上也能运行。</p>' +
       '<ul><li><b>IE6 / IE7 / IE8</b>：可打开并运行。这些版本没有 <i>right/bottom</i> 定位、没有 addEventListener、没有 canvas，' +
       '所以页面会自动切到“老 IE 布局”：桌面与窗口用脚本算像素，纸牌背面与牌位虚线换成纯色，画图、字符映射、系统监视器改为文字说明，' +
       '录音机与媒体播放器提示“本机播放不可用，文件仍在 C: 盘”。数据用 IE 的 userData 保存。</li>' +
       '<li><b>IE9 / IE10 / IE11</b>：走标准布局，canvas 可用；IE11 强制文档模式 11（避免掉进兼容视图）。IE11 及以上需要 TLS 1.2 才能打开 https 站点。</li>' +
       '<li><b>iOS Safari</b>：单指拖标题栏移动窗口、双指缩放不被当成拖动；输入框聚焦时窗口自动上移避开软键盘，' +
       '横竖屏与地址栏伸缩会重新贴合可视区；输入框字号 16px，避免聚焦时页面被放大。</li>' +
       '<li><b>Chrome / Edge / Firefox / Safari 桌面版</b>：完整支持，使用 localStorage 保存。</li></ul>' +
       '<p>若浏览器禁用了本地存储，会自动退回 cookie 保存（容量较小）。' +
       '任何程序在老浏览器里启动失败时会弹出说明窗口，而不是白屏或静默失败。</p>'
  },
  osk: {
    title: '屏幕键盘',
    body: '<p>屏幕键盘把所有按键画在窗口里，鼠标或手指点一下就等于按了那个键。</p>' +
      '<p><b>用法</b>：先在终端、记事本或对话框里点一下输入框（光标进去），再点屏幕键盘上的键；' +
      '状态栏会显示当前输入目标。Caps / Shift 是按一次切换一次（再按一次取消），会改变字母大小写。' +
      '退格删一个字符，回车等于按下 Enter（终端里就是执行命令），方向键会交给输入框自己处理。</p>' +
      '<p><b>用途</b>：手机上没有物理键盘、或者实体键盘坏了、只想用触摸输入的时候。</p>' +
      '<p>窗口不可缩放，避免按键挤变形；老浏览器（IE6/7/8）下同样可用，只是按键边框没有圆角。</p>'
  },
  puzzle: {
    title: '拼图',
    body: '<p>滑块拼图：盘面里有一个空格，点与空格上下左右相邻的方块就会滑过去，把 1 到 N×N-1 按顺序排好即完成。</p>' +
      '<p><b>操作</b>：上方下拉框选 3×3 / 4×4 / 5×5 难度，「新局」重新打乱。' +
      '打乱是用随机合法走法做的，所以每一局都保证可解。显示「步数」和「用时」，完成后方块变绿并提示总步数。</p>' +
      '<p>提示：先把第一行和第一列排好，剩下的格子再收尾会快很多。</p>'
  }
};

W.HELP_KEYS = ['desktop', 'progman', 'notepad', 'calc', 'clock', 'mines', 'files', 'trash', 'control', 'tasklist', 'log', 'legal', 'shortcut', 'browser', 'osk', 'puzzle'];

W.apps.help = function (opts) {
  opts = opts || {};
  var topic = opts.topic || (W.activeWin && W.HELP[W.activeWin.app] ? W.activeWin.app : 'desktop');

  var keys = W.HELP_KEYS || ['desktop', 'progman', 'notepad', 'calc', 'clock', 'mines', 'files', 'trash', 'control', 'tasklist', 'log', 'legal', 'shortcut', 'browser', 'osk', 'puzzle'];
  /* 只显示确实有内容的主题，避免老版本残留的空项 */
  var okKeys = [], kk;
  for (kk = 0; kk < keys.length; kk++) if (W.HELP[keys[kk]]) okKeys.push(keys[kk]);
  keys = okKeys;
  var win = W.createWin({
    title: 'Windows 帮助', app: 'help', w: 520, h: 380, mem: 64,
    x: opts.x, y: opts.y,
    menu: [
      { label: '文件(F)', items: [{ label: '退出', fn: function () { win.close(); } }] },
      { label: '编辑(E)', items: [{ label: '复制', fn: function () { W.alert('帮助', '请选中文字后使用 Ctrl+C。'); } }] },
      { label: '书签(B)', items: [{ label: '桌面与窗口', fn: function () { show('desktop'); } }, { label: '程序管理器', fn: function () { show('progman'); } }] },
      { label: '帮助(H)', items: [{ label: '关于', fn: function () { W.launch('about'); } }] }
    ]
  });

  var wrap = W.el('div');
  wrap.style.position = 'relative';
  wrap.style.height = '100%';
  win.body.appendChild(wrap);

  var nav = W.el('div');
  nav.style.position = 'absolute';
  nav.style.left = '0';
  nav.style.top = '0';
  nav.style.bottom = '0';
  nav.style.width = '132px';
  nav.style.overflow = 'auto';
  nav.style.background = '#c0c0c0';
  nav.style.borderRight = '1px solid #808080';
  wrap.appendChild(nav);

  var pane = W.el('div');
  pane.style.position = 'absolute';
  pane.style.left = '140px';
  pane.style.right = '0';
  pane.style.top = '0';
  pane.style.bottom = '0';
  pane.style.overflow = 'auto';
  pane.style.background = '#fff';
  pane.style.padding = '6px 10px';
  pane.className = 'help';
  wrap.appendChild(pane);

  var cur = null;
  for (var i = 0; i < keys.length; i++) {
    (function (k) {
      var a = W.el('div');
      a.style.padding = '3px 6px';
      a.style.cursor = 'default';
      a.innerHTML = '▸ ' + W.esc(W.HELP[k].t);
      a.onclick = function () { show(k); };
      nav.appendChild(a);
      W.HELP[k]._node = a;
    })(keys[i]);
  }

  function show(k) {
    if (!W.HELP[k]) k = 'desktop';
    cur = k;
    pane.innerHTML = W.HELP[k].h;
    pane.scrollTop = 0;
    for (var j = 0; j < keys.length; j++) {
      var n = W.HELP[keys[j]]._node;
      if (!n) continue;
      n.style.background = (keys[j] === k) ? '#000080' : '';
      n.style.color = (keys[j] === k) ? '#fff' : '';
    }
    nav.scrollTop = 0;
  }

  show(topic);
  return win;
};

/* ==================== 关于 ==================== */
W.apps.about = function (opts) {
  var u = W.fs.usage();
  var w = W.createWin({
    title: '关于 Windows 3.1 桌面（网页版）', app: 'about', w: 400, h: 300, mem: 24,
    x: opts && opts.x, y: opts && opts.y, resizable: false
  });
  var d = W.el('div');
  d.style.padding = '14px';
  d.innerHTML =
    '<div style="font-size:15px;font-weight:bold;margin-bottom:6px">Microsoft Windows 3.1 桌面 · 网页版</div>' +
    '<div style="line-height:20px">' +
    '版本：<b>' + W.VERSION + '</b><br>' +
    '构建日期：' + W.BUILD_DATE + '<br>' +
    '运行环境：' + (navigator.appName || '') + ' / ' + (W.ua.ie ? ('IE ' + W.ua.ie) : '现代浏览器') + '<br>' +
    '存储方式：' + ({ local: 'localStorage', ud: 'userData（IE）', cookie: 'cookie 回退' }[W.store.kind()]) + '<br>' +
    '本机身份：' + W.uid + '<br>' +
    '文档：' + u.count + ' 个 / ' + u.bytes + ' 字节' +
    '</div>' +
    '<div style="margin-top:10px;padding:8px;border:1px solid #808080;background:#dfdfdf;line-height:19px">' +
    '本程序为浏览器原生重新实现，不含任何模拟器内核或远程桌面组件。<br>' +
    '所有数据仅保存在你自己的设备上，不联网、不上传、无网络共享功能。' +
    '</div>';
  w.body.appendChild(d);
  return w;
};

/* ==================== 控制面板 ==================== */
W.apps.control = function (opts) {
  var win = W.createWin({
    title: '控制面板', app: 'control', w: 500, h: 380, mem: 72,
    x: opts && opts.x, y: opts && opts.y,
    menu: [
      { label: '设置(S)', items: [{ label: '退出', fn: function () { win.close(); } }] },
      { label: '帮助(H)', items: [{ label: '帮助主题', key: 'F1', fn: function () { W.launch('help', { topic: 'control' }); } }] }
    ]
  });

  var wrap = W.el('div');
  wrap.style.position = 'relative';
  wrap.style.height = '100%';
  win.body.appendChild(wrap);

  var left = W.el('div');
  left.style.position = 'absolute';
  left.style.left = '0'; left.style.top = '0'; left.style.bottom = '0';
  left.style.width = '126px';
  left.style.padding = '6px 4px';
  left.style.borderRight = '1px solid #808080';
  wrap.appendChild(left);

  var right = W.el('div');
  right.style.position = 'absolute';
  right.style.left = '132px'; right.style.right = '0'; right.style.top = '0'; right.style.bottom = '0';
  right.style.overflow = 'auto';
  right.style.padding = '8px 10px';
  wrap.appendChild(right);

  var pages = [
    ['显示', pageDisplay],
    ['鼠标/键盘', pageInput],
    ['日期/时间', pageTime],
    ['协议与隐私', pageLegal],
    ['数据管理', pageData],
    ['更新公告', pageUpdate],
    ['关于本机', pageAbout]
  ];

  var cur = null;
  for (var i = 0; i < pages.length; i++) {
    (function (p, idx) {
      var b = W.el('div');
      b.style.padding = '5px 6px';
      b.style.cursor = 'default';
      b.style.border = '1px solid transparent';
      b.innerHTML = '<span style="display:inline-block;width:16px">◼</span>' + W.esc(p[0]);
      b.onclick = function () { go(idx); };
      left.appendChild(b);
      p._node = b;
    })(pages[i], i);
  }

  function go(idx) {
    cur = idx;
    for (var j = 0; j < pages.length; j++) {
      var n = pages[j]._node;
      n.style.background = (j === idx) ? '#000080' : '';
      n.style.color = (j === idx) ? '#fff' : '';
    }
    right.innerHTML = '';
    pages[idx][1](right);
  }

  function pageDisplay(el) {
    var wall = W.get('wall.color', '#008080');
    el.innerHTML = '<h3 style="margin:0 0 8px;font-size:13px">桌面外观</h3>' +
      '<div style="margin-bottom:6px">桌面颜色：</div>';
    var colors = ['#008080', '#000080', '#004040', '#400040', '#004000', '#404040', '#006060', '#800040'];
    var row = W.el('div');
    for (var i = 0; i < colors.length; i++) {
      (function (c) {
        var s = W.el('div');
        s.style.display = 'inline-block';
        s.style.width = '26px';
        s.style.height = '22px';
        s.style.marginRight = '4px';
        s.style.background = c;
        s.style.border = '2px solid';
        s.style.borderColor = (c === wall) ? '#000' : '#dfdfdf #404040 #404040 #dfdfdf';
        s.onclick = function () { W.set('wall.color', c); W.applyWallpaper(); pageRefresh(el); };
        row.appendChild(s);
      })(colors[i]);
    }
    el.appendChild(row);

    var pats = [['无', 'none'], ['点阵', 'dots'], ['斜线', 'lines'], ['网格', 'grid']];
    var p2 = W.el('div');
    p2.style.marginTop = '10px';
    p2.innerHTML = '<div style="margin-bottom:4px">背景图案：</div>';
    var sel = W.el('select', 'txt');
    for (var k = 0; k < pats.length; k++) {
      var o = W.el('option');
      o.value = pats[k][1];
      o.text = pats[k][0];
      if (W.get('wall.pattern', 'none') === pats[k][1]) o.selected = true;
      sel.appendChild(o);
    }
    sel.onchange = function () { W.set('wall.pattern', sel.value); W.applyWallpaper(); };
    p2.appendChild(sel);
    el.appendChild(p2);

    var snapBox = W.el('div');
    snapBox.style.marginTop = '10px';
    snapBox.style.lineHeight = '20px';
    snapBox.innerHTML = '<div style="margin-bottom:4px">图标排列：</div>' +
      '<label><input type="checkbox" id="cp_snap"' + (W.snap.on() ? ' checked' : '') + '> 拖动时对齐到网格</label><br>' +
      '<label><input type="checkbox" id="cp_guide"' + (W.snap.guide() ? ' checked' : '') + '> 拖动时显示参考线</label>';
    el.appendChild(snapBox);

    var info = W.el('div');
    info.style.marginTop = '12px';
    info.style.color = '#404040';
    info.style.lineHeight = '19px';
    info.innerHTML = '窗口边距、字号与配色遵循 Windows 3.1 原版风格；移动端会自动放大标题栏按钮以便触摸。<br>' +
      '关掉“对齐到网格”后，桌面图标和组窗口内的程序项可以停在任意位置；参考线是拖动时那两条蓝色虚线。';
    el.appendChild(info);

    var applySnap = W.el('button', 'btn');
    applySnap.innerHTML = '应用排列设置';
    applySnap.style.marginTop = '8px';
    applySnap.onclick = function () {
      W.snap.set({ on: W.$('cp_snap').checked, guide: W.$('cp_guide').checked });
      W.toast('图标排列设置已保存');
    };
    el.appendChild(applySnap);
  }

  function pageRefresh(el) {
    /* 重绘当前页 */
    var i = cur;
    if (i == null) return;
    el.innerHTML = '';
    pages[i][1](el);
  }

  function pageInput(el) {
    el.innerHTML = '<h3 style="margin:0 0 8px;font-size:13px">鼠标 / 键盘</h3>' +
      '<div style="line-height:20px">双击速度：只影响组图标与桌面图标的双击间隔判定，浏览器不提供系统级设置。</div>' +
      '<div style="margin-top:8px">双击间隔（毫秒）：<input id="cp_dbl" class="txt" style="width:70px" value="' + W.esc(W.get('dbl', '400')) + '"></div>' +
      '<div style="margin-top:8px;line-height:20px">触摸设备：窗口可拖动标题栏移动，右下角拖动缩放；长按图标不会弹出菜单（避免与系统菜单冲突）。</div>';
    var b = W.el('button', 'btn');
    b.innerHTML = '应用';
    b.style.marginTop = '8px';
    b.onclick = function () {
      var v = parseInt(W.$('cp_dbl').value, 10);
      if (isNaN(v) || v < 150 || v > 1200) { W.alert('鼠标', '请输入 150–1200 之间的数值。'); return; }
      W.set('dbl', String(v));
      W.alert('鼠标', '已保存：' + v + ' 毫秒');
    };
    el.appendChild(b);
  }

  function pageTime(el) {
    var d = new Date();
    el.innerHTML = '<h3 style="margin:0 0 8px;font-size:13px">日期 / 时间</h3>' +
      '<div style="line-height:22px">' +
      '当前时间：<b>' + W.dateStr(d) + ':' + W.pad(d.getSeconds(), 2) + '</b><br>' +
      '时区：' + (d.getTimezoneOffset() / -60) + ' 小时（UTC' + (d.getTimezoneOffset() <= 0 ? '+' : '') + (d.getTimezoneOffset() / -60) + '）<br>' +
      '时间来自你的设备，网页无法修改系统时间。' +
      '</div>' +
      '<div style="margin-top:10px;color:#404040">设置 → 日期/时间 在原生版里会打开控制面板小程序，这里直接显示系统时间与日期格式示例。</div>';
  }

  function pageLegal(el) {
    el.innerHTML = '<h3 style="margin:0 0 8px;font-size:13px">协议与隐私</h3>' +
      '<div style="line-height:20px">' +
      '已同意的用户协议版本：<b>' + W.esc(W.cookie.get('w31_agree') || '（未记录）') + '</b><br>' +
      '当前协议版本：<b>' + W.AGREEMENT + '</b><br>' +
      '当前程序版本：<b>' + W.VERSION + '</b><br>' +
      '公告已确认版本：<b>' + W.esc(W.cookie.get('w31_seen') || '（未记录）') + '</b>' +
      '</div>';
    var b1 = W.el('button', 'btn');
    b1.innerHTML = '重新阅读协议';
    b1.style.marginTop = '10px';
    b1.onclick = function () { W.showAgreement(true); };
    el.appendChild(b1);

    var b2 = W.el('button', 'btn');
    b2.innerHTML = '重新查看更新公告';
    b2.style.marginLeft = '6px';
    b2.onclick = function () { W.showChangelog(true); };
    el.appendChild(b2);
  }

  function pageData(el) {
    var u = W.fs.usage();
    el.innerHTML = '<h3 style="margin:0 0 8px;font-size:13px">数据管理</h3>' +
      '<div style="line-height:20px">本机身份：<b>' + W.uid + '</b><br>' +
      '存储后端：<b>' + ({ local: 'localStorage', ud: 'userData', cookie: 'cookie' }[W.store.kind()]) + '</b><br>' +
      '文档数：' + u.count + ' 个，共 ' + u.bytes + ' 字节<br>' +
      '窗口会话：' + (W.load('session', []) || []).length + ' 个窗口被记住</div>';

    var row = W.el('div');
    row.style.marginTop = '10px';

    var b1 = W.el('button', 'btn');
    b1.innerHTML = '导出数据';
    b1.onclick = function () {
      var dump = {
        uid: W.uid, version: W.VERSION, agreement: W.cookie.get('w31_agree'),
        groups: W.pm.groups(), files: W.fs.list('C'), trash: W.fs.trash()
      };
      W.dialog({
        title: '导出数据', w: 460, h: 300,
        html: '<div style="margin-bottom:6px">复制下面全部内容即可备份：</div><textarea id="cp_dump" class="txt" style="width:98%;height:190px;font-family:monospace;font-size:11px"></textarea>',
        buttons: [{ label: '关闭' }]
      });
      setTimeout(function () { W.$('cp_dump').value = W.json.stringify(dump); }, 50);
    };
    row.appendChild(b1);

    var b2 = W.el('button', 'btn');
    b2.innerHTML = '清除本机数据';
    b2.style.marginLeft = '6px';
    b2.onclick = function () {
      W.confirm('清除数据', '将删除本机身份下的全部文档、分组和设置，并让协议 cookie 失效，需要重新同意。继续吗？', function () {
        var keys = W.store.all(W.uid + '.');
        for (var i = 0; i < keys.length; i++) W.store.del(keys[i].replace(/^w31\./, ''));
        W.cookie.del('w31_agree');
        W.cookie.del('w31_seen');
        location.reload();
      });
    };
    row.appendChild(b2);

    var b3 = W.el('button', 'btn');
    b3.innerHTML = '切换用户';
    b3.style.marginLeft = '6px';
    b3.onclick = function () {
      W.confirm('切换用户', '将换成一个全新的本机身份（相当于另一台电脑的桌面），当前数据会保留但要切回来才能看到。继续吗？', function () {
        W.store.del('uid');
        location.reload();
      });
    };
    row.appendChild(b3);
    el.appendChild(row);
  }

  function pageUpdate(el) {
    el.innerHTML = '<h3 style="margin:0 0 8px;font-size:13px">更新公告</h3>' +
      '<div style="line-height:20px">当前版本 <b>' + W.VERSION + '</b>（' + W.BUILD_DATE + '）<br>' +
      '公告是否已确认：' + (W.cookie.get('w31_seen') === W.VERSION ? '<b>已确认（本版本不再弹出）</b>' : '未确认') + '</div>';
    var b = W.el('button', 'btn');
    b.innerHTML = '查看本版本公告';
    b.style.marginTop = '10px';
    b.onclick = function () { W.showChangelog(true); };
    el.appendChild(b);
  }

  function pageAbout(el) {
    el.innerHTML = '<h3 style="margin:0 0 8px;font-size:13px">关于本机</h3>' +
      '<div style="line-height:20px">' +
      '程序版本：' + W.VERSION + '<br>' +
      '构建：' + W.BUILD_DATE + '<br>' +
      '浏览器：' + W.esc(navigator.userAgent) + '<br>' +
      '屏幕：' + W.viewport().w + '×' + W.viewport().h + '<br>' +
      '平台标记：' + (W.ua.ie ? 'IE' + W.ua.ie : '') + (W.ua.ios ? ' iOS' : '') + (W.ua.android ? ' Android' : '') + (W.ua.touch ? ' 触摸' : ' 鼠标') +
      '</div>';
  }

  go(0);
  return win;
};

/* ==================== 文件管理器 ==================== */
W.apps.files = function (opts) {
  var vp0 = W.viewport();
  var narrow = vp0.w < 600;
  var curDrive = W.get('fm.drive', 'C');
  var win = W.createWin({
    title: '文件管理器', app: 'files', w: narrow ? 486 : 720, h: narrow ? 400 : 420, mem: 96,
    x: opts && opts.x, y: opts && opts.y, data: { key: curDrive },
    menu: [
      {
        label: '文件(F)', items: [
          { label: '新建文本…', fn: function () { newFile(); } },
          { label: '新建文件夹…', fn: function () { newDir(); } },
          { label: '打开', id: 'fm.open', fn: function () { openSel(); } },
          '-',
          { label: '复制到另一窗格', id: 'fm.copy', fn: function () { transfer('copy'); } },
          { label: '移动到另一窗格', id: 'fm.move', fn: function () { transfer('move'); } },
          '-',
          { label: '删除', key: 'Del', id: 'fm.del', fn: function () { delSel(); } },
          { label: '重命名…', id: 'fm.ren', fn: function () { renSel(); } },
          { label: '属性…', id: 'fm.prop', fn: function () { prop(); } },
          '-',
          { label: '查找…', key: 'F3', fn: function () { findDlg(); } },
          '-',
          { label: '退出', fn: function () { win.close(); } }
        ]
      },
      {
        label: '磁盘(D)', items: [
          { label: 'C: 本机文档', fn: function () { setDrive('C'); } },
          { label: 'A: 软盘区', fn: function () { setDrive('A'); } },
          '-',
          { label: '格式化 A: …', id: 'fm.fmta', fn: function () { formatA(); } },
          { label: '磁盘空间…', id: 'fm.space', fn: function () { spaceDlg(); } },
          '-',
          { label: '网络驱动器…', fn: function () { netDisabled(); } },
          { label: '共享目录…', fn: function () { netDisabled(); } }
        ]
      },
      {
        label: '查看(V)', items: [
          { label: '刷新', key: 'F5', fn: function () { renderAll(); } },
          { label: '双窗格', id: 'fm.dual', fn: function () { toggleDual(); } },
          { label: '目录树', id: 'fm.tree', fn: function () { toggleTree(); } },
          '-',
          { label: '显示字节数', id: 'fm.size', fn: function () { showSize = !showSize; renderAll(); } },
          { label: '显示隐藏文件', id: 'fm.hid', fn: function () { showHidden = !showHidden; W.set('fm.showHidden', showHidden ? '1' : '0'); renderAll(); } },
          { label: '按名称排序', fn: function () { sortMode = 'name'; renderAll(); } },
          { label: '按大小排序', fn: function () { sortMode = 'size'; renderAll(); } },
          { label: '按时间排序', fn: function () { sortMode = 'time'; renderAll(); } }
        ]
      },
      { label: '帮助(H)', items: [{ label: '帮助主题', key: 'F1', fn: function () { W.launch('help', { topic: 'files' }); } }] }
    ]
  });

  var showSize = true, sortMode = 'name';
  var showHidden = (W.get('fm.showHidden', '0') === '1');
  var dual = !narrow, treeOn = !narrow;
  var active = 0;
  var panes = [{ dir: '', sel: null }, { dir: '', sel: null }];
  var expanded = {};

  var wrap = W.el('div');
  wrap.style.position = 'relative';
  wrap.style.height = '100%';
  win.body.appendChild(wrap);

  var tree = W.el('div');
  tree.style.position = 'absolute';
  tree.style.left = '0'; tree.style.top = '0'; tree.style.bottom = '22px';
  tree.style.overflow = 'auto';
  tree.style.background = '#fff';
  tree.style.borderRight = '1px solid #808080';
  tree.style.padding = '4px 2px';
  tree.style.fontSize = '11px';
  wrap.appendChild(tree);

  var paneEls = [], listEls = [], headEls = [];
  var k;
  for (k = 0; k < 2; k++) {
    var pe = W.el('div');
    pe.style.position = 'absolute';
    pe.style.top = '0'; pe.style.bottom = '22px';
    pe.style.background = '#fff';
    pe.style.overflow = 'auto';
    var hd = W.el('div');
    hd.style.cssText = 'position:sticky;top:0;background:#c0c0c0;border-bottom:1px solid #808080;padding:3px 5px;font-size:11px;font-weight:bold;white-space:nowrap;overflow:hidden;';
    pe.appendChild(hd);
    var le = W.el('div');
    le.style.cssText = 'padding:0;';
    pe.appendChild(le);
    wrap.appendChild(pe);
    paneEls.push(pe); listEls.push(le); headEls.push(hd);
  }

  /* 清单第 9 项：选中状态、视图开关统一在一处给出 */
  win.menuState = function () {
    var p = panes[active] || panes[0];
    var has = !!p.sel;
    return {
      'fm.open': { dis: !has },
      'fm.copy': { dis: !has },
      'fm.move': { dis: !has },
      'fm.del': { dis: !has },
      'fm.ren': { dis: !has },
      'fm.prop': { dis: !has },
      'fm.dual': { chk: dual },
      'fm.tree': { chk: treeOn },
      'fm.size': { chk: showSize },
      'fm.hid': { chk: showHidden },
      'fm.fmta': { dis: curDrive !== 'A' }
    };
  };

  var sbar = W.el('div', 'sbar');
  sbar.innerHTML = '<span id="fm_st1">C:\\</span><span id="fm_st2"></span>';
  wrap.appendChild(sbar);

  function layout() {
    var vp = W.viewport(), treeW = treeOn ? (vp.w < 600 ? 96 : 132) : 0;
    var avail = Math.max(120, win.w - 4 - treeW - 2);
    var pw = dual ? Math.floor((avail - 6) / 2) : avail;
    tree.style.display = treeOn ? 'block' : 'none';
    tree.style.width = treeW + 'px';
    paneEls[0].style.left = treeW + 'px';
    paneEls[0].style.width = pw + 'px';
    paneEls[0].style.display = 'block';
    paneEls[1].style.display = dual ? 'block' : 'none';
    paneEls[1].style.left = (treeW + pw + 6) + 'px';
    paneEls[1].style.width = pw + 'px';
    paneEls[1].style.borderLeft = dual ? '1px solid #808080' : 'none';
    if (!dual) active = 0;
  }

  function netDisabled() {
    W.alert('网络功能已停用', '本网页版按设计不提供网络共享、网络驱动器映射与共享目录功能。\n原生版中的这部分实现存在已知缺陷，网页端不再移植。');
  }

  function setDrive(d) {
    curDrive = d;
    W.set('fm.drive', d);
    panes[0].dir = ''; panes[1].dir = '';
    panes[0].sel = null; panes[1].sel = null;
    renderAll();
  }

  function toggleDual() {
    dual = !dual;
    layout(); renderAll();
  }

  function toggleTree() {
    treeOn = !treeOn;
    layout(); renderAll();
  }

  /* ---------- 目录树 ---------- */
  function treeRender() {
    if (!treeOn) { tree.innerHTML = ''; return; }
    tree.innerHTML = '';
    var root = W.el('div');
    root.innerHTML = '<b>我的电脑</b>';
    root.style.padding = '1px 2px';
    tree.appendChild(root);
    var drives = [{ id: 'C', t: 'C: 本机文档' }, { id: 'A', t: 'A: 软盘区' }], i;
    for (i = 0; i < drives.length; i++) {
      (function (dr) {
        var n = W.el('div');
        var on = (curDrive === dr.id);
        n.style.cssText = 'padding:2px 2px 2px 10px;cursor:default;' + (on ? 'background:#000080;color:#fff;' : '');
        n.innerHTML = (on ? '▾ ' : '▸ ') + W.esc(dr.t);
        n.onclick = function () {
          setDrive(dr.id);
          expanded[dr.id] = true;
          renderAll();
        };
        tree.appendChild(n);
        if (on) subTree('', dr.id, 1);
      })(drives[i]);
    }
    var tb = W.el('div');
    tb.style.cssText = 'padding:2px 2px 2px 10px;';
    tb.innerHTML = '　回收站';
    tb.onclick = function () { W.launch('trash'); };
    tree.appendChild(tb);
  }

  function subTree(dir, drive, depth) {
    var kids = W.fs.childDirs(dir, drive), i;
    for (i = 0; i < kids.length; i++) {
      (function (path) {
        var name = path.substring(path.lastIndexOf('\\') + 1);
        var key = drive + ':' + path;
        var row = W.el('div');
        var isOpen = !!expanded[key];
        var act = (curDrive === drive && (panes[active].dir === path));
        var mark = curDrive === drive ? (isOpen ? '▾ ' : '▸ ') : '· ';
        row.style.cssText = 'padding:1px 2px 1px ' + (10 + depth * 11) + 'px;cursor:default;white-space:nowrap;' +
          (act ? 'background:#000080;color:#fff;' : '');
        row.innerHTML = mark + W.esc(name);
        row.onclick = function () {
          expanded[key] = !isOpen;
          panes[active].dir = path;
          panes[active].sel = null;
          renderAll();
        };
        tree.appendChild(row);
        if (isOpen) subTree(path, drive, depth + 1);
      })(kids[i]);
    }
  }

  /* ---------- 窗格 ---------- */
  function childDirsOf(dir) { return W.fs.childDirs(dir, curDrive); }

  function paneFiles(p) {
    var arr = W.fs.dirList(p.dir, curDrive), i;
    var out = [];
    for (i = 0; i < arr.length; i++) {
      if (arr[i].isdir) continue;
      if (!showHidden && W.fs.isHidden && W.fs.isHidden(arr[i])) continue;
      out.push(arr[i]);
    }
    out.sort(function (a, b) {
      if (sortMode === 'size') return (b.text.length - a.text.length) || (a.name < b.name ? -1 : 1);
      if (sortMode === 'time') return (a.mtime < b.mtime ? 1 : a.mtime > b.mtime ? -1 : 0);
      return a.name < b.name ? -1 : a.name > b.name ? 1 : 0;
    });
    return out;
  }

  function renderPane(i) {
    if (i === 1 && !dual) return;
    var p = panes[i], el = paneEls[i], list = listEls[i], hd = headEls[i];
    var pathTxt = curDrive + ':\\' + (p.dir ? p.dir : '');
    hd.innerHTML = '<span style="float:right;cursor:default" id="fm_up' + i + '">上一级</span>' + W.esc(pathTxt);
    var up = W.$('fm_up' + i);
    if (up) up.onclick = function () {
      var d = p.dir;
      var k2 = d.lastIndexOf('\\');
      p.dir = k2 < 0 ? '' : d.substring(0, k2);
      p.sel = null;
      renderAll();
    };

    var dirs = childDirsOf(p.dir), arr = paneFiles(p), html = '', j;
    html += '<table class="tlist" cellspacing="0" cellpadding="0" style="width:100%">';
    for (j = 0; j < dirs.length; j++) {
      (function (path) {
        var nm = path.substring(path.lastIndexOf('\\') + 1);
        html += '<tr data-d="' + W.esc(path) + '"><td style="width:20px;text-align:center">▣</td><td>' + W.esc(nm) + '</td>' +
          '<td style="width:64px">&lt;目录&gt;</td><td style="width:96px"></td></tr>';
      })(dirs[j]);
    }
    for (j = 0; j < arr.length; j++) {
      html += '<tr data-n="' + W.esc(arr[j].name) + '"><td style="text-align:center">▤</td><td>' + W.esc(arr[j].name) + '</td>' +
        '<td>' + (showSize ? (arr[j].text.length + ' 字节') : '') + '</td><td>' + W.esc(arr[j].mtime) + '</td></tr>';
    }
    if (!dirs.length && !arr.length) html += '<tr><td colspan="4" style="padding:8px;color:#606060">（空）</td></tr>';
    html += '</table>';
    list.innerHTML = html;

    var trs = list.getElementsByTagName('tr');
    for (j = 0; j < trs.length; j++) {
      (function (tr) {
        var dn = tr.getAttribute('data-d'), fn = tr.getAttribute('data-n');
        if (!dn && !fn) return;
        tr.onclick = function () {
          active = i;
          p.sel = dn ? null : fn;
          p.selDir = dn || null;
          markAll();
        };
        if (fn && W.dnd) {
          /* 清单第 19 项：把文件行拖出去 */
          tr.onmousedown = function () { W.dnd.begin({ type: 'file', name: fn, drive: curDrive }); };
          tr.ondragstart = function () { return false; };
        }
        tr.ondblclick = function () {
          active = i;
          if (dn) { p.dir = dn; p.sel = null; p.selDir = null; renderAll(); }
          else { p.sel = fn; p.selDir = null; openSel(); }
        };
      })(trs[j]);
    }
    /* 点击窗格空白处切换活动窗格 */
    paneEls[i].onclick = function () { active = i; markAll(); };
    markAll();
  }

  function markAll() {
    var i, j;
    for (i = 0; i < (dual ? 2 : 1); i++) {
      var trs = listEls[i].getElementsByTagName('tr');
      for (j = 0; j < trs.length; j++) {
        var dn = trs[j].getAttribute('data-d'), fn = trs[j].getAttribute('data-n');
        var on = (panes[i].sel && fn === panes[i].sel) || (panes[i].selDir && dn === panes[i].selDir);
        if (dn || fn) {
          trs[j].style.background = on ? '#000080' : '';
          trs[j].style.color = on ? '#fff' : '';
        }
      }
      headEls[i].style.background = (active === i) ? '#a0a0a0' : '#c0c0c0';
    }
  }

  function status() {
    var sp = W.fs.space(curDrive), st1 = W.$('fm_st1'), st2 = W.$('fm_st2');
    if (st1) st1.innerHTML = W.esc(curDrive + ':\\' + (panes[active].dir || '') + '　' + sp.files + ' 个文件　' +
      (sp.bytes / 1024).toFixed(1) + ' KB / ' + (sp.cap >= 1048576 ? (sp.cap / 1048576).toFixed(0) + ' MB' : (sp.cap / 1024).toFixed(0) + ' KB'));
    if (st2) st2.innerHTML = '网页版 · 无网络共享';
  }

  function renderAll() {
    treeRender();
    renderPane(0);
    if (dual) renderPane(1);
    status();
  }

  /* ---------- 文件操作 ---------- */
  function curPane() { return panes[active]; }

  function needSel() {
    if (!curPane().sel) { W.alert('文件管理器', '请先选择一个文件。'); return false; }
    return true;
  }

  function openSel() {
    if (!needSel()) return;
    var rec = W.fs.findIn(curPane().dir, curPane().sel, curDrive);
    if (!rec) { W.alert('文件管理器', '文件不存在。'); return; }
    var app = W.assoc ? W.assoc.get(rec.name) : '';
    if (app) { W.launch(app, { key: rec.name }); return; }
    /* 没有关联：问一次，可顺便建立关联 */
    W.confirm('打开', '“' + rec.name + '”没有关联的程序。\n\n用记事本打开？', function () {
      W.launch('notepad', { key: rec.name });
    }, '用记事本打开');
  }

  function newFile() {
    W.prompt('新建文本', '文件名：', 'NEW.TXT', function (v) {
      v = W.trim(v).toUpperCase();
      if (!v) return;
      if (W.fs.findIn(curPane().dir, v, curDrive)) { W.alert('新建文本', '同名文件已存在。'); return; }
      W.fs.writeIn(curPane().dir, v, '', curDrive);
      renderAll();
    });
  }

  function newDir() {
    W.prompt('新建文件夹', '文件夹名：', 'NEWDIR', function (v) {
      v = W.trim(v).toUpperCase();
      if (!v) return;
      var p = curPane().dir;
      var full = p ? (p + '\\' + v) : v;
      if (!W.fs.mkdir(full, curDrive)) { W.alert('新建文件夹', '目录已存在或名称无效。'); return; }
      expanded[curDrive + ':' + p] = true;
      renderAll();
    });
  }

  function delSel() {
    if (!needSel()) return;
    var p = curPane();
    var rec = W.fs.findIn(p.dir, p.sel, curDrive);
    if (rec && W.fs.isRO(rec)) {
      W.alert('删除', '“' + p.sel + '”是只读文件，不能在文件管理器里删除。\n先在「文件 → 属性」取消“只读”。');
      return;
    }
    W.confirm('删除', '把“' + p.sel + '”放入回收站？', function () {
      if (!W.fs.delIn(p.dir, p.sel, curDrive)) { W.alert('删除', '删除失败（只读或已不存在）。'); return; }
      p.sel = null;
      renderAll();
    });
  }

  function renSel() {
    if (!needSel()) return;
    var p = curPane();
    W.prompt('重命名', '新名称：', p.sel, function (v) {
      v = W.trim(v).toUpperCase();
      if (!v) return;
      if (!W.fs.renameIn(p.dir, p.sel, v, curDrive)) { W.alert('重命名', '重命名失败（可能同名已存在）。'); return; }
      p.sel = v;
      renderAll();
    });
  }

  function prop() {
    var p = curPane();
    if (!p.sel) {
      W.alert('属性', '磁盘 ' + curDrive + ':\n位置：' + (p.dir || '\\') + '\n容量：' + (W.fs.space(curDrive).cap / 1024).toFixed(0) + ' KB');
      return;
    }
    var r = W.fs.findIn(p.dir, p.sel, curDrive);
    if (!r) return;
    var a = W.fs.at(r);
    var html = '<div style="line-height:19px">' +
      '名称：<b>' + W.esc(r.name) + '</b><br>' +
      '位置：' + W.esc(curDrive + ':\\' + (p.dir || '')) + '<br>' +
      '大小：' + (r.text ? r.text.length : 0) + ' 字节　修改时间：' + W.esc(r.mtime) + '<br>' +
      '属性：<b>' + W.fs.attrStr(r) + '</b>（R 只读 · H 隐藏 · A 存档）</div>' +
      '<div style="margin-top:8px;line-height:20px">' +
      '<label><input type="checkbox" id="at_ro"' + (a.ro ? ' checked' : '') + '> 只读（禁止修改、改名与删除）</label><br>' +
      '<label><input type="checkbox" id="at_hid"' + (a.hid ? ' checked' : '') + '> 隐藏（默认不在文件列表显示）</label><br>' +
      '<label><input type="checkbox" id="at_arc"' + (a.arc ? ' checked' : '') + '> 存档（内容改动后自动置位，备份后清除）</label>' +
      '</div>';
    W.dialog({
      title: '属性 - ' + r.name, html: html, w: 380, h: 236,
      buttons: [
        {
          label: '确定', pri: true, fn: function () {
            W.fs.setAttr(curDrive, p.dir, r.name, {
              ro: W.$('at_ro').checked, hid: W.$('at_hid').checked, arc: W.$('at_arc').checked
            });
            p.sel = W.$('at_hid').checked && !showHidden ? null : p.sel;
            renderAll();
          }
        },
        { label: '取消' }
      ]
    });
  }

  /* ---------- 复制 / 移动（带进度与冲突处理） ---------- */
  function transfer(mode) {
    if (!dual) { W.alert('双窗格', '请先在「查看」菜单里打开双窗格，才能复制到另一窗格。'); return; }
    /* 源窗格 = 有选中项的那个窗格（刚点完目标目录时活动窗格会切到目标侧） */
    var a = active;
    if (!panes[a].sel && panes[1 - a].sel) a = 1 - a;
    active = a;
    var p = panes[a];
    if (!p.sel) { W.alert('文件管理器', '请先在某个窗格里选择一个文件。'); return; }
    var src = W.fs.findIn(p.dir, p.sel, curDrive);
    if (!src) { W.alert('文件管理器', '文件不存在。'); return; }
    var other = panes[1 - a];
    if (other.dir === p.dir) { W.alert(mode === 'copy' ? '复制' : '移动', '目标窗格与源窗格是同一个目录。'); return; }
    var exist = W.fs.findIn(other.dir, src.name, curDrive);
    if (exist) { conflict(mode, src, other, exist); return; }
    runTransfer(mode, src, other, false);
  }

  function conflict(mode, src, other, exist) {
    W.dialog({
      title: '确认文件替换',
      w: 360,
      html: W.esc('目标目录已存在同名文件：\n' + curDrive + ':\\' + (other.dir ? other.dir + '\\' : '') + src.name +
        '\n\n已存在：' + (exist.text ? exist.text.length : 0) + ' 字节，修改时间：' + exist.mtime +
        '\n将被：' + (src.text ? src.text.length : 0) + ' 字节，修改时间：' + src.mtime + ' 覆盖'),
      buttons: [
        { label: '是（覆盖）', pri: true, fn: function () { runTransfer(mode, src, other, true); } },
        { label: '否（跳过）' },
        { label: '取消' }
      ]
    });
  }

  function existSize(rec) { return rec.text ? rec.text.length : 0; }

  function runTransfer(mode, src, other, overwrite) {
    var dlg = W.dialog({
      title: mode === 'copy' ? '正在复制…' : '正在移动…',
      w: 340,
      html: '<div id="tr_msg" style="font-size:11px;line-height:16px">' +
        W.esc(src.name + '  →  ' + curDrive + ':\\' + (other.dir ? other.dir + '\\' : '')) + '</div>' +
        '<div class="prog"><i id="tr_bar" style="width:0%"></i></div>',
      buttons: [{ label: '取消', keep: true, fn: function () { aborted = true; } }]
    });
    var aborted = false, tick = 0;
    function step() {
      if (aborted) { dlg.close(true); W.toast('已取消'); return; }
      tick += 10;
      var bar = W.$('tr_bar'), msg = W.$('tr_msg');
      if (bar) bar.style.width = Math.min(100, tick) + '%';
      if (msg) msg.innerHTML = W.esc(src.name + '  →  ' + (other.dir || '\\')) + '　' + Math.min(100, tick) + '%';
      if (tick < 100) { setTimeout(step, 45); return; }
      var nr = mode === 'copy' ? W.fs.copyTo(src, curDrive, other.dir, src.name, overwrite)
        : W.fs.moveTo(src, curDrive, other.dir, src.name, overwrite);
      dlg.close(true);
      if (!nr) { W.alert(mode === 'copy' ? '复制' : '移动', '操作失败（目标文件可能已存在）。'); return; }
      if (mode === 'move') panes[active].sel = null;
      renderAll();
      W.toast(mode === 'copy' ? '已复制 1 个文件' : '已移动 1 个文件');
    }
    setTimeout(step, 60);
  }

  /* ---------- 磁盘空间 ---------- */
  function spaceDlg() {
    var spC = W.fs.space('C'), spA = W.fs.space('A');
    function bar(sp, label) {
      var pct = Math.min(100, Math.round(sp.bytes / sp.cap * 100));
      return '<div style="margin-bottom:8px"><b>' + label + '</b><div class="prog"><i style="width:' + pct + '%"></i></div>' +
        '<div style="font-size:11px;line-height:15px">已用 ' + (sp.bytes / 1024).toFixed(1) + ' KB / ' +
        (sp.cap / 1024).toFixed(0) + ' KB（' + pct + '%），剩余 ' + ((sp.cap - sp.bytes) / 1024).toFixed(1) + ' KB<br>' +
        '文件 ' + sp.files + ' 个，目录 ' + sp.dirs + ' 个</div></div>';
    }
    W.dialog({
      title: '磁盘空间', w: 380,
      html: bar(spC, 'C: 本机文档（虚拟 2.0 MB）') + bar(spA, 'A: 软盘区（虚拟 1.44 MB）') +
        '<div style="font-size:11px;color:#404040">容量是网页版的虚拟配额，文件内容实际保存在浏览器本地存储里；' +
        '存满时请删除大文件或清空回收站。</div>',
      buttons: [{ label: '确定', pri: true }]
    });
  }

  function formatA() {
    W.confirm('格式化 A:', '将清空 A: 软盘区的全部文件与目录（网页虚拟软盘，不会影响本机磁盘）。继续吗？', function () {
      W.fs.format('A');
      panes[0].dir = ''; panes[0].sel = null;
      panes[1].dir = ''; panes[1].sel = null;
      renderAll();
      W.toast('A: 已格式化');
    });
  }

  /* ---------- 查找（F3） ---------- */
  function wildMatch(name, pat) {
    pat = String(pat || '*.*').toUpperCase();
    if (pat === '*.*' || pat === '*') return true;
    var re = '', i, ch;
    for (i = 0; i < pat.length; i++) {
      ch = pat.charAt(i);
      if (ch === '*') re += '.*';
      else if (ch === '?') re += '.';
      else if ('\\^$.|+()[]{}'.indexOf(ch) >= 0) re += '\\' + ch;
      else re += ch;
    }
    return new RegExp('^' + re + '$').test(String(name).toUpperCase());
  }

  function findDlg() {
    var d = W.dialog({
      title: '查找 - ' + curDrive + ':', w: 460, h: 340,
      buttons: [{ label: '开始查找', pri: true, keep: true, fn: function () { doFind(d); } }, { label: '关闭' }],
      html: '<div style="line-height:22px">名称：<input id="fn_name" class="txt" style="width:140px" value="*.*">' +
        '　包含文字：<input id="fn_text" class="txt" style="width:130px"></div>' +
        '<div style="line-height:22px">范围：<select id="fn_scope" class="txt">' +
        '<option value="cur">当前驱动器（' + curDrive + ':）</option><option value="all">所有驱动器</option></select>' +
        '　<label><input type="checkbox" id="fn_sub" checked> 含子目录</label></div>' +
        '<div id="fn_res" style="height:170px;overflow:auto;background:#fff;border:1px solid #808080;font-size:11px"></div>'
    });
  }

  function doFind(d) {
    var nm = W.$('fn_name').value, tx = W.$('fn_text').value;
    var scope = W.$('fn_scope').value, sub = W.$('fn_sub').checked;
    var res = W.fs.search({ drive: scope === 'all' ? '' : curDrive, dir: curPane().dir, name: nm, text: tx, sub: sub });
    var box = W.$('fn_res'), i, html = '';
    if (!res.length) html = '<div style="padding:6px;color:#606060">没有找到匹配的文件。</div>';
    else {
      html = '<table class="tlist" style="width:100%" cellspacing="0" cellpadding="0">';
      for (i = 0; i < res.length; i++) {
        html += '<tr data-i="' + i + '"><td style="width:18px;text-align:center">▤</td><td>' + W.esc(res[i].name) + '</td>' +
          '<td style="width:120px">' + W.esc(res[i].drive + ':\\' + (res[i].dir || '')) + '</td>' +
          '<td style="width:78px">' + (res[i].text ? res[i].text.length : 0) + ' 字节</td></tr>';
      }
      html += '</table>';
    }
    box.innerHTML = html;
    var trs = box.getElementsByTagName('tr');
    for (i = 0; i < trs.length; i++) {
      (function (tr) {
        var idx = tr.getAttribute('data-i');
        if (idx == null) return;
        var rec = res[parseInt(idx, 10)];
        tr.onclick = function () { rec.selOn = true; };
        tr.ondblclick = function () {
          if (curDrive !== rec.drive) setDrive(rec.drive);
          panes[0].dir = rec.dir || '';
          panes[0].sel = rec.name;
          active = 0;
          renderAll();
          W.launch('notepad', { key: rec.name });
        };
      })(trs[i]);
    }
    d.focus();
    W.toast('找到 ' + res.length + ' 个文件');
  }

  /* 测试/自动化钩子：定位窗格、执行复制移动（与菜单同一套代码路径） */
  win.data.fmApi = {
    setPane: function (i, dir, s) { panes[i].dir = dir || ''; panes[i].sel = s || null; active = i; renderAll(); },
    transfer: transfer,
    panes: panes,
    dual: function () { return dual; },
    state: function () { return active + '|' + panes[0].dir + '/' + panes[0].sel + '|' + panes[1].dir + '/' + panes[1].sel; },
    setDual: function (v) { dual = !!v; layout(); renderAll(); }
  };

  win.onResize = function () { layout(); };
  layout();
  renderAll();
  W.winObservers.push(renderAll);
  /* 自测钩子：选中项 / 打开属性对话框（无菜单点击也能验） */
  win.data.prop = prop;
  win.data.sel = function () { var p2 = panes[active]; return p2.sel ? (p2.dir + '|' + p2.sel) : ''; };
  return win;
};

/* ==================== 回收站 ==================== */
W.apps.trash = function (opts) {
  var win = W.createWin({
    title: '回收站', app: 'trash', w: 440, h: 300, mem: 32,
    x: opts && opts.x, y: opts && opts.y,
    menu: [
      { label: '文件(F)', items: [
        { label: '还原', fn: function () { restore(); } },
        { label: '清空回收站', fn: function () { empty(); } },
        { label: '退出', fn: function () { win.close(); } }
      ] },
      {
        label: '选项(O)', items: [
          { label: '设置容量上限…', fn: function () { setCap(); } },
          { label: '立即按上限清理', fn: function () { doTrim(); } }
        ]
      },
      { label: '帮助(H)', items: [{ label: '帮助主题', key: 'F1', fn: function () { W.launch('help', { topic: 'trash' }); } }] }
    ]
  });

  var wrap = W.el('div');
  wrap.style.padding = '4px';
  win.body.appendChild(wrap);

  /* 清单第 20 项：容量上限（超出自动清理最旧项目） */
  var capBar = W.el('div');
  capBar.style.cssText = 'padding:2px 0 5px;font-size:11px;color:#000;';
  wrap.appendChild(capBar);

  var box = W.el('div', 'sunken');
  box.style.height = '172px';
  box.style.overflow = 'auto';
  box.style.background = '#fff';
  wrap.appendChild(box);

  var btns = W.el('div');
  btns.style.paddingTop = '6px';
  wrap.appendChild(btns);

  var b1 = W.el('button', 'btn');
  b1.innerHTML = '还原';
  b1.onclick = restore;
  btns.appendChild(b1);

  var b2 = W.el('button', 'btn');
  b2.innerHTML = '清空回收站';
  b2.style.marginLeft = '6px';
  b2.onclick = empty;
  btns.appendChild(b2);

  var sel = -1;

  function render() {
    var t = W.fs.trash(), i, html = '<table class="tlist" style="width:100%" cellspacing="0" cellpadding="0">';
    for (i = 0; i < t.length; i++) {
      html += '<tr' + (i === sel ? ' class="on"' : '') + ' data-i="' + i + '"><td style="width:22px;text-align:center">▤</td><td>' + W.esc(t[i].name) + '</td><td style="width:120px">' + W.esc(t[i].deleted) + '</td></tr>';
    }
    if (!t.length) html += '<tr><td style="padding:10px;color:#606060">回收站是空的。</td></tr>';
    html += '</table>';
    box.innerHTML = html;
    var sp = W.fs.trashSpace();
    var pct = sp.cap ? Math.min(100, Math.round(sp.bytes * 100 / sp.cap)) : 0;
    capBar.innerHTML = '占用 ' + (sp.bytes / 1024).toFixed(1) + ' KB / 上限 ' + (sp.cap / 1024).toFixed(0) + ' KB（' + sp.count + ' 项）' +
      '<div style="height:8px;border:1px solid #808080;background:#fff;margin-top:3px">' +
      '<div style="height:100%;width:' + pct + '%;background:' + (pct > 85 ? '#800000' : '#000080') + '"></div></div>' +
      '<div style="color:#404040;margin-top:2px">超出上限时会自动清掉最旧的项目（先入先出）。</div>';
    var trs = box.getElementsByTagName('tr');
    for (i = 0; i < trs.length; i++) {
      (function (tr) {
        var idx = tr.getAttribute('data-i');
        if (idx == null) return;
        tr.onclick = function () { sel = parseInt(idx, 10); render(); };
        tr.ondblclick = function () { sel = parseInt(idx, 10); restore(); };
      })(trs[i]);
    }
  }

  function restore() {
    if (sel < 0) { W.alert('回收站', '请先选择一项。'); return; }
    if (!W.fs.restore(sel)) { W.alert('回收站', '还原失败。'); return; }
    sel = -1;
    render();
    W.onWinChange();
  }

  function empty() {
    W.confirm('清空回收站', '清空后无法恢复，确定吗？', function () {
      W.fs.emptyTrash();
      sel = -1;
      render();
    });
  }

  function setCap() {
    W.prompt('回收站容量', '上限（KB）：', String(Math.round(W.fs.trashCap() / 1024)), function (v) {
      var kb = parseInt(v, 10);
      if (isNaN(kb) || kb < 4) { W.alert('回收站', '请输入不小于 4 KB 的数值。'); return; }
      W.fs.setTrashCap(kb * 1024);
      sel = -1;
      render();
    });
  }

  function doTrim() {
    var n = W.fs.trimTrash();
    sel = -1;
    render();
    if (!n) W.alert('回收站', '当前占用没有超过上限，无需清理。');
  }

  render();
  return win;
};

/* ==================== 窗口日志 ==================== */
W.apps.log = function (opts) {
  var win = W.createWin({
    title: '窗口操作日志', app: 'log', w: 520, h: 320, mem: 24,
    x: opts && opts.x, y: opts && opts.y,
    menu: [
      { label: '文件(F)', items: [
        { label: '清空', fn: function () { W.logBuf = []; render(); } },
        { label: '导出到文本框', fn: function () { exportLog(); } },
        { label: '关闭', fn: function () { win.close(); } }
      ] },
      { label: '选项(O)', items: [
        { label: '开关日志', fn: function () { toggle(); } }
      ] },
      { label: '帮助(H)', items: [{ label: '帮助主题', key: 'F1', fn: function () { W.launch('help', { topic: 'log' }); } }] }
    ]
  });

  var wrap = W.el('div');
  wrap.style.padding = '4px';
  win.body.appendChild(wrap);

  var head = W.el('div');
  head.style.padding = '0 0 4px';
  wrap.appendChild(head);

  var box = W.el('textarea', 'txt');
  box.style.width = '98%';
  box.style.height = '230px';
  box.style.fontFamily = '"Courier New",monospace';
  box.style.fontSize = '11px';
  box.style.background = '#fff';
  wrap.appendChild(box);

  function render() {
    head.innerHTML = '状态：<b>' + (W.logOn ? '已开启（同时输出到控制台）' : '仅内存记录') + '</b>　共 ' + W.logBuf.length + ' 条';
    box.value = W.logBuf.join('\r\n');
    box.scrollTop = box.scrollHeight;
  }

  function toggle() {
    W.logOn = !W.logOn;
    W.set('log.on', W.logOn ? '1' : '0');
    render();
  }

  function exportLog() {
    W.dialog({
      title: '导出日志', w: 460, h: 280,
      html: '复制下面内容：<br><textarea id="log_out" class="txt" style="width:98%;height:180px;font-family:monospace;font-size:11px"></textarea>',
      buttons: [{ label: '关闭' }]
    });
    setTimeout(function () { W.$('log_out').value = W.logBuf.join('\r\n'); }, 40);
  }

  W.winObservers.push(render);
  render();
  return win;
};
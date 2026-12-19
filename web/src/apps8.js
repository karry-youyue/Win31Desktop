/* ===================================================== apps8.js · 通讯三件套
   拨号网络 / 邮件客户端 / 新闻阅读器（清单第 44、45、46 项）
   说明：网页版没有后端，这三件都是**本地协议模拟**——
   电话簿、连接状态、TCP/IP 配置、收发件、订阅组、文章缓存全部存在本浏览器里，
   不建立任何网络连接、不做任何文件共享。                                    */

/* ---------------------------------------------------------------- 公共小工具 */
W.today = function () { return W.dateStr(); };

W.xlist = function () { return W.el('div'); };

/* ============================================================ 44 拨号网络 */
W.apps.dialup = function (opts) {
  opts = opts || {};
  var win = W.createWin({
    title: '拨号网络', app: 'dialup', w: 660, h: 460, mem: 118,
    x: opts.x, y: opts.y,
    menu: [
      { label: '连接(C)', items: [
        { label: '拨号…', fn: function () { dial(); } },
        { label: '断开', fn: function () { hangup(); } },
        { label: '重拨', fn: function () { redial(); } },
        '-', { label: '退出', fn: function () { win.close(); } }
      ] },
      { label: '编辑(E)', items: [
        { label: '新建电话簿项…', fn: function () { editEntry(-1); } },
        { label: '编辑选中项…', fn: function () { editEntry(sel()); } },
        { label: '删除选中项', fn: function () { delEntry(); } }
      ] },
      { label: '查看(V)', items: [
        { label: 'TCP/IP 配置…', fn: function () { tcpipDlg(); } },
        { label: '连接日志…', fn: function () { logDlg(); } },
        { label: '刷新', fn: function () { render(); } }
      ] },
      { label: '帮助(H)', items: [
        { label: '帮助主题', key: 'F1', fn: function () { W.launch('help', { topic: 'dialup' }); } }
      ] }
    ]
  });

  var entries = W.load('net.book', null);
  if (!entries) {
    entries = [
      { name: '我的 ISP（模拟）', number: '16300', user: 'guest', pass: 'guest', dns: '202.96.128.86' },
      { name: '公司拨号服务器', number: '0757-88888888', user: 'karry', pass: '', dns: '10.0.0.1' },
      { name: '校园网（模拟）', number: '9,0757-1234567', user: 'student', pass: '', dns: '10.10.0.2' }
    ];
  }
  var tcpip = W.load('net.tcpip', null) ||
    { ip: '192.168.0.10', mask: '255.255.255.0', gw: '192.168.0.1', dns1: '202.96.128.86', dns2: '8.8.8.8', dhcp: 1 };
  var conn = { on: 0, since: 0, speed: 0, ip: '', number: '' };
  var log = W.load('net.log', []);
  var pickIdx = 0, timer = null;

  var outer = W.el('div');
  outer.style.cssText = 'position:absolute;left:0;top:0;right:0;bottom:0;padding:8px;font-size:12px;';
  win.body.appendChild(outer);

  var top = W.el('div');
  top.style.cssText = 'font-weight:bold;margin-bottom:6px;';
  top.innerHTML = '电话簿';
  outer.appendChild(top);

  var listBox = W.el('div');
  listBox.style.cssText = 'border:1px solid #808080;background:#fff;height:120px;overflow:auto;';
  outer.appendChild(listBox);

  var mid = W.el('div');
  mid.style.cssText = 'margin-top:8px;';
  outer.appendChild(mid);

  var statusBox = W.el('div');
  statusBox.style.cssText = 'border:1px solid #808080;background:#fff;padding:8px;height:150px;overflow:auto;';
  mid.appendChild(statusBox);

  var btnBar = W.el('div');
  btnBar.style.cssText = 'margin-top:8px;';
  outer.appendChild(btnBar);

  function sel() { return pickIdx; }
  function cur() { return entries[pickIdx]; }

  function addLog(msg) {
    log.push({ t: W.dateStr(), m: msg });
    if (log.length > 200) log.shift();
    W.save('net.log', log);
    render();
  }

  function render() {
    var html = '', i;
    for (i = 0; i < entries.length; i++) {
      html += '<div data-i="' + i + '" style="padding:4px 6px;cursor:pointer;' +
        (i === pickIdx ? 'background:#000080;color:#fff;' : '') + '">' +
        W.esc(entries[i].name) + ' <span style="color:' + (i === pickIdx ? '#c0c0c0' : '#606060') + '">· ' +
        W.esc(entries[i].number) + '</span></div>';
    }
    listBox.innerHTML = html || '<div style="padding:6px;color:#606060">电话簿为空，用「编辑 → 新建电话簿项」添加。</div>';
    var els = listBox.getElementsByTagName('div'), k;
    for (k = 0; k < els.length; k++) {
      (function (el) {
        var ix = el.getAttribute && el.getAttribute('data-i');
        if (ix === null || ix === undefined) return;
        el.onclick = function () { pickIdx = parseInt(ix, 10); render(); };
        el.ondblclick = function () { pickIdx = parseInt(ix, 10); dial(); };
      })(els[k]);
    }

    var s = '';
    if (conn.on) {
      var sec = Math.floor((new Date().getTime() - conn.since) / 1000);
      s += '<div style="font-size:13px;color:#006000;font-weight:bold;margin-bottom:6px">● 已连接</div>';
      s += '<table style="font-size:12px;border-collapse:collapse">' +
        row('连接名', cur() ? cur().name : '—') +
        row('电话号码', conn.number || '—') +
        row('本机 IP', conn.ip || '—') +
        row('链路速率', conn.speed + ' bps（模拟）') +
        row('已连接时长', fmtDur(sec)) +
        row('DNS', tcpip.dns1 + (tcpip.dns2 ? ' / ' + tcpip.dns2 : '')) +
        '</table>';
    } else {
      s += '<div style="font-size:13px;color:#a00000;font-weight:bold;margin-bottom:6px">○ 未连接</div>';
      s += '<div style="line-height:1.6">这里模拟的是拨号上网：拨号会让状态从「正在拨号」走到「已连接」，' +
        '并记录速率、本机 IP 与在线时长。<br>网页版不发任何数据包，也不会访问任何服务器——' +
        '「上网」只是界面状态，用于复现 Windows 3.1 的操作手感。</div>';
      s += '<div style="margin-top:8px;color:#404040">最近一次：' + (log.length ? W.esc(log[log.length - 1].t + ' ' + log[log.length - 1].m) : '（暂无记录）') + '</div>';
    }
    statusBox.innerHTML = s;

    btnBar.innerHTML = '';
    if (conn.on) {
      mkBtn('断开', function () { hangup(); }, true);
      mkBtn('重拨', function () { redial(); });
    } else {
      mkBtn('拨号', function () { dial(); }, true);
      mkBtn('新建…', function () { editEntry(-1); });
      mkBtn('TCP/IP 配置…', function () { tcpipDlg(); });
    }
    mkBtn('连接日志…', function () { logDlg(); });
  }

  function row(k, v) {
    return '<tr><td style="padding:1px 12px 1px 0;color:#404040">' + k + '</td><td>' + W.esc(v) + '</td></tr>';
  }
  function fmtDur(sec) {
    var h = Math.floor(sec / 3600), m = Math.floor((sec % 3600) / 60), s2 = sec % 60;
    return (h ? h + ' 小时 ' : '') + m + ' 分 ' + s2 + ' 秒';
  }
  function mkBtn(txt, fn, pri) {
    var b = W.el('button', 'btn' + (pri ? ' pri' : ''));
    b.innerHTML = txt;
    b.style.marginRight = '6px';
    b.onclick = fn;
    btnBar.appendChild(b);
  }

  function dial() {
    if (conn.on) { W.alert('拨号网络', '已经连接，请先断开。'); return; }
    var e = cur();
    if (!e) { W.alert('拨号网络', '请先在电话簿里选一项，或新建一项。'); return; }
    if (!tcpip.dhcp && !tcpip.ip) { W.alert('拨号网络', 'TCP/IP 未配置：请先在「查看 → TCP/IP 配置」填好 IP。'); return; }
    addLog('开始拨号：' + e.name + '（' + e.number + '）');
    statusBox.innerHTML = '<div style="font-size:13px;color:#000080;font-weight:bold">正在拨号…</div>' +
      '<div style="margin-top:6px">' + W.esc(e.number) + '</div>' +
      '<div style="margin-top:6px;color:#404040">正在检测拨号音 → 正在拨号 → 正在验证用户名和密码 → 正在登录网络</div>';
    var step = 0;
    var stages = ['检测拨号音…', '正在拨号 ' + e.number + '…', '正在验证用户名和密码…', '正在登录网络…'];
    if (timer) clearInterval(timer);
    timer = setInterval(function () {
      step++;
      if (step <= stages.length) {
        statusBox.innerHTML = '<div style="font-size:13px;color:#000080;font-weight:bold">正在拨号…</div>' +
          '<div style="margin-top:6px">' + W.esc(stages[step - 1]) + '</div>' +
          '<div style="margin-top:10px;font-family:Courier New,monospace">' +
          new Array(step * 6 + 1).join('■') + '</div>';
        return;
      }
      clearInterval(timer); timer = null;
      conn.on = 1; conn.since = new Date().getTime();
      conn.speed = 33600 + Math.round(Math.random() * 22000);
      conn.ip = tcpip.dhcp ? ('10.0.' + (Math.round(Math.random() * 200) + 10) + '.' + (Math.round(Math.random() * 240) + 2)) : tcpip.ip;
      conn.number = e.number;
      addLog('连接成功：速率 ' + conn.speed + ' bps，本机 IP ' + conn.ip);
      render();
    }, 520);
  }

  function hangup() {
    if (!conn.on) { W.alert('拨号网络', '当前没有连接。'); return; }
    var d = Math.floor((new Date().getTime() - conn.since) / 1000);
    addLog('已断开：本次在线 ' + fmtDur(d));
    conn.on = 0; conn.since = 0; conn.ip = '';
    render();
  }

  function redial() {
    var e = cur();
    if (!e) { W.alert('拨号网络', '电话簿里没有选中项。'); return; }
    if (conn.on) hangup();
    addLog('重拨：' + e.name);
    dial();
  }

  function editEntry(ix) {
    var e = ix >= 0 ? entries[ix] : { name: '', number: '', user: '', pass: '', dns: '' };
    var html = '<table style="font-size:12px;width:100%">' +
      '<tr><td>名称</td><td><input id="dn" class="txt" style="width:100%" value="' + W.esc(e.name) + '"></td></tr>' +
      '<tr><td>电话号码</td><td><input id="dnum" class="txt" style="width:100%" value="' + W.esc(e.number) + '"></td></tr>' +
      '<tr><td>用户名</td><td><input id="du" class="txt" style="width:100%" value="' + W.esc(e.user) + '"></td></tr>' +
      '<tr><td>密码</td><td><input id="dp" class="txt" type="password" style="width:100%" value="' + W.esc(e.pass) + '"></td></tr>' +
      '</table>';
    W.dialog({
      title: ix >= 0 ? '编辑电话簿项' : '新建电话簿项', w: 380, h: 250, html: html,
      buttons: [
        { label: '保存', pri: true, fn: function () {
          var nm = W.trim(W.$('dn').value);
          if (!nm) { W.alert('拨号网络', '名称不能为空。'); return false; }
          var rec = { name: nm, number: W.trim(W.$('dnum').value), user: W.trim(W.$('du').value), pass: W.$('dp').value, dns: '' };
          if (ix >= 0) entries[ix] = rec; else { entries.push(rec); pickIdx = entries.length - 1; }
          W.save('net.book', entries);
          render();
          return true;
        } },
        { label: '取消' }
      ]
    });
  }

  function delEntry() {
    if (!entries.length) return;
    var e = cur();
    W.confirm('拨号网络', '删除电话簿项「' + e.name + '」？', function () {
      entries.splice(pickIdx, 1);
      if (pickIdx >= entries.length) pickIdx = entries.length - 1;
      if (pickIdx < 0) pickIdx = 0;
      W.save('net.book', entries);
      render();
    });
  }

  function tcpipDlg() {
    var html = '<div style="font-size:12px;line-height:1.8">' +
      '<label><input type="checkbox" id="dhcp"' + (tcpip.dhcp ? ' checked' : '') + '> 由服务器自动分配 IP（DHCP）</label><br>' +
      'IP 地址 <input id="tip" class="txt" size="16" value="' + W.esc(tcpip.ip) + '">　' +
      '子网掩码 <input id="tmask" class="txt" size="16" value="' + W.esc(tcpip.mask) + '"><br>' +
      '默认网关 <input id="tgw" class="txt" size="16" value="' + W.esc(tcpip.gw) + '"><br>' +
      '主 DNS <input id="td1" class="txt" size="16" value="' + W.esc(tcpip.dns1) + '">　' +
      '备用 DNS <input id="td2" class="txt" size="16" value="' + W.esc(tcpip.dns2) + '">' +
      '<div style="color:#404040;margin-top:6px">这些值只用于界面显示与日志，网页版不会真的去连接。</div></div>';
    W.dialog({
      title: 'TCP/IP 配置', w: 470, h: 250, html: html,
      buttons: [
        { label: '确定', pri: true, fn: function () {
          var ip = W.trim(W.$('tip').value);
          /* 清单第 4 项：走统一校验框架 */
          if (!W.valid.form([
            { el: W.$('tip'), label: 'IP 地址', value: ip, rules: [['req'], ['ip']] },
            { el: W.$('tmask'), label: '子网掩码', value: W.trim(W.$('tmask').value), rules: [['req'], ['mask']] },
            { el: W.$('tgw'), label: '默认网关', value: W.trim(W.$('tgw').value), rules: [['ip']], mark: false },
            { el: W.$('td1'), label: '主 DNS', value: W.trim(W.$('td1').value), rules: [['ip']] },
            { el: W.$('td2'), label: '备用 DNS', value: W.trim(W.$('td2').value), rules: [['ip']], mark: false }
          ])) return false;
          tcpip = {
            dhcp: W.$('dhcp').checked ? 1 : 0, ip: ip,
            mask: W.trim(W.$('tmask').value), gw: W.trim(W.$('tgw').value),
            dns1: W.trim(W.$('td1').value), dns2: W.trim(W.$('td2').value)
          };
          W.save('net.tcpip', tcpip);
          addLog('TCP/IP 配置已更新：' + (tcpip.dhcp ? 'DHCP' : ip));
          return true;
        } },
        { label: '取消' }
      ]
    });
  }

  function logDlg() {
    var html = '', i;
    if (!log.length) html = '<div style="color:#606060">暂无连接记录。</div>';
    else {
      html = '<div style="max-height:230px;overflow:auto;font-size:12px;font-family:Courier New,monospace">';
      for (i = log.length - 1; i >= 0; i--) html += W.esc(log[i].t) + '  ' + W.esc(log[i].m) + '<br>';
      html += '</div>';
    }
    W.dialog({
      title: '连接日志（最近 ' + log.length + ' 条）', w: 460, h: 320, html: html,
      buttons: [
        { label: '清空', fn: function () { log = []; W.save('net.log', log); render(); return true; } },
        { label: '关闭', pri: true }
      ]
    });
  }

  render();
  win.data.dialApi = {
    entries: function () { return entries; },
    state: function () { return { on: conn.on, ip: conn.ip, speed: conn.speed, log: log.length, pick: pickIdx }; },
    pick: function (i) { pickIdx = i; render(); },
    dial: function () { dial(); },
    tick: function () {
      /* 供测试推进：跳过动画，直接置为已连接 */
      if (timer) { clearInterval(timer); timer = null; }
      var e = cur();
      if (!e) return false;
      conn.on = 1; conn.since = new Date().getTime() - 65000;
      conn.speed = 48000; conn.ip = tcpip.dhcp ? '10.0.12.77' : tcpip.ip; conn.number = e.number;
      addLog('连接成功（测试推进）');
      render();
      return true;
    },
    hangup: function () { hangup(); },
    tcpip: function () { return tcpip; }
  };
  return win;
};

/* ========================================================== 45 邮件客户端 */
W.apps.mail = function (opts) {
  opts = opts || {};
  var win = W.createWin({
    title: '邮件', app: 'mail', w: 780, h: 520, mem: 180,
    x: opts.x, y: opts.y,
    menu: [
      { label: '文件(F)', items: [
        { label: '新建邮件…', fn: function () { compose(); } },
        { label: '发送/接收', key: 'F5', fn: function () { sendRecv(); } },
        '-', { label: '退出', fn: function () { win.close(); } }
      ] },
      { label: '编辑(E)', items: [
        { label: '地址簿…', fn: function () { addressBook(); } },
        { label: '规则…', fn: function () { rulesDlg(); } },
        { label: '删除选中邮件', fn: function () { delMsg(); } }
      ] },
      { label: '查看(V)', items: [
        { label: '收件箱', fn: function () { folder = 'in'; render(); } },
        { label: '发件箱', fn: function () { folder = 'out'; render(); } },
        { label: '已发送', fn: function () { folder = 'sent'; render(); } },
        { label: '已删除', fn: function () { folder = 'trash'; render(); } },
        '-', { label: '刷新', fn: function () { render(); } }
      ] },
      { label: '帮助(H)', items: [
        { label: '帮助主题', key: 'F1', fn: function () { W.launch('help', { topic: 'mail' }); } }
      ] }
    ]
  });

  var db = W.load('mail.db', null);
  if (!db) {
    db = {
      addr: [
        { name: '系统管理员', mail: 'postmaster@win31.local' },
        { name: '同事 · 小林', mail: 'lin@win31.local' },
        { name: '同事 · 老王', mail: 'wang@win31.local' }
      ],
      rules: [{ field: 'from', contains: 'promo', to: 'trash' }],
      msgs: [
        { id: 1, folder: 'in', from: 'postmaster@win31.local', to: 'me@win31.local', subj: '欢迎使用 Win31 邮件',
          body: '这是一封本地模拟邮件。\n\n网页版没有邮件服务器：收件箱、发件箱、已发送、已删除全部存在你自己的浏览器里，' +
                '点「发送/接收」只是在本机内投递，不会联网发送任何东西。\n\n可以先试试「文件 → 新建邮件」，收件人填 postmaster@win31.local。',
          date: W.dateStr(), read: 0, att: '' },
        { id: 2, folder: 'in', from: 'lin@win31.local', to: 'me@win31.local', subj: '关于麻将的解法',
          body: '你说那个麻将每局都有解？我试了提示，确实是跟着点就能清空。\n\n对了斗地主你玩过没，农民会互相让牌那个。',
          date: W.dateStr(), read: 0, att: '' },
        { id: 3, folder: 'in', from: 'wang@win31.local', to: 'me@win31.local', subj: '本周例会材料',
          body: '材料放在虚拟盘 C:\\README.TXT 里了，记得看一下。', date: W.dateStr(), read: 1, att: 'README.TXT' }
      ]
    };
  }
  var folder = 'in', pick = -1;

  var bar = W.el('div');
  bar.style.cssText = 'position:absolute;left:0;top:0;right:0;height:30px;padding:4px 6px;background:#c0c0c0;' +
    'border-bottom:1px solid #808080;font-size:12px;';
  win.body.appendChild(bar);

  var tree = W.el('div');
  tree.style.cssText = 'position:absolute;left:0;top:30px;bottom:0;width:150px;background:#fff;border-right:1px solid #808080;overflow:auto;font-size:12px;';
  win.body.appendChild(tree);

  var listEl = W.el('div');
  listEl.style.cssText = 'position:absolute;left:150px;top:30px;bottom:0;width:280px;background:#fff;border-right:1px solid #808080;overflow:auto;';
  win.body.appendChild(listEl);

  var viewEl = W.el('div');
  viewEl.style.cssText = 'position:absolute;left:430px;top:30px;right:0;bottom:0;background:#fff;overflow:auto;padding:8px;font-size:12px;';
  win.body.appendChild(viewEl);

  function folderName(f) {
    return f === 'in' ? '收件箱' : f === 'out' ? '发件箱' : f === 'sent' ? '已发送' : '已删除';
  }
  function countIn(f) {
    var n = 0, i;
    for (i = 0; i < db.msgs.length; i++) if (db.msgs[i].folder === f) n++;
    return n;
  }
  function msgsIn(f) {
    var out = [], i;
    for (i = 0; i < db.msgs.length; i++) if (db.msgs[i].folder === f) out.push(db.msgs[i]);
    return out;
  }
  function nextId() {
    var m = 0, i;
    for (i = 0; i < db.msgs.length; i++) if (db.msgs[i].id > m) m = db.msgs[i].id;
    return m + 1;
  }
  function persist() { W.save('mail.db', db); }

  function render() {
    var f = ['in', 'out', 'sent', 'trash'], html = '', i;
    for (i = 0; i < f.length; i++) {
      html += '<div data-f="' + f[i] + '" style="padding:6px 8px;cursor:pointer;' +
        (f[i] === folder ? 'background:#000080;color:#fff;' : '') + '">' + folderName(f[i]) +
        ' <span style="float:right">' + countIn(f[i]) + '</span></div>';
    }
    html += '<div style="padding:10px 8px;border-top:1px solid #c0c0c0;color:#404040;line-height:1.6">' +
      '本地模拟<br>不联网收发</div>';
    tree.innerHTML = html;
    var els = tree.getElementsByTagName('div'), k;
    for (k = 0; k < els.length; k++) {
      (function (el) {
        var ff = el.getAttribute && el.getAttribute('data-f');
        if (!ff) return;
        el.onclick = function () { folder = ff; pick = -1; render(); };
      })(els[k]);
    }

    bar.innerHTML = '';
    mkBtn('新邮件', function () { compose(); }, true);
    mkBtn('发送/接收', function () { sendRecv(); });
    mkBtn('地址簿', function () { addressBook(); });
    mkBtn('删除', function () { delMsg(); });

    var ms = msgsIn(folder), li = '';
    if (!ms.length) li = '<div style="padding:10px;color:#606060">这个文件夹是空的。</div>';
    for (i = 0; i < ms.length; i++) {
      var m = ms[i];
      li += '<div data-id="' + m.id + '" style="padding:5px 6px;border-bottom:1px solid #e0e0e0;cursor:pointer;' +
        (m.id === pick ? 'background:#000080;color:#fff;' : '') + '">' +
        '<div style="' + (m.read ? '' : 'font-weight:bold') + '">' + W.esc(m.subj) + '</div>' +
        '<div style="color:' + (m.id === pick ? '#c0c0c0' : '#606060') + '">' + W.esc(m.from) + ' · ' + W.esc(m.date) +
        (m.att ? ' · 附件' : '') + '</div></div>';
    }
    listEl.innerHTML = li;
    var me = listEl.getElementsByTagName('div'), q;
    for (q = 0; q < me.length; q++) {
      (function (el) {
        var id = el.getAttribute && el.getAttribute('data-id');
        if (id === null || id === undefined) return;
        el.onclick = function () { openMsg(parseInt(id, 10)); };
      })(me[q]);
    }

    var cur = findMsg(pick);
    if (!cur) {
      viewEl.innerHTML = '<div style="color:#606060">从左边选一封邮件查看。</div>';
    } else {
      var h = '<div style="font-size:13px;font-weight:bold;margin-bottom:6px">' + W.esc(cur.subj) + '</div>';
      h += '<table style="font-size:12px;color:#404040;margin-bottom:8px">' +
        '<tr><td style="padding-right:10px">发件人</td><td>' + W.esc(cur.from) + '</td></tr>' +
        '<tr><td>收件人</td><td>' + W.esc(cur.to) + '</td></tr>' +
        '<tr><td>日期</td><td>' + W.esc(cur.date) + '</td></tr>' +
        (cur.att ? '<tr><td>附件</td><td><a href="javascript:void(0)" id="__mat">' + W.esc(cur.att) + '</a></td></tr>' : '') +
        '</table><div style="border-top:1px solid #c0c0c0;padding-top:8px;white-space:pre-wrap;line-height:1.6">' +
        W.esc(cur.body) + '</div><div style="margin-top:10px">' +
        '<button class="btn" id="__mreply">回复</button> ' +
        '<button class="btn" id="__mdel">删除</button></div>';
      viewEl.innerHTML = h;
      if (cur.att && W.$('__mat')) {
        W.$('__mat').onclick = function () {
          var rec = W.fs.read(cur.att);
          W.alert('附件', rec ? ('来自虚拟盘 C:\\' + cur.att + '\n\n' + rec.text.substring(0, 800)) :
            ('虚拟盘里没有 ' + cur.att + '，可能已被删除或改名。'));
        };
      }
      W.$('__mreply').onclick = function () { compose(cur.from, 'Re: ' + cur.subj, '\n\n----- 原邮件 -----\n' + cur.body); };
      W.$('__mdel').onclick = function () { delMsg(); };
    }
  }

  function mkBtn(txt, fn, pri) {
    var b = W.el('button', 'btn' + (pri ? ' pri' : ''));
    b.innerHTML = txt;
    b.style.marginRight = '5px';
    b.onclick = fn;
    bar.appendChild(b);
  }
  function findMsg(id) {
    var i;
    for (i = 0; i < db.msgs.length; i++) if (db.msgs[i].id === id) return db.msgs[i];
    return null;
  }
  function openMsg(id) {
    pick = id;
    var m = findMsg(id);
    if (m && !m.read) { m.read = 1; persist(); }
    render();
  }
  function delMsg() {
    var m = findMsg(pick);
    if (!m) { W.alert('邮件', '请先选一封邮件。'); return; }
    if (m.folder === 'trash') {
      var arr = [], i;
      for (i = 0; i < db.msgs.length; i++) if (db.msgs[i].id !== m.id) arr.push(db.msgs[i]);
      db.msgs = arr;
    } else { m.folder = 'trash'; }
    pick = -1; persist(); render();
  }

  function compose(to, subj, body) {
    var addrOpts = '', i;
    for (i = 0; i < db.addr.length; i++) {
      addrOpts += '<option value="' + W.esc(db.addr[i].mail) + '">' + W.esc(db.addr[i].name + ' <' + db.addr[i].mail + '>') + '</option>';
    }
    var atts = W.fs.list('C'), attOpts = '<option value="">（无附件）</option>';
    for (i = 0; i < atts.length; i++) if (!atts[i].isdir) attOpts += '<option value="' + W.esc(atts[i].name) + '">' + W.esc(atts[i].name) + '</option>';
    var html = '<div style="font-size:12px">' +
      '收件人 <input id="mto" class="txt" style="width:60%" value="' + W.esc(to || '') + '"> ' +
      '<select id="maddr" class="txt">' + '<option value="">地址簿…</option>' + addrOpts + '</select><br>' +
      '主题 <input id="msub" class="txt" style="width:80%" value="' + W.esc(subj || '') + '"><br>' +
      '附件 <select id="matt" class="txt">' + attOpts + '</select>' +
      '<textarea id="mbody" class="txt" style="width:100%;height:150px;margin-top:6px">' + W.esc(body || '') + '</textarea>' +
      '<div style="color:#404040;margin-top:4px">发送只在本机投递：不会连接任何邮件服务器。</div></div>';
    W.dialog({
      title: '新邮件', w: 520, h: 400, html: html,
      buttons: [
        { label: '发送', pri: true, fn: function () {
          var t = W.trim(W.$('mto').value), s = W.trim(W.$('msub').value), b = W.$('mbody').value;
          if (!t) { W.alert('邮件', '请填写收件人。'); return false; }
          if (t.indexOf('@') < 0) { W.alert('邮件', '收件人地址应像 name@host 这样。'); return false; }
          var msg = { id: nextId(), folder: 'out', from: 'me@win31.local', to: t, subj: s || '（无主题）',
            body: b, date: W.dateStr(), read: 1, att: W.$('matt').value };
          db.msgs.push(msg);
          persist(); folder = 'out'; pick = msg.id; render();
          W.toast('已放入发件箱，点「发送/接收」投递');
          return true;
        } },
        { label: '存为发件箱', fn: function () {
          var t = W.trim(W.$('mto').value) || '(未填)';
          var msg = { id: nextId(), folder: 'out', from: 'me@win31.local', to: t, subj: W.trim(W.$('msub').value) || '（草稿）',
            body: W.$('mbody').value, date: W.dateStr(), read: 1, att: W.$('matt').value, draft: 1 };
          db.msgs.push(msg); persist(); folder = 'out'; pick = msg.id; render();
          return true;
        } },
        { label: '取消' }
      ]
    });
    if (W.$('maddr')) {
      W.$('maddr').onchange = function () { if (this.value) W.$('mto').value = this.value; };
    }
  }

  function sendRecv() {
    var out = msgsIn('out'), sent = 0, i, j, m;
    for (i = 0; i < out.length; i++) {
      m = out[i];
      /* 规则：命中就进已删除/指定文件夹（模拟收信规则） */
      m.folder = 'sent';
      m.date = W.dateStr();
      sent++;
      /* 发给本地用户时，自动回一封到收件箱（模拟同机投递） */
      if (m.to.indexOf('@win31.local') > 0 && m.to !== 'me@win31.local') {
        db.msgs.push({ id: nextId(), folder: 'in', from: 'postmaster@win31.local', to: 'me@win31.local',
          subj: '已投递：' + m.subj, body: '你的邮件已投递给 ' + m.to + '。\n\n（本机模拟投递，未离开这台浏览器。）',
          date: W.dateStr(), read: 0, att: '' });
      } else if (m.to === 'me@win31.local') {
        db.msgs.push({ id: nextId(), folder: 'in', from: 'me@win31.local', to: 'me@win31.local',
          subj: m.subj, body: m.body, date: W.dateStr(), read: 0, att: m.att });
      }
    }
    /* 收信：按规则把命中项挪走 */
    var inc = msgsIn('in');
    for (i = 0; i < inc.length; i++) {
      for (j = 0; j < db.rules.length; j++) {
        var r = db.rules[j];
        if (r.field === 'from' && inc[i].from.indexOf(r.contains) >= 0) inc[i].folder = r.to;
        if (r.field === 'subj' && inc[i].subj.indexOf(r.contains) >= 0) inc[i].folder = r.to;
      }
    }
    persist(); render();
    W.alert('邮件', sent ? ('已投递 ' + sent + ' 封（本机模拟，未联网）。') : '发件箱是空的：先在「新邮件」里写一封，或点「存为发件箱」。');
  }

  function addressBook() {
    var html = '<div style="font-size:12px;max-height:200px;overflow:auto">', i;
    for (i = 0; i < db.addr.length; i++) {
      html += '<div style="padding:3px 0">' + W.esc(db.addr[i].name) + ' &lt;' + W.esc(db.addr[i].mail) + '&gt; ' +
        '<a href="javascript:void(0)" onclick="W.__mailDel(' + i + ')">删除</a></div>';
    }
    html += '</div><div style="margin-top:8px;font-size:12px">姓名 <input id="an" class="txt" size="10"> ' +
      '邮件 <input id="am" class="txt" size="16"> ' +
      '<button class="btn" id="__aadd">添加</button></div>';
    W.dialog({
      title: '地址簿', w: 420, h: 300, html: html,
      buttons: [{ label: '关闭', pri: true }]
    });
    W.__mailDel = function (i) {
      db.addr.splice(i, 1); persist(); render();
      W.toast('已删除该地址');
    };
    if (W.$('__aadd')) {
      W.$('__aadd').onclick = function () {
        var n = W.trim(W.$('an').value), m2 = W.trim(W.$('am').value);
        if (!n || !m2) { W.alert('地址簿', '姓名和邮件都要填。'); return; }
        db.addr.push({ name: n, mail: m2 });
        persist();
        W.toast('已添加：' + n);
      };
    }
  }

  function rulesDlg() {
    var html = '<div style="font-size:12px;line-height:1.8">' +
      '规则按顺序判断，命中就移动到指定文件夹（模拟 Outlook 规则）。</div><div id="rl" style="font-size:12px;margin-top:6px">';
    var i;
    for (i = 0; i < db.rules.length; i++) {
      html += '<div>' + (i + 1) + '. 若 ' + (db.rules[i].field === 'from' ? '发件人' : '主题') +
        ' 含 “' + W.esc(db.rules[i].contains) + '” → 移到 ' + folderName(db.rules[i].to) + '</div>';
    }
    if (!db.rules.length) html += '<div style="color:#606060">暂无规则。</div>';
    html += '</div><div style="margin-top:8px;font-size:12px">' +
      '<select id="rf"><option value="from">发件人</option><option value="subj">主题</option></select> 含 ' +
      '<input id="rc" class="txt" size="12"> → 移到 <select id="rt">' +
      '<option value="trash">已删除</option><option value="in">收件箱</option><option value="sent">已发送</option></select> ' +
      '<button class="btn" id="__radd">添加</button></div>';
    W.dialog({
      title: '邮件规则', w: 460, h: 300, html: html,
      buttons: [
        { label: '清空全部', fn: function () { db.rules = []; persist(); return true; } },
        { label: '关闭', pri: true }
      ]
    });
    if (W.$('__radd')) {
      W.$('__radd').onclick = function () {
        var c = W.trim(W.$('rc').value);
        if (!c) { W.alert('规则', '请填写关键字。'); return; }
        db.rules.push({ field: W.$('rf').value, contains: c, to: W.$('rt').value });
        persist();
        W.toast('规则已添加');
      };
    }
  }

  render();
  win.data.mailApi = {
    count: function (f) { return countIn(f); },
    folder: function () { return folder; },
    setFolder: function (f) { folder = f; pick = -1; render(); },
    ids: function () { var a = msgsIn(folder), o = [], i; for (i = 0; i < a.length; i++) o.push(a[i].id); return o; },
    open: function (id) { openMsg(id); },
    text: function (id) { var m = findMsg(id); return m ? (m.subj + '|' + m.from + '|' + m.to) : '-'; },
    compose: function (to, subj, body, att) {
      var msg = { id: nextId(), folder: 'out', from: 'me@win31.local', to: to, subj: subj, body: body,
        date: W.dateStr(), read: 1, att: att || '' };
      db.msgs.push(msg); persist(); render();
      return msg.id;
    },
    send: function () { sendRecv(); }
  };
  return win;
};

/* ========================================================== 46 新闻阅读器 */
W.apps.news = function (opts) {
  opts = opts || {};
  var win = W.createWin({
    title: '新闻阅读器', app: 'news', w: 760, h: 500, mem: 150,
    x: opts.x, y: opts.y,
    menu: [
      { label: '文件(F)', items: [
        { label: '下载头条', key: 'F5', fn: function () { download(); } },
        { label: '清除本地缓存', fn: function () { clearCache(); } },
        '-', { label: '退出', fn: function () { win.close(); } }
      ] },
      { label: '查看(V)', items: [
        { label: '只显示未读', fn: function () { onlyUnread = !onlyUnread; render(); } },
        { label: '全部标记为已读', fn: function () { markAll(); } }
      ] },
      { label: '帮助(H)', items: [
        { label: '帮助主题', key: 'F1', fn: function () { W.launch('help', { topic: 'news' }); } }
      ] }
    ]
  });

  /* 内置“服务器”文章池：本地模拟 NNTP，不联网 */
  var POOL = [
    { grp: 'comp.os.ms-windows.programmer.win32', subj: 'WM_PAINT 里不要做重活',
      from: 'peter@example.org', body: '在 WM_PAINT 里做耗时计算会让窗口拖动时发白。正确做法是算到缓存位图，再 BitBlt 上去。', parent: 0 },
    { grp: 'comp.os.ms-windows.programmer.win32', subj: 'Re: WM_PAINT 里不要做重活',
      from: 'li@example.cn', body: '补充一句：BeginPaint/EndPaint 必须成对，别在里面弹对话框。', parent: 1 },
    { grp: 'comp.os.ms-windows.programmer.win32', subj: '16 位段与 far 指针还有人用吗',
      from: 'old@example.com', body: '维护老代码时天天见。选对内存模型比什么都重要，small 模型下指针默认 near。', parent: 0 },
    { grp: 'alt.games.mahjong', subj: '麻将有没有必胜的开局',
      from: 'mj@example.cn', body: '没有必胜，但“先清边角、留中间活口”能显著提高通关率。层数越深越要先拆上层。', parent: 0 },
    { grp: 'alt.games.mahjong', subj: 'Re: 麻将有没有必胜的开局',
      from: 'fan@example.cn', body: '我一般先看有哪些牌只出现两次，那些优先消。', parent: 4 },
    { grp: 'cs.web.dev', subj: '单文件网页应用怎么做数据隔离',
      from: 'web@example.org', body: '给每个浏览器一个随机 uid 做前缀，存储键带前缀就天然隔离，不需要账号系统。', parent: 0 },
    { grp: 'cs.web.dev', subj: 'Re: 单文件网页应用怎么做数据隔离',
      from: 'karry@example.cn', body: '再配一层 cookie 记协议版本，版本一变就重弹协议门，挺省事。', parent: 6 },
    { grp: 'cs.web.dev', subj: 'IE6 还能跑现代思路的代码吗',
      from: 'legacy@example.org', body: '不用框架、只用 DOM0 和 var，很多东西反而能跑。关键是别用 ES5 的数组方法。', parent: 0 },
    { grp: 'rec.games.chess', subj: '开局别急着出动后',
      from: 'chess@example.org', body: '先把马和象活动开，王车易位再考虑后的方向。', parent: 0 },
    { grp: 'comp.sys.ibm.pc.hardware', subj: '老机器的电容问题',
      from: 'hw@example.org', body: '九十年代的机器，电解电容干了很常见，先换电源再查主板。', parent: 0 }
  ];
  var GROUPS = ['comp.os.ms-windows.programmer.win32', 'alt.games.mahjong', 'cs.web.dev', 'rec.games.chess', 'comp.sys.ibm.pc.hardware'];

  var st = W.load('news.state', null);
  if (!st) st = { cached: [], read: [], grp: GROUPS[0], pick: -1 };
  if (!st.cached) st.cached = [];
  if (!st.read) st.read = [];

  var onlyUnread = 0;

  var left = W.el('div');
  left.style.cssText = 'position:absolute;left:0;top:0;bottom:0;width:210px;background:#fff;border-right:1px solid #808080;overflow:auto;font-size:12px;';
  win.body.appendChild(left);

  var listEl = W.el('div');
  listEl.style.cssText = 'position:absolute;left:210px;top:0;bottom:150px;right:0;background:#fff;border-bottom:1px solid #808080;overflow:auto;font-size:12px;';
  win.body.appendChild(listEl);

  var viewEl = W.el('div');
  viewEl.style.cssText = 'position:absolute;left:210px;bottom:0;right:0;height:150px;background:#fff;overflow:auto;padding:8px;font-size:12px;';
  win.body.appendChild(viewEl);

  function persist() { W.save('news.state', st); }
  function inGrp(grp) {
    var out = [], i;
    for (i = 0; i < st.cached.length; i++) if (st.cached[i].grp === grp) out.push(st.cached[i]);
    return out;
  }
  function isRead(a) {
    var i;
    for (i = 0; i < st.read.length; i++) if (st.read[i] === a.key) return 1;
    return 0;
  }
  function markRead(a) {
    if (!isRead(a)) { st.read.push(a.key); persist(); }
  }
  function unreadOf(grp) {
    var arr = inGrp(grp), n = 0, i;
    for (i = 0; i < arr.length; i++) if (!isRead(arr[i])) n++;
    return n;
  }
  function mkBtn(txt, fn, pri) { return { txt: txt, fn: fn, pri: pri }; }

  function render() {
    var html = '<div style="padding:6px 8px;background:#c0c0c0;border-bottom:1px solid #808080;font-weight:bold">订阅组</div>', i;
    for (i = 0; i < GROUPS.length; i++) {
      html += '<div data-g="' + W.esc(GROUPS[i]) + '" style="padding:6px 8px;cursor:pointer;border-bottom:1px solid #e8e8e8;' +
        (GROUPS[i] === st.grp ? 'background:#000080;color:#fff;' : '') + '">' + W.esc(GROUPS[i]) +
        ' <span style="float:right">' + unreadOf(GROUPS[i]) + '</span></div>';
    }
    html += '<div style="padding:8px;color:#404040;line-height:1.6">共缓存 ' + st.cached.length +
      ' 篇<br>本地模拟 NNTP<br>不连接服务器</div>';
    html += '<div style="padding:0 8px 8px"><button class="btn" id="__dl" style="width:100%">下载头条 (F5)</button></div>';
    left.innerHTML = html;
    var els = left.getElementsByTagName('div'), k;
    for (k = 0; k < els.length; k++) {
      (function (el) {
        var g = el.getAttribute && el.getAttribute('data-g');
        if (!g) return;
        el.onclick = function () { st.grp = g; st.pick = -1; persist(); render(); };
      })(els[k]);
    }
    if (W.$('__dl')) W.$('__dl').onclick = function () { download(); };

    var arr = inGrp(st.grp), li = '', shown = 0;
    for (i = 0; i < arr.length; i++) {
      var a = arr[i];
      if (onlyUnread && isRead(a)) continue;
      shown++;
      var pad = a.parent ? 22 : 6;
      li += '<div data-k="' + W.esc(a.key) + '" style="padding:4px 6px 4px ' + pad + 'px;border-bottom:1px solid #eee;cursor:pointer;' +
        (a.key === st.pick ? 'background:#000080;color:#fff;' : '') + '">' +
        (a.parent ? '<span style="color:#808080">└ </span>' : '') +
        '<span style="' + (isRead(a) ? 'color:#808080;' : 'font-weight:bold;') + '">' + W.esc(a.subj) + '</span>' +
        '<div style="color:' + (a.key === st.pick ? '#c0c0c0' : '#606060') + ';font-size:11px">' +
        W.esc(a.from) + ' · ' + W.esc(a.date) + ' · ' + a.body.length + ' 字节</div></div>';
    }
    if (!shown) li = '<div style="padding:14px;color:#606060">' + (onlyUnread ? '没有未读文章。' : '这个组还没有缓存文章，点左边的「下载头条」。') + '</div>';
    listEl.innerHTML = li;
    var me = listEl.getElementsByTagName('div'), q;
    for (q = 0; q < me.length; q++) {
      (function (el) {
        var key = el.getAttribute && el.getAttribute('data-k');
        if (!key) return;
        el.onclick = function () { openArt(key); };
      })(me[q]);
    }

    var cur = null;
    for (i = 0; i < st.cached.length; i++) if (st.cached[i].key === st.pick) cur = st.cached[i];
    if (!cur) viewEl.innerHTML = '<div style="color:#606060">选一篇文章看正文。</div>';
    else {
      viewEl.innerHTML = '<div style="font-weight:bold;margin-bottom:4px">' + W.esc(cur.subj) + '</div>' +
        '<div style="color:#606060;margin-bottom:6px">' + W.esc(cur.from) + ' · ' + W.esc(cur.grp) + ' · ' + W.esc(cur.date) + '</div>' +
        '<div style="white-space:pre-wrap;line-height:1.6">' + W.esc(cur.body) + '</div>';
    }
  }

  function openArt(key) {
    var i;
    st.pick = key;
    for (i = 0; i < st.cached.length; i++) if (st.cached[i].key === key) markRead(st.cached[i]);
    persist(); render();
  }

  function download() {
    var grp = st.grp, added = 0, i, exists, k;
    for (i = 0; i < POOL.length; i++) {
      if (POOL[i].grp !== grp) continue;
      exists = 0;
      for (k = 0; k < st.cached.length; k++) if (st.cached[k].key === grp + '#' + i) exists = 1;
      if (exists) continue;
      st.cached.push({
        key: grp + '#' + i, grp: grp, subj: POOL[i].subj, from: POOL[i].from,
        body: POOL[i].body, parent: POOL[i].parent, date: W.dateStr()
      });
      added++;
    }
    persist(); render();
    W.alert('新闻阅读器', added ? ('已从模拟服务器取回 ' + added + ' 篇文章（本地缓存，未联网）。') : '这个组的文章都已经在本地缓存里了。');
  }

  function clearCache() {
    W.confirm('新闻阅读器', '清除本地缓存的全部文章与已读标记？', function () {
      st.cached = []; st.read = []; st.pick = -1;
      persist(); render();
      W.toast('本地缓存已清空');
    });
  }

  function markAll() {
    var arr = inGrp(st.grp), i;
    for (i = 0; i < arr.length; i++) markRead(arr[i]);
    render();
  }

  render();
  win.data.newsApi = {
    groups: function () { return GROUPS; },
    pickGroup: function (g) { st.grp = g; st.pick = -1; persist(); render(); },
    download: function () { download(); },
    count: function () { return inGrp(st.grp).length; },
    unread: function () { return unreadOf(st.grp); },
    keys: function () { var a = inGrp(st.grp), o = [], i; for (i = 0; i < a.length; i++) o.push(a[i].key); return o; },
    open: function (k) { openArt(k); },
    state: function () { return { grp: st.grp, cached: st.cached.length, read: st.read.length, pick: st.pick }; }
  };
  return win;
};

/* ------------------------------------------------------------- F1 帮助主题 */
(function () {
  function reg(k, t, h) {
    if (W.HELP[k]) return;
    W.HELP[k] = { t: t, h: h };
    W.HELP_KEYS.push(k);
  }
  reg('dialup', '拨号网络',
    '<h3>拨号网络（清单第 44 项）</h3>' +
    '<p>复现 Windows 3.1 拨号上网的操作流程，全部在本机模拟：</p>' +
    '<ul><li><b>电话簿</b>：每项有名称、电话号码、用户名、密码。双击一项直接拨号。</li>' +
    '<li><b>拨号</b>：依次走「检测拨号音 → 拨号 → 验证用户名密码 → 登录网络」，成功后显示链路速率、本机 IP 与在线时长。</li>' +
    '<li><b>断开 / 重拨</b>：断开时把本次在线时长写进连接日志；重拨会先断开再拨当前选中的项。</li>' +
    '<li><b>TCP/IP 配置</b>：DHCP 或手工填 IP、掩码、网关、DNS，格式会校验（192.168.0.10 这样）。</li>' +
    '<li><b>连接日志</b>：记录每次拨号、连接成功、断开、配置变更，可清空。</li>' +
    '<li>这些数字只用于界面与日志，浏览器不会发出任何数据包。</li></ul>');
  reg('mail', '邮件',
    '<h3>邮件（清单第 45 项）</h3>' +
    '<ul><li><b>四个文件夹</b>：收件箱、发件箱、已发送、已删除。删除会先移到「已删除」，再删一次才真的消失。</li>' +
    '<li><b>写邮件</b>：「文件 → 新建邮件」，收件人支持从地址簿挑，附件从虚拟盘 C: 里选，正文可多行。</li>' +
    '<li><b>发送/接收（F5）</b>：把发件箱里的信投递出去——投给本机地址会收到回执或副本；命中规则的邮件会被自动挪到指定文件夹。</li>' +
    '<li><b>规则</b>：「编辑 → 规则」，按发件人或主题的关键字移动邮件，规则按顺序生效。</li>' +
    '<li><b>地址簿</b>：增删联系人，写邮件时下拉即选。</li>' +
    '<li>没有后端邮件服务器：所有邮件都存在这台浏览器里，点发送不会联网。</li></ul>');
  reg('news', '新闻阅读器',
    '<h3>新闻阅读器（清单第 46 项）</h3>' +
    '<ul><li><b>订阅组</b>：左侧列出五个模拟新闻组，右边数字是未读数。</li>' +
    '<li><b>下载头条（F5）</b>：从内置的模拟服务器文章池取回该组文章，存进本地缓存；已取过的不会重复。</li>' +
    '<li><b>线程</b>：回复类文章会缩进显示在父文章下面，方便顺着读。</li>' +
    '<li><b>已读标记</b>：点开即标记已读（变灰），「查看 → 只显示未读」可过滤，「全部标记为已读」一键清。</li>' +
    '<li><b>清除本地缓存</b>：删掉所有缓存文章与已读记录。</li>' +
    '<li>模拟 NNTP：文章来自程序内置的样本，不连接任何新闻服务器。</li></ul>');
})();

/* Home's fluid grid (proposed boards): the planner's rows-and-columns layout (planner spec 001
 * FR-041..FR-048) applied to Home's pages, the planner's widgets as Home modules (home spec FR-060..
 * FR-068), the synthetic ink. Every entry is made up; the ink is Kalam with a wobble per word, never
 * anyone's writing. window.HOME.page(opts) returns everything one screen draws. */
(function () {
  'use strict';
  const H = {};
  const HEAD = 34, MORE = 26, ROW = 34, TROW = 48, GAP = 10;

  /* ---------- Sample data: March, the 1st a Monday (no year), today Thursday 11 ---------- */
  const MONTH = { name: 'March', days: 31, first: 0, today: 11 };
  const DOW3 = ['Mon', 'Tue', 'Wed', 'Thu', 'Fri', 'Sat', 'Sun'];
  const DOW2 = ['Mo', 'Tu', 'We', 'Th', 'Fr', 'Sa', 'Su'];
  const EVT = {
    8: [{ t: 'yoga', at: '18:00' }], 9: [{ t: 'dentist check', at: '08:30' }, { t: 'haircut', at: '12:00' }],
    10: [{ t: 'call the landlord', at: '16:00' }],
    11: [{ t: 'bin day', at: 'all day', all: true }, { t: 'team call', at: '09:30' }, { t: 'dentist', at: '14:00' }, { t: 'pick up the parcel', at: '17:30' }],
    12: [{ t: 'cinema', at: '20:00' }], 13: [{ t: 'market', at: '09:00' }], 14: [{ t: 'lunch at home', at: '12:30' }]
  };
  const EVDAYS = new Set([2, 3, 5, 8, 9, 10, 11, 12, 13, 14, 15, 17, 19, 22, 23, 24, 26, 27, 30]);
  const TODO_DAY = [{ t: 'call the bank about the card', age: 3 }, { t: 'buy stamps', done: true, age: 2 }, { t: 'post the letter', age: 1 }];
  const TODO_WEEK = [{ t: 'book train tickets', age: 7 }, { t: 'water the plants', done: true, age: 6 }, { t: 'pay the gas bill', age: 5 },
    { t: 'return the library books', age: 4 }, { t: 'fix the bike light', done: true, age: 3 }, { t: 'order printer ink', age: 2 }, { t: 'sort the photos', age: 1 }];
  const APPS = [['KOReader', 'book'], ['Firefox ESR', 'sphere'], ['Notes', 'pencil'], ['Terminal', 'terminal'], ['Calendar', 'calendar'], ['Files', 'folder'], ['Mail', 'mail'], ['Chess', 'chess'],
    ['Clock', 'clock'], ['Maps', 'sphere'], ['Photos', 'folder'], ['Radio', 'clock'], ['Settings', 'tune'], ['Software', 'folder']];

  /* ---------- Icons (24 px, stroked) ---------- */
  const IC = {
    home: 'M3 11l9-8 9 8 M5 10v10h14V10', chevL: 'M15 5l-7 7 7 7', chevR: 'M9 5l7 7-7 7', plus: 'M12 5v14 M5 12h14',
    trash: 'M5 7h14 M9 7V4h6v3 M7 7l1 13h8l1-13', check: 'M5 13l4 4 10-10', close: 'M6 6l12 12 M18 6L6 18',
    wifi: 'M3 9a14 14 0 0118 0 M6 12.5a10 10 0 0112 0 M9 16a6 6 0 016 0 M12 19.5v.1',
    battery: 'M3 8h15v8H3z M18 10.5h2.5v3H18', tune: 'M4 7h10 M18 7h2 M4 17h2 M10 17h10 M16 5v4 M8 15v4',
    book: 'M4 5.5C6 4.5 9 4.5 12 6c3-1.5 6-1.5 8-.5V19c-2-1-5-1-8 .5-3-1.5-6-1.5-8-.5z M12 6v13.5',
    sphere: 'M12 3a9 9 0 100 18 9 9 0 000-18z M3 12h18 M12 3c3 3 3 15 0 18 M12 3c-3 3-3 15 0 18',
    pencil: 'M4 20l1-4L16 5l3 3L8 19z M14 7l3 3', terminal: 'M4 5h16v14H4z M7 9l3 3-3 3 M12 15h5',
    calendar: 'M4 6h16v14H4z M4 10h16 M8 3v5 M16 3v5', folder: 'M3 6h6l2 2h10v11H3z', mail: 'M3 6h18v13H3z M3 7l9 7 9-7',
    chess: 'M12 5a2.5 2.5 0 100 5 2.5 2.5 0 000-5z M9.5 12h5l-.5 4h-4z M7 19h10', clock: 'M12 3a9 9 0 100 18 9 9 0 000-18z M12 7v5l3 2',
    moon: 'M20 14A8 8 0 019.5 4 8 8 0 1020 14z', week: 'M4 5h16v15H4z M4 10h16 M8 13h8 M8 16.5h8',
    todo: 'M4 7l2 2 3-3 M12 7h8 M4 15l2 2 3-3 M12 15h8', month: 'M4 5h16v15H4z M4 10h16 M10 5v15 M15 5v15',
    star: 'M12 4l2.5 5.2 5.7.8-4.1 4 1 5.7-5.1-2.7-5.1 2.7 1-5.7-4.1-4 5.7-.8z', update: 'M12 4v10 M8 10l4 4 4-4 M5 19h14',
    swapL: 'M20 12H5 M10 6l-6 6 6 6', swapR: 'M4 12h15 M14 6l6 6-6 6', more: 'M5 12h.1 M12 12h.1 M19 12h.1', info: 'M12 3a9 9 0 100 18 9 9 0 000-18z M12 11v6 M12 7.5v.1',
    rotate: 'M5 12a7 7 0 107-7 M5 4v5h5', app: 'M4 4h7v7H4z M13 4h7v7h-7z M4 13h7v7H4z M13 16.5h7 M16.5 13v7', cat: 'M4 6h16 M4 12h16 M4 18h10'
  };
  H.IC = IC;

  /* ---------- Synthetic ink (the planner's, copied) ---------- */
  const hash = s => { let h = 2166136261; for (let i = 0; i < s.length; i++) { h ^= s.charCodeAt(i); h = Math.imul(h, 16777619); } return h >>> 0; };
  const rnd = seed => () => { seed = (Math.imul(seed ^ (seed >>> 15), 1 | seed) + 0x6d2b79f5) >>> 0; let t = seed; t = Math.imul(t ^ (t >>> 7), 61 | t) ^ t; return ((t ^ (t >>> 14)) >>> 0) / 4294967296; };
  const ink = (text, fs) => {
    const r = rnd(hash(text));
    return String(text).split(' ').filter(Boolean).map(t => {
      const dy = (r() * 2 - 1) * fs * 0.16, rot = (r() * 2 - 1) * 3.2, sk = -2 - r() * 12, sz = 0.9 + r() * 0.22, gap = r() * 0.25;
      return { t, cls: 'hm-w', st: 'font-size:' + (fs * sz).toFixed(1) + 'px;transform:translateY(' + dy.toFixed(1) + 'px) rotate(' + rot.toFixed(1) + 'deg) skewX(' + sk.toFixed(1) + 'deg);margin-right:' + (fs * (0.3 + gap)).toFixed(1) + 'px' };
    });
  };
  const typed = (text, fs, soft) => String(text).split(' ').filter(Boolean).map(t => ({ t, cls: 'hm-w hm-w--typed' + (soft ? ' is-soft' : ''), st: 'font-size:' + fs + 'px;margin-right:' + (fs * 0.28).toFixed(1) + 'px' }));
  const words = (text, o, fs) => o.ink ? ink(text, fs || 19) : typed(text, fs ? fs - 3 : 16);

  /* ---------- What a widget declares (min / preferred width, min height, what its content needs) ---------- */
  const WG = {
    continue: { name: 'Continue reading', icon: 'book', origin: 'Built in', mod: 'koreader-progress', shows: 'the book you were reading and where', minW: 300, prefW: 520, minH: 136, needH: () => 156, kind: 'compresses' },
    apps: { name: 'Favourite apps', icon: 'star', origin: 'Built in', mod: 'apps-favourite', shows: 'your favourite apps, to open', minW: 150, prefW: 420, minH: HEAD + 92 + MORE, needH: c => HEAD + c.rows * 92 + 12, kind: 'truncates' },
    allapps: { name: 'All apps', icon: 'app', origin: 'Built in', mod: 'apps-all', shows: 'every app, A to Z', minW: 150, prefW: 420, minH: HEAD + 92 + MORE, needH: c => HEAD + c.rows * 92 + 12, kind: 'truncates' },
    cat: { name: 'App category', icon: 'cat', origin: 'Built in', mod: 'apps-category', shows: 'the apps of one category', minW: 150, prefW: 360, minH: HEAD + 92 + MORE, needH: c => HEAD + c.rows * 92 + 12, kind: 'truncates' },
    notes: { name: 'Recent notes', icon: 'pencil', origin: 'Built in', mod: 'notes-recent', shows: 'the notes you wrote last', minW: 220, prefW: 340, minH: HEAD + 3 * 28 + MORE, needH: () => HEAD + 5 * 28 + 12, kind: 'truncates' },
    next: { name: 'Next', icon: 'calendar', origin: 'Built in', mod: 'calendar-next', shows: 'your next appointment', minW: 220, prefW: 320, minH: 116, needH: () => 140, kind: 'compresses' },
    updates: { name: 'Updates', icon: 'update', origin: 'Built in', mod: 'package-updates', shows: 'what can be updated', minW: 200, prefW: 300, minH: 112, needH: () => 130, kind: 'compresses' },
    today: { name: 'Today', icon: 'calendar', origin: 'From the planner', mod: 'planner-today', shows: 'the day’s events and to-dos, in your hand', minW: 210, prefW: 340, minH: HEAD + 2 * ROW + MORE, needH: c => HEAD + c.h + 12, kind: 'truncates', sm: [250, 232], lg: [410, 330] },
    week: { name: 'This week', icon: 'week', origin: 'From the planner', mod: 'planner-week', shows: 'the seven days, their entries in short', minW: 262, prefW: 430, minH: HEAD + 7 * 30, needH: () => HEAD + 7 * 56, kind: 'truncates', sm: [262, 252], lg: [420, 430] },
    todo: { name: 'To-dos', icon: 'todo', origin: 'From the planner', mod: 'planner-todos', shows: 'the to-dos of the week', minW: 220, prefW: 330, minH: HEAD + 2 * TROW + MORE, needH: c => HEAD + c.n * TROW + 12, kind: 'truncates', sm: [250, 232], lg: [410, 424] },
    month: { name: 'Month', icon: 'month', origin: 'From the planner', mod: 'planner-month', shows: 'the days of the month, marking days with entries', minW: 190, prefW: 270, minH: HEAD + 22 + 6 * 24, needH: () => HEAD + 22 + 6 * 40, kind: 'compresses', sm: [262, 252], lg: [330, 330] },
    sky: { name: 'Tonight’s sky', icon: 'moon', origin: 'Your widget', mod: 'sky.lua', shows: 'moon phase and what is up tonight', minW: 240, prefW: 360, minH: 100, needH: () => 116, kind: 'compresses' }
  };
  H.WG = WG;

  const todayItems = o => {
    const items = [];
    if (o.empty) return items;
    EVT[MONTH.today].forEach(e => items.push({ k: e.all ? 'all' : 'ev', lead: e.at, t: e.t, h: ROW }));
    TODO_DAY.forEach(d => items.push({ k: 'td', t: d.t, done: d.done, age: d.age, h: TROW }));
    return items;
  };
  const content = (n, o) => {
    const w = n.wg;
    if (w === 'today') return { h: todayItems(o).reduce((a, i) => a + i.h, 0) };
    if (w === 'todo') return { n: o.empty ? 0 : TODO_WEEK.length };
    if (w === 'apps' || w === 'allapps' || w === 'cat') { const cols = Math.max(1, Math.floor(((o.land ? 380 : 670) - 16) / 88)); return { rows: Math.ceil((w === 'allapps' ? 14 : 7) / cols) }; }
    return {};
  };

  /* ---------- The fluid grid: every child its minimum, then towards what it needs by weight, then the rest to the growers ---------- */
  function measure(n, axis, o) {
    if (n.wg) {
      const d = WG[n.wg], c = content(n, o);
      if (axis === 'w') return { min: d.minW, need: d.prefW };
      const min = d.minH, need = Math.max(min, d.needH(c));
      return { min, need };
    }
    const kids = n.c.map(ch => measure(ch, axis, Object.assign({}, o)));
    const kind = o.land && n.land ? n.land : n.k;
    const along = (kind === 'row') === (axis === 'w');
    const G = GAP * Math.max(0, kids.length - 1);
    if (!kids.length) return { min: 0, need: 0 };
    if (along) return { min: kids.reduce((a, b) => a + b.min, 0) + G, need: kids.reduce((a, b) => a + b.need, 0) + G };
    return { min: Math.max(...kids.map(k => k.min)), need: Math.max(...kids.map(k => k.need)) };
  }
  function share(total, items) {
    const s = items.map(i => i.min);
    let R = total - s.reduce((a, b) => a + b, 0);
    const short = R < 0;
    for (let pass = 0; pass < 8 && R > 0.5; pass++) {
      const act = items.map((it, i) => s[i] < it.need ? i : -1).filter(i => i >= 0);
      if (!act.length) break;
      const W = act.reduce((a, i) => a + items[i].w, 0);
      let used = 0;
      for (const i of act) { const add = Math.min(R * items[i].w / W, items[i].need - s[i]); s[i] += add; used += add; }
      R -= used;
    }
    if (R > 0.5) {
      const g = items.map((it, i) => it.grow ? i : -1).filter(i => i >= 0);
      const W = g.reduce((a, i) => a + items[i].w, 0);
      for (const i of g) s[i] += R * items[i].w / W;
      if (g.length) R = 0;
    }
    return { s, short, deficit: short ? -R : 0 };
  }
  const hasGrow = n => !!n.grow || (n.c || []).some(hasGrow);
  function place(n, x, y, w, h, o, out) {
    if (n.wg) { out.push({ n, x, y, w, h }); return; }
    if (!n.c.length) return;
    const kind = o.land && n.land ? n.land : n.k, axis = kind === 'row' ? 'w' : 'h';
    const total = (axis === 'w' ? w : h) - GAP * (n.c.length - 1);
    const items = n.c.map(ch => { const m = measure(ch, axis, o); return { min: m.min, need: m.need, w: ch.w || 1, grow: axis === 'w' ? true : hasGrow(ch) }; });
    const r = share(total, items);
    if (r.short) { out.short = true; out.deficit = Math.max(out.deficit || 0, Math.round(r.deficit)); }
    let p = axis === 'w' ? x : y;
    n.c.forEach((ch, i) => {
      const sz = Math.max(items[i].min, r.s[i]);
      if (axis === 'w') place(ch, Math.round(p), y, Math.round(sz), h, o, out); else place(ch, x, Math.round(p), w, Math.round(sz), o, out);
      p += sz + GAP;
    });
  }
  const DIM = { portrait: { W: 702, H: 936, cw: 670, ch: 692 }, landscape: { W: 936, H: 702, cw: 904, ch: 458 } };
  H.DIM = DIM;
  H.layout = (tree, land, o) => { const d = DIM[land ? 'landscape' : 'portrait'], out = []; place(tree, 0, 0, d.cw, d.ch + ((o && o.dh) || 0), Object.assign({ land }, o || {}), out); return out; };

  /* ---------- The pages: one tree each, turned where noted ---------- */
  const W = (id, wg, x) => Object.assign({ id, wg }, x || {});
  const P = {
    p1: { root: { k: 'col', land: 'row', c: [
      { k: 'col', w: 3, c: [W('continue', 'continue'), W('today', 'today', { w: 2, grow: true })] },
      { k: 'col', w: 2, c: [W('apps', 'apps', { grow: true }), W('sky', 'sky')] }] } },
    p2: { root: { k: 'col', land: 'row', c: [
      W('week', 'week', { w: 3, grow: true }),
      { k: 'row', land: 'col', w: 2, c: [W('todo', 'todo', { grow: true }), W('month', 'month')] }] } },
    p3: { root: { k: 'col', c: [W('allapps', 'allapps', { grow: true })] } }
  };
  const clone = x => JSON.parse(JSON.stringify(x));
  // variants for the arranging states
  P['p1-w'] = clone(P.p1); P['p1-w'].root.c[0].w = 7; P['p1-w'].root.c[1].w = 3;  // the gap between the page's two parts dragged one step: 3 : 2 is 6 : 4 on the pair's scale, then 7 : 3
  P['p1-d'] = { root: { k: 'col', land: 'row', c: [                              // Today dropped to the left of Favourite apps
    W('continue', 'continue'), { k: 'row', land: 'col', w: 2, c: [W('today', 'today', { grow: true }), W('apps', 'apps', { grow: true })] }, W('sky', 'sky')] } };
  P['p1-x'] = clone(P.p1);                                                        // too much for the page: three more widgets
  P['p1-x'].root.c[1].c.push(W('week', 'week'), W('todo', 'todo'), W('month', 'month'));
  P['p1-r'] = clone(P.p1); P['p1-r'].root.c[0].c.pop(); P['p1-r'].root.c[0].c.push(W('today', 'today', { w: 2, grow: true }));
  H.P = P;
  /* The gaps of a laid-out page: between two neighbouring children of a row or column, whichever kind (spec 004
     FR-015). A child's box is that of the widgets under it; which way the pair lies is read from the boxes. */
  H.gaps = (root, placed) => {
    const out = [];
    const box = n => { let b = null; const walk = m => { if (m.wg) { const r = placed.find(q => q.n === m); if (r) b = b ? { x0: Math.min(b.x0, r.x), y0: Math.min(b.y0, r.y), x1: Math.max(b.x1, r.x + r.w), y1: Math.max(b.y1, r.y + r.h) } : { x0: r.x, y0: r.y, x1: r.x + r.w, y1: r.y + r.h }; } else (m.c || []).forEach(walk); }; walk(n); return b; };
    const walk = n => {
      if (n.wg || !n.c) return;
      const bx = n.c.map(box);
      for (let i = 0; i + 1 < n.c.length; i++) {
        const A = bx[i], B = bx[i + 1];
        if (!A || !B) continue;
        const vertical = B.x0 - A.x1 > B.y0 - A.y1;
        out.push({ vertical, node: n, idx: i, A, B, c: vertical ? (A.x1 + B.x0) / 2 : (A.y1 + B.y0) / 2,
          c0: vertical ? Math.min(A.y0, B.y0) : Math.min(A.x0, B.x0), c1: vertical ? Math.max(A.y1, B.y1) : Math.max(A.x1, B.x1) });
      }
      n.c.forEach(walk);
    };
    walk(root);
    return out;
  };
  // a widget has options when its module has a settings sheet: those from the planner do
  H.hasOptions = id => (WG[id] || {}).origin === 'From the planner';
  H.weightOf = (tmpl, id) => { let r = 1; const walk = n => { if (n.id === id) r = n.w || 1; (n.c || []).forEach(walk); }; walk((P[tmpl] || P.p1).root); return r; };

  /* ---------- A card's content ---------- */
  const fitList = (items, avail, more) => {
    // drop order (FR-048): done to-dos first, then the oldest open ones, then events from the end
    const tot = a => a.reduce((s, i) => s + i.h, 0);
    let cur = items.slice(), dropped = 0;
    while (cur.length && tot(cur) + (dropped ? MORE : 0) > avail) {
      let idx = -1, best = -1;
      cur.forEach((it, i) => { if (it.k === 'td' && it.done && idx < 0) idx = i; });
      if (idx < 0) cur.forEach((it, i) => { if (it.k === 'td' && !it.done && (it.age || 0) > best) { best = it.age || 0; idx = i; } });
      if (idx < 0) idx = cur.length - 1;
      cur.splice(idx, 1); dropped++;
    }
    return { rows: cur, more: dropped };
  };
  const rowModel = (it, o) => ({ lead: it.lead || '', k: it.k, tick: it.k === 'td' ? (it.done ? 'done' : 'open') : '', cls: 'hm-row' + (it.done ? ' is-done' : '') + (it.k === 'td' ? ' is-td' : '') + (it.k === 'all' ? ' is-all' : ''),
    st: 'height:' + it.h + 'px', words: words(it.t, o, it.k === 'td' ? 20 : 18), later: o.later && it.k === 'td' });

  H.card = (n, w, h, o) => {
    o = o || {};
    const d = WG[n.wg], c = { kind: n.wg, w, h, title: n.title || d.name, icon: IC[d.icon], tag: '', rows: [], more: 0, moreT: '', body: 'rows', cls: '' };
    const bodyH = h - HEAD;
    if (n.wg === 'today') {
      c.tag = 'Thu 11 March';
      const items = todayItems(o);
      if (!items.length) { c.body = 'empty'; c.empty = { a: 'Nothing planned today', b: 'Tap to open the day in the planner' }; }
      else { const f = fitList(items, bodyH - 6, true); c.rows = f.rows.map(it => rowModel(it, o)); c.more = f.more; }
    } else if (n.wg === 'todo') {
      c.tag = o.later ? 'this week · dashed = later' : 'this week';
      const items = o.empty ? [] : TODO_WEEK.map(t => ({ k: 'td', t: t.t, done: t.done, age: t.age, h: TROW }));
      if (!items.length) { c.body = 'empty'; c.empty = { a: 'Nothing to do this week', b: 'Tap to open the week in the planner' }; }
      else { const f = fitList(items, bodyH - 6, true); c.rows = f.rows.map(it => rowModel(it, o)); c.more = f.more; }
    } else if (n.wg === 'week') {
      c.tag = 'week 10'; c.body = 'week';
      const rh = Math.max(30, Math.min(58, Math.floor((bodyH - 4) / 7))), lines = rh >= 46 ? 2 : 1;
      c.days = [0, 1, 2, 3, 4, 5, 6].map(i => {
        const day = 8 + i, ev = o.empty ? [] : (EVT[day] || []).filter(e => !e.all || day === MONTH.today);
        const shown = ev.slice(0, lines), left = ev.length - shown.length;
        return { lead: DOW3[i], num: day, cls: 'hm-wk' + (day === MONTH.today ? ' is-today' : ''), st: 'height:' + rh + 'px',
          ev: shown.map(e => ({ at: e.at === 'all day' ? 'all day' : e.at, words: words(e.t, o, lines > 1 ? 18 : 17) })), left: left > 0 ? '+' + left : '' };
      });
    } else if (n.wg === 'month') {
      c.tag = MONTH.name; c.body = 'month';
      c.hdr = DOW2; c.cells = [];
      for (let i = 0; i < MONTH.first; i++) c.cells.push({ cls: 'hm-mm-d is-out', d: '' });
      for (let d = 1; d <= MONTH.days; d++) c.cells.push({ cls: 'hm-mm-d' + (!o.empty && EVDAYS.has(d) ? ' has' : '') + (d === MONTH.today ? ' is-today' : ''), d: String(d) });
    } else if (n.wg === 'apps' || n.wg === 'allapps' || n.wg === 'cat') {
      c.body = 'apps';
      const list = n.wg === 'allapps' ? APPS.slice().sort((a, b) => a[0].localeCompare(b[0])) : APPS.slice(0, 7);
      const cols = Math.max(1, Math.floor((w - 16) / 88));
      const fitAll = Math.floor((bodyH - 8) / 92) * cols >= list.length;
      const rowsCap = Math.max(1, Math.floor((bodyH - (fitAll ? 8 : MORE + 4)) / 92));
      const cap = fitAll ? list.length : rowsCap * cols;
      c.apps = list.slice(0, cap).map(a => ({ name: a[0], icon: IC[a[1]] }));
      c.cols = cols; c.more = list.length - c.apps.length;
      if (n.wg === 'allapps') c.tag = 'A to Z'; else if (n.wg === 'apps') c.tag = 'in your order';
    } else if (n.wg === 'continue') {
      c.body = 'continue'; c.tag = 'KOReader'; c.narrow = w < 420;
    } else if (n.wg === 'sky') {
      c.body = 'sky'; c.tag = 'sky.lua';
    } else if (n.wg === 'notes') { c.body = 'sky'; } else { c.body = 'sky'; }
    c.moreT = c.more ? '+' + c.more + ' more' : '';
    c.rowsT = c.rows.length;
    return c;
  };

  /* ---------- A whole screen ---------- */
  H.page = o => {
    const land = o.orient === 'landscape', d = DIM[land ? 'landscape' : 'portrait'];
    const tree = (P[o.tmpl || 'p1'] || P.p1).root;
    const lay = H.layout(tree, land, { dh: o.dh });
    const other = H.layout(tree, !land, { dh: o.dh });
    const widgets = lay.map(r => ({ id: r.n.id, kind: r.n.wg, x: r.x, y: r.y, w: r.w, h: r.h, cls: 'hm-wg', c: H.card(r.n, r.w, r.h, o) }));
    return { d, widgets, short: !!lay.short, deficit: lay.deficit || 0, shortOther: !!other.short, deficitOther: other.deficit || 0, orient: land ? 'landscape' : 'portrait' };
  };
  H.cases = (kind, extra) => {
    const d = WG[kind], base = { wg: kind, id: kind };
    const mk = (cap, size, o) => ({ cap, w: size[0], h: size[1], size: size[0] + ' × ' + size[1], c: H.card(base, size[0], size[1], o) });
    if (kind === 'month') return { sm: [mk('Smallest', d.sm, { ink: true }), mk('Smallest · empty', d.sm, { ink: true, empty: true })], lg: [mk('Preferred', d.lg, { ink: true }), mk('Preferred · empty', d.lg, { ink: true, empty: true })] };
    return {
      sm: [mk('Smallest · in the hand', d.sm, { ink: true }), mk('Smallest · text only', d.sm, { ink: false }), mk('Smallest · empty', d.sm, { ink: true, empty: true })],
      lg: [mk('Preferred · in the hand', d.lg, { ink: true, later: extra && extra.later }), mk('Preferred · text only', d.lg, { ink: false, later: extra && extra.later })]
    };
  };
  H.ADD = [
    { grp: 'Built in', sub: 'Home’s own widgets, shipped with Home', ids: ['apps', 'allapps', 'cat', 'continue', 'notes', 'next', 'updates'] },
    { grp: 'From the planner', sub: 'Modules installed with the planner; they draw your handwriting', ids: ['today', 'week', 'todo', 'month'] },
    { grp: 'Your widgets', sub: 'Script widgets in your own folder', ids: ['sky'] }
  ];
  window.HOME = H;
})();

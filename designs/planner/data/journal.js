/* The planner's journal boards (GlassineOS/planner spec 003): the sample day's entries, the results the
 * paper replies with, the marked days and the journal's settings. Everything is made up (no names, no
 * brands); the day is the planner's sample Thursday 11 March (data/planner.js). The ink is the
 * planner's synthetic ink (PLANNER.ink); results, times and headings are typed, never ink.
 * Needs data/planner.js first. */
(function () {
  'use strict';
  const PL = window.PLANNER, J = {};
  const MONTH = PL.MONTH;
  J.dow3 = d => PL.DOW[(MONTH.first + d - 1) % 7].slice(0, 3);
  J.dateText = d => J.dow3(d) + ' ' + d + ' Mar';
  J.TODAY = MONTH.today;

  /* ---------- Icons (stroke paths, the planner's set) ---------- */
  J.IC = {
    chevL: 'M15 5l-7 7 7 7', chevR: 'M9 5l7 7-7 7', plus: 'M12 5v14 M5 12h14', close: 'M6 6l12 12 M18 6L6 18',
    info: 'M12 3a9 9 0 1 0 0 18 9 9 0 0 0 0-18z M12 11v6 M12 7.5h.01', search: 'M10.5 4a6.5 6.5 0 1 0 0 13 6.5 6.5 0 0 0 0-13z M15.3 15.3L20 20',
    clock: 'M12 3a9 9 0 1 0 0 18 9 9 0 0 0 0-18z M12 7v5l3 2',
    calendar: 'M4 6h16v14H4z M4 10h16 M8 3v5 M16 3v5', edit: 'M4 20h4L19 9l-4-4L4 16z M13.5 6.5l4 4', trash: 'M5 7h14 M9 7V4h6v3 M7 7l1 13h8l1-13',
    home: 'M4 11l8-7 8 7v9h-5v-6h-6v6H4z', wifi: 'M2.5 9a14 14 0 0 1 19 0 M5.5 12.5a9.5 9.5 0 0 1 13 0 M8.5 16a5 5 0 0 1 7 0 M12 19.5h.01', battery: 'M3 8h16v8H3z M21 11v2 M5.5 10.5h9v3h-9z',
    entry: 'M5 4h14v16H5z M8 9h8 M8 13h8 M8 17h5', event: 'M4 5h16v15H4z M8 3v4 M16 3v4 M8 11h5 M8 15h8', todo: 'M4 6h3v3H4z M10 7.5h10 M4 14h3v3H4z M10 15.5h10',
    list: 'M4 7h2 M9 7h11 M4 12h2 M9 12h11 M4 17h2 M9 17h11', ask: 'M9 9a3 3 0 1 1 4.5 2.6c-1 .6-1.5 1.2-1.5 2.4 M12 17.5h.01 M12 3a9 9 0 1 0 0 18 9 9 0 0 0 0-18z',
    margin: 'M4 5h16v14H4z M15 5v14 M17.5 9h.01 M17.5 12h.01 M17.5 15h.01', link: 'M10 14a4 4 0 0 0 5.7 0l3-3a4 4 0 0 0-5.7-5.7l-1 1 M14 10a4 4 0 0 0-5.7 0l-3 3a4 4 0 0 0 5.7 5.7l1-1',
    lock: 'M6 11h12v9H6z M8.5 11V8a3.5 3.5 0 0 1 7 0v3', server: 'M4 5h16v6H4z M4 13h16v6H4z M8 8h.01 M8 16h.01'
  };

  /* ---------- The day: entries in the order begun (FR-008), an event note among them (FR-017) ---------- */
  J.ENTRIES = [
    { id: 'j1', time: '07:48', text: 'light on the kitchen wall again. made soup for the week and had the radio on low.' },
    { id: 'j2', time: '14:55', note: { title: 'dentist', ev: 'e3', when: '14:00–15:00' }, text: 'a quick visit. no new fillings, next check in September. bring the insurance card again.' },
    { id: 'j3', time: '20:10', text: 'a long walk after dinner. the park smelled of rain. read two chapters and thought about the shelf. need longer screws, will look tomorrow.' }
  ];
  // a second note on the same event, begun later (Scenario 5)
  J.NOTE2 = { id: 'j2b', time: '16:10', note: { title: 'dentist', ev: 'e3', when: '14:00–15:00' }, text: 'asked about the x-ray from May. they will post a copy, bring it to the next check.' };
  // the question of the paper-replies boards: the last paragraph of the entry being written (FR-040)
  J.ASK = { id: 'j4', time: '21:32', text: 'when did I last go to the dentist?', question: 'when did I last go to the dentist' };
  // a slot note of the day (001 FR-022): the planner's sample morning note
  J.SLOT = { name: 'Morning', lines: PL.data.NOTE.day.morning.split('|') };
  // the day's events, in time order, as the margin shows them (FR-012)
  J.EVENTS = [{ id: 'e5', when: 'all day', t: 'bin day' }, { id: 'e1', when: '07:00', t: 'run' }, { id: 'e2', when: '09:30', t: 'team call' },
    { id: 'e3', when: '14:00', t: 'dentist' }, { id: 'e4', when: '17:30', t: 'pick up the parcel' }];

  /* ---------- Results of Ask (FR-041, FR-045): kind, date, a reading cut to about 80 characters ---------- */
  J.RESULTS = [
    { kind: 'Note', d: 9, t: 'on dentist check · she said the left side needs more care. a softer brush head, and floss every evening.' },
    { kind: 'Event', d: 9, t: 'dentist check · 08:30–09:00' },
    { kind: 'Entry', d: 2, t: 'toothache again. called for an appointment, they could see me on the ninth.' },
    { kind: 'To-do', d: 8, t: 'buy a softer toothbrush', done: true },
    { kind: 'Entry', d: 6, t: 'too many sweets at the party. my teeth hurt, remember to ask about it.' },
    { kind: 'To-do', d: 3, t: 'order floss' },
    { kind: 'Event', d: 3, t: 'dentist, moved to the ninth' },
    { kind: 'Entry', d: 1, t: 'new month, new plans. start with the dentist and the passport.' },
    // the next 8, behind More
    { kind: 'Entry', d: 5, t: 'the gum is still tender when I brush.' }
  ];
  J.INDEX_NEWEST = 'Wed 10 Mar';
  J.ICON = { Entry: 'entry', Note: 'edit', Event: 'event', 'To-do': 'todo' };

  /* ---------- Marked days: dates that hold journal entries or event notes (FR-013) ---------- */
  J.MARKED = [1, 2, 3, 5, 6, 8, 9, 11, 12, 14, 17, 19, 23, 26];
  J.isMarked = d => J.MARKED.indexOf(d) >= 0;
  // a ribbon, the planner's own small drawing; the mini month's event dot stays a dot
  J.RIBBON = 'M1 0.75h9v13L5.5 11 1 13.75z';

  /* ---------- Ink: one run of words, broken into lines by an estimate of their width ---------- */
  // The words are made once (each word's ink is its own), so a width change moves words between lines
  // and every word keeps its ink (FR-007). The estimate is for the ink face at fs; it errs short.
  J.words = (text, fs, salt, opts) => PL.ink(text, Object.assign({ fs, salt: salt || '', mode: 'raw' }, opts || {}));
  J.wrap = (words, fs, width) => {
    const lines = [[]];
    let x = 0;
    words.forEach(w => {
      const wid = w.t.length * fs * 0.54 + fs * 0.4;
      if (x + wid > width && lines[lines.length - 1].length) { lines.push([]); x = 0; }
      lines[lines.length - 1].push(w); x += wid;
    });
    return lines;
  };
  J.typed = (text, fs) => PL.typed(text, { fs });

  /* ---------- Settings (FR-024, FR-027, FR-047, FR-050) ---------- */
  J.PLACES = [
    { id: 'device', name: 'On this device', sub: 'the default · never synced', state: 'ok' },
    { id: 'cloud', name: 'cloud.example.org', sub: 'Team and Family · its server takes journal entries', state: 'ok' },
    { id: 'cal', name: 'calendar.example.net', sub: 'Work', state: 'refused', why: 'This server keeps events and to-dos only. It says it doesn’t take journal entries, so the journal can’t be kept there.' },
    { id: 'mail', name: 'mail.example.com', sub: 'Home', state: 'unknown', why: 'This server doesn’t say what it keeps. The planner tries once with an entry when you pick it, and says why if it is refused.' }
  ];

  window.JOURNAL = J;
})();

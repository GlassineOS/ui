// SPDX-License-Identifier: GPL-2.0-or-later
// What the boards show of triggers and of workflows you make (hub spec 012 FR-110 to FR-127): the events as the hub names
// them, the words the page says them in, and examples. The workflow `explain-failed-runs`, what waits and what triggers
// did are examples, not the hub's.
(() => {
  // [id, the kind of item it is about, the end of "When …"]; kind "" is an agent asking
  const events = [
    ['issue.opened', 'issue', 'an issue is opened'], ['issue.closed', 'issue', 'an issue is closed'], ['issue.labelled', 'issue', 'an issue gets a label'], ['issue.commented', 'issue', 'someone comments on an issue'],
    ['pr.opened', 'pr', 'a pull request is opened'], ['pr.updated', 'pr', 'a pull request gets new commits'], ['pr.labelled', 'pr', 'a pull request gets a label'], ['pr.commented', 'pr', 'someone comments on a pull request'],
    ['pr.approved', 'pr', 'a pull request is approved'], ['pr.changes_requested', 'pr', 'a pull request is sent back'], ['pr.merged', 'pr', 'a pull request is merged'], ['pr.closed', 'pr', 'a pull request is closed without merging'],
    ['pr.checks_failed', 'pr', 'a pull request’s checks fail'], ['pr.checks_passed', 'pr', 'a pull request’s checks pass'], ['run.failed', 'run', 'a run fails'], ['run.succeeded', 'run', 'a run succeeds'],
    ['agent', '', 'an agent asks'],
  ].map(([id, kind, words]) => ({ id, kind, words }));
  const eventWords = (e) => (events.find((x) => x.id === e) || { words: e }).words;
  const listWords = (xs) => (xs.length < 2 ? xs.join('') : xs.slice(0, -1).join(', ') + ' and ' + xs[xs.length - 1]);
  const eventsWords = (xs) => (xs.length > 1 ? xs.slice(0, -1).map(eventWords).join(', ') + ' or ' + eventWords(xs[xs.length - 1]) : xs.length ? eventWords(xs[0]) : 'nothing yet');
  const fitsStart = (e, on) => (e === 'agent' ? ['issue', 'pr', 'run'].includes(on) : (events.find((x) => x.id === e) || { kind: e.split('.')[0] }).kind === on);
  const limitWords = (t) => [(t.repos || []).length ? 'in ' + listWords(t.repos) : 'in every repository', (t.labels || []).length ? 'labelled ' + t.labels.join(' or ') : ''].filter(Boolean).join(', ');

  // the first text of a new workflow (hubd/machinestore.py, blank)
  const blank = (name) => ({ schema: 1, name, initial: 'session', launch: { personas: ['researcher'], result: 'none' },
    start: [{ on: 'issue', label: name, summary: 'Say what it does.', ceiling: 'Read only.', models: ['sonnet', 'opus'], efforts: ['low', 'medium', 'high'],
      prompt: 'Look at issue {number} of GlassineOS/{repo} and report here, in this session. You change nothing.\n' }],
    state: { session: { final: true, grant: { tools: ['AskUserQuestion'], hub_tools: ['get_issue', 'docs_search', 'work_search', 'notes_find'], checkout: false } } } });
  // a copy under `name` (hubd/machinestore.py, copied): what only one workflow may have is renamed or dropped
  const copy = (def, name) => {
    const d = JSON.parse(JSON.stringify(def)), ids = {};
    d.name = name;
    d.start = (d.start || []).map((s, i) => {
      const id = i ? name.slice(0, 60) + '-' + (i + 1) : name;
      ids[s.id || def.name] = id;
      const out = { ...s, label: s.label + ' (' + name + ')' };
      if (i) out.id = id; else delete out.id;
      delete out.lead; delete out.verb;
      return out;
    });
    if (d.trigger) d.trigger = d.trigger.map((t) => (t.start ? { ...t, start: ids[t.start] || t.start } : t));
    if (d.launch) delete d.launch.singleton;
    return d;
  };

  const explain = blank('explain-failed-runs');
  Object.assign(explain.start[0], { on: 'run', label: 'Say why it failed', summary: 'Reads a failed run and says why it failed.', prompt: 'Look at run {number} of GlassineOS/{repo} and report here, in this session. You change nothing.\n' });
  explain.state.session.grant.hub_tools[0] = 'get_run';
  explain.trigger = [{ on: ['run.failed', 'agent'] }];

  const said = { workflow: 'explain-failed-runs', label: 'Say why it failed', event: 'run.failed', repo: 'images' };
  window.ORGTRIGGERS = {
    events, eventWords, eventsWords, listWords, fitsStart, limitWords, blank, copy,
    NAME: /^[a-z0-9][a-z0-9_-]{0,63}$/,
    mine: { 'explain-failed-runs': explain },
    // what waits and what triggers did, as the hub lists them (GET /api/triggers)
    queue: { running: 3, limit: 3,
      waiting: [{ ...said, id: 'w1', number: 4021, why: 'waits: 3 triggered sessions run at once' }],
      recent: [{ ...said, at: 'Dec 24, 09:59', number: 4007, outcome: 'started', session: 'images-177' },
        { ...said, at: 'Dec 24, 05:39', number: 3988, outcome: 'skipped', why: 'a session of this workflow did it' }] },
  };
})();

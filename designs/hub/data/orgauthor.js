// SPDX-License-Identifier: GPL-2.0-or-later
// Writing a workflow with the workflow author: three examples, played draft by draft. Nothing runs behind them.
// steps have the shape of data/orgflows.js. A draft names what differs from the draft or version before it:
//   mark: 'new' | 'changed' | 'gone' on a step; was: the sentences it replaces
// A turn is [from, text, lines?] as in data/orgwork.js; from 'draft' marks the place where draft n appeared.
(() => {
  const copy = (steps, edits, add = []) => steps.flatMap((s) => {
    const e = edits[s.id];
    return [e ? { ...s, ...e } : { ...s }, ...add.filter((a) => a.after === s.id)];
  });
  const flows = window.ORGFLOWS.flows;
  const read = ['Read code, issues and docs'];

  // 1. a new workflow, from a sentence
  const cause = { id: 'cause', name: 'Find the cause', who: ['CI diagnostician'], says: 'Reads the failed run and names the cause and the smallest fix.', may: [...read, 'Read runs and their logs'], asks: [], device: null,
    next: [['fix', 'The cause is in our code'], ['issue', 'The cause is somewhere else']] };
  const fix = { id: 'fix', name: 'Fix', who: ['CI fixer'], says: 'Makes the smallest fix on a branch and opens a draft pull request.', may: [...read, 'Run commands in a sandbox', 'Push to its own branch'], asks: [], device: null,
    next: [['ready', 'The checks pass'], ['issue', 'It has tried 3 times and they still fail']] };
  const ready = { id: 'ready', name: 'Ready to merge', who: ['You'], says: 'The pull request waits for you, with the cause in its first line.', may: [], asks: ['Merging'], device: null, next: [['merged', 'You merge it'], ['fix', 'You ask for changes', 'back']] };
  const merged = { id: 'merged', name: 'Merged', end: true, who: [], says: 'The fix is in.', may: [], asks: [], device: null, next: [] };
  const issue = { id: 'issue', name: 'Draft an issue', side: true, end: true, who: ['Issue writer'], says: 'Drafts an issue with the cause and what was tried. You file it.', may: read, asks: ['Filing the issue'], device: null, next: [] };
  const again = { id: 'again', name: 'Run it again', mark: 'new', who: ['The hub'], says: 'Runs the failed job once more, before anyone reads anything.', may: ['Run a failed job again, once'], asks: [], device: null,
    next: [['passed', 'It passes this time'], ['cause', 'It fails again']] };
  const passed = { id: 'passed', name: 'Noted as flaky', side: true, end: true, mark: 'new', who: ['The hub'], says: 'Notes the test as flaky, and stops.', may: [], asks: [], device: null, next: [] };

  const fresh = {
    id: 'new', flow: null, title: 'From a failed run to a fix', starts: 'From a run: “Fix this failure”', about: 'A failed run gets its cause found and a small fix, or an issue when the fix isn’t ours.',
    save: 'Save as a new workflow', savedWords: 'Saved. “Fix this failure” is now on every failed run.',
    asked: 'When a run fails on main, find out why and fix it if it’s small. Otherwise write it down.',
    drafts: [
      { n: 1, did: 'Four steps, and an issue when the fix isn’t ours', steps: [cause, fix, issue, ready, merged].map((s) => ({ ...s, mark: 'new' })),
        rights: ['Push to its own branch'], checks: ['Every step can be reached and left', 'Fixing stops after 3 tries', 'Merging and filing stay with you'],
        past: [['images, release build', 'Would have opened a fix', 'It was fixed by hand after 2 days'], ['shell, account tests', 'Would have opened a fix', 'It passed when it ran again'], ['epd, lint', 'Would have opened a fix', 'It was fixed by hand the same day']] },
      { n: 2, did: 'Runs a failed job once more before anyone reads it', steps: [again, passed, cause, fix, issue, ready, merged],
        rights: ['Run a failed job again, once'], checks: ['Every step can be reached and left', 'Fixing stops after 3 tries', 'Merging and filing stay with you'],
        past: [['images, release build', 'Would have opened a fix', 'It was fixed by hand after 2 days'], ['shell, account tests', 'Noted as flaky, nobody started', 'It passed when it ran again'], ['epd, lint', 'Would have opened a fix', 'It was fixed by hand the same day']] },
    ],
    // what has been said by the time each draft stands; the ask under a draft leads to the next one
    talk: [
      [['you', 'When a run fails on main, find out why and fix it if it’s small. Otherwise write it down.'],
        ['tools', 'Read 3 workflows and 12 failed runs', ['read_workflow run-investigate', 'read_workflow run-fix', 'read_workflow pr-fix-checks', 'list_runs status=failure limit=12']],
        ['agent', 'You have “Investigate failure” and “Fix on a branch” already, but you start each by hand. I joined them and added the way out when the cause isn’t ours.'],
        ['draft', 1],
        ['agent', 'I tried it on 3 past failures. One of them, the account tests in shell, passed when it ran again, so a fixer would have worked for nothing.']],
      [['agent', 'Done. A failed job runs once more first. On the same 3 failures, nobody would have started for the flaky one.'], ['draft', 2]],
    ],
    asks: [
      { title: 'Run a failed job once more before anyone looks?', text: '4 of the last 12 failures passed the second time. It costs one more run of the failed job.', answers: ['Yes, once', 'No, keep it like this'], says: ['Yes, once.', 'No, keep it like this.'] },
      null,
    ],
  };

  // 2. a change to a workflow that runs today
  const impl = flows.find((f) => f.id === 'implementor');
  const now = impl.steps.filter((s) => !s.proposed);
  const review = now.find((s) => s.id === 'review');
  const skip = copy(now, { review: { mark: 'changed', next: [['merge-ready', 'The review and the checks pass, and only docs changed'], ...review.next],
    was: 'Every change went to Test.' } });
  const change = {
    id: 'change', flow: 'implementor', title: impl.title, starts: impl.starts, about: impl.about,
    save: 'Save as version 8', savedWords: 'Saved as version 8. The 2 pieces of work that run on version 7 finish on it.',
    asked: 'A change that only touches docs doesn’t need the QA engineer.',
    drafts: [
      { n: 1, did: 'A docs-only change goes from Review to Ready to merge', steps: skip, rights: [], checks: ['Every step can be reached and left', 'The way back is limited to 3 rounds', 'It may do nothing it couldn’t do before'],
        past: [['Installer: the README is out of date', 'Would have skipped Test, 14 minutes sooner', 'QA found nothing'], ['Accounts: remove sync', 'Nothing would have changed', 'QA found 1 problem'], ['Boards: search', 'Nothing would have changed', 'QA found nothing']] },
    ],
    talk: [
      [['you', 'A change that only touches docs doesn’t need the QA engineer.'],
        ['tools', 'Read the workflow and the 9 sessions that ran on it', ['read_workflow implementor', 'docs_search "workflows"']],
        ['agent', 'Of the 9 past pieces of work, 2 only touched docs. The QA engineer found nothing in either and took 14 minutes on average.'],
        ['draft', 1],
        ['agent', 'Docs means files under docs/ and Markdown files. A pull request that also touches code still goes to Test.']],
    ],
    asks: [null],
  };

  // 3. the Steward's proposal, opened to ask for something else
  const add = impl.steps.find((s) => s.proposed), qa = impl.steps.find((s) => s.id === 'qa');
  const held = copy(impl.steps, { [add.id]: { mark: 'new' }, qa: { mark: 'changed', was: 'A tested change was ready to merge.',
    next: qa.next.map((x) => x[0] === add.next[0][0] ? [add.id, x[1], x[2]] : x) } });
  const device = {
    id: 'device', flow: 'implementor', title: impl.title, starts: impl.starts, about: impl.about,
    save: 'Save as version 8', savedWords: 'Saved as version 8. The 2 pieces of work that run on version 7 finish on it.', asked: '',
    drafts: [
      { n: 1, did: 'Adds the step “On the device” after Test', steps: held, rights: ['Run tests on a device you lent'], checks: impl.change.checks.slice(0, 2),
        past: [['Boot: board keys', 'Would have waited for a device', 'It was merged without a run on one'], ['Accounts: remove sync', 'Nothing would have changed', 'QA found 1 problem'], ['Boards: search', 'Nothing would have changed', 'QA found nothing']] },
    ],
    talk: [
      [['draft', 1], ['agent', 'The Steward asked for this step: ' + impl.change.text[0].toLowerCase() + impl.change.text.slice(1)], ['agent', 'What should be different?']],
    ],
    asks: [null],
  };

  window.ORGAUTHOR = {
    // what the board says around the examples
    empty: 'Its steps appear here as you describe it.',
    reply: 'Got it. (An example: no workflow author runs behind this board.)',
    played: '(This board plays one example, whatever you type.)',
    declined: 'All right. Draft 1 stays as it is, and you can save it.',
    examples: { new: fresh, change, device },
    // what you can say when nothing is written yet
    hints: ['When a run fails on main, find out why and fix it if it’s small. Otherwise write it down.', 'Every pull request that changes the panel code gets a look from the designer.'],
    // what the author noticed in how work ran; each opens the conversation it would start
    noticed: [['Docs-only changes wait for the QA engineer', '2 of the last 9 pieces of work, 14 minutes each, and QA found nothing', 'change']],
  };
})();

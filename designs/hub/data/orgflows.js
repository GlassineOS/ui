// SPDX-License-Identifier: GPL-2.0-or-later
// What OrgWorkflows shows: the hub's own default workflows as of 2026-12-24, in plain words. "On the device" is a proposal of
// these boards and exists in no workflow yet. Which work sits in which step is an example (data/orgwork.js holds the work).
window.ORGFLOWS = {
  // what the workflow author opens with; where each idea leads, as the editor's props. The numbers are examples.
  author: {
    says: 'Say what should happen, and when. It drafts the change, the hub checks it, and nothing is saved until you save it. It changes the hub\u2019s workflows; it can\u2019t add a new one.',
    ideas: [
      { text: 'Have a security auditor read changes to credentials', why: '2 of 9 pull requests touched them', go: { flow: 'implementor', draft: 'security' } },
      { text: 'Test boot and kernel changes on a device', why: 'Proposed, not built. The Steward\u2019s change is waiting for your answer', go: { flow: 'implementor', draft: 'device' } },
      { text: 'When a run fails on main, find out why', why: 'You started this by hand 4 times', go: { flow: '', said: 'When a run fails on main, find out why, and fix it if it\u2019s small.' } },
    ],
  },
  // Where a workflow starts from: [the place, [[the button there, the workflow, what comes out of it]]]
  starts: [
    ['An issue', [['Work on this', 'implementor', 'A pull request ready to merge'], ['Design it on the boards', 'design', 'Boards in a draft pull request'], ['Draft docs for it', 'issue-docs', 'A docs pull request'], ['Triage', 'issue-triage', 'Labels for you to apply'], ['Open a session', 'issue-session', 'Yours to steer']]],
    ['A pull request', [['Take this on', 'implementor', 'Reviewed and ready to merge'], ['Review this PR', 'pr-review', 'A review for you to post'], ['Address review', 'pr-address-review', 'Fixes on its branch'], ['Fix failing checks', 'pr-fix-checks', 'Fixes on its branch'], ['Prepare for merge', 'pr-merge-prep', 'A report'], ['Security audit', 'pr-security-audit', 'One comment'], ['Explain the diff', 'pr-explain', 'A report'], ['Open a session', 'pr-session', 'Yours to steer']]],
    ['A run', [['Investigate failure', 'run-diagnose', 'The cause and the smallest fix'], ['Fix on a branch', 'run-fix', 'A draft pull request'], ['Check for flakiness', 'run-flaky', 'A report'], ['Why was it slow?', 'run-slow', 'A report'], ['Explain this run', 'run-explain', 'A report']]],
    ['A repository', [['Maintain this repository', 'repo-maintainer', 'Keeps its work moving'], ['Issue', 'new-issue', 'Draft issues'], ['Roadmap item', 'new-roadmap-item', 'Draft issues'], ['Security audit', 'new-security-audit', 'Draft issues'], ['Architecture audit', 'new-architecture-audit', 'Draft issues'], ['Docs gap sweep', 'new-docs-sweep', 'Draft issues'], ['Dependency review', 'new-dependency-review', 'Draft issues']]],
    ['The project', [['Steward', 'project-steward', 'Keeps the overview'], ['Ask for a workflow change', 'workflow-change', 'A change for you to save'], ['Research a question', 'knowledge-research', 'A report'], ['Compact notes', 'notes-compact', 'Changes for you to apply'], ['Sweep notes', 'notes-sweep', 'Draft issues']]],
  ],
  // The workflows with more than one step. next: [to, when, "back" for a way back]. may: what the step allows. asks: what it asks you.
  flows: [
    { id: 'implementor', title: 'From an issue to a pull request ready to merge', starts: 'Work on this, Take this on', version: 'Version 7',
      about: 'An implementor leads and never builds. An engineer makes the change, a code reviewer reads it, and a QA engineer runs it.',
      steps: [
        { id: 'implement', name: 'Implement', who: ['Engineer', 'Designer, for a design question no board answers'], says: 'The engineer makes the change on its own branch and opens a draft pull request.', may: ['Read code, issues and docs', 'Run commands in a sandbox', 'Push to its own branch', 'Comment on the pull request'], asks: ['Starting a design session'],
          next: [['review', 'The engineer is done and the checks pass'], ['fix', 'The engineer is done and the checks fail', 'back'], ['stuck', 'The engineer is blocked']], device: null },
        { id: 'review', name: 'Review', who: ['Code reviewer, a fresh one each round'], says: 'A code reviewer reads the change since the last round and gives a verdict.', may: ['Read code, issues and docs', 'Run commands in a sandbox', 'Comment on the pull request'], asks: [],
          next: [['qa', 'The review and the checks pass'], ['fix', 'The review or the checks fail', 'back'], ['stuck', 'It has been fixed 3 times and still fails']], device: null },
        { id: 'qa', name: 'Test', who: ['QA engineer, when a person sees or uses the change', 'Designer, when a board covers it'], says: 'The QA engineer runs the change and checks that its tests cover what matters.', may: ['Read code, issues and docs', 'Run commands in a sandbox', 'Use the development hub'], asks: [],
          next: [['merge-ready', 'The tests and the checks pass'], ['fix', 'Something fails', 'back'], ['stuck', 'It has been fixed 3 times and still fails']], device: 'It runs in a sandbox and can\u2019t reach a device.' },
        { id: 'device', proposed: true, name: 'On the device', who: ['The hub runs the tests', 'QA engineer reads the results'], says: 'Proposed, not built. The QA engineer names the tests. The hub runs them once you lend a device, and records the commit, the device and the system it ran on.', may: ['Name tests that the repository already holds', 'Read their results'], asks: ['Lending a device, when a test restarts it, closes apps or changes its screen'],
          next: [['merge-ready', 'Every test passed for the latest commit'], ['fix', 'A test failed', 'back'], ['stuck', 'It has been fixed 3 times and still fails']],
          device: 'Needed when the change touches boot, loader, linux, images, packages, epd or sway. Otherwise this step is skipped, and the work says so.' },
        { id: 'fix', name: 'Fix', side: true, who: ['The same engineer, resumed'], says: 'The engineer fixes what the review, the tests or the checks found. At most 3 rounds.', may: ['Read code, issues and docs', 'Run commands in a sandbox', 'Push to its own branch'], asks: [],
          next: [['review', 'The fixes are in and the checks pass'], ['stuck', 'The engineer is blocked']], device: 'A new commit makes earlier device results out of date.' },
        { id: 'stuck', name: 'Stuck', side: true, end: true, who: ['You'], says: 'Three rounds of fixes didn\u2019t settle it, or the engineer is blocked. You decide how it goes on.', may: [], asks: ['How to go on'], next: [], device: null },
        { id: 'merge-ready', name: 'Ready to merge', who: ['You'], says: 'Everything passed. Merging is your decision.', may: ['Mark the pull request as ready'], asks: ['Merging'],
          next: [['merged', 'You merge it'], ['fix', 'The checks start to fail', 'back']], device: null },
        { id: 'merged', name: 'Merged', end: true, who: [], says: 'The work is done.', may: [], asks: [], next: [], device: null },
      ],
      change: { by: 'Steward', title: 'Add a step: On the device', text: 'Proposed, not built. A change to boot, kernel or panel code can merge today without ever having run on a device, because the QA engineer works in a sandbox. It can\u2019t be saved yet: the hub doesn\u2019t know how a device test went.', yes: 'Open it in the editor', no: 'Discard', checks: ['Every step can be reached and left', 'The way back is limited to 3 rounds', 'Replayed on 3 past pull requests: 1 would have waited for a device'] } },
    { id: 'repo-maintainer', title: 'Maintain a repository', starts: 'Maintain this repository', version: 'Version 2', about: 'A maintainer keeps a repository\u2019s work moving and starts an implementor for each issue that is ready, at most 3 at once.',
      steps: [
        { id: 'track', name: 'Track', who: ['Repository maintainer', 'Implementors, at most 3'], says: 'Sorts open issues and pull requests by how far they are, and starts an implementor for an issue that is ready.', may: ['Read issues, pull requests and runs', 'Start implementors'], asks: ['The first implementor it starts'], next: [['stalled', 'Something hasn\u2019t moved for days'], ['spent', 'Its token budget is used up']], device: null },
        { id: 'stalled', name: 'Unblock', who: ['Repository maintainer'], says: 'Acts on what has stalled, or brings it to you with a proposal.', may: ['Read issues, pull requests and runs'], asks: ['What it can\u2019t decide itself'], next: [['track', 'Every stall is dealt with', 'back'], ['spent', 'Its token budget is used up']], device: null },
        { id: 'spent', name: 'Budget used', end: true, who: [], says: 'Says where the repository\u2019s work stands, and stops.', may: [], asks: [], next: [], device: null },
      ] },
    { id: 'qa-audit', title: 'Test a change', starts: 'Started by other workflows', version: 'Version 3', about: 'A QA engineer runs a pull request and checks whether its tests cover what matters.',
      steps: [
        { id: 'run', name: 'Run it', who: ['QA engineer'], says: 'Runs the repository\u2019s tests and checks, and the development hub where the change shows there.', may: ['Read code, issues and docs', 'Run commands in a sandbox'], asks: [], next: [['report', 'It ran, and what couldn\u2019t run is known']], device: 'It runs in a sandbox and can\u2019t reach a device.' },
        { id: 'report', name: 'Report', end: true, who: ['QA engineer'], says: 'Hands a verdict and its findings to the implementor.', may: [], asks: [], next: [], device: null },
      ] },
    { id: 'workflow-change', title: 'Change a workflow', starts: 'Ask for a workflow change', version: 'Version 1', about: 'You say what should change. A workflow author drafts it, the hub checks it, and you save it.',
      steps: [
        { id: 'draft', name: 'Draft', who: ['Workflow author'], says: 'Writes the change. The hub checks each draft and replays it on past sessions.', may: ['Read workflows and how sessions ran', 'Keep drafts'], asks: [], next: [['review', 'The draft allows something sensitive'], ['propose', 'The draft passes and allows nothing sensitive'], ['ask', 'Three drafts in a row fail']], device: null },
        { id: 'ask', name: 'Ask you', side: true, who: ['You'], says: 'Says what the checks found and what it proposes.', may: [], asks: ['How to go on'], next: [['draft', 'You answer', 'back']], device: null },
        { id: 'review', name: 'Review', who: ['Code reviewer'], says: 'Reads a draft that would allow something sensitive.', may: ['Read the draft'], asks: [], next: [['propose', 'The review passes'], ['draft', 'The review fails', 'back']], device: null },
        { id: 'propose', name: 'Your decision', end: true, who: ['You'], says: 'You save the change, ask for more, or discard it.', may: [], asks: ['Saving it'], next: [], device: null },
      ] },
  ],
  // [the work's id, the workflow, the step it is in]; a one-step workflow has no step
  running: [['handoff', 'implementor', 'qa', 'device'], ['devices', 'implementor', 'implement'], ['search-boards', 'pr-review'], ['revoked', 'issue-session'], ['locks', 'pr-fix-checks'], ['installer-docs', 'issue-docs']],
};

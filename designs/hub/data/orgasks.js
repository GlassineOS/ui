// SPDX-License-Identifier: GPL-2.0-or-later
// What sessions ask a person, as OrgAsk shows it: only what the hub really gets. Examples.
// question or permission: { id, kind, session, who, family, face, since, refs, after,
//   permission only: tool, command, why (its own words), always (what "Always allow" would cover), left and wait (seconds),
//   questions: [{ id, header, question, multi, options: [{ label, recommended, description, preview?: { kind: 'diff' | 'text', body } }] }] }
// A diff body is text whose lines start with '+', '-' or a space. Anything else is shown as it is.
// merge or device (a decision, not a question): { id, kind, session, who, ..., decision: { id, made, says, why, head?, actions?, device?, ends?, after } }
// trigger (a start that asks first; no session asks): decision: { id, made, workflow, label, event, repo, number, author, reasons, after }
window.ORGASKS = [
  { id: 'revoked-fix', kind: 'question', session: 'revoked-fix', who: 'Engineer', family: 'build', face: 'En', since: '38 min', refs: ['shell#118'],
    after: 'Good, I\u2019ll do that and open a pull request.',
    questions: [{ id: 'fix', header: 'Fix', question: 'Which fix do you want?', multi: false, options: [
      { label: 'Wait for the sync in the test (Recommended)', recommended: true, description: 'Changes only the test: it waits until the sync has stopped.',
        preview: { kind: 'diff', body: ' def test_revoked_password(account, server):\n     server.revoke(account.user)\n     account.sync()\n+    wait_until(lambda: not account.syncing,\n+               timeout=5)\n     assert account.status == "sign-in needed"' } },
      { label: 'Make the account report it sooner', recommended: false, description: 'Changes the program: the account stops saying \u201cSyncing\u201d as soon as the server refuses the password.',
        preview: { kind: 'diff', body: ' def _on_reply(self, reply):\n     if reply.code == 401:\n-        self._queue.retry_later()\n+        self._queue.stop()\n+        self.syncing = False\n+        self._set_status("sign-in needed")\n         return\n     self._apply(reply)' } },
      { label: 'Mark the test as flaky for now', recommended: false, description: 'The test runs again when it fails, up to 3 times.',
        preview: { kind: 'diff', body: '+@pytest.mark.flaky(reruns=3)\n def test_revoked_password(account, server):\n     server.revoke(account.user)' } },
    ] }] },
  { id: 'devices-page', kind: 'question', session: 'devices-page', who: 'Engineer', family: 'build', face: 'En', since: '6 min', refs: ['hub:device-hub'],
    after: 'Thanks. I\u2019ll build the page that way.',
    questions: [
      { id: 'card', header: 'Card', question: 'How should a lent device show on the Work page?', multi: false, options: [
        { label: 'A line under the repositories (Recommended)', recommended: true, description: 'One line with the device, what runs and how long is left.',
          preview: { kind: 'text', body: 'repositories: images, shell, hub\nimages: 2 working    shell: 1 waiting    hub: idle\n\nNote Air   Lent: cold boot test, 5 min left   [Take back]' } },
        { label: 'A card of its own at the top', recommended: false, description: 'Bigger, with the tests that wait and a button to take it back.',
          preview: { kind: 'text', body: 'Note Air   [Lent]\nCold boot with a broken kernel    5 min left\n1 test waits after it\n[Take back]  [Open]\n\nimages   shell   hub' } },
        { label: 'Only on the piece of work', recommended: false, description: 'The Work page stays as it is.',
          preview: { kind: 'text', body: 'Note Air: cold boot through the block list\nimages#147   checks fail\nQA engineer fixes the test fixture\n\nNote Air   Lent to this work' } },
      ] },
      { id: 'mayrun', header: 'May run', question: 'Which tests may run without asking you?', multi: true, options: [
        { label: 'Only read the state (Recommended)', recommended: true, description: 'Battery, USB mode and which system is running.' },
        { label: 'Take a picture of the screen', recommended: false, description: 'The picture stays on this computer.' },
        { label: 'Copy files', recommended: false, description: 'To and from a test folder on the device.' },
        { label: 'Restart it', recommended: false, description: 'For tests that need a fresh start.' },
      ] },
      { id: 'results', header: 'Results', question: 'Where should test results be kept?', multi: false, options: [
        { label: 'On this computer, with the other results (Recommended)', recommended: true, description: 'In the artifacts folder. Nothing goes into a repository.' },
        { label: 'Also as a short note on the pull request', recommended: false, description: 'Passed or failed, the device and the base. Anyone who can read the repository sees it.' },
      ] },
    ] },
  { id: 'keep-branch', kind: 'question', session: 'installer-51', who: 'Docs writer', family: 'write', face: 'Do', since: '3 min', refs: ['installer#51'], after: 'I\u2019ll do that.',
    questions: [{ id: 'where', header: 'Where', question: 'Should the README change go in its own pull request?', multi: false, options: [
      { label: 'Its own pull request (Recommended)', recommended: true, description: '' },
      { label: 'With the next code change', recommended: false, description: '' },
    ] }] },
  { id: 'push-locks', kind: 'permission', session: 'locks-fix', who: 'CI fixer', family: 'investigate', face: 'CI', since: '2 min', refs: ['images#177'],
    tool: 'Bash', command: 'git push origin fix/image-locks', why: 'Push the pinned versions so that the checks run again', always: 'git push origin fix/image-locks',
    left: 480, wait: 600, after: 'Pushed. The checks are running.', questions: [] },
  { id: 'merge-96', kind: 'merge', session: 'boards-review', who: 'Code reviewer', family: 'review', face: 'Re', since: '26 min', refs: ['ui#96'], questions: [],
    decision: { id: 'd-7c41', made: '26 min ago', says: 'Merge ui#96 at 4be19a0c2d77', head: '4be19a0c2d77',
      why: 'All checks pass, and the review found nothing open. It adds 366 lines to boards only.', after: 'Merged. The boards are on the site in a few minutes.' } },
  { id: 'lend', kind: 'device', session: 'handoff-lead', who: 'Implementor', family: 'build', face: 'Im', since: '4 min', refs: ['images#147'], questions: [],
    decision: { id: 'd-3f2a', made: '4 min ago', says: 'Go for reboot and eye-test, on note-air, for handoff-lead, 2 runs left', actions: ['reboot', 'eye-test'], device: 'note-air', ends: 2,
      why: 'Cold boot with a kernel that can\u2019t start, then a normal boot again. About 8 minutes; if the fallback fails, you hold the power button.', after: 'Thanks. I\u2019m running both boot tests now.' } },
  // a trigger that doesn't start by itself (hub spec 012 FR-114): the hub asks, no session does
  { id: 'start-4033', kind: 'trigger', session: '', who: '', family: 'organise', face: '>_', since: '12 min', refs: ['images run 4033'], questions: [],
    decision: { id: 'd-9b02', made: '12 min ago', workflow: 'explain-failed-runs', label: 'Say why it failed', event: 'run.failed', repo: 'images', number: 4033, author: 'someone',
      reasons: ['it was opened by someone outside the organization', 'it comes from a fork'] } },
  // a problem a session reported, that the Steward puts to the maintainer (hub spec 010 FR-012)
  { id: 'problem-41c0', kind: 'problem', session: 'steward', who: 'The Steward', family: 'steward', face: 'St', since: '6 min', refs: ['images#177'], questions: [],
    decision: { id: 'd-51ce', made: '6 min ago', question: 'May the CI fixer rerun failed jobs of the pull request it works on?', proposal: 'I\u2019d ask the Workflow author to add that one right to pr-fix-checks. It reruns only what already ran, on its own pull request. You save the change, or not.',
      title: 'The CI fixer can\u2019t rerun the job it fixed', session: 'images-177', repo: 'images', number: 177, blocking: true } },
];

// What is asked, in one line: the list in Needs you and the line in a conversation say the same.
window.ORGASKED = (a) => a.title || (a.kind === 'merge' ? 'Merge ' + a.refs[0] + '?' : a.kind === 'device' ? 'May it use ' + a.decision.device + '?' : a.kind === 'problem' ? a.decision.question : a.kind === 'trigger' ? 'Start ' + a.decision.label + ' on ' + a.decision.repo + (a.decision.event.startsWith('run.') ? ' run ' : ' #') + a.decision.number + '?'
  : a.kind === 'permission' ? 'Run a command?' : a.questions.length > 1 ? a.questions.length + ' questions: ' + a.questions.map((q) => q.header).join(', ') : a.questions[0].question);

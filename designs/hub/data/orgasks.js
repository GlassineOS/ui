// SPDX-License-Identifier: GPL-2.0-or-later
// What sessions ask a person, as OrgAsk shows it. Examples.
// { id, kind: 'question' | 'permission' | 'merge' | 'device', who, family, face, since, title, why: [paragraphs], refs, waits, after,
//   reply (optional: an example answer to "Ask back"),
//   questions: [{ id, header, question, help?, multi, other, options: [{ label, recommended, description, effects?: [{ tone, text }],
//     preview?: { kind: 'diff' | 'code' | 'text' | 'mock', title, body } }] }] }
// A diff body is text whose lines start with '+', '-' or a space. A mock body is rows of blocks:
// [[{ t: words, k: 'title' | 'soft' | 'chip' | 'ask' | 'button' | 'main' | 'bar' }]].
window.ORGASKS = [
  { id: 'revoked-fix', kind: 'question', who: 'Engineer', family: 'build', face: 'En', since: '38 min', refs: ['shell#118'],
    title: 'Which fix do you want?',
    why: [
      'The test for a revoked password fails 7 times in 200 runs. It looks at the account before the sync has stopped, so the account still says \u201cSyncing\u201d.',
      'Both fixes work. They differ in what they change: only the test, or also what users see for a moment after a password is revoked.',
      'I ran each of the first two fixes 200 times with no failure. I have not tried them on a device.',
    ],
    waits: 'It waits until you answer.', after: 'Good, I\u2019ll do that and open a pull request.',
    reply: 'Only with the second fix. Today a revoked account can show \u201cSyncing\u201d for about a second before it says that you need to sign in.',
    questions: [{ id: 'fix', header: 'Fix', question: 'Which fix do you want?', multi: false, other: true, options: [
      { label: 'Wait for the sync in the test', recommended: true, description: 'Changes only the test: it waits until the sync has stopped.',
        effects: [{ tone: 'pass', text: 'Users see no difference' }],
        preview: { kind: 'diff', title: 'test/accounts/test_revoked.py', body: ' def test_revoked_password(account, server):\n     server.revoke(account.user)\n     account.sync()\n+    wait_until(lambda: not account.syncing,\n+               timeout=5)\n     assert account.status == "sign-in needed"' } },
      { label: 'Make the account report it sooner', recommended: false, description: 'Changes the program: the account stops saying \u201cSyncing\u201d as soon as the server refuses the password.',
        effects: [{ tone: 'pass', text: 'Also fixes a short wrong \u201cSyncing\u201d for users' }, { tone: 'back', text: 'Touches 3 more files' }],
        preview: { kind: 'diff', title: 'accounts/account.py', body: ' def _on_reply(self, reply):\n     if reply.code == 401:\n-        self._queue.retry_later()\n+        self._queue.stop()\n+        self.syncing = False\n+        self._set_status("sign-in needed")\n         return\n     self._apply(reply)' } },
      { label: 'Mark the test as flaky for now', recommended: false, description: 'The test runs again when it fails, up to 3 times.',
        effects: [{ tone: 'fail', text: 'The fault stays' }],
        preview: { kind: 'diff', title: 'test/accounts/test_revoked.py', body: '+@pytest.mark.flaky(reruns=3)\n def test_revoked_password(account, server):\n     server.revoke(account.user)' } },
    ] }] },
  { id: 'devices-page', kind: 'question', who: 'Engineer', family: 'build', face: 'En', since: '6 min', refs: ['hub:device-hub'],
    title: 'Three choices for the device page',
    why: ['The queue and the device tool work. Before I build the page, I need to know how a lent device looks and what the hub may do by itself.'],
    waits: 'It waits until you answer.', after: 'Thanks. I\u2019ll build the page that way.',
    reply: 'A test can restart the device only if you allow it here or lend it for that test.',
    questions: [
      { id: 'card', header: 'Card', question: 'How should a lent device show on the Work page?', multi: false, other: true, options: [
        { label: 'A line under the repositories', recommended: true, description: 'One line with the device, what runs and how long is left.',
          preview: { kind: 'mock', title: 'Work page', body: [[{ t: 'images', k: 'title' }, { t: 'shell', k: 'title' }, { t: 'hub', k: 'title' }], [{ t: '2 working', k: 'soft' }, { t: 'asks you', k: 'ask' }, { t: 'idle', k: 'soft' }], [{ t: '', k: 'bar' }], [{ t: 'Note Air', k: 'title' }, { t: 'Lent: cold boot test, 5 min left', k: 'soft' }, { t: 'Take back', k: 'button' }]] } },
        { label: 'A card of its own at the top', recommended: false, description: 'Bigger, with the tests that wait and a button to take it back.',
          preview: { kind: 'mock', title: 'Work page', body: [[{ t: 'Note Air', k: 'title' }, { t: 'Lent', k: 'chip' }], [{ t: 'Cold boot with a broken kernel', k: 'soft' }, { t: '5 min left', k: 'soft' }], [{ t: '1 test waits after it', k: 'soft' }], [{ t: 'Take back', k: 'main' }, { t: 'Open', k: 'button' }], [{ t: '', k: 'bar' }], [{ t: 'images', k: 'title' }, { t: 'shell', k: 'title' }, { t: 'hub', k: 'title' }]] } },
        { label: 'Only on the piece of work', recommended: false, description: 'The Work page stays as it is.',
          preview: { kind: 'mock', title: 'Note Air: cold boot through the block list', body: [[{ t: 'images#147', k: 'title' }, { t: 'checks fail', k: 'chip' }], [{ t: 'QA engineer fixes the test fixture', k: 'soft' }], [{ t: '', k: 'bar' }], [{ t: 'Note Air', k: 'title' }, { t: 'Lent to this work', k: 'soft' }]] } },
      ] },
      { id: 'mayrun', header: 'May run', question: 'Which tests may run without asking you?', help: 'Everything you leave out still asks first.', multi: true, other: true, options: [
        { label: 'Only read the state', recommended: true, description: 'Battery, USB mode and which system is running.', effects: [{ tone: 'pass', text: 'Changes nothing on the device' }] },
        { label: 'Take a picture of the screen', recommended: false, description: 'The picture stays on this computer.', effects: [{ tone: 'back', text: 'Shows whatever is on your screen' }] },
        { label: 'Copy files', recommended: false, description: 'To and from a test folder on the device.', effects: [{ tone: 'back', text: 'Writes to the device' }] },
        { label: 'Restart it', recommended: false, description: 'For tests that need a fresh start.', effects: [{ tone: 'fail', text: 'Closes every open app' }] },
      ] },
      { id: 'results', header: 'Results', question: 'Where should test results be kept?', multi: false, other: true, options: [
        { label: 'On this computer, with the other results', recommended: true, description: 'In the artifacts folder. Nothing goes into a repository.' },
        { label: 'Also as a short note on the pull request', recommended: false, description: 'Passed or failed, the device and the base. Anyone who can read the repository sees it.' },
      ] },
    ] },
  { id: 'push-locks', kind: 'permission', who: 'CI fixer', family: 'investigate', face: 'CI', since: '2 min', refs: ['images#177'],
    title: 'Push the fixed image locks?',
    why: ['I pinned the versions that replaced the ones gone from the mirror. The checks run again only once the branch is pushed.'],
    waits: 'Waits 8 minutes more, then it is refused. Nothing runs until you allow it.', after: 'Pushed. The checks are running.',
    reply: 'No. It adds one commit to the branch of images#177 and overwrites nothing.',
    questions: [{ id: 'push', header: 'Push', question: 'May it run this command?', multi: false, other: false, options: [
      { label: 'Allow once', recommended: false, description: '', preview: { kind: 'code', title: 'Command', body: 'git push origin fix/image-locks' } },
      { label: 'Allow this push in this session', recommended: false, description: 'Covers exactly git push origin fix/image-locks, until this session ends. Other branches and --force still ask.' },
      { label: 'Deny', recommended: false, description: '' },
    ] }] },
  { id: 'merge-96', kind: 'merge', who: 'Code reviewer', family: 'review', face: 'Re', since: '26 min', refs: ['ui#96'],
    title: 'Merge ui#96?',
    why: ['All checks pass, and the review found nothing open. It adds 366 lines to boards only.'],
    waits: 'It waits until you answer.', after: 'Merged. The boards are on the site in a few minutes.',
    reply: 'No file outside the designs folder changes.',
    questions: [{ id: 'merge', header: 'Merge', question: 'Merge ui#96?', multi: false, other: false, options: [
      { label: 'Merge', recommended: true, description: '' },
      { label: 'Not yet', recommended: false, description: '' },
    ] }] },
  { id: 'lend', kind: 'device', who: 'Implementor', family: 'build', face: 'Im', since: '4 min', refs: ['images#147'],
    title: 'Lend it the Note Air for 2 tests?',
    why: ['It boots a kernel that can\u2019t start, checks the fallback, and boots normally again; about 8 minutes, 2 restarts; if the fallback fails, you hold the power button.'],
    waits: 'It waits until you answer.', after: 'Thanks. The hub is running both tests now.',
    reply: 'Holding the power button for about 10 seconds restarts it into the normal system.',
    questions: [{ id: 'lend', header: 'Device', question: 'Lend it the Note Air for 2 tests?', multi: false, other: false, options: [
      { label: 'Lend it for these', recommended: true, description: '' },
      { label: 'Lend it for an hour', recommended: false, description: '' },
      { label: 'Not now', recommended: false, description: '' },
    ] }] },
];

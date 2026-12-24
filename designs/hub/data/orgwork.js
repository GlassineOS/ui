// SPDX-License-Identifier: GPL-2.0-or-later
// What OrgWork shows. The issues and pull requests are the organization's own open ones as of 2026-12-23 (public).
// The pieces of work are one reading of them; the sessions, what they say and what they ask are examples.
window.ORGWORK = {
  asOf: '23 December 2026',
  layers: [
    ['System', ['abl', 'boot', 'loader', 'linux', 'images', 'packages', 'builders', 'bootstrap-onyx-noteair', 'qrtr-diag-sink']],
    ['Screen and desktop', ['epd', 'sway', 'protocols', 'shell', 'ui', 'wvkbd']],
    ['Apps', ['home', 'planner', 'pim', 'handwriting', 'rnote', 'assistant', 'llama.cpp', 'installer']],
    ['Project', ['hub', 'workspace', 'docs', 'search', '.github']],
  ],
  // [repository, number, kind, title, state]; a pull request's state is "open|draft fail|pass|run|none"
  items: [
    ["images", 177, "pr", "Locks: refresh, locked versions gone", "open fail"],
    ["images", 147, "pr", "onyx-noteair: board keys for the block-list kernel hand-off (draft, after the device trial)", "open fail"],
    ["ui", 96, "pr", "Boards: Planner Ask \"Looking…\" state; Settings Search page", "open pass"],
    ["handwriting", 179, "pr", "models: release layout of model 7 (one model, several languages)", "open pass"],
    ["shell", 93, "pr", "predict-model: attribution of the word models (Tatoeba, Wikipedia)", "open pass"],
    ["boot", 117, "pr", "Trial boots: glassine.trial=bare keeps nothing", "draft fail"],
    ["linux", 8, "pr", "dma-buf: system_heap: no device sync at the end of a read-only CPU access", "draft pass"],
    ["loader", 48, "pr", "build(deps): bump actions/download-artifact from 4 to 8", "open none"],
    ["loader", 47, "pr", "build(deps): bump actions/checkout from 4 to 7", "open none"],
    ["loader", 46, "pr", "build(deps): bump actions/upload-artifact from 4 to 7", "open none"],
    ["planner", 2, "pr", "Spike: UI prototype of the planner (do not merge)", "draft none"],
    ["handwriting", 24, "pr", "recognizer: words split where the pen left a gap (draft: inert on the data at hand)", "draft none"],
    ["installer", 2, "pr", "spike: fastboot over WebUSB from one Rust core", "draft pass"],
    ["workspace", 21, "pr", "workspace.toml: add installer", "open pass"],
    ["images", 33, "pr", "kernel: reproducible Image.gz across builds from scratch", "draft none"],
    ["hub", 49, "pr", "Notes: delete a note", "draft pass"],
    ["images", 176, "issue", "boot-qemu: noteair-base fails when the initramfs or boot export has to be built (no amd64 emulation on the arm runner)", "open"],
    ["shell", 118, "issue", "test/accounts: \"a revoked password\" is flaky, the account stays in Syncing", "open"],
    ["hub", 114, "issue", "Kernel release check: tree id without provides/features (table growth)", "open"],
    ["hub", 113, "issue", "Containers pack: glassine-setup-apply calls /usr/sbin/glassine-subids, which doesn't exist", "open"],
    ["pim", 8, "issue", "A restore during a running sync is undone by that sync", "open"],
    ["hub", 107, "issue", "Unlock with a pattern or PIN (device and keyring), factors open for more", "open"],
    ["shell", 69, "issue", "Restore apps after a restart (setting)", "open"],
    ["ui", 58, "issue", "Settings > Gestures: boards for a visual gesture setup (13 triggers incl. edges)", "open"],
    ["ui", 57, "issue", "Start menu: boards for the loader menu (e-ink and PC)", "open"],
    ["shell", 59, "issue", "Lock screen on resume for people who opted to lock on suspend", "open"],
    ["ui", 46, "issue", "Installer: boards for the install run screens", "open"],
    ["installer", 51, "issue", "README and CLAUDE.md are out of date: still say \"Nothing built yet\", no command-line, emergency-mode or vendor-data section", "open"],
    ["installer", 39, "issue", "Host access for USB modes: ship a udev rule and a Windows driver step", "open"],
    ["installer", 31, "issue", "emergency-read: open points after #28", "open"],
    ["installer", 18, "issue", "Emergency mode (Qualcomm EDL): backup from stock", "open"],
    ["abl", 1, "issue", "fastboot: only the first command per boot works (receive re-armed with 16 MiB)", "open"],
    ["images", 32, "issue", "Kernel Image.gz differs between two builds from scratch (blocks kernel publishing)", "open"],
    ["boot", 21, "issue", "Bare boot picks a base by name order", "open"],
    ["packages", 23, "issue", "device-onyx-noteair: glassine-clock should provide clock instead of hwclock", "open"],
    ["packages", 22, "issue", "glassine-deploy doesn't install glassine-bootimg-promote's OpenRC script", "open"],
    ["ui", 7, "issue", "Interleaf and design boards (specs 002, 003): build order", "open"],
    ["hub", 57, "issue", "Block-list cold boot (hub#53): on-device test with a deliberately broken kernel", "open"],
    ["hub", 53, "issue", "Note Air kernel hand-off: block-list cold boot from the bootloader", "open"],
    ["hub", 52, "issue", "Workflows: state machines over personas that drive instructions, tool access and which agents start", "open"],
    ["hub", 50, "issue", "A handheld layer between common and e-ink, and SoC packages, so device packages hold only values", "open"],
    ["hub", 25, "issue", "Make Flatpak auto-updates configurable (on by default)", "open"],
    ["bootstrap-onyx-noteair", 1, "issue", "What moves here, and when", "open"],
    ["images", 1, "issue", "What lands here, and in which order", "open"],
    ["protocols", 1, "issue", "Consumers switch from their own copies to this repository", "open"],
    ["epd", 12, "issue", "The CI exception at build.yml:27 also exempts any file named after the driver", "open"],
    ["epd", 10, "issue", "Following the README's real-waveform test puts a vendor file in the tree, and nothing stops it being committed", "open"],
    ["epd", 7, "issue", "The daemon's scan and commit are tested by awk-extracting lines from glassine-epdd-desktop.c", "open"],
    ["epd", 6, "issue", "Separate the kernel link from the drive loop in epd-drm.c (GlassineOS/hub#3)", "open"],
    ["epd", 5, "issue", "Isolate the stock-kernel /dev/ebc backend behind one update interface (GlassineOS/hub#3)", "open"],
    ["epd", 2, "issue", "One panel description for the engine's geometry and wire facts (GlassineOS/hub#3, stage A)", "open"],
    ["epd", 1, "issue", "Should the engine read bit planes during a run?", "open"],
    ["shell", 4, "issue", "Keep in step with the private tree until the cutover", "open"],
    ["shell", 3, "issue", "Place what the first export left out", "open"],
    ["shell", 1, "issue", "Move device-specific code into per-device config", "open"],
    ["hub", 12, "issue", "One command to update the workspace and the hub, and restart what changed", "open"],
    ["hub", 10, "issue", "Give sessions a test environment: make test-env, pre-run by the hub", "open"],
    ["hub", 9, "issue", "Organize checkouts by organization, under a neutral root", "open"],
    ["hub", 8, "issue", "Build images from Dockerfile stages with BuildKit, and migrate to it", "open"],
    ["hub", 7, "issue", "Let sessions test on devices by name", "open"],
    ["hub", 5, "issue", "N64 controller gets no input device on a fresh Bluetooth connect (hid_nintendo -110)", "open"],
    ["hub", 4, "issue", "Let sandboxed sessions fetch through the hub and keep real git", "open"],
    ["hub", 3, "issue", "Make epd device-agnostic", "open"],
    ["hub", 2, "issue", "Build the post-lab workspace from docs/workspace.md", "open"],
    ["sway", 2, "issue", "Integration tests across sway and epd need a home at the pins level", "open"],
    ["sway", 1, "issue", "Port the host tests to run from this repository", "open"]
  ],
  // A piece of work: what it's about, and everything in any repository that belongs to it
  work: [
    { id: 'handoff', hw: ['waits', 'Waits for the Note Air'], title: 'Note Air: cold boot through the block list', refs: ['hub#53', 'hub#57', 'images#147'], device: 'Note Air', lead: 'handoff-lead' },
    { id: 'search-boards', hw: null, title: 'Settings search and the planner\u2019s \u201cLooking\u2026\u201d state', refs: ['ui#96'] },
    { id: 'revoked', hw: null, title: 'Accounts: the revoked password test is flaky', refs: ['shell#118'] },
    { id: 'devices', hw: ['waits', 'One test left on the Note Air'], title: 'Test on devices from the hub', refs: ['hub#7'], branches: [['workspace', 'device-hub'], ['hub', 'device-hub']], device: 'Note Air', lead: 'devices-lead' },
    { id: 'locks', hw: ['needs', 'Needs a run on a device'], title: 'Refresh the image locks', refs: ['images#177'] },
    { id: 'installer-docs', hw: null, title: 'Installer: the README is out of date', refs: ['installer#51'] },
    { id: 'panel', hw: ['needs', 'Needs a run on a device'], title: 'Make the panel engine device-agnostic', refs: ['hub#3', 'epd#2', 'epd#5', 'epd#6'] },
    { id: 'repro', hw: ['needs', 'Needs a run on a device'], title: 'Reproducible kernel images', refs: ['images#32', 'images#33'] },
    { id: 'emergency', hw: ['needs', 'Needs a run on a device'], title: 'Installer: backup and recovery over USB', refs: ['installer#18', 'installer#31', 'installer#39'] },
    { id: 'loader-deps', hw: null, title: 'Loader: update the build actions', refs: ['loader#46', 'loader#47', 'loader#48'] },
  ],
  // A device belongs to the person, who lends it. A test belongs to a piece of work and to one commit; the hub runs it, not the
  // session. needs: what it does beyond reading and running its own program (empty: it only needs the lock).
  devices: [
    { id: 'note-air', name: 'Note Air', usb: 'On USB', battery: '85%, charging', base: '20261213-31290efc', state: 'Free',
      tests: [
        { id: 't-coldboot', title: 'Cold boot with a kernel that can\u2019t start', work: 'handoff', ref: 'images#147', commit: 'latest commit', by: 'QA engineer', minutes: 5, needs: ['Restarts it once'], hands: 'If the fallback fails, you hold the power button.' },
        { id: 't-normal', title: 'Normal boot still works', work: 'handoff', ref: 'images#147', commit: 'latest commit', by: 'QA engineer', minutes: 3, needs: ['Restarts it once'], hands: '' },
        { id: 't-queue', title: 'A waiting session is woken when the lock is free', work: 'devices', ref: 'hub', commit: 'latest commit', by: 'Implementor', minutes: 4, needs: [], hands: '' },
      ],
      results: [
        { title: 'Commands, file copies and a screenshot under the lock', work: 'devices', ref: 'workspace', outcome: 'Passed', when: 'an hour ago', base: '20261213-31290efc', current: true },
        { title: 'Normal boot still works', work: 'handoff', ref: 'images#147', outcome: 'Passed', when: 'yesterday', base: '20261213-31290efc', current: false },
      ] },
  ],
  // under: the session that started this one; without it, you did. live: waits | working | idle. at: the item or branch it works on. A tools message folds its lines.
  sessions: [
    { id: 'images-keeper', who: 'Repo maintainer', family: 'organise', heads: 'images', work: 'handoff', at: 'images:main', live: 'working', since: '1 h', doing: 'Watches two pieces of work',
      log: [['you', 'Look after images today.'], ['tools', 'Read the open issues and pull requests', ['open_work images']], ['agent', 'Two things can move: the block list needs a boot test, and the locks fail their checks. An implementor has the first, and a CI fixer the second.']] },
    { id: 'handoff-lead', under: 'images-keeper', who: 'Implementor', family: 'build', work: 'handoff', at: 'images#147', live: 'waits', since: '4 min', doing: 'Asks for the Note Air',
      ask: { kind: 'device', device: 'note-air', title: 'Lend it the Note Air for 2 tests?', text: 'It boots a kernel that can\u2019t start, checks that the bootloader falls back, and boots normally again. About 8 minutes, 2 restarts. If the fallback fails, you hold the power button.', yes: 'Lend it for these', no: 'Not now',
        after: 'Thanks. The hub is running both tests now. I\u2019ll have the results in about 8 minutes.' },
      log: [
        ['lead', 'Get the block-list hand-off to the point where it can be merged.'],
        ['agent', 'The board keys are in and the image builds. What\u2019s missing is hub#57: a cold boot with a kernel that can\u2019t start.'],
        ['tools', 'Built the image and read the boot log', ['make image BOARD=onyx-noteair', 'dev take --purpose \u201cread the boot log\u201d --expect 5m', 'dev ssh -- dmesg', 'dev release']],
        ['agent', 'The checks on images#147 fail for a missing key in the test fixture. The QA engineer is fixing that. The boot test needs the device.'],
      ] },
    { id: 'handoff-qa', under: 'handoff-lead', who: 'QA engineer', family: 'review', work: 'handoff', at: 'hub#57', live: 'working', since: '11 min', doing: 'Fixes the test fixture',
      log: [
        ['lead', 'images#147 fails its checks. Please fix the fixture and write down the steps for the cold-boot test.'],
        ['tools', 'Ran the board tests', ['make check', 'test_board_keys: missing key \u201cblock_list\u201d']],
        ['agent', 'One fixture predates the new key. I\u2019m adding it and running the tests again.'],
      ] },
    { id: 'handoff-review', under: 'handoff-lead', who: 'Code reviewer', family: 'review', work: 'handoff', at: 'images#147', live: 'idle', since: '1 h', doing: 'Reviewed: 2 comments, both answered',
      log: [['lead', 'Please review images#147.'], ['tools', 'Read the diff and the bootloader docs', ['gh pr diff 147', 'docs_search \u201cblock list\u201d']], ['agent', 'Two comments: the offset needs a bounds check, and the key\u2019s name differs from the docs. Both are fixed now. I have nothing else.']] },
    { id: 'boards-review', who: 'Code reviewer', family: 'review', work: 'search-boards', at: 'ui#96', live: 'waits', since: '26 min', doing: 'Ready to merge',
      ask: { kind: 'merge', title: 'Merge ui#96?', text: 'All checks pass, and the review found nothing open. It adds 366 lines to boards only.', yes: 'Merge', no: 'Not yet', after: 'Merged. The boards are on the site in a few minutes.' },
      log: [['you', 'Review ui#96.'], ['tools', 'Rendered the changed boards', ['boards check designs/planner', 'boards check designs/shell']], ['agent', 'Both boards render cleanly in every voice. I found nothing to change.']] },
    { id: 'revoked-fix', who: 'Engineer', family: 'build', work: 'revoked', at: 'shell#118', live: 'waits', since: '38 min', doing: 'Asks which fix you want',
      ask: { kind: 'question', title: 'Which fix do you want?', text: 'The test looks at the account before the sync has stopped.', yes: 'Wait for the sync in the test', no: 'Make the account report it sooner', after: 'Good, I\u2019ll do that and open a pull request.' },
      log: [['you', 'Find out why shell#118 is flaky.'], ['tools', 'Ran the test 200 times', ['pytest test/accounts -k revoked --count 200', '7 failed, 193 passed']], ['agent', 'It fails when the sync takes longer than a second: the account still says \u201cSyncing\u201d. There are two ways to fix it.']] },
    { id: 'devices-lead', who: 'Implementor', family: 'build', work: 'devices', at: 'hub#7', live: 'working', since: '52 min', doing: 'Reviews both halves',
      log: [['you', 'Wire up all tooling to use the device inside the hub.'], ['agent', 'I split it: one engineer extends the device tool, one builds the page and the queue. I review both and test on the device.'], ['tools', 'Reviewed the hub half', ['git diff hubd/', 'pytest tests/test_devicequeue.py']], ['agent', 'Two things to fix in the queue before it goes further.']] },
    { id: 'devices-tool', under: 'devices-lead', who: 'Engineer', family: 'build', work: 'devices', at: 'workspace:device-hub', live: 'working', since: '48 min', doing: 'Runs the tests',
      log: [['lead', 'Extend the device tool: devices by name, commands under the lock.'], ['tools', 'Edited 3 files', ['tools/dev', 'tools/devlib.py', 'tests/test_dev.py']], ['agent', 'The commands are in. I\u2019m running every test file.']] },
    { id: 'devices-page', under: 'devices-lead', who: 'Engineer', family: 'build', work: 'devices', at: 'hub:device-hub', live: 'idle', since: '20 min', doing: 'Done, waits for the review',
      log: [['lead', 'Build the device card and wake who waits for the lock.'], ['tools', 'Edited 12 files', ['hubd/devicequeue.py', 'hubd/devicetool.py', 'app/hub/static/app.js']], ['agent', 'Built, and the tests pass.']] },
    { id: 'locks-fix', under: 'images-keeper', who: 'CI fixer', family: 'investigate', work: 'locks', at: 'images#177', live: 'working', since: '6 min', doing: 'Reads the failed build',
      log: [['lead', 'Fix the checks on images#177.'], ['tools', 'Read the failed run', ['gh run view --log-failed']], ['agent', 'Some locked versions are gone from the mirror. I\u2019m pinning the ones that replaced them.']] },
    { id: 'installer-51', who: 'Docs writer', family: 'write', work: 'installer-docs', at: 'installer#51', live: 'working', since: '2 min', doing: 'Reads the command-line help',
      log: [['you', 'Bring the README up to date.'], ['tools', 'Read the code and the help text', ['cargo run -- --help']], ['agent', 'The README says nothing is built yet, but there are working commands. I\u2019m writing them down.']] },
  ],
  steward: { id: 'steward', who: 'Steward', family: 'organise', live: 'idle', since: '', doing: 'Keeps the overview',
    log: [['agent', 'Four things wait for you. ui#96 is the quickest: it\u2019s ready to merge. Lending the Note Air for 8 minutes unblocks images#147. shell#118 needs a choice between two fixes, and I propose a workflow step for device tests.'],
      ['agent', 'Nobody is on the kernel reproducibility work, and it blocks publishing kernels. I\u2019d start there next.']] },
};

// The sessions as threads: each with those it started under it, what asks for you first.
window.ORGFACES = { Steward: 'St', 'Workflow author': 'Wa', 'Repo maintainer': 'Ma', Implementor: 'Im', 'QA engineer': 'QA', 'Code reviewer': 'Re', Engineer: 'En', 'CI fixer': 'CI', 'Docs writer': 'Do' };
window.ORGTHREADS = function (sessions) {
  const ids = new Set(sessions.map((s) => s.id));
  const rank = (t) => t.asks ? 0 : t.works ? 1 : 2;
  const grow = (s) => {
    const kids = sessions.filter((k) => k.under === s.id).map(grow).sort((a, b) => rank(a) - rank(b));
    const sum = (k) => kids.reduce((n, t) => n + t[k], 0);
    return { s, kids, asks: (s.ask ? 1 : 0) + sum('asks'), works: (!s.ask && s.live === 'working' ? 1 : 0) + sum('works'), n: 1 + sum('n') };
  };
  return sessions.filter((s) => !s.under || !ids.has(s.under)).map(grow).sort((a, b) => rank(a) - rank(b));
};

// The words for one device, the same on the Work page, in one piece of work and on the device's own page.
// at: { usb, queue (test ids lent to the hub, the first one runs), held, passed (test ids, newest first), asked }
window.ORGDEVICE = function (dev, at) {
  const minutes = (ts) => ts.reduce((n, t) => n + t.minutes, 0);
  const restarts = (ts) => ts.filter((t) => t.needs.some((n) => n.startsWith('Restarts'))).length;
  const count = (n, one) => n + ' ' + one + (n === 1 ? '' : 's');
  const cost = (ts) => 'about ' + minutes(ts) + ' min' + (restarts(ts) ? ', ' + count(restarts(ts), 'restart') : '');
  const on = at.usb !== 'none';
  const byId = (id) => dev.tests.find((t) => t.id === id);
  const running = on && at.queue.length ? byId(at.queue[0]) : null;
  const left = running ? at.queue.slice(1).map(byId) : [];
  const waiting = dev.tests.filter((t) => !at.passed.includes(t.id) && t !== running);
  const status = (t) => at.passed.includes(t.id) ? 'Passed' : t === running ? 'Runs now' : !on ? 'Waits for the device to be connected' : at.held ? 'Waits while you have it'
    : at.queue.includes(t.id) ? 'Next' : t.needs.length ? 'Waits for you to lend it' : 'Runs by itself when it is free and you aren\u2019t using it';
  const results = [...at.passed.map((id) => ({ ...byId(id), outcome: 'Passed', when: 'just now', base: dev.base, current: true })), ...dev.results];
  const battery = dev.battery.split(',')[0];
  return {
    on, running, left, waiting, status, results, minutes, restarts, cost, count,
    stateWords: !on ? 'Not connected' : at.held ? (running ? 'You have it, after this test' : 'You have it') : running ? 'Lent to the hub' : dev.usb + ', ' + dev.state.toLowerCase() + ', ' + battery,
    workWords: running ? 'Runs: ' + running.title + '. ' + (left.length ? left.length + ' left, about ' + minutes(left) + ' min' : 'The last one')
      : waiting.length ? count(waiting.length, 'test') + (waiting.length === 1 ? ' waits, ' : ' wait, ') + cost(waiting) : 'No tests wait',
  };
};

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
  bumps: [{ title: 'Update the build actions', refs: ['loader#46', 'loader#47', 'loader#48'] }],
  // goal: the roadmap goal this piece is part of
  work: [
    { id: 'handoff', goal: 'Try a new kernel on the Note Air without risking the only boot', title: 'Note Air: cold boot through the block list', refs: ['hub#53', 'hub#57', 'images#147'], lead: 'handoff-lead' },
    { id: 'search-boards', title: 'Settings search and the planner\u2019s \u201cLooking\u2026\u201d state', refs: ['ui#96'] },
    { id: 'revoked', title: 'Accounts: the revoked password test is flaky', refs: ['shell#118'] },
    { id: 'devices', goal: 'Sessions test on real devices from the hub', title: 'Test on devices from the hub', refs: ['hub#7'], branches: [['workspace', 'device-hub'], ['hub', 'device-hub']], lead: 'devices-lead' },
    { id: 'locks', title: 'Refresh the image locks', refs: ['images#177'] },
    { id: 'models', title: 'Handwriting: the release layout of model 7', refs: ['handwriting#179'] },
    { id: 'installer-docs', title: 'Installer: the README is out of date', refs: ['installer#51'] },
    { id: 'panel', goal: 'The e-ink engine runs on a second panel', title: 'Make the panel engine device-agnostic', refs: ['hub#3', 'epd#2', 'epd#5', 'epd#6'] },
    { id: 'repro', goal: 'Every image is built from stages, and can be built again', title: 'Reproducible kernel images', refs: ['images#32', 'images#33'] },
    { id: 'emergency', title: 'Installer: backup and recovery over USB', refs: ['installer#18', 'installer#31', 'installer#39'] },
  ],
  // A device belongs to the person, who lends it. A test belongs to a piece of work and to one commit; the hub runs it, not the
  // session. needs: what it does beyond reading and running its own program (empty: it only needs the lock).
  // a device as the hub lists it: what it last reported, in sentences. results is proposed, not built: the hub runs no test.
  devices: [
    { id: 'note-air', name: 'note-air', lines: ['On USB now, in its system mode', 'Free when last reported, 2 min ago. A by-hand `mkdir` doesn\u2019t report', 'Disk space left: 12 GB', 'Bases on the device: 20261213-31290efc'],
      offLines: ['Not on USB', 'Free when last reported, 3 h ago. A by-hand `mkdir` doesn\u2019t report'],
      results: [
        { title: 'Commands, file copies and a screenshot under the lock', ref: 'workspace', outcome: 'Passed', when: 'an hour ago', base: '20261213-31290efc' },
        { title: 'Normal boot still works', ref: 'images#147', outcome: 'Passed, for an older commit', when: 'yesterday', base: '20261213-31290efc' },
      ] },
  ],
  // under: the session that started this one; without it, you did. live: waits | working | idle. at: the item or branch it works on. A tools message folds its lines.
  sessions: [
    { id: 'images-keeper', who: 'Repo maintainer', family: 'organise', heads: 'images', work: 'handoff', at: 'images:main', live: 'working', since: '1 h', doing: 'Watches two pieces of work',
      log: [['you', 'Look after images today.'], ['tools', 'Read the open issues and pull requests', ['open_work images']], ['agent', 'Two things can move: the block list needs a boot test, and the locks fail their checks. An implementor has the first, and a CI fixer the second.']] },
    { id: 'handoff-lead', under: 'images-keeper', who: 'Implementor', family: 'build', work: 'handoff', at: 'images#147', live: 'waits', since: '4 min', doing: 'Waiting for your answer',
      ask: { id: 'lend', device: 'note-air' },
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
    { id: 'boards-review', who: 'Code reviewer', family: 'review', work: 'search-boards', at: 'ui#96', live: 'waits', since: '26 min', doing: 'Waiting for your answer',
      ask: { id: 'merge-96' },
      log: [['you', 'Review ui#96.'], ['tools', 'Rendered the changed boards', ['boards check designs/planner', 'boards check designs/shell']], ['agent', 'Both boards render cleanly in every voice. I found nothing to change.']] },
    { id: 'revoked-fix', who: 'Engineer', family: 'build', work: 'revoked', at: 'shell#118', live: 'waits', since: '38 min', doing: 'Waiting for your answer',
      ask: { id: 'revoked-fix' },
      log: [['you', 'Find out why shell#118 is flaky.'], ['tools', 'Ran the test 200 times', ['pytest test/accounts -k revoked --count 200', '7 failed, 193 passed']], ['agent', 'It fails when the sync takes longer than a second: the account still says \u201cSyncing\u201d. There are two ways to fix it.']] },
    { id: 'devices-lead', who: 'Implementor', family: 'build', work: 'devices', at: 'hub#7', live: 'working', since: '52 min', doing: 'Reviews both halves',
      log: [['you', 'Wire up all tooling to use the device inside the hub. A session should find a device by its name, take its lock, run commands and copy files under it, take a picture of the screen when I ask, and give it back. What needs my word waits for it. Keep the tool usable by hand over ssh, and test on the Note Air only with a go from me.'], ['agent', 'I split it: one engineer extends the device tool, one builds the page and the queue. I review both and test on the device.'], ['hub', 'devices-tool finished: the commands are in and its tests pass.'], ['tools', 'Reviewed the hub half', ['git diff hubd/', 'pytest tests/test_devicequeue.py']], ['agent', 'Two things to fix in the queue before it goes further.']] },
    { id: 'devices-tool', under: 'devices-lead', who: 'Engineer', family: 'build', work: 'devices', at: 'workspace:device-hub', live: 'working', since: '48 min', doing: 'Runs the tests',
      log: [['lead', 'Extend the device tool: devices by name, commands under the lock.'], ['tools', 'Edited 3 files', ['tools/dev', 'tools/devlib.py', 'tests/test_dev.py']], ['agent', 'The commands are in. I\u2019m running every test file.']] },
    { id: 'devices-page', under: 'devices-lead', who: 'Engineer', family: 'build', work: 'devices', at: 'hub:device-hub', live: 'waits', since: '6 min', doing: 'Waiting for your answer',
      ask: { id: 'devices-page' },
      log: [['lead', 'Build the device card and wake who waits for the lock.'], ['tools', 'Edited 12 files', ['hubd/devicequeue.py', 'hubd/devicetool.py', 'app/hub/static/app.js']], ['agent', 'The queue and the wake-up are built, and the tests pass. Before I build the page I need three choices from you.']] },
    { id: 'locks-fix', under: 'images-keeper', who: 'CI fixer', family: 'investigate', work: 'locks', at: 'images#177', live: 'waits', since: '2 min', doing: 'Waiting for your answer',
      ask: { id: 'push-locks' },
      log: [['lead', 'Fix the checks on images#177.'], ['tools', 'Read the failed run', ['gh run view --log-failed']], ['agent', 'Some locked versions are gone from the mirror. I\u2019ve pinned the ones that replaced them, and the checks run again once it\u2019s pushed.']] },
    { id: 'installer-51', who: 'Docs writer', family: 'write', work: 'installer-docs', at: 'installer#51', live: 'working', since: '2 min', doing: 'Reads the command-line help',
      log: [['you', 'Bring the README up to date.'], ['tools', 'Read the code and the help text', ['cargo run -- --help']], ['agent', 'The README says nothing is built yet, but there are working commands. I\u2019m writing them down.']] },
  ],
  steward: { id: 'steward', who: 'Steward', family: 'organise', live: 'idle', since: '', doing: 'Idle', asks: 'Waiting for your answer',
    log: [['agent', 'Seven things wait for you. ui#96 is the quickest: it\u2019s ready to merge. A go for one restart of the Note Air unblocks images#147. shell#118 needs a choice between three fixes, the device page has three questions, images#177 wants to push, I propose a workflow step for device tests, and the Archivist has changes to the notes for you to look at.'],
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

// what sessions reported as stopping them needlessly (hub spec 010 FR-009 to FR-016): examples
window.ORGPROBLEMS = [
  { id: 'p-41c0a7e2', title: 'The CI fixer can\u2019t rerun the job it fixed', tool: 'rerun', line: 'Holds it up \u00b7 Waits for your answer \u00b7 images-177 \u00b7 24 Dec, 09:12', tried: 'Rerun the failed job of images run 4007 after the fix was pushed.', said: 'this session can\u2019t use rerun', needs: 'To rerun failed jobs of the pull request it works on.', from: 'images-177, in the workflow pr-fix-checks, on images#177' },
  { id: 'p-9be2115d', title: 'The QA step asks for a check this repository doesn\u2019t have', tool: 'request_move', line: 'Holds it up \u00b7 The Workflow author drafts a change \u00b7 docs-61 \u00b7 24 Dec, 08:40', tried: 'Move on to review with every check green.', said: 'pr.checks is not known: the repository runs no checks', needs: 'A way on for repositories without checks.', from: 'docs-61, in the workflow implementor, at work, on docs#61' },
  { id: 'p-03d7f6aa', title: 'The code search finds nothing in a repository made today', tool: 'code_search', line: 'The Steward has read it \u00b7 researcher-search \u00b7 24 Dec, 08:02', tried: 'Search for the index format.', said: 'No matches; the repository isn\u2019t in the index.', needs: 'New repositories in the index within the hour, or an answer that says so.', from: 'researcher-search, in the workflow research' },
];

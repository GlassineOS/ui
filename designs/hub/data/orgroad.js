// SPDX-License-Identifier: GPL-2.0-or-later
// What OrgRoadmap shows. The goals are the open issues of GlassineOS/hub as of 2026-12-24 (public), with the issues and
// pull requests that name them. Their order, the split into steps and what the sessions do are one reading: examples.
// goal: { id, ref, title, why, when: 'now'|'next'|'later', stage: 'planned'|'progress'|'review'|'done', work?: a piece of work in ORGWORK,
//   after?: [goal ids], done: [[words, 'met'|'open'|'check']], steps: [{ id, title, state, after?: [step ids], parts: [[ref, kind, state, title]], note? }], more?: words }
// a step's state: done | now (somebody works on it) | waits (for you) | open (nobody on it)
window.ORGROAD = {
  asOf: '24 December 2026',
  goals: [
    { id: 'handoff', ref: 'hub#53', when: 'now', stage: 'progress', work: 'handoff', title: 'Try a new kernel on the Note Air without risking the only boot',
      why: 'Kernel updates on the Note Air are paused: a bad kernel would leave it unbootable. The bootloader learns to start a trial kernel once and fall back by itself.',
      done: [['The trial kernel starts, and a broken one falls back', 'open'], ['A damaged image is ignored', 'open'], ['The docs say it is verified on the device, with the date', 'open']],
      steps: [
        { id: 'h1', title: 'Design', state: 'done', parts: [['hub#54', 'issue', 'closed', 'Design page in boot']] },
        { id: 'h2', title: 'The bootloader can do it', state: 'done', after: ['h1'], parts: [['hub#55', 'issue', 'closed', 'Feasibility spike, before any flash']] },
        { id: 'h3', title: 'Writer for the boot image', state: 'done', after: ['h1'], parts: [['hub#56', 'issue', 'closed', 'glassine-bootimg writer']] },
        { id: 'h4', title: 'Board keys in the image', state: 'now', after: ['h3'], parts: [['images#147', 'pr', 'checks fail', 'Board keys for the kernel hand-off']] },
        { id: 'h5', title: 'Test on the device', state: 'waits', after: ['h2', 'h4'], note: 'Needs the Note Air for about 8 minutes', parts: [['hub#57', 'issue', 'open', 'On-device test with a deliberately broken kernel']] },
      ] },
    { id: 'devices', ref: 'hub#7', when: 'now', stage: 'progress', work: 'devices', title: 'Sessions test on real devices from the hub',
      why: 'Today a session has to ask you to try things by hand. You lend the device, the hub runs what waits and gives it back.',
      done: [['A session finds a device by its name', 'met'], ['A waiting session is woken when the device is free', 'met'], ['The hub runs a test and records the result itself', 'open']],
      steps: [
        { id: 'd1', title: 'Device tool', state: 'done', parts: [['workspace#24', 'pr', 'merged', 'Devices by name, commands, files and screenshots under the lock']] },
        { id: 'd2', title: 'Device page and wake-up', state: 'done', after: ['d1'], parts: [['hub#120', 'pr', 'merged', 'Ask, show the screen, wake who waits for the lock']] },
        { id: 'd3', title: 'How a lent device shows', state: 'waits', who: ['devices-page'], after: ['d2'], note: 'Three questions for you', parts: [['ui#115', 'pr', 'open', 'Hub boards: Work, Workflows and devices']] },
        { id: 'd4', title: 'The hub runs the tests', state: 'open', after: ['d3'], parts: [] },
      ] },
    { id: 'images', ref: 'hub#8', when: 'now', stage: 'progress', title: 'Every image is built from stages, and can be built again',
      why: 'A small change should rebuild only what follows it, and two builds of the same source should give the same kernel.',
      done: [['A base for the Note Air comes from the images repository', 'met'], ['The old build is retired', 'check'], ['Two kernel builds from scratch are identical', 'open']],
      steps: [
        { id: 'i1', title: 'Stages and locks', state: 'done', parts: [['images#2', 'pr', 'merged', 'Stage chain for the root file system, with locks'], ['docs#18', 'pr', 'merged', 'Decision 0013']] },
        { id: 'i2', title: 'Kernel and boot image', state: 'done', after: ['i1'], parts: [['images#12', 'pr', 'merged', 'Kernel and device-tree stages'], ['images#13', 'pr', 'merged', 'Initramfs and boot image stages']] },
        { id: 'i3', title: 'A base that boots', state: 'done', after: ['i2'], parts: [['images#17', 'pr', 'merged', 'Building a base'], ['images#20', 'pr', 'merged', 'A built base boots as a deployment']] },
        { id: 'i4', title: 'The same kernel twice', state: 'open', after: ['i2'], parts: [['images#32', 'issue', 'open', 'Kernel differs between two builds from scratch'], ['images#33', 'pr', 'draft', 'Reproducible kernel across builds']] },
      ] },
    { id: 'epd', ref: 'hub#3', when: 'next', stage: 'planned', title: 'The e-ink engine runs on a second panel',
      why: 'The engine still assumes one device in its code. A second panel should need values, not a fork.',
      done: [['Panel size and driver come from the device’s settings', 'open'], ['The engine starts on a second panel', 'open']],
      steps: [
        { id: 'e1', title: 'Kernel link on its own', state: 'open', parts: [['epd#6', 'issue', 'open', 'Separate the kernel link from the drive loop']] },
        { id: 'e2', title: 'Stock-kernel backend behind one interface', state: 'open', parts: [['epd#5', 'issue', 'open', 'Isolate the stock-kernel backend']] },
        { id: 'e3', title: 'Values from the device’s settings', state: 'open', after: ['e1', 'e2'], parts: [] },
      ] },
    { id: 'unlock', ref: 'hub#107', when: 'next', stage: 'planned', title: 'Unlock with a pattern or a PIN',
      why: 'One strong key per person. A pattern or a PIN checks you and releases it, so other ways to unlock can follow.',
      done: [['A pattern unlocks the device and the keyring', 'open'], ['A PIN works when the pattern doesn’t', 'open'], ['Wrong guesses are counted and slowed down', 'open']], steps: [],
      plan: { says: 'I read hub#107 and split it into four steps. The key store comes first, because the other three depend on where the key lives. Nothing is filed until you save.', steps: [
        { title: 'Key store', repo: 'packages', words: 'One strong key per person, sealed by the TPM or kept in a file only the system reads' },
        { title: 'Check a pattern and a PIN', repo: 'packages', words: 'Count wrong guesses and slow them down', after: [0] },
        { title: 'Lock screen', repo: 'shell', words: 'Draw the pattern with a finger or the pen, PIN as the other way', after: [1] },
        { title: 'Set it up in Settings', repo: 'shell', words: 'Choose, change and remove a way to unlock', after: [1] },
      ] } },
    { id: 'handheld', ref: 'hub#50', when: 'next', stage: 'planned', after: ['images'], title: 'A new device needs only its values',
      why: 'Much of what sits in the Note Air’s package is true of any tablet, or of a whole chip family. It moves to layers of its own.',
      done: [['The device package holds only values', 'open'], ['The tablet layer builds without a device', 'open']], steps: [],
      plan: { says: 'hub#50 lists each piece and where it belongs. I made one step per layer. The clock fix (packages#22, packages#23) fits the second one.', steps: [
        { title: 'Tablet layer', repo: 'images', words: 'What is true of any battery-powered touch device' },
        { title: 'Chip family package', repo: 'packages', words: 'The clock and memory pieces that depend on the chip', after: [0] },
        { title: 'Note Air down to values', repo: 'packages', words: 'Only what no other device shares stays', after: [0, 1] },
      ] } },
    { id: 'workflows', ref: 'hub#52', when: 'now', stage: 'progress', title: 'Work follows workflows you can read and change',
      why: 'A workflow decides who works, what they may do and when the work moves on. You can see it and edit it.',
      done: [['Every action runs as a workflow', 'met'], ['A session can start others and gets their results', 'met'], ['You edit one in the hub, with an agent beside you', 'open']],
      steps: [
        { id: 'w1', title: 'The engine', state: 'done', parts: [['hub#73', 'pr', 'merged', 'The definition core'], ['hub#75', 'pr', 'merged', 'Every action is a one-state workflow']] },
        { id: 'w2', title: 'Sessions under sessions', state: 'done', after: ['w1'], parts: [['hub#83', 'pr', 'merged', 'Managed sessions and the chain of owners'], ['hub#84', 'pr', 'merged', 'The implementor, QA engineer and maintainer']] },
        { id: 'w3', title: 'Design of the editor', state: 'now', after: ['w2'], parts: [['ui#115', 'pr', 'open', 'Hub boards: Work, Workflows and devices']] },
        { id: 'w4', title: 'The editor in the hub', state: 'open', after: ['w3'], parts: [] },
      ] },
    { id: 'layout', ref: 'hub#9', when: 'later', stage: 'planned', after: ['workspace'], title: 'Room for more than one organization',
      why: 'Checkouts move under the name of their organization. It touches nearly everything, so it waits until the open work has merged.', done: [], steps: [] },
    { id: 'workspace', ref: 'hub#2', when: 'later', stage: 'progress', title: 'One workspace for lab work, with its own tools',
      why: 'Dumps, notes, device runs and benchmarks each get a tool, and results stay out of the repositories.',
      done: [['Each kind of result has a tool that files it', 'met'], ['The lab notes have moved in', 'open']],
      steps: [
        { id: 'k1', title: 'Tools', state: 'done', parts: [['workspace#2', 'pr', 'merged', 'art: index, find, verify and remove'], ['workspace#5', 'pr', 'merged', 'notes: claims with where they come from'], ['workspace#9', 'pr', 'merged', 'loop: try a build on the device']] },
        { id: 'k2', title: 'Lab notes move in', state: 'open', after: ['k1'], parts: [] },
      ] },
    { id: 'flatpak', ref: 'hub#25', when: 'now', stage: 'review', finished: true, title: 'You decide when Flatpak apps update',
      why: 'Automatic, only a notice, or off.',
      done: [['A fresh install updates apps by itself', 'check'], ['Settings switches between automatic, notice and off', 'met'], ['The choice survives an update and a rollback', 'check']],
      steps: [
        { id: 'f1', title: 'Update job follows the choice', state: 'done', parts: [['images#154', 'pr', 'merged', 'Flatpak update job follows a policy']] },
        { id: 'f2', title: 'Settings', state: 'done', after: ['f1'], parts: [['shell#111', 'pr', 'merged', 'Settings: Flatpak updates policy']] },
      ] },
    { id: 'testenv', ref: 'hub#10', when: 'now', stage: 'review', finished: true, title: 'Sessions can run the tests of a repository',
      why: 'The hub prepares the test environment before a session starts.',
      done: [['Every session finds its test environment ready', 'met'], ['A slow or failed setup never stops a session', 'check']],
      steps: [
        { id: 't1', title: 'In the workspace', state: 'done', parts: [['workspace#23', 'pr', 'merged', 'make test-env']] },
        { id: 't2', title: 'In the hub', state: 'done', after: ['t1'], parts: [['hub#109', 'pr', 'merged', 'Sessions get a test environment']] },
      ] },
  ],
  // open issues of hub that belong to no goal
  loose: [['hub#5', 'N64 controller gets no input device on a fresh Bluetooth connect'], ['hub#113', 'Containers pack calls a program that doesn’t exist'], ['hub#114', 'Kernel release check: table growth']],
  steward: {
    says: 'Two goals look finished, and the new unlock has no plan yet. Two goals wait for something only you can give.',
    ideas: [
      { goal: 'flatpak', text: 'Finish “You decide when Flatpak apps update”', why: 'Both parts are merged. Two points still need a look on a device.' },
      { goal: 'unlock', plan: true, text: 'Plan the unlock with me', why: 'It is next, and nobody could start on it today.' },
      { goal: 'epd', text: 'Start on the second panel', why: 'Two steps don’t depend on anything, and nobody is on them.' },
    ],
  },
};

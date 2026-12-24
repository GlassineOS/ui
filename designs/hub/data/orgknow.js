// SPDX-License-Identifier: GPL-2.0-or-later
// What OrgKnowledge shows. Claims marked `doc` are shortened from the published docs (docs commit de09ef4):
// their titles, statuses and verification dates are real. Everything else (notes, research reports, what the
// Archivist proposes) is an invented example: there are no notes yet.
(function () {
  const AIR = 'devices/onyx-noteair/';
  const DEAD = 'dead-ends/';
  // a claim from the docs: [id, topic, how, words, page, date, extra]
  const doc = (id, topic, how, text, page, date, extra) => ({ id, topic, how, text, page, date, doc: true, ...(extra || {}) });
  // a note: [id, topic, how, words, date, extra]
  const note = (id, topic, how, text, date, extra) => ({ id, topic, how, text, date, doc: false, ...(extra || {}) });
  const record = (id, topic, n, title, status, text) => ({ id, topic, n, title, status, text, page: 'decisions/' + n });
  const dead = (id, topic, title, tried, why, instead, date) => ({ id, topic, title, tried, why, instead, date, page: DEAD });

  window.ORGKNOW = {
    commit: 'de09ef4',
    // the folder each column has in the notes
    folders: ['boot', 'noteair', 'build', 'project'],
    areas: [
      ['Boot and recovery', [['bootchain', 'Boot chain and bootloader'], ['recovery', 'Recovery'], ['root', 'Root and deployments'], ['installer', 'Installer']]],
      ['Note Air hardware', [['display', 'Display and e-ink engine'], ['storage', 'Storage and data'], ['power', 'Power and suspend'], ['radios', 'Radios and audio'], ['input', 'Touch, pen and buttons']]],
      ['Images and releases', [['images', 'Images from stages'], ['updates', 'Updates'], ['versions', 'Versions and names']]],
      ['Project rules', [['licences', 'Licences and contributing'], ['search', 'Docs and search'], ['specs', 'Specs and acceptance']]],
    ],
    claims: [
      doc('d1', 'bootchain', 'seen', 'Secure boot is not enforced: the bootloader is unlocked and a self-built bootloader signed with the public test keys is accepted.', AIR + '#boot-chain', '2026-03-26'),
      doc('d2', 'bootchain', 'seen', 'The bootloader boots the active slot with the highest priority. Nothing on the device marks a boot as successful, so the slot you want must be pinned.', AIR + '#slots', '2026-06-03'),
      doc('d3', 'bootchain', 'seen', 'Closing the cover and powering on reaches fastboot without a working system (only with the GlassineOS bootloader).', AIR + '#modes-and-how-to-reach-them', '2026-10-04'),
      doc('d4', 'bootchain', 'seen', 'Writing xbl, or any partition on the never-write list, can brick the device.', AIR + '#never-write', ''),
      doc('d10', 'recovery', 'decided', 'There is one GlassineOS recovery, the same on every machine. Other systems keep their own recovery as a secondary.', 'decisions/0007', '2026-11-12'),
      doc('d11', 'recovery', 'seen', 'TWRP on the vendor kernel works and can be put back. The recovery partition currently serves test boots.', AIR + '#status', '2026-06-08'),
      doc('o1', 'recovery', 'open', 'Until the kernel hand-off works, how do kernel updates get a test boot? They are paused.', 'architecture/boot-flow#open-questions', '', { track: 'hub#53' }),
      doc('d20', 'root', 'decided', 'Bases are read-only btrfs subvolumes. A deployment is a base plus its own layers on the data partition, and the root is read-only by default.', 'decisions/0010', '2026-11-05'),
      doc('d21', 'root', 'seen', 'On the Note Air, deployments boot and are accepted, and a base update arrived as an incremental stream.', 'architecture/root-and-deployments', '2026-11-01'),
      doc('o2', 'root', 'open', 'Rollback and reset are untested on hardware.', 'architecture/root-and-deployments', '', { track: '' }),
      doc('d30', 'installer', 'decided', 'One guided flow for every device: inspect, plan, confirm, back up, install, verify. The installer does exactly the confirmed plan.', 'decisions/0014', '2026-11-12'),
      doc('d31', 'installer', 'decided', 'The installer core is one library in Rust. Every interface is a client of it.', 'decisions/0015', '2026-11-12'),
      doc('o3', 'installer', 'open', 'Which partition layout does an installed system get? Devices run a development layout today.', 'architecture/boot-flow#open-questions', '', { track: '' }),

      doc('d40', 'display', 'seen', 'There is no e-ink timing controller: the processor computes every waveform frame and streams it to the panel.', AIR + '#display', '2026-09-27'),
      doc('d41', 'display', 'seen', 'Never write the panel supply’s voltage or timing registers: they are stored in the chip, and a wrong value can damage the panel.', AIR + '#display', '2026-09-27'),
      doc('d42', 'display', 'seen', 'The waveform file is the device’s own vendor file. GlassineOS reads it from the device and never ships it.', AIR + '#display', '2026-09-27'),
      doc('d43', 'display', 'seen', 'The GPU works partly: the e-ink engine uses it, browser hardware rendering faults.', AIR + '#core', '2026-09-29'),
      note('c1', 'display', 'seen', 'No full refresh is needed after resume with the current engine build.', '2026-12-19', { base: '20261213-example', cmd: 'resume ten times and watch the panel' }),
      note('c2', 'display', 'seen', 'A full refresh is needed after every resume, or ghosting stays on the screen.', '2026-11-20', { base: '20261104-example', cmd: 'resume and take a photo' }),
      note('c3', 'display', 'archive', 'LUT tables are always 4096 bytes.', '2026-10-02', { from: 'an old agent memory file' }),
      note('c4', 'display', 'seen', 'Waveform table sizes differ between modes: there is no single size.', '2026-12-05', { base: '20261201-example', cmd: 'list the tables of the waveform file' }),
      note('c5', 'display', 'guess', 'The faint ghost in grey areas may come from the panel temperature reading.', '2026-12-16'),

      doc('d50', 'storage', 'seen', 'Storage is eMMC, about 32 GB. It works at HS200 on the mainline kernel; HS400 has not been tried.', AIR + '#core', '2026-09-27'),
      doc('d51', 'storage', 'decided', 'User data lives in its own LUKS2 volume, unlocked with the login password. The system root is not encrypted.', 'decisions/0006', '2026-10-31'),
      doc('d52', 'storage', 'seen', 'Format Data, or turning Android encryption on, erases or locks GlassineOS data while /home is on the shared data partition.', AIR + '#storage-slots-and-data', ''),
      note('c10', 'storage', 'seen', 'Storage runs at HS400 on the mainline kernel.', '2026-12-18', { base: '20261213-example', cmd: 'cat /sys/kernel/debug/mmc0/ios' }),
      note('c11', 'storage', 'inferred', 'Writing a whole system image should now take much less time than it did.', '2026-12-18', { rests: ['c10'] }),
      note('c12', 'storage', 'inferred', 'The install guide can drop its warning that writing the image is slow.', '2026-12-19', { rests: ['c11'] }),
      note('c13', 'storage', 'user', 'Keep /home on the shared data partition until the installed layout is decided.', '2026-11-30'),
      note('c14', 'storage', 'open', 'Does HS400 stay stable across suspend and resume?', '2026-12-18'),

      doc('d60', 'power', 'seen', 'Suspend reaches the lowest power state of the processor.', AIR + '#core', '2026-10-01'),
      doc('d61', 'power', 'seen', 'The processor is capped at 1401.6 MHz for now on the mainline kernel.', AIR + '#core', '2026-09-28'),
      doc('d62', 'power', 'seen', 'Processor idle needs an OS-initiated hierarchy; the firmware refuses the other mode.', AIR + '#core', '2026-09-29'),
      doc('o4', 'power', 'open', 'How much current does suspend draw? Not measured yet.', AIR + '#status', '', { track: '' }),

      doc('d70', 'radios', 'seen', 'Wi-Fi works and needs the modem processor to run. Stopping the modem crashes the next suspend.', AIR + '#radios-and-audio', '2026-09-28'),
      doc('d71', 'radios', 'seen', 'Bluetooth works, audio included. The chip has no address of its own; the system assigns one.', AIR + '#radios-and-audio', '2026-10-01'),
      doc('d72', 'radios', 'seen', 'The speaker works. The microphone is untested.', AIR + '#status', '2026-10-03'),
      note('c20', 'radios', 'seen', 'Bluetooth audio needs its service restarted after a resume.', '2026-11-08', { base: '20261104-example', cmd: 'play a file after resume', stale: true }),
      note('c21', 'radios', 'user', 'The speaker is mono; do not offer a balance slider.', '2026-12-02'),
      note('c22', 'radios', 'user', 'One speaker only, so no left and right balance in Settings.', '2026-12-09'),

      doc('d80', 'input', 'seen', 'Touch and pen work. The pen has pressure, hover, tilt and an eraser.', AIR + '#input', '2026-09-28'),
      doc('d81', 'input', 'seen', 'There is only a power button: no volume keys.', AIR + '#input', '2026-09-27'),
      note('c30', 'input', 'open', 'Is the stray tap after resume gone with the written fix?', '2026-12-10', { docsay: 'The docs say a fix is written and untested.' }),

      doc('d90', 'images', 'decided', 'Images are built from Dockerfile stages with BuildKit, from Alpine and our own packages.', 'decisions/0013', '2026-11-05'),
      doc('d91', 'images', 'decided', 'No device names in the generic stages: a new device adds a stage and rebuilds nothing above it.', 'decisions/0013', '2026-11-05'),
      note('c40', 'images', 'seen', 'Images are built by the old script from Alpine’s root file system tools.', '2026-10-14', { base: '20261014-example', cmd: 'read the build log' }),
      doc('d95', 'updates', 'seen', 'A base update arrived on the Note Air as an incremental stream, and live packages were replayed onto the new base.', 'architecture/root-and-deployments', '2026-11-01'),
      doc('o5', 'updates', 'open', 'Signed update streams from CI are not built yet.', 'architecture/root-and-deployments', '', { track: '' }),
      doc('d100', 'versions', 'decided', 'Images carry calendar versions, libraries and daemons semantic versions, forks the upstream version with -glassine.', 'decisions/0005', '2026-10-03'),
      doc('d101', 'versions', 'decided', 'The domain is glassine.org, and our app IDs are org.glassine.*.', 'decisions/0004', '2026-10-03'),
      doc('d110', 'licences', 'decided', 'Our daemons and tools are GPL-2.0-or-later, libraries that apps link LGPL or MIT, documentation CC-BY-SA-4.0.', 'decisions/0002', '2026-10-03'),
      doc('d111', 'licences', 'decided', 'No sign-off and no contributor agreement. AI-assisted commits name the tool and model, and nothing is sent upstream unsolicited.', 'decisions/0003', '2026-10-03'),
      doc('d112', 'licences', 'decided', 'GlassineOS is an independent distribution based on Alpine Linux.', 'decisions/0001', '2026-11-05'),
      doc('d120', 'search', 'decided', 'The docs search is built once in the docs CI, with a small model for the site and a larger one for coding agents.', 'decisions/0011', '2026-10-31'),
      doc('d121', 'specs', 'decided', 'Every code repository uses Spec Kit with one organization preset. End-to-end behaviour is accepted in the images repository.', 'decisions/0009', '2026-10-03'),
    ],
    decisions: [
      record('r7', 'recovery', '0007', 'Recovery: one GlassineOS recovery, other systems’ recoveries as secondary', 'Accepted 3 Oct 2026, revised 12 Nov 2026', 'A machine that keeps another system can hand over to that system’s recovery. TWRP stays plain TWRP.'),
      record('r8', 'bootchain', '0008', 'Stock-kernel flavor: bring your own kernel', 'Accepted 3 Oct 2026', 'The installer prepares the kernel from your own device. No vendor binary passes through GlassineOS.'),
      record('r10', 'root', '0010', 'Root file system: read-only bases, deployments, live packages', 'Accepted 28 Oct 2026, revised 5 Nov 2026', 'Updates are tried before they count, and a reset needs no reinstall.'),
      record('r14', 'installer', '0014', 'Installation: one guided flow, device descriptions, platform backends', 'Accepted 12 Nov 2026', 'Device knowledge lives in a device description, not in the flow.'),
      record('r15', 'installer', '0015', 'Installer stack: a Rust core, the Interleaf web form, LVGL on the device later', 'Accepted 12 Nov 2026', 'The screens are web pages built like the hub’s front end.'),
      record('r6', 'storage', '0006', 'User data: LUKS2 data volume unlocked at login', 'Accepted 3 Oct 2026, revised 31 Oct 2026', 'The key is never bound to the vendor’s trusted environment. A recovery key is offered at first boot.'),
      record('r13', 'images', '0013', 'Images from Dockerfile stages, built with BuildKit', 'Accepted 3 Nov 2026, amended 5 Nov 2026', 'One lockfile per stage, with the exact versions it installed.'),
      record('r5', 'versions', '0005', 'Version scheme', 'Accepted 3 Oct 2026', 'Every released artifact gets a changelog entry.'),
      record('r4', 'versions', '0004', 'Domain glassine.org and org.glassine.* IDs', 'Accepted 3 Oct 2026', 'These end up on every installed device, so they are fixed early.'),
      record('r1', 'licences', '0001', 'GlassineOS is an independent Alpine-based distribution', 'Accepted 3 Oct 2026, revised 5 Nov 2026', 'It does not depend on postmarketOS tooling, packages or branding.'),
      record('r2', 'licences', '0002', 'Licenses', 'Accepted 3 Oct 2026', 'Every release points to the exact sources of its GPL binaries.'),
      record('r3', 'licences', '0003', 'AI-assisted contribution model, no DCO, nothing upstream unsolicited', 'Accepted 3 Oct 2026', 'Every repository states plainly that it is a hobby project, largely AI-written.'),
      record('r11', 'search', '0011', 'Semantic search over the documentation: static and transformer profiles', 'Accepted 31 Oct 2026', 'Keywords and meaning are combined in one ranking.'),
      record('r12', 'search', '0012', 'Where documentation lives, and what the search index covers', 'Proposed 3 Nov 2026', 'Cross-cutting pages live in the docs; what changes with the code lives beside the code.'),
      record('r9', 'specs', '0009', 'Specs per repository (Spec Kit and org preset), acceptance in images', 'Accepted 3 Oct 2026', 'Cross-repository decisions stay decision records in the docs.'),
    ],
    dead: [
      dead('x1', 'bootchain', 'fastboot flash and fastboot boot', 'Flash and boot images over fastboot, with the stock and several modified bootloaders.', 'Every transfer hangs at “Sending”; the cause is suspected below the bootloader code we can change.', 'Write partitions with dd from a running system, or over EDL.', '2026-03-27'),
      dead('x2', 'bootchain', 'A boot counter in UEFI variables', 'Count failed boots in the bootloader with UEFI non-volatile variables.', 'The variables don’t survive a watchdog or forced reset, and the device boot-looped.', 'Use the retry attributes of the partition table slots.', '2026-03-28'),
      dead('x3', 'bootchain', 'The “five presses” recovery sequence', 'Hold power, then press it five times, from a 2021 blog post.', 'It never worked on this device.', 'Close the cover and power on for fastboot, or reboot recovery.', '2026-10-04'),
      dead('x4', 'recovery', 'The standard SDM636 firehose loader', 'Emergency download with the standard loader for this processor.', 'It loads, then hangs reading the partition table and never writes.', 'Use the “peek” firehose loader.', '2026-06-02'),
      dead('x5', 'display', 'Real A2 updates through the stock kernel', 'Patch the stock e-ink driver so the fast A2 waveform reaches the panel.', 'The driver is closed, and patches that bypassed the conversion crashed the kernel.', 'Our own e-ink engine on the mainline kernel.', '2026-03-30'),
      dead('x6', 'display', 'Compositing in the e-ink engine with a read-back', 'The engine blended windows on the GPU and read the result back.', 'About twice as slow as blending on the processor.', 'The compositor renders on the GPU and hands its buffer to the engine, with no read-back.', '2026-10-11'),
      dead('x7', 'storage', 'Decrypting stock Android’s data from another system', 'Unlock the stock disk encryption from TWRP.', 'The vendor’s trusted environment refuses every request outside a normal Android boot.', 'Data without Android’s encryption; GlassineOS uses LUKS2.', '2026-06-08'),
      dead('x8', 'power', 'The qcom-cpufreq-hw driver as it is', 'Frequency scaling with the mainline driver.', 'On this processor the OS must program the frequency hardware, which the driver doesn’t do.', 'A port of two other drivers, capped for now.', '2026-09-28'),
      dead('x9', 'power', 'Platform-coordinated processor idle', 'Cluster idle states in the platform-coordinated mode.', 'The firmware refuses that mode, so the clusters never slept.', 'An OS-initiated idle hierarchy with the stock state IDs.', '2026-09-28'),
      dead('x10', 'radios', 'Generic Wi-Fi firmware files', 'The generic linux-firmware files for this Wi-Fi chip.', 'They are built for another processor.', 'The device’s own files, in a per-board directory.', '2026-09-27'),
    ],
    history: [
      { topic: 'display', text: 'Retracted: the engine reads frames back from the GPU.', date: '2026-10-11' },
      { topic: 'display', text: 'Replaced: the panel was thought to have a timing controller.', date: '2026-09-27' },
      { topic: 'radios', text: 'Retracted: Bluetooth audio does not work.', date: '2026-10-01' },
      { topic: 'storage', text: 'Deleted c7 on 2026-12-01: shown wrong by the factory partition table. Its text is gone.', date: '2026-12-01' },
    ],
    // claims that cannot both hold
    disagree: [
      { id: 'g1', topic: 'storage', a: 'c10', b: 'd50', about: 'How fast the storage runs' },
      { id: 'g2', topic: 'display', a: 'c1', b: 'c2', about: 'Whether a full refresh is needed after resume' },
    ],
    // what the Archivist proposes; nothing changes until the person applies it
    ops: [
      { id: 'p1', topic: 'radios', verb: 'Merge two notes into one', before: ['c21', 'c22'], after: 'One speaker, mono: Settings offers no left and right balance.', why: 'Both say the same thing, a week apart.', cmd: "tools/notes set noteair/radios 'One speaker, mono: no balance in Settings.' --user --replaces c21 && tools/notes set noteair/radios --retract c22 --by c100 --why merged" },
      { id: 'p2', topic: 'input', verb: 'Answer an open question', before: ['c30'], after: 'The stray tap after resume is gone with the written fix.', why: 'A device run on 22 December answered it (an example run).', cmd: "tools/notes set noteair/input 'The stray tap after resume is gone.' --seen 'base=20261222-example, cmd=suspend, resume, watch' && tools/notes set noteair/input --close c30 --why 'answered by that run'" },
      { id: 'p3', topic: 'display', verb: 'Delete a note that is wrong', before: ['c3'], after: '', why: 'c4, seen on a device, shows that there is no single table size. Only the id, date and reason would stay.', cmd: "tools/notes set noteair/display --delete c3 --by c4 --why 'table sizes differ between modes'" },
      { id: 'p4', topic: 'images', verb: 'Supersede an old note', before: ['c40'], after: 'Images are built from Dockerfile stages with BuildKit.', why: 'Decision 0013 replaced the script.', cmd: "tools/notes set build/images 'Images are built from Dockerfile stages with BuildKit.' --user --replaces c40" },
    ],
    reports: [
      { id: 'rp1', q: 'Can the recovery be tried without writing the recovery partition?', when: '21 December', answer: 'Not yet. Until the kernel hand-off works, the recovery partition is also where test boots go.', open: 'Whether a hand-off from the running system can start the recovery on this device: the one kexec attempt hung.', sources: ['architecture/boot-flow#open-questions', 'devices/onyx-noteair/#status', 'hub#53'], keep: { topic: 'recovery', text: 'Can a hand-off from the running system start the recovery on the Note Air?' } },
      { id: 'rp2', q: 'Why does fastboot flash hang at “Sending”?', when: '12 December', answer: 'No cause found. It hangs with every bootloader tried, stock included, and is suspected to be below the code we can change.', open: 'Whether a USB capture would show where the transfer stops.', sources: ['dead-ends/#fastboot-flash-and-fastboot-boot', 'abl#1'], keep: { topic: 'bootchain', text: 'Would a USB capture show where the fastboot transfer stops?' } },
    ],
    // two closed items, so that "Open only" has something to leave out (examples)
    closed: [['boot', 12, 'issue', 'Example: keep the crash log across a warm reset', 'closed'], ['hub', 21, 'pr', 'Example: show the storage used by each deployment', 'closed']],
    // which pieces of work belong to a topic (ids of ORGWORK.work)
    related: { recovery: ['handoff', 'emergency'], bootchain: ['handoff'], display: ['panel'], images: ['repro', 'locks'], installer: ['emergency', 'installer-docs'], storage: ['devices'], power: ['devices'], input: ['devices'] },
  };
})();

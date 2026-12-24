# Hocket for OP-XY

**The current R31 version is built into [Morph](https://github.com/erhenius/OP-XY-MORPH).** Morph, Hocket, Print Player and Mic Triggers run as **one SDK 2 controller on AUX 4**. Build Morph once from the linked repository. Leave this standalone project out of the R31 build.

[Build Morph R31](https://github.com/erhenius/OP-XY-MORPH/blob/main/docs/INSTALLATION.md) · [Hocket controls](https://github.com/erhenius/OP-XY-MORPH/blob/main/docs/QUICK_REFERENCE.md#3-hocket) · [Illustrated guide · pp. 15–23](https://github.com/erhenius/OP-XY-MORPH/blob/main/docs/Morph-Quick-Reference.pdf) · [R31 code](https://github.com/erhenius/OP-XY-MORPH/blob/main/sdk2/morphcapture/NoteRoutes.hpp)

## Play Hocket in Morph

A single note on T1 can play a bass, start an arpeggio on T2 and send a delayed answer to T3. Hocket sits **after** the selected player. With no player, it takes played or sequenced notes directly.

**Open it** · Select an instrument. Tap that track key again to latch the HUD and press **M4**. AUX 4 M4 is still the stock LFO. Hocket keeps running when the HUD closes.

<img src="https://raw.githubusercontent.com/erhenius/OP-XY-MORPH/main/docs/r31/hocket.gif" width="480" alt="Hocket playhead, handoffs, interval editor and Spray">

| On the playhead | Turn | Press |
| --- | --- | --- |
| **K1** | Off, Note, Spray or Arp | In Arp or Spray, send the incoming Root or the generated Steps. |
| **K2** | Note velocity split, Arp swing or Spray nudge | Open the semitone editor. |
| **K3** | Phrase rate from 1/32 to 1/2, including dotted values | Arp Once or Repeat. Spray decay from 250 ms to 5 s. |
| **K4** | Phrase gate from 5% to 100% | Skip disabled steps or keep them as rests. |

**Try a split.** Choose Note. Hold Shift and turn K1 for T2, K2 for its delay, K3 for T3 and K4 for its delay. Set Vel fork to 64. Notes at 64 or above go to T2 and softer notes go to T3. Turn the fork Off to send to both. The source still sounds.

**Build a phrase.** Choose Arp or Spray. The phrase replaces the held root on the source. Press K2 to edit intervals. Turn K1–K4 for steps 1–4, or hold Shift for steps 5–8. Press K4 to switch pitch and step activity. Press K1 to change order. K2 returns to the playhead.

<img src="https://raw.githubusercontent.com/erhenius/OP-XY-MORPH/main/docs/r31/editor.png" width="380" alt="Eight intervals with steps one to four enabled"> <img src="https://raw.githubusercontent.com/erhenius/OP-XY-MORPH/main/docs/r31/capture.png" width="380" alt="Keyboard capture after two notes">

**Play the intervals in.** Press K3 in the editor, play up to eight notes, then press K3 to keep or K4 to cancel. The first note sets zero. In Spray, release a note to hear the tail. Six released phrases can fade on each track. The seventh retires the oldest with a short handoff.

*Screens and animation from the [R31 controller renderer](https://github.com/erhenius/OP-XY-MORPH/blob/main/docs/PROVENANCE.md).*

---

## Standalone SDK 2 development

This repository preserves the independent Hocket project. Its host tests cover a different implementation from the [integrated R31 controller](https://github.com/erhenius/OP-XY-MORPH/tree/main/sdk2/morphcapture).

> **SDK 2 on main** · [Open-XY SDK 2 · 387f6132](https://github.com/etcetc000/open-xy/commit/387f61321ff725949a370529003f1bffd57339d8) · [SDK 1.46 source](https://github.com/erhenius/OP-XY-HOCKET/tree/de33c2d087519add3d217aea35128340212f5c20)
>
> The host tests exercise the routing and timing logic with simulated player ports. The native cross-track adapter, player screen and project service still need integration. Test muted destinations, note release and handoffs on the device.
>
> The host routing test passed. The saved-control comparison passed. Hardware validation is pending. Use the linked SDK 1.46 revision for older packages and instructions.

### Check the SDK 2 source

Use the pinned Open-XY checkout in a sibling folder named `open-xy`. From this repository's root, run the following host checks.

```sh
python3.12 ../open-xy/sdk.py test --no-cpu --machine hocket
```

## Earlier standalone releases · SDK 1.x

The controls, package links and hardware results below apply to the standalone releases. For the current four tools, use the [Morph R31 guide](https://github.com/erhenius/OP-XY-MORPH/blob/main/docs/QUICK_REFERENCE.md).

<details>
<summary>Show standalone installation, manuals and controls</summary>

Hocket is a note player for the **Teenage Engineering OP-XY**. Play or sequence a note on one instrument track and let another answer with its own sound. You can **chain all eight instrument tracks** when Hocket is active on each one. Each track can send to two destinations, with a separate delay for each send.

![One C moves from T1 through T8, advancing one track every sixteenth note. The handoff page shows the next destination.](docs/hocket.gif)

In this example, all eight tracks use **Note**. T1 sends to T2, T2 sends to T3, and so on. With a 1/16 delay at each hop, T8 plays seven sixteenths after T1. Try a different instrument on each track to hear the note move.

**[Illustrated player manual (PDF)](docs/Hocket-Manual.pdf)** · **[Release notes](RELEASE.md)**

**Earlier SDK 1.42 collection.** The Open-XY 0.0.8 collection for OP-XY OS 1.2.1 includes Hocket as `hocket`. A fresh build reproduced the baseline firmware digest. For a standalone build, use this repository’s documented SDK requirements. [Collection build and verification](https://github.com/erhenius/OP-XY-Mic-Trigger/blob/c6eddfa88a5ca1095d13f3c20a773ff55aa68e36/docs/BUILDING.md#sdk-142-collection-build)

## Legacy SDK 1.46 source

**[Download the SDK 1.46 source ZIP](https://github.com/erhenius/OP-XY-HOCKET/raw/de33c2d087519add3d217aea35128340212f5c20/release/Hocket-SDK1.46.zip)** · [Open-XY v0.0.8.5](https://github.com/etcetc000/open-xy/tree/v0.0.8.5) · OP-XY OS 1.2.1

The host checks passed. The Linux Blackfin development build matched a fresh rebuild. Hardware testing is pending. This package contains source code. Supply your own stock OS for the build.

The SDK 1.46 port uses the player mute gate and reserves space for Hocket alongside the new player parts. Host checks covered 512 routing cases, shared notes, project recall and both renderer modes.

## Install the earlier release with TE Builder

1. Download the Hocket release ZIP, or use **Code → Download ZIP** on GitHub.
2. In TE Builder, use **File → Import Machine ZIP…** and choose that ZIP.
3. Select your XY, add **Hocket** from the available machines, and build. This release targets **OP-XY OS 1.2.1** and uses the Open-XY revision pinned in the bundle. Use your configured Blackfin toolchain.
4. Stage the completed build on that XY and complete the normal firmware installation. After boot, open an instrument track’s **player/arp selector** and choose **Hocket**.

## Make your first handoff

1. Put different sounds on **T1** and **T2** so you can hear which track is playing. Select Hocket as the player on both.
2. On **T2**, turn **K1** to **Arp**. The starting grid plays offsets of **0, +7, +12, +19** semitones. Keep both sends Off.
3. On **T1**, turn **K1** to **Note**. Hold **Shift**, turn **K1** to select **T2**, and leave **K2** at **1/16**. Release Shift.
4. Hold C on T1. Its instrument sustains C. One sixteenth later, T2 starts its four-note phrase. For a continuous answer, press **K3** on T2’s playhead until it reads **Repeat**, then hold C again.

## Chain or split the route

Start anywhere in the chain. Choose Hocket in the player/arp selector on every track you want to participate, then set each sender’s destinations under **Shift**. Sends start **Off**. To recreate the animation, use only the upper send on T1–T7, leave both sends Off on T8, and leave **Vel fork** Off throughout.

For a split, try **T1 Note → T2 Arp** on the upper send and **T1 Note → T3 Spray** on the lower. Set T1’s **Vel fork** to 64. A hard accent starts the arpeggio, and a soft touch starts the cloud. Either receiver can send onward. On Arp and Spray, **Root** hands off the incoming note once. **Steps** hands off each sounding pitch with its gate and timing.

## Choose what travels

| Playhead | What you hear | A useful gesture |
| --- | --- | --- |
| **Note** | One sustained note following the incoming gate. | Turn **K2** for **Vel fork**. Hard hits take the upper send, soft hits the lower. |
| **Arp** | A phrase of up to eight editable semitone offsets, with rests and shuffle. | Turn **K2** for **Swing**. Choose **Steps** to pass the swung attacks on. |
| **Spray** | Repeated hits drawn from the enabled pitches. Releasing the key starts a timed fade. | Turn **K2** for **Nudge**. Press **K3** to choose a tail of up to five seconds. |

In **Note**, Vel fork defaults to **Off**, which sends to both destinations. Set it to **64** to send velocities 64–127 up and 1–63 down. Split points run from 16 to 120 in steps of eight. The fork compares the incoming note-on velocity. Instrument sensitivity can stay at zero. Each branch keeps its own delay. If the selected branch is Off, only the local note plays.

In **Arp**, Swing moves every other time slot by **−95% to +95% of one Rate step**. Zero is straight. Negative values rush the offbeat and positive values drag it. Try **+34%** for a triplet feel. Rests count in Rest mode and an odd-length repeat carries the swing across the wrap.

In **Spray**, pitches come from the semitone editor. **Nudge** ranges from 0–100% in 5% steps. At full depth, each hit after the first can rush or drag by up to half a Rate step. Offsets are relative to the grid, so the phrase stays in time. **Steps** forwards the timing you hear plus the branch delay. Turn K2 while holding a phrase to change the timing of upcoming steps. A hit already scheduled keeps its deadline.

**Shift** on the playhead reveals the two destinations and their independent delays. **Press K2** to open the eight-slot editor. Turn K1–K4 for slots 1–4, or hold Shift for 5–8. Press K3 there to capture notes from the keyboard.

On the Arp and Spray playheads, turn **K3** for rates from **1/32 to 1/2**. A trailing dot means dotted (one and a half times the straight value). Turn **K4** for **5–100% gate**, in **5%** steps. Note mode follows the incoming gate.

The eight columns show the phrase from left to right. The vertical scale fits the lowest and highest enabled pitches and prints each used semitone offset once. When nearby pitches crowd the scale, short lines connect the labels to their true heights. A single enabled pitch sits in the middle.

![Four Hocket views shown together: the playhead, Shift handoffs, semitone editor, and direct note capture. The animation cycles through Note, Arp and Spray.](docs/hocket-menus.gif)

## Save and share a project

Save normally on the XY. Hocket recalls the sends, delays, committed grid and playback options for each instrument track. When copying a project or workspace, keep its matching **.xy** and **.oxy** files together. Press **Keep** in the editor to include a recorded take.

Stock track linking can trigger a player independently of a Hocket handoff. If you hear an unexpected double attack, try the same passage with stock linking off. A handoff path visits a given track once. **Repeat** on an Arp track is the control for a phrase that cycles while held.

## Source and checks

The [machine source](hocket/) implements the playheads and scheduling. The [bundle manifest](machine-bundle.json) declares the pinned SDK commit, patch order and hashes that TE Builder uses. The integration patch is included at the repository root. The Open-XY license notice is included in [OPEN-XY-LICENSE](OPEN-XY-LICENSE).

With the bundle’s patch applied to the pinned SDK, run the host checks from the repository root. Substitute your checkout path for `/path/to/open-xy`.

```sh
python3.12 checks/run.py --sdk /path/to/open-xy
```

</details>

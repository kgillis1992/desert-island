# Listing Desert Island on The Firmware Hub

What The Firmware Hub (<https://thefirmwarehub.com>) needs to list Desert Island, what is already prepared in this
repository, and the steps the owner takes, in order. Nothing here has been submitted. Sources: the Hub's knowledge base
(<https://thefirmwarehub.com/kb/>: "How to sign your release", "Getting your firmware listed", "Your card's text, from
your repository"), its instructions for makers (<https://thefirmwarehub.com/fmhub.md>) and its submission page
(<https://thefirmwarehub.com/submit/>), read on 2026-11-28. The Hub changes its rules; read those pages again before
submitting.

## What the Hub requires, and where Desert Island stands

| # | Requirement | Status |
| --- | --- | --- |
| 1 | Open source, a licence that allows passing it on, source public, a `LICENSE` in the root | GPL-3.0-only, `LICENSE` is in the root. Done once the repository is public. |
| 2 | A release on GitHub with the `.fwsc` attached (a 0.x or beta version gets a beta tag) | `release.yml` makes it on the tag `v1.0-beta1`. The release has **two** packages: `desert-island-1.0-beta1.fwsc` and `desert-island-1.0-beta1-1core.fwsc`. The Hub asks which is the firmware when there is more than one: say `desert-island-1.0-beta1.fwsc` (the single-core one is a fallback). |
| 3 | Its own identity, an `FM-1_` number no other firmware uses (check at <https://thefirmwarehub.com/submit/#check>) | **Done: `FM-1_967`** (`tools/build.py` `PRODUCT`, `firmware/src/desert-island.c` `FELUCCA_ID`). Checked on 2026-11-28 against the Hub's `catalog.json` (344 firmwares, `updated` 2026-11-28 18:01 UTC) with the same rule as the submit page's check: no firmware's `product` equals it, no catalogue pattern other than the catch-all `FM-1_\d{3,8}` matches it (the Hub lists ChoralRoot's pattern that way), and none of the 6 reserved patterns does. It is 3 digits, so M-VAVE's own updater (M-Updater, which accepts 1 to 3 digits after `FM-1_`) still recognises a running Desert Island unit; it is 900 or above, so both installers tell it apart by its INFO text as before; it is not the start of any listed firmware's longer number (the nearest, Shine On, reserves `FM-1_96[3-9]\d`, four digits). Re-run the check on the submit page just before submitting: the catalogue changes. Units that run the pre-change 1.0-beta1 or 0.x builds report `FM-1_920`; both installers still install the new package over them, because they recognise Desert Island by its INFO text and not by the number (docs/INSTALL-COMPAT.md "Desert Island's identity"). |
| 4 | The update loader in the package, so players can leave Desert Island again | In the package (Felucca's loader, `FELUCCA-LOADER-1`). The real-unit results are recorded below. |
| 5 | **Tested on a real FM-1**: installed from V15 and from another custom firmware, and another firmware installed from it; an interrupted update resumes; the USB port name is one the Hub knows | **Passed on an original FM-1 on 2026-11-28** using the command-line installer. Install and return paths passed, an interrupted transfer resumed, and the USB product string was verified. A power cut during the write was untested. |
| 6 | An `fmhub.json` in the repository root, on the default branch, with the `verify` code once submitted | Drafted in `docs/hub/fmhub.json`; see "The card" below. |
| 7 | Its own name under the maker's own name; a fork links the original in its README | The name is Desert Island, the author line Kyle Gillis; the README says "Built on ChoralRoot by Michael P Jones (Quixotic7)" with the link and keeps the Felucca line. No Hub firmware has "Desert" or "Island" in its name or repository. |
| 8 | If it cannot read other firmwares' saves, say so in the README | The README says old ChoralRoot and Desert Island 0.x saves are not read and that no other firmware can use Desert Island's sounds or settings. |
| - | Optional: **Built from source on GitHub** (the key on the card) | `release.yml` already calls `zvenson/fm1-build/.github/workflows/build.yml@v1` with the three permissions the Hub asks for (`contents: write`, `id-token: write`, `attestations: write`), builds with `tools/hub_build.sh` and attests the packages. Never replace or add a package by hand afterwards: the Hub compares the SHA-256 with the signed one. |

## The card

The card's text comes from `fmhub.json` in the repository root, and the Hub reads it every three hours once the
firmware is listed. The [draft card](hub/fmhub.json) uses a [240 × 240 screenshot](hub/card.png) captured from the headless host emulator.
The optional fields `editor`, `cheat` and `video` are omitted. The draft card says:

> A pocket songwriting instrument for the FM-1. Play chords on the 11 top-row keys and a lead that follows them on the lower keys. Save 11 songs in SEQUENCE mode and choose from 48 sounds in ten groups, including sampled Mellotron tapes.

Its `sounds` line reads:

> licensed: Taijiguy’s Mellotron M400S tapes via Antonio Altea’s FMEL-1, free for non-commercial use. Casio CZ-1 factory tones, no licence granted. The other sounds are synthesized in code.

See [CREDITS.md](../CREDITS.md) for the sound sources. The Hub reviews the declared rights before listing.

Copy the draft card to the repository root for submission: `cp docs/hub/fmhub.json fmhub.json`.

## Before tagging

Release-build facts the owner must settle first (BUILDING.md "Releasing"):

1. **Fill in the two SHA-256 values.** `web/releases.json` lists 1.0-beta1 first (the draft job refuses a tag
   that is not the first entry) with stand-in values for `sha256` and `sha256_1core` (all zeros and one). Build
   `./build.sh --release 1.0-beta1` on the Mac (Docker, `FMEL_TAPES` set) and copy the sums of
   `build/release-1.0-beta1/desert-island-1.0-beta1.fwsc` and `desert-island-1.0-beta1-1core.fwsc` into
   `web/releases.json`. `tools/hub_build.sh` compares what GitHub builds with them and stops the release before anything
   is signed if they differ (the build is reproducible: GitHub's runner makes the same bytes as the Mac). Then
   `python3 tests/releases_test.py`.
2. **The release stays a draft until you publish it.** `release.yml`'s last job (`publish`) is gated on
   `vars.AUTO_PUBLISH == 'true'`, so pushing a tag leaves a checked draft release with the signed packages for the
   owner to read and press Publish (which starts `pages.yml`). Setting the repository variable `AUTO_PUBLISH=true`
   restores the automatic `publish` job (checking `SHA256SUMS`, attestations and `web/releases.json`, then running
   `gh release edit --draft=false`).
3. GitHub settings of the new repository: **Settings > Pages > Source: GitHub Actions** (once, before the first
   release; `pages.yml` deploys to the `github-pages` environment from the default branch). Actions must be allowed to
   use `zvenson/fm1-build` and the actions `release.yml` pins.
4. The tag is `v1.0-beta1`. Because the version has a suffix `-beta1`, the release is marked a pre-release and
   `pages.yml` still runs (a beta publishes the site). Whether the Hub's three-hourly sync takes a pre-release as the
   "newest release" is not stated in its documents: look at the card after the first sync.

## Tested as a player will use it

On 2026-11-28 the owner's orchestrator tested Desert Island 1.0-beta1 on an original M-VAVE FM-1 with Puya
flash (JEDEC ID `0x856014`) using `tools/fm1_install.py`. The unit ID is withheld.

| Test | Observed result |
| --- | --- |
| Install Desert Island 1.0-beta1 `FM-1_967` over Desert Island 1.0-beta1 `FM-1_920` | Passed. The unit reported `FM-1_967`. The USB product string was `Desert Island FM-1`. macOS may show a cached older port name. |
| Leave Desert Island for official V15 (SHA-256 `db1642b2…edb8a`) | Passed. The unit ran `FM-1_015`. |
| Install Desert Island from official V15 | Passed. The unit ran `FM-1_967`. |
| Leave Desert Island for ChoralRoot 0.41 (GitHub release, SHA-256 `8da57076…0652`) | Passed. The unit ran `FM-1_920` ChoralRoot 0.41. |
| Install Desert Island from ChoralRoot 0.41, stopping the transfer at 40% | Passed. The unit waited in update mode as `ota-FM-1_900` with “update not finished”. The next install reported “in update mode: the write will be finished” and the unit ran `FM-1_967`. |
| Cut power during the write | Untested. |

### Hub form text for “How you tested”

> On 2026-11-28 we used tools/fm1_install.py on an original M-VAVE FM-1 with Puya flash (0x856014, unit ID
> withheld). Desert Island 1.0-beta1 FM-1_967 installed over Desert Island 1.0-beta1 FM-1_920. It reported
> FM-1_967 and the USB product string “Desert Island FM-1” (macOS may display a cached older port name).
> We switched to official V15 (SHA-256 db1642b2…edb8a), booted FM-1_015, then reinstalled Desert Island
> and booted FM-1_967. We switched to ChoralRoot 0.41 from its GitHub release (SHA-256 8da57076…0652)
> and booted FM-1_920. We stopped the transfer back to Desert Island at 40%. The unit waited as
> ota-FM-1_900 with “update not finished”. The retry reported “in update mode: the write will be finished”
> and the unit booted FM-1_967. A power cut during the write and the newer FM-1 hardware are untested.
> The firmware package is desert-island-1.0-beta1.fwsc. The separate 1-core package is a hardware fallback.

## The submission, step by step

1. Finish "Before tagging", make the repository `kgillis1992/desert-island` public with its full history, and
   push the tag `v1.0-beta1`. Watch **Actions > release**; when it is green, review the draft release with the
   signed packages and press Publish (unless `AUTO_PUBLISH=true` is set); the site follows (`pages.yml`).
2. Check a package: `gh attestation verify desert-island-1.0-beta1.fwsc --repo kgillis1992/desert-island --signer-workflow zvenson/fm1-build/.github/workflows/build.yml`.
3. Use the real-unit results above in the submission.
4. Check the identity `FM-1_967` once more at <https://thefirmwarehub.com/submit/#check> (requirement 3: free on 2026-11-28).
5. Copy `docs/hub/fmhub.json` to the root as `fmhub.json`, push, and use "Check your file" at
   <https://thefirmwarehub.com/kb/#fmhub> to see exactly what the card will show.
6. Fill in the form at <https://thefirmwarehub.com/submit/>: the firmware's name (Desert Island), the maker's name (Kyle
   Gillis), the repository link (<https://github.com/kgillis1992/desert-island>) and how it was tested (the paste-ready text above). The Hub mails a confirmation link at
   once: open it, the check only starts then.
7. The mail and the status page show a short code. Add it to `fmhub.json` as `"verify": "hub-xxxxxxxx"` (the code as
   shown; never invent one), push, and press "Check again" on the status page (or wait a day). The result comes by mail.
   The kb page also gives a plain mail route: zven@thefirmwarehub.com with the name, the repository and a sentence.
8. After listing: new versions need only a GitHub release with the `.fwsc` attached; the card text and picture change
   by editing `fmhub.json` and the image and pushing. Never mail text changes.

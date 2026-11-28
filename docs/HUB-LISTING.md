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
| 4 | The update loader in the package, so players can leave Desert Island again | In the package (Felucca's loader, `FELUCCA-LOADER-1`). Check it with step 5 below. |
| 5 | **Tested on a real FM-1**: installed from V15 and from another custom firmware, and another firmware installed from it; an interrupted update resumes; the USB port name is one the Hub knows | **Owner to do** (checklist below). Untested firmwares are not listed. |
| 6 | An `fmhub.json` in the repository root, on the default branch, with the `verify` code once submitted | Drafted in `docs/hub/fmhub.json`; see "The card" below. |
| 7 | Its own name under the maker's own name; a fork links the original in its README | The name is Desert Island, the author line Kyle Gillis; the README says "Built on ChoralRoot by Michael P Jones (Quixotic7)" with the link and keeps the Felucca line. No Hub firmware has "Desert" or "Island" in its name or repository. |
| 8 | If it cannot read other firmwares' saves, say so in the README | The README says old ChoralRoot and Desert Island 0.x saves are not read and that no other firmware can use Desert Island's sounds or settings. |
| - | Optional: **Built from source on GitHub** (the key on the card) | `release.yml` already calls `zvenson/fm1-build/.github/workflows/build.yml@v1` with the three permissions the Hub asks for (`contents: write`, `id-token: write`, `attestations: write`), builds with `tools/hub_build.sh` and attests the packages. Never replace or add a package by hand afterwards: the Hub compares the SHA-256 with the signed one. |

## The card

The card's text comes from `fmhub.json` in the repository root, and the Hub reads it every three hours once the
firmware is listed. A draft is in **`docs/hub/fmhub.json`**, with the picture **`docs/hub/card.png`** (a 240 x 240 PNG,
8.6 KB, of the home screen as the firmware draws it, captured from the headless host emulator, so not a photo of a unit;
retake it from a real FM-1 if you prefer):

```json
{
  "what": "An Omnichord-style chord instrument: the 11 top-row keys play chords, the lower keys play a lead over them, each with its own sound. 48 sounds in ten groups, including sampled Mellotron tapes, plus effects, latch, chord editing on the fly and 11 saved songs.",
  "author": "Kyle Gillis",
  "kinds": ["chords"],
  "play": "https://kgillis1992.github.io/desert-island/emu/",
  "image": "docs/hub/card.png",
  "color": "#F2A93B",
  "sounds": "licensed: Mellotron M400S tapes recorded by Taijiguy, via FMEL-1 (Antonio Altea), free for non-commercial use; Casio CZ-1 factory tones (Casio, no licence granted, as in Melodee and ChoralRoot); in the repository only, unused: Sequential Prophet-5 factory bank (no licence granted) and VSCO-2 CE / VCSL samples (CC0); the rest made in code"
}
```

Checked against the Hub's rules: valid JSON; `what` is 258 characters of English with no links, code or HTML (limit 300);
`kinds` is one of the allowed values; the picture is square, 240 x 240, PNG, under 300 KB; only allowed fields.
Not included: `editor` (the device manager at `webapp/installer/manager.html` would qualify, but it still describes
ChoralRoot's engines), `cheat` and `video` (all optional).

**The `sounds` line: the owner chose to submit as-is (2026-11-28), naming every source honestly.** The Hub's rule asks makers to take other companies' factory banks out; Melodee and ChoralRoot are listed with the same Casio CZ-1 tones, and the Hub's review decides. The Hub asks the maker to state where every sample and sound bank in
the package comes from, and by writing it the maker confirms they may share all of it and answer for it; the Hub reads
"licensed" lines before listing. What the repository shows (CREDITS.md has the sources and licences):

- the Vibe 1, Flute 1 and cello (Strings 1) samples are Taijiguy's Mellotron M400S recordings, taken from FMEL-1
  (GPL-3.0). FMEL-1's own licensing says they are "free to use, but cannot be used in any commercial, for profit
  software"; Desert Island is free and not sold, but that is a non-commercial licence, not a free-software one.
- the CZ-1 sounds (the jazz and pipe organs, piano, strings, brass, flutes, voices in the catalog) are Casio's
  factory tones, included as data; the rights stay with Casio, and no licence was granted. Whether the Hub accepts that
  line is not known. The alternatives are to ask the Hub (zven@thefirmwarehub.com) before submitting, or to drop those
  sounds.
- the VA and WHEEL sounds are made in code.

Copy the file to the repository root once the `sounds` line is settled: `cp docs/hub/fmhub.json fmhub.json`.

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

The Hub runs no tests of its own; the owner checks these on a real FM-1 with the exact file from the release, and
writes in the submission what was done:

- Install from the official V15 firmware, then from another custom firmware (Felucca, Melodee or ChoralRoot): both end
  with Desert Island running and the Hub naming it after Connect.
- With Desert Island running, install another firmware from the Hub: Desert Island must start that package's update
  loader (otherwise players can only leave with OCT- held at power-on).
- Unplug during "Writing" once, plug in again and press Install: the update continues.
- USB: the FM-1 appears as a MIDI device, answers the identity request with `FM-1_967`, and its port
  name is **"Desert Island FM-1"** (`firmware/src/usb.c`, product string): the Hub knows the port name "FM-1" or the
  firmware's own, "tell us", so name it in the submission.
- Has been tested on an original FM-1 (Puya, 0x856014) only; say so, and that newer units (0xB36014, the logo-front
  units) are untested by the maker.

## The submission, step by step

1. Finish "Before tagging", make the repository `kgillis1992/desert-island` public with its full history, and
   push the tag `v1.0-beta1`. Watch **Actions > release**; when it is green, review the draft release with the
   signed packages and press Publish (unless `AUTO_PUBLISH=true` is set); the site follows (`pages.yml`).
2. Check a package: `gh attestation verify desert-island-1.0-beta1.fwsc --repo kgillis1992/desert-island --signer-workflow zvenson/fm1-build/.github/workflows/build.yml`.
3. Run the player tests above.
4. Check the identity `FM-1_967` once more at <https://thefirmwarehub.com/submit/#check> (requirement 3: free on 2026-11-28).
5. Settle the `sounds` line, copy `docs/hub/fmhub.json` to the root as `fmhub.json`, push, and use "Check your file" at
   <https://thefirmwarehub.com/kb/#fmhub> to see exactly what the card will show.
6. Fill in the form at <https://thefirmwarehub.com/submit/>: the firmware's name (Desert Island), the maker's name (Kyle
   Gillis), the repository link (<https://github.com/kgillis1992/desert-island>) and how it was tested (the list above;
   mention the two packages and that `desert-island-1.0-beta1.fwsc` is the firmware). The Hub mails a confirmation link at
   once: open it, the check only starts then.
7. The mail and the status page show a short code. Add it to `fmhub.json` as `"verify": "hub-xxxxxxxx"` (the code as
   shown; never invent one), push, and press "Check again" on the status page (or wait a day). The result comes by mail.
   The kb page also gives a plain mail route: zven@thefirmwarehub.com with the name, the repository and a sentence.
8. After listing: new versions need only a GitHub release with the `.fwsc` attached; the card text and picture change
   by editing `fmhub.json` and the image and pushing. Never mail text changes.

A short text for the mail or the form's description: "Desert Island is an Omnichord-style chord instrument for the FM-1:
the top-row keys play chords, the lower keys a lead over them, each with its own sound. A fork of ChoralRoot (Quixotic7),
built on Felucca, GPL-3.0. Beta 1.0-beta1, tested on an original FM-1; the flash chip 0xB36014 and the newer screens are
handled from M-VAVE's source and not yet tried on a newer unit."

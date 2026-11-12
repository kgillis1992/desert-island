# 130 — VESPER (fatcatstudios-hub/vesper-fm1)

Catalogue entry #130. Hub URL used: <https://thefirmwarehub.com/> (data from
<https://thefirmwarehub.com/catalog.json>, `updated: 2026-11-12 21:02 UTC`).
Repo: <https://github.com/fatcatstudios-hub/vesper-fm1>. Licence: **GPL-3.0 with the FM1 SDK linking
exception** — note the hub's `lic` field is **empty** for this entry, so the licence had to be read from
the repo. See below.

## What it is

An ambient worship synth: 16 scenes, each stacking four lush voices around a key, everything in a major
key you choose, with a global effects chain built for pads and atmosphere. [VERIFIED — `README.md`]

## What is genuinely valuable for Desert Island

### 1. A complete, honest provenance block in the README

The README's opening bullets are the best short provenance statement in the catalogue
(`README.md:9–12`):

> - **Works on every FM-1**, the first units and the newer ones with the UC25HQ80 flash chip (since 2.0.2).
> - **Identity:** `FM-1_8837202` (2.0.2)
> - **Built on:** fm1-base and felucca-bsp (MPL-2.0). VESPER's own code and the open FM1 engine it plays
>   through are GPL-3.0 with the FM1 SDK linking exception.
> - **Samples:** piano, marimba and glockenspiel from Versilian Studios VSCO-2 Community Edition (CC0).
>   They are built into the firmware, so there is nothing extra to install.

Four facts, four lines: hardware compatibility, firmware identity string, platform lineage with its
licence, and sample provenance with its licence. **This is exactly the "small sound bank with documented
provenance" format Desert Island needs** — and note the CC0 sample source (VSCO-2 CE) is a concrete,
usable, licence-clean option for our own bank.

The flash-chip note is the third independent confirmation of the two-flash-part issue (also FoMni
2026-11-05, CoralFlower 2026-11-10 — see `017-fomni.md`, `052-coralflower.md`). It is now
unambiguous: **any FM-1 firmware that touches flash must handle both the original part and the UC25HQ80.**

### 2. The hub's licence field can be empty — read the repo

This entry and `emb` (Evander's Music Box) both show `lic: None` in the hub catalogue, but both repos
carry a real licence:

- VESPER: `LICENSE.md`, the same M-VAVE-authored "FM1 APP license" template DX747 uses — "Company-owned
  APP sources are licensed under GNU GPL version 3 only, with the linking permission below" plus a
  GPLv3 §7 additional permission for linking `libfm1_engine.a`. [VERIFIED — `LICENSE.md:1–17`]
- Evander's Music Box: `LICENSE`, plain GPL-3.0-or-later ("either version 3 of the License, or (at your
  option) any later version"). [VERIFIED — `LICENSE:1–7`]

**Methodological note for this survey:** the hub's `lic` field is not authoritative. Two of 198 entries
are blank there and both have licences. Anyone auditing this catalogue should read `LICENSE*` in each
repo, which is what I did for every entry here.

### 3. The M-VAVE licence template is being reused across projects

VESPER's `LICENSE.md` and DX747's `LICENSE.md` are the same document, both copyright "珠海笙科智能科技
有限公司 (M-VAVE)". So the FM1 SDK's licence template is circulating as a standard, and projects that
link the binary SDK adopt it wholesale. That is worth knowing: it means the "GPL-3.0 + SDK exception"
licence class is likely to grow, and it also means the exception text has a canonical source rather than
being reinvented per project. See `158-dx747.md` for the analysis of what the exception actually permits.

### 4. A global FX chain designed for pads

"shape the whole mix with a global effects chain built for pads and atmosphere" (`README.md`). Desert
Island has per-layer delay and reverb sends; a *global* chain after the layer sum is the complementary
design, and it is what X0X-RMX's `fxbus` implements (`016-x0x-rmx.md`). If we ever want a master
character stage, those two are the references.

## Licence and compatibility

**GPL-3.0-only + FM1 SDK linking exception.** Same analysis as DX747 (`158-dx747.md`):

- **VESPER's own code: compatible** with our GPL-3.0 project; GPL-3.0-**only** means no `-or-later`
  relicensing.
- **Files marked with the SDK exception: do not copy.**
- **The platform (`fm1-base`, `felucca-bsp`) is MPL-2.0** — usable but not clean; see `030-amb.md`.
- **The samples are CC0** (VSCO-2 CE), which is the cleanest possible provenance and safe to reuse.

## Maturity and activity

- Last push: **2026-11-09**. [VERIFIED — GraphQL `pushedAt`]
- Stars: 2; hub installs: not in the top sort. [VERIFIED — hub catalogue]
- Not archived, not a fork. [VERIFIED — GraphQL]
- Version 2.0.2, with a documented identity string and hardware compatibility statement.

## What is NOT worth taking

- **The 16 scenes / worship-ambient voice design.** Not our instrument.
- **The platform layer** (`fm1-base`, MPL-2.0). We have our own.
- **The sample content itself** unless we specifically want piano/marimba/glockenspiel — but note the
  *source* (VSCO-2 CE, CC0) as a candidate for our own bank.

## Concrete adoption candidates, with paths

| Idea | Source | Effort |
|---|---|---|
| Four-line provenance block: hardware, identity, platform+licence, samples+licence | `README.md:9–12` | trivial |
| Use VSCO-2 Community Edition (CC0) as a licence-clean sample source | `README.md:12` | reference |
| Handle both FM-1 flash parts (original and UC25HQ80) | `README.md:9` | medium |
| A global FX chain after the layer sum, for master character | `README.md` | reference |
| Treat the hub's `lic` field as non-authoritative; read `LICENSE*` | this entry and `emb` | policy |

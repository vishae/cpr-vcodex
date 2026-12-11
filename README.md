> **This fork is no longer maintained, and is archived as of December 2026.**
>
> I've stopped working on it. I now use [BookOrbit](https://github.com/bookorbit/bookorbit) as my library and reading-sync server, with [CrossInk-BookOrbit](https://github.com/agosez/CrossInk-Bookorbit) firmware on my X4. So the Calibre-based setup this fork was built around is no longer one I use. If you're syncing reading progress through Calibre, I'd suggest looking at a newer system like BookOrbit instead.
>
> **A caution if you build from this code.** Much of the later work here was done without first merging upstream's fixes, and the fork fell well behind [franssjz/cpr-vcodex](https://github.com/franssjz/cpr-vcodex). Some of those changes caused more problems than they solved, and I can't vouch that every commit is a correct fix, especially on the unmerged branches (`2026-09-15-session`, `merge/upstream-stage1`). For a maintained CPR-vCodex, use franssjz's repo directly.
>
> The code stays here as it is, for reference.

> **This is a personal fork of [franssjz/cpr-vcodex](https://github.com/franssjz/cpr-vcodex)**, based on release [`1.5.0.104-cpr-vcodex`](https://github.com/franssjz/cpr-vcodex/releases/tag/1.5.0.104-cpr-vcodex). For the full feature set, install instructions, dictionary/font setup, and everything else CPR-vCodex does, see franssjz's repo and his [README](https://github.com/franssjz/cpr-vcodex#readme) -- this fork doesn't change any of that. Below is only what's different here.

# cpr-vcodex (personal fork)

<p align="center">
  <img src="./docs/images/500x100.png" alt="CPR-vCodex logo" width="500" />
  <br />
  <sub>Logo contributed by Which-Estimate4566, from the upstream project.</sub>
</p>

## What I changed in this fork

**Cover Grid** -- a mosaic library browser: a 3x3 grid of book covers alongside the existing file list, opened as its own Apps shortcut. Recursively scans the library folder, shows titles under covers, and generates covers incrementally so the grid stays navigable. Books can be grouped by author or series from EPUB metadata, with a two-step picker that shows either a text list or a cover grid per grouping type. A persisted library index makes repeat opens fast -- a grouping open dropped from ~14 s to ~0.4 s on a 40-book library -- with prompts when the library has changed or hasn't been indexed yet. Also: a configurable library folder, bulk "Generate all covers", and "Delete cover cache".

### Earlier work, now upstream

Two KOReader sync changes started here and have since been contributed to and released by upstream CPR-vCodex, so they are **no longer differences** -- they're described here only because this fork is where they began. Multiple sync accounts shipped upstream in [`1.3.0.37-cpr-vcodex`](https://github.com/franssjz/cpr-vcodex/releases/tag/1.3.0.37-cpr-vcodex) via [PR #150](https://github.com/franssjz/cpr-vcodex/pull/150), and that version has been merged back into this fork.

- **Fixed KOReader sync sending the wrong date.** The outgoing progress update never included a timestamp field, even though the rest of the sync protocol already supported one. Syncs now send the actual current time. (In practice this turned out to be a no-op against the reference sync server, which stamps its own received-date regardless -- see the commit message for the full story. Kept anyway since it completes a field the protocol's own download path already expects.)
- **Support for multiple KoReader sync accounts.** Previously the firmware could only remember one KoReader server/username/password at a time. A profile list (`Settings > KOReader Sync > KOReader Profiles`) saves several accounts and switches which one is active, the same way OPDS servers already worked. Existing single-account setups keep working unchanged.

  Why this matters in practice:
  - If the default `https://sync.koreader.rocks` goes down -- which it can -- a saved backup server profile can be switched to without losing or overwriting the original credentials.
  - For a self-hosted [koreader-sync-server](https://github.com/koreader/koreader-sync-server), the same server may need to be reached differently depending on which network the device is on (e.g. a LAN address at home versus a different address elsewhere). Separate profiles let each network's correct address be saved and switched to, rather than re-entering the server URL every time.

  How it's stored: the full profile list plus which one is active lives in a new `/.crosspoint/koreader_profiles.json`. The original `/.crosspoint/koreader.json` (the file stock crosspoint-reader/CrossPoint Reader also reads) keeps its old single-account shape and is always rewritten to mirror whichever profile is active, so switching back to stock firmware on the same SD card still works.

  **Known limitation:** that mirroring only runs one way. If you edit KoReader credentials from a different firmware that only knows the single-account `koreader.json` shape (e.g. stock CrossPoint Reader), the profile store won't notice -- you'd need to re-enter that change here. No profiles are ever lost, they just won't auto-update from an edit made elsewhere.

Full detail in the [commit history](https://github.com/vishae/cpr-vcodex/commits/master).

## Flashing

Grab the latest `*-cpr-vcodex.bin` from this fork's [releases](https://github.com/vishae/cpr-vcodex/releases) (or build one locally with `pio run -e default`), then flash it the same way franssjz's own [Easy installation](https://github.com/franssjz/cpr-vcodex#easy-installation) instructions describe.

## Credits

- the **CrossPoint Reader** project and **franssjz/cpr-vcodex** for everything this fork builds on
- [zgredex](https://github.com/zgredex) for the original `Lyra Carousel` Home theme, adapted to CPR-vCodex by [erickosanchezj](https://github.com/erickosanchezj)
- Which-Estimate4566 for the logo artwork

---

Not affiliated with Xteink or any manufacturer of the X4 hardware.

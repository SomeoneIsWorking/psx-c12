---
id: 0001-addresses-from-the-decomp-symbol-map
title: Guest addresses from the decomp symbol map
status: done
created: 2026-11-15
---

# 0001 — Guest addresses from the decomp symbol map

C-12's decomp is `external/c12-decomp` (MIT, ours). Its maps name every guest address and structure offset
`game/facts/title_facts.h` holds, and the port reads them as generated constants instead of hand copies.

## Design

`external/symbol-constants` (github.com/SomeoneIsWorking/symbol-constants, shared by every port) reads the decomp's
`config/images.toml` during the build and writes one header per map: `c12::symbols::scus_946_66` for the executable's
addresses and structures, `c12::symbols::scratchpad` for the draw state in the scratchpad. `title_facts.h` keeps the
port's names over them, and the values that are the port's own: flags, limits, the packet pool window.

A new guest address goes into the decomp's map first (a decomp commit, with the submodule bump in the port change that
uses it).

## Left as offsets

The front end's words (`kFrontEnd*`) are offsets into the relocatable module `RELOCS/GT.LVB`, which has no map yet;
they stay in `title_facts.h` until it does.

## Progress

- 2026-12-23: done. A compile-time comparison of all 293 constants of the old header with the new one found no
  difference.

# Omega — future feature ideas

Ideas not scheduled for any current work. **Always ask before implementing.** When working on current features, avoid architectural decisions that close these off.

For shipped features see [DevelopmentHistory.md](DevelopmentHistory.md).

## Status legend

- 🟢 **Open**: not started, no architectural blockers
- 🟡 **Partial blocker**: current code shape needs a localised refactor first
- 🔵 **Deferred**: understood, parked until release or an external action

## Scheduled

Taken into the plan by the owner on 2026-12-23 as one product, Omega Rack. Design: [rack/design.md](rack/design.md); structural rules: [design-plugin-family.md](design-plugin-family.md), "Hosting instruments: Omega Rack".

### Patching between Omega plugins

Delivered inside the rack: cables between the jacks of instruments in different slots, one engine sample of delay each, feedback allowed. Patching between separate plugin instances on different host tracks is not planned: a host runs tracks on its own threads in no fixed order, so it could never be sample-locked. It stays possible: the patch bay's external inputs do not care who writes them.

### A combined rack

Omega Rack: eight slots, each holding any Omega instrument or nothing, compiled into one plugin (VST3, CLAP) and Standalone, with a mixer and multiple outputs. Macros for DAW automation come later, on a fixed bank of host parameters reserved from the first build.

## Unscheduled ideas

None at present.

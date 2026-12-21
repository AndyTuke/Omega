# Omega — future feature ideas

Ideas not scheduled for any current work. **Always ask before implementing.** When working on current features, avoid architectural decisions that close these off.

For shipped features see [DevelopmentHistory.md](DevelopmentHistory.md).

## Status legend

- 🟢 **Open**: not started, no architectural blockers
- 🟡 **Partial blocker**: current code shape needs a localised refactor first
- 🔵 **Deferred**: understood, parked until release or an external action

## Unscheduled ideas

### 🟢 Patching between Omega plugins

The reference instruments are designed to be patched together. A later version could route control signals between Omega instances in a host (for example one plugin's sequencer clocking another). Keep the patch-bay model in omega-core generic enough that a jack could one day connect outside its own plugin.

### 🟢 A combined rack

One plugin hosting several Omega instruments side by side with a shared patch bay. Keep products thin over omega-core so an instrument can be hosted as a component rather than only as a whole plugin.

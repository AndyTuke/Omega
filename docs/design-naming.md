# Naming conventions

Owner: the `architecture-steward` (Ted). Read before naming a class, file, folder or parameter.

## Products

| Working title | Product name | Folder | Namespace | Plugin code | CLAP id |
|---|---|---|---|---|---|
| Percussion synth (DFAM reference) | *owner to choose* | | | | |
| Semi-modular mono synth (Mother-32 reference) | *owner to choose* | | | | |
| Generative sequencer synth (Labyrinth reference) | Omega Labyrinth (working name) | `omega-labyrinth` | `omega::labyrinth` | `Olab` | `com.transwarp.omega-labyrinth` |

Rules: product names are original and never contain a manufacturer's trademark. Folders are lower-case with hyphens (`omega-<name>`); the namespace is `omega::<name>` with hyphens as underscores; plugin codes are four characters, unique in the family, starting with an upper-case letter; CLAP ids are `com.transwarp.<folder>`. The manufacturer code `TDP1` and company name are set once in the root CMakeLists.txt.

## Source layout

Every product's `Source/` has the same eight folders, empty ones kept with a `.gitkeep`: `Audio, License, Modulation, Persistence, Plugin, Sequencer, Tests, UI`. `omega-core/` uses the same eight.

## Code

- Namespaces: shared code in `omega::`, product code in `omega::<name>::`.
- Types and files: `PascalCase` (`LadderFilter.h`, `class LadderFilter`). Functions and variables: `camelCase`. Constants: `kPascalCase`.
- Parameter IDs: `camelCase`, stable once released (a saved state refers to them); a renamed parameter keeps its ID.
- Tests: `<Subject>Tests.cpp`.
- Use the neutral term in omega-core (`voice`, `step`, `jack`, `channel`) and the instrument's own term only in product code.

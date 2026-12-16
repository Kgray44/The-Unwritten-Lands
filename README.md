# The Unwritten Lands

*A world not yet discovered. A story not yet written.*

An Unreal Engine 5 cooperative open-world exploration game. Seeded worlds, grounded cinematic landscapes, optional engineering and companionship, and genuine discovery even for the people creating it.

**Status (2026-12-16):** design/bootstrap only; no implemented game or verified build yet.

## One lead Codex chat, two delegated refinement agents

**[Start the lead chat](docs/18-REFINEMENT-MISSIONS.md)** · [Run a slice](docs/12-CONTINUOUS-DEVELOPMENT.md) · [Deliver a playable build](docs/16-BUILD-PIPELINE.md)

One persistent Genesis Core chat owns implementation and integration. At every playable slice it delegates Visual Fidelity and Optimization to its own Codex subagents using the same stable revision, queues a background package, and immediately starts the next slice. The subagents return focused changes to Core for integration. No separate user-managed refinement chats are required. Packaging runs independently, with a strict limit of **four versions including staging**.

These documents define the workflow. The game, worker and agent dispatch capabilities have yet to be verified locally.

| Guide | Use it to |
|---|---|
| [12 · Continuous development](docs/12-CONTINUOUS-DEVELOPMENT.md) | Assign a slice, exchange revisions and integrate late returns |
| [13 · Visual fidelity](docs/13-VISUAL-FIDELITY.md) | Review lighting, motion and composition on a coastal walk |
| [14 · Performance](docs/14-PERFORMANCE.md) | Compare frame pacing, CPU, GPU and memory with the same scene settings |
| [15 · Environmental simulation](docs/15-ENVIRONMENTAL-SIMULATION.md) | Connect wind, foliage, waves, weather, light and sound |
| [16 · Build pipeline](docs/16-BUILD-PIPELINE.md) | Queue, rotate, smoke-test and publish a Windows build |
| [17 · Resource coordination](docs/17-RESOURCE-COORDINATION.md) | Protect play sessions, editor work, disk space and benchmarks |
| [18 · Refinement missions](docs/18-REFINEMENT-MISSIONS.md) | Launch the single lead chat; use the two internal delegation templates |

## Founding documents

- [AGENTS.md](AGENTS.md): binding implementation rules.
- [Genesis delivery plan](docs/01-GENESIS.md): start playing immediately; do not wait for all systems.
- [Vision and scope](docs/00-VISION.md)
- [Native Unreal authoring](docs/02-EDITOR.md)
- [World generation](docs/03-WORLD.md)
- [Character and co-op](docs/04-PLAYER-NETWORK.md)
- [Environment and rendering](docs/05-ENVIRONMENT.md)
- [Ocean and water](docs/06-WATER.md)
- [Architecture and persistence](docs/07-ARCHITECTURE.md)
- [Builds, performance and verification](docs/08-DELIVERY.md)
- [Roadmap and parallel work](docs/09-ROADMAP.md)
- [Technical references and asset policy](docs/10-REFERENCES.md)
- [Codex launch mission](docs/11-CODEX-MISSION.md)

## Non-negotiables

Use a normal editable UE5 project, not a custom renderer or editor replacement. Start with the installed compatible UE5 version and standard template. Deliver playable checkpoints before polishing. Support first- and third-person in one character. Design for authoritative co-op from day one; a successful second-player connection is **not** a mandatory advancement gate when the owner accepts solo progress. Preserve all manual authoring. Keep the world capable of surprising its creators.

The first goal is walking around in a generated coastal wilderness, not finishing an RPG. Multiplayer, ocean improvements and art may advance independently.

## Getting started

The repository currently contains design documents only. The implementation agent must discover the installed engine and compiler, create the native project, and update this section with verified paths and launch instructions. See the Genesis plan for priorities.

This public repository must not contain restricted assets, engine source, personal information, secrets, or unlicensed third-party content. A project-specific license decision remains with the owner.

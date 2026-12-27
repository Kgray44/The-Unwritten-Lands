# Foundry desktop panel · F07 implementation candidate

The visual control panel is a local, standard-library Tkinter application. It uses the existing FoundryOperator and FoundrySchedulerState authority, not a second queue, web server, browser, worker, or Unreal runner. This source candidate is not a qualification of the physical laptop layout or native workflow.

## Launch intentionally

From the reviewed source checkout, run:

```powershell
python Tools/FoundryPanel.py --launch
```

Without the explicit launch flag the command only prints help. The panel always points at the established local Foundry queue; no arbitrary root, command, server, or registry editor is exposed. Closing the panel does not stop the worker or cancel a request. The panel never installs or automatically starts a worker. Explicit confirmed lifecycle controls call the reviewed managed-worker API.

The application has a persistent mode/worker/resource header, current claims, four-second quiet read-only refresh (one background task at a time), search and kind filters, readable/laterally scrollable exact IDs, actual selected record detail, current evaluation reasons and last selected cohort, registry and standing policies, claim result evidence and local machine observations. It retains selection on refresh when visible. Actual active claims show an indeterminate indicator rather than fabricated progress/ETA. The status shows whether the last read is stale and disables writes until refreshed. CPU is a sampled observation (first sample may be unprimed); RAM/storage availability and observed player/native process names and lease/grace markers are not an admission grant. GPU/VRAM and reservation/ETA readback are explicitly unavailable in the current backend.

## Controls actually supported by the existing authority

| Panel | Actual existing operator action |
| --- | --- |
| Start worker / Request stop / Restart (safe stop) | Separate lifecycle generation CAS, actual trusted installation and ownership checks. Start is an explicit request; running requires actual acknowledged PID/token. Stop waits for current safe stage, never kills. Restart requests stop only; after observed stopped the operator must explicitly Start again. Stale/unknown/pending states are shown without false success. |
| Auto, Manual, Pause, Drain | Set exact observed scheduler generation. They do not interrupt native phases or remove independent gaming/lease gates. |
| Resume as Auto or Manual | Explicit mode selection; the current backend does not persist a separate underlying preference. |
| Run next / Run now | One durable request, exact generation and ready target when provided. Never launches or preempts from this panel. Current gaming/player observation prevents a new request here; worker independently checks real resources and ownership. |
| Hold / Release | Exact unused pending grant revision; no frozen/claimed grant mutation. |
| Prioritize / Deprioritize | Existing allowed levels +1,+2,-1,-2, exact grant revision. |
| Cancel pending | Only an unused ready/held grant, complete bounded Pending metadata, explicit consequential confirmation with current known dependents. Records terminal NOT RUN. No process kill, no commit deletion. New intake may appear after observation; backend rechecks target revision and grant ownership. Hold remains reversible. |
| Retry | Exact failed/held/recovery-hold claim attempt with no active child, uncertainty or conflicting active claim; frozen or original pending cohort prerequisite. Existing backend rechecks exact state. |
| Gaming mode / Full development | Existing Foundry-owned marker API. A foreign marker is never overwritten or removed. Independent player grace and scheduler restrictions remain. |

The panel shows policy settings and optional Skip as unavailable rather than fabricating backend functions. In particular the current CLI's whole-grant skip is not an optional-test decision and is deliberately not exposed. No active-stop, reconciliation, registration, admission, merge, publication, arbitrary command, external listener, or launch authority is available here.

All writes are parsed and executed by the existing typed operator API; the backend compare-and-set generation, revision, or attempt remains the final authority. A stale request is a visible refusal, not a success. A panel request UUID distinguishes a local action response; the current backend has no durable command-ID acknowledgment or replay protocol, so the GUI does not claim durable idempotence beyond backend CAS. The visible response reports *saved request/state*, not that Unreal already started.

## Scope and verification

Run the pure source/adapter tests without opening the panel:

```powershell
python -B Tools/TestFoundryPanel.py
```

The fixture uses mocked typed backend calls and temporary local paths; it does not open the real queue or mutate actual host state. It checks exact generation/revision/attempt argument mapping, mode/lease restrictions, pending cancellation and dependent visibility, retry/standing-policy gates, stale refusal, separate lifecycle generation/request/acknowledgement, explicit restart two-step, unknown/unsupported actions, and explicit GUI launch isolation.

Pending metadata is bounded to 128 records/2 MiB of detail and up to 4096 IDs; if details are absent or incomplete the panel explicitly refuses cancellation. It does not open arbitrary linked paths, execute content from a contribution, or read licensed assets or private save contents. Registry and claim/evidence fields are displayed as text, with copying available to the owner.

Native/foreground GUI manual acceptance is **NOT RUN**: actual layout on laptop and external display, keyboard/assistive navigation, worker live refresh, durable action observations, actual player/grace behavior, and same-worker native qualification still require the reviewed F07 walkthrough. The current source does not certify F07 complete or enable automatic dispatch. See [Control-Panel.md](Control-Panel.md) and [Acceptance.md](Acceptance.md).

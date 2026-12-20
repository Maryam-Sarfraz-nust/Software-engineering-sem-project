# PeerLink

PeerLink is a serverless peer-to-peer group chat and file-sharing program written in C++17 over UDP. It is the group project for EC-360 Software Engineering (Computer Networks & Software Engineering).

## Team

| Member | GitHub | Focus |
|---|---|---|
| Mariam Mukhtiar | `MariamMukhtiar` | Membership, discovery and group chat |
| Maryam Sarfraz | `Maryam-Sarfraz-nust` | Reliable UDP transport, protocol and testing |
| Faryal Malik | | Distributed storage, multi-source download and fault tolerance |

## Scrum roles by sprint

| Sprint | Dates | Product Owner | Scrum Master | Developers |
|---|---|---|---|---|
| 1 Requirements | 30 Nov – 6 Dec | Mariam | Maryam | all three |
| 2 Design | 7 – 13 Dec | Maryam | Faryal | all three |
| 3 Core features | 14 – 20 Dec | Faryal | Mariam | all three |
| 4 Storage and release | 21 – 27 Dec | Mariam | Maryam | all three |

Sprint 3 ends on Sunday 20 Dec, as proposed on 18 Dec. This is not yet confirmed by the team.

## Repository layout

- `app/` – the PeerLink program (`peer.cpp`, `src/protocol/`, `tests/`)
- `app/tests/acceptance-checklist.md` – test runs for each story
- `docs/` – project plan, requirements, backlog, architecture, protocol specification, test plan and release notes

## Building (Linux / WSL)

```
cd app
g++ -std=c++17 -Wall -Wextra -Wpedantic peer.cpp src/protocol/header.cpp -o peer
```

## Links

- Repository: https://github.com/Maryam-Sarfraz-nust/Software-engineering-sem-project
- Protocol specification: https://github.com/Maryam-Sarfraz-nust/Software-engineering-sem-project/blob/main/docs/05-protocol-specification.md
- Sprint 3 PR (#8, merged): https://github.com/Maryam-Sarfraz-nust/Software-engineering-sem-project/pull/8
- ClickUp Scrum Records: https://app.clickup.com/1100370000022689/docs/z8rzdfj351-538

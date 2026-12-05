# Project Plan & Scrum Execution Framework — PeerLink

**Project:** PeerLink — Decentralized UDP-Based P2P Group Communication & File-Sharing System  
**Courses:** Computer Networks (EC-330) & Software Engineering (EC-360)  
**Repository:** `Maryam-Sarfraz-nust/Software-engineering-sem-project`  
**Document Version:** v0.1 (Sprint 1)

---

## 1. Software Development Life Cycle (SDLC) & Process Model

PeerLink is engineered using an **Iterative & Incremental Agile (Scrum)** process model tailored to the core SDLC phases (Feasibility, Requirements Engineering, High-Level & Low-Level System Design, Incremental Coding & Unit Testing, Integration & System Testing, and Evolutionary Maintenance).

### Why Iterative Scrum Over Classical Waterfall?
* **Protocol & Concurrency Uncertainty:** Building TCP-like reliability, ordered group chat, and multi-source chunk failover on top of connectionless UDP requires early validation of packet loss, peer churn, and race conditions rather than deferring integration to the end.
* **Incremental Risk Reduction:** Delivering vertical slices (UDP transport & discovery $\rightarrow$ ordered chat & distributed chunk storage $\rightarrow$ parallel multi-source download & live crash failover) ensures a working, testable multi-peer increment at the end of every sprint.
* **Traceability & Engineering Discipline:** Combining Scrum ceremonies and ClickUp backlog tracking with formal architectural artifacts (Wire Protocol Specification, SRS, HLD/LLD diagrams, and empirical benchmark graphs) satisfies both Agile adaptability and rigorous systems engineering standards.

---

## 2. Scrum Roles & Responsibilities

| Role | Team Member | GitHub Handle | Core Responsibilities |
| :--- | :--- | :--- | :--- |
| **Scrum Master & Developer** | **Maryam Sarfraz** | `@Maryam-Sarfraz-nust` | Facilitates Sprint Planning, Daily Scrums, Reviews, and Retrospectives; enforces Definition of Ready (DoR) and Definition of Done (DoD); reviews/merges Pull Requests; manages milestone tags (`v0.1-requirements`, etc.); authors `docs/00-project-plan.md` and `docs/02-requirements.md`; implements core UDP networking and protocol modules. |
| **Product Owner & Developer** | **Mariam Mukhtiar** | `@MariamMukhtiar` | Owns and prioritizes the Product Backlog in ClickUp (`EN-01`); defines user stories and acceptance criteria; accepts completed increments in Sprint Reviews; co-designs protocol specification and distributed chunk storage/rebalancing. |
| **Developer & QA Lead** | **Faryal Malik** | `@Faryal Malik` | Co-develops ordered group chat, multi-source download, and fault-tolerance logic; leads unit testing, packet-loss/churn simulation, live 4-peer demo verification, and performance benchmarking. |

---

## 3. Sprint Roadmap & Milestones

Work is organized into time-boxed sprints tracked in **ClickUp (*PeerLink SE Project*)**:

| Sprint | Target Window | Sprint Goal | Key Deliverables & Milestone Tag |
| :--- | :--- | :--- | :--- |
| **Sprint 1** | Nov 30 – Dec 06, 2026 | Project setup, backlog initialization, requirements engineering, and protocol baseline | ClickUp workspace & `clickup/backlog.csv` (`EN-01`), GitHub repo & `README.md` (`EN-02`), `docs/00-project-plan.md` (`EN-02`), `docs/02-requirements.md` (`EN-04`), initial protocol draft. **Tag:** `v0.1-requirements` |
| **Sprint 2** | Dec 07 – Dec 13, 2026 | Application-layer wire protocol lock-in, reliable UDP transport, and serverless peer discovery | Finalized `docs/01-protocol-spec.md` & `docs/03-architecture-design.md` (HLD/LLD + sequence diagrams), UDP socket framing, sequence/ACK/retransmission layer, LAN broadcast/bootstrap discovery, heartbeat failure detection. **Tag:** `v0.2-transport-discovery` |
| **Sprint 3** | Dec 14 – Dec 20, 2026 | Ordered group chat and distributed chunked file storage with join rebalancing | Sender-ordered duplicate-free group chat, fixed-size file chunking ($\ge 2$ files $\ge 2\text{ MB}$ per peer), $\ge 2\times$ replica placement (no peer holds a complete file), new-peer catalog sync & chunk takeover. **Tag:** `v0.3-chat-storage` |
| **Sprint 4** | Dec 21 – Dec 27, 2026 | Parallel multi-source download, live crash failover, benchmarking, and final report | Concurrent multi-peer chunk fetching, file integrity verification, mid-download peer termination failover, optional enhancements (re-replication/encryption/private chat), benchmark graphs, and LMS submission ZIP. **Tag:** `v1.0-release` |

---

## 4. Scrum Ceremonies & Artifacts

### Ceremonies
* **Sprint Planning:** Held at the start of each sprint to select prioritized, DoR-compliant items from the Product Backlog into the Sprint Backlog and estimate effort using Fibonacci Story Points (`1, 2, 3, 5, 8, 13`).
* **Daily Scrum (15-minute Async/Sync Check-in):** Each member shares: *(1) What was completed since the last check-in, (2) What will be worked on next, and (3) Any technical or coordination blockers.*
* **Sprint Review:** Conducted at the end of each sprint to demonstrate working software/documentation increments against Acceptance Criteria for Product Owner sign-off.
* **Sprint Retrospective:** Team reflects on *what went well, what went wrong, and concrete process improvements* for the next sprint.

### Artifacts
* **Product Backlog & Sprint Backlogs:** Maintained in ClickUp and version-controlled via `clickup/backlog.csv`.
* **Progress Tracking:** Sprint completion and velocity tracked via ClickUp sprint lists and burn-down status.
* **Code & Documentation Increments:** Hosted on GitHub (`Maryam-Sarfraz-nust/Software-engineering-sem-project`).

---

## 5. Quality Gates: Definition of Ready (DoR) & Definition of Done (DoD)

### Definition of Ready (DoR)
A backlog item may enter a Sprint Backlog only when:
1. Written clearly with a well-defined objective or user story format (*As a [role], I want [goal], so that [reason]*).
2. Measurable **Acceptance Criteria** (Functional & Non-Functional) are documented.
3. Estimated in **Story Points** and prioritized by the Product Owner.
4. Dependencies and protocol interfaces are identified with no unresolved blockers.
5. Sized small enough to be completed within a single sprint.

### Definition of Done (DoD)
A task or user story is marked **Complete** only when:
1. Code or documentation is authored cleanly and matches `docs/01-protocol-spec.md`.
2. Unit and integration tests pass (including simulated packet loss, reordering, and peer churn where applicable).
3. Committed from the author's own GitHub account using the format `#<clickup-task-id> <TASK-CODE>: <summary>`.
4. Reviewed and approved via a GitHub Pull Request (or verified on `main` by the Scrum Master) with diagrams rendering properly.
5. ClickUp subtasks/checklists are checked off and task status is updated to **Complete**.

---

## 6. Configuration Management & Git Workflow

* **Branching Strategy:** `main` holds verified sprint deliverables. Feature and documentation tasks are developed on short-lived branches (`docs/<topic>`, `feat/<module>`, `fix/<issue>`) and merged via Pull Requests.
* **Commit Convention:**
  ```text

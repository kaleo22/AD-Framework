# Capture the Flag (CTF) Requirements

Leonard Kämpf · September 2026

## 1 Requirements

### 1.1 Functional Requirements

| ID | Requirement | Priority | Verification |
| --- | --- | --- | --- |
| `REQ-F-001` | The framework must provide a two-dimensional, grid-based game world. | Must | Test |
| `REQ-F-002` | The game world must support static obstacles in the form of walls. | Must | Test |
| `REQ-F-003` | The framework must support at least two independent agents simultaneously. | Must | Test |
| `REQ-F-004` | The framework must be able to load each agent at runtime through a defined plugin interface. | Must | Test |
| `REQ-F-005` | The framework must be able to unload agents while the program is running. | Must | Test |
| `REQ-F-006` | The game logic must run in rounds. | Must | Test |
| `REQ-F-007` | In each round, every agent must base its decision on the world state at the time of its turn. | Must | Test |
| `REQ-F-008` | The framework must collect actions from all agents in turn order before evaluating and executing them. | Must | Test |
| `REQ-F-009` | Each agent must receive one observation of its visible surroundings per round. | Must | Test |
| `REQ-F-010` | An agent's observation may contain information only about objects within its defined vision radius. | Must | Test |
| `REQ-F-011` | An agent's vision radius must be configurable. | Must | Test |
| `REQ-F-012` | It must be possible to describe visible objects relative to the agent's own position. | Must | Test |
| `REQ-F-013` | An agent must not receive current world-state information about areas outside its field of view. | Must | Test |
| `REQ-F-014` | The framework must support exploration. Agents can discover unknown areas only by moving and bringing those areas into view. | Must | Test |
| `REQ-F-015` | The framework must account for a configurable protection radius between agents. | Must | Test |
| `REQ-F-016` | The framework must reject a move that would violate the protection radius around another agent. | Must | Test |
| `REQ-F-017` | The framework must reject a move if the destination contains a wall or another impassable game element. | Must | Test |
| `REQ-F-018` | An invalid move must leave the agent's position unchanged. | Must | Test |
| `REQ-F-019` | In the next round, the framework must inform each agent whether its previous action was executed successfully. | Must | Test |
| `REQ-F-020` | The framework must support flags as distinct game elements. | Must | Test |
| `REQ-F-021` | The game engine must manage the positions of the flags. | Must | Test |
| `REQ-F-022` | An agent may receive information about a flag only when the flag is within that agent's field of view. | Must | Test |
| `REQ-F-023` | It must be possible to define a target position or target area for each flag. | Must | Test |
| `REQ-F-024` | The framework must be able to detect when a flag has been successfully picked up, carried, or delivered to a defined target area. | Must | Test |
| `REQ-F-025` | The framework must accept movement commands as discrete actions such as `MoveUp`, `MoveDown`, `MoveLeft`, `MoveRight`, or `Stay`. | Must | Test |
| `REQ-F-026` | The framework should be able to load game maps from an external file or configuration. | Should | Test |
| `REQ-F-027` | The vision radius is 2 cells and the protection radius is 1 cell. Each defines a square centered on the agent. | Must | Test |
| `REQ-F-028` | The framework must be able to display the current game state graphically. | Must | Test |
| `REQ-F-029` | The graphics should resemble simple pixel art. | Should | Inspection |
| `REQ-F-030` | The framework must be able to run without a graphical user interface. | Must | Test |
| `REQ-F-031` | Agents and the framework must communicate only through the defined agent interface. | Must | Review/Test |
| `REQ-F-032` | An agent may influence the internal world state only through actions provided by the game engine. | Must | Review/Test |
| `REQ-F-033` | The framework must handle erroneous or invalid agent actions without putting the game world into an undefined state. | Must | Test |
| `REQ-F-034` | An agent may carry at most one flag at a time. | Must | Test |
| `REQ-F-035` | Agents must use `Pick Up` to pick up a flag and `Place` to put it down. | Must | Test |
| `REQ-F-036` | The objective of the game is to place the opponent's flag at the target the agent has found. | Must | Test |

### 1.2 Non-Functional Requirements

| ID | Requirement | Priority | Verification |
| --- | --- | --- | --- |
| `REQ-NF-001` | The documentation must describe the interface between the framework and its agents unambiguously. | Must | Inspection |
| `REQ-NF-002` | The agent interface should be platform-independent so that plugins can, in principle, be integrated as either Windows DLLs or Linux shared libraries. | Should | Review |
| `REQ-NF-003` | The framework must produce reproducible results given the same input data, map, and random seed. | Must | Test |
| `REQ-NF-004` | The framework must be modular so that the game engine, rendering, plugin management, and agent interface can be developed largely independently of one another. | Must | Review |
| `REQ-NF-005` | The public agent interface should be kept as small and stable as possible. | Should | Review |
| `REQ-NF-006` | The game engine's core functions must support automated testing. | Must | Test |
| `REQ-NF-007` | The source code must be structured and documented so that it is easy to follow. | Must | Review |

### 1.3 Project and Development Requirements

| ID | Requirement | Priority | Verification |
| --- | --- | --- | --- |
| `REQ-P-001` | The project must use Git for version control. | Must | Inspection |
| `REQ-P-002` | Stable revisions of the project must be identified by version numbers or Git tags. | Must | Inspection |
| `REQ-P-003` | Changes to the public agent interface must be versioned and documented. | Must | Inspection |
| `REQ-P-004` | The repository must document how to build the project and integrate custom agents. | Must | Inspection |
| `REQ-P-005` | The repository must contain automated tests for the framework's core functions. | Must | Inspection/Test |
| `REQ-P-006` | The repository should have a clear structure with separate areas for source code, tests, documentation, maps, and example agents. | Should | Inspection |

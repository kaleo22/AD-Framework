# Diary


# Development Log – AD Framework

**Developer:** Leonard Kämpf
**Project:** AD Framework
**Role:** Framework and Game Engine Development

This document records weekly development activities, technical decisions, problems, and upcoming tasks.

## Week 51 (14.12. – 18.12.2026)
### Activities

- Increased the map size from 16 × 10 to 80 × 50 cells. Updated the SFML renderer to keep the entire map centred and the tiles square when the window size changes.
- Refined the research question for the asymmetric maze generator and drafted a cost function for Stage 2. The aim is to balance the two players’ routes while preserving layout variety and asymmetry.
- On the 80 × 50 map for seed 42, the framework reports a shortest round trip of 154 moves for each player. The distance gap is zero for this seed.
- 
### Decisions

- Keep each tile at 60 × 60 world units and scale the SFML view to fit the window.
- For Stage 2, use the same eight movement directions as the engine. Let simulated annealing change one wall or floor cell at a time, protect bases and flags, and reject changes that disconnect the map.
### Challenges and adjustments

- The project plan averages 15 hours per week. I worked fewer hours this week. I also went down a rabbit hole exploring Monte Carlo rollouts for my own agent. I did not get as far as implementing Stage 2 or comparing the maps before and after optimisation.

### Open Issues / Next Steps
- Put the agent idea aside for now and test reproducible maze generation, map loading and connectivity with fixed seeds.
- Implement the Stage 2 cost function and simulated annealing loop. Record the initial and final cost for each seed.

--

## Week 50 (07.12. – 11.12.2026)

### Activities

- Added and passed GoogleTest cases in `tests/REQ-11-20.cpp` for REQ-F-025, REQ-F-027, REQ-F-033, and REQ-F-034 to REQ-F-036. They verify discrete agent movement, vision and protection radii, invalid actions resolving to `Wait` with failure feedback and valid movement in the next round, and flag handling (single-flag limit, explicit pickup and placement, and game completion on delivery).
- Verified graphical state rendering for REQ-F-028 with a visual test displaying mirrored actions of both agents, and added `scripts/test_req_28_29.bat` to run it separately.
- Implemented the first working version of the seeded procedural maze generator (`include/game/maze_generator.h`) as a header-only braided DFS generator with corner base and flag placement.
- Added 8-directional shortest capture route distance and distance-gap calculations to evaluate generated maps.
- Extended the engine and renderer with `GameEngine::loadMaze` and `SFMLRenderer::setTitle`, and added `--seed <number>` CLI support in `src/main.cpp` to load generated maps and show their capture distance metrics.
- Merged `test-stage1` into `main` after verifying the build and seeded map execution.

### Decisions

- Disabled the graphical test for REQ-F-028 in the regular test script (`scripts/test_req_11_20.bat`) so automated runs stay separate from manual visual checks via `scripts/test_req_28_29.bat`.
- Set the verification method for REQ-F-031 and REQ-F-032 in `REQUIREMENTS.md` to architecture review.
- Built the initial maze generator as a header-only braided DFS baseline with capture route gap metrics before adding stricter fairness criteria.

### Open Issues / Next Steps

- Refine the maze generator with explicit fairness and asymmetry constraints based on the capture distance and cost metrics.
- Add automated unit tests for the maze generator and seeded map loading.

---

## Week 49 (30.11. – 04.12.2026)

### Activities

- Added six GoogleTest cases for REQ-F-016 to REQ-F-024. They cover blocked moves, flag pickup and placement, visibility, and delivery. All 10 cases in the updated suite passed in the Windows test run on 3 December.
- Tested the edge of the 5×5 field of view. A flag three cells to the right of the agent was initially hidden. After the agent moved one cell toward it, the flag appeared in the outermost column.
- Added `setFlagTarget(flag, {x, y})` to assign a delivery target to each flag. The coordinates must point to a base cell. Each agent's observation uses these assignments to distinguish its own target from the opponent's.
- Implemented the end-of-game check. In the delivery test, Player 1 picks up Team 2's flag, carries it to the assigned base at `(1, 3)` and drops it. The engine sets `flag2Delivered` and switches to `Finished` at the end of the round.

### Decisions

- As agreed last week, the vision radius stays fixed at 2 cells, giving each agent a 5×5 view. The protection radius stays fixed at 1 cell.

### Resolved Issues

- Fixed the failing wall test for REQ-F-017. The wall at `(0, 1)` is one cell left of the agent at `(1, 1)`. The test now checks `center - 1` after the engine update and confirms that the blocked move results in `Wait`.

### Open Issues / Next Steps

- Write and run the remaining requirement tests, which cover simpler cases.
- Build the first working version of the asymmetric maze generator by next week's update.

---

## Week 48 (23.11. – 27.11.2026)

### Activities

- Translated the CTF requirements into English, revised their wording and corrected the numbering in `REQUIREMENTS.md`.
- Updated REQ-F-007 to reflect turn order. The engine checks and executes each agent's action before the next agent takes its turn. The second agent therefore sees the result of the first agent's action.
- Added GoogleTest cases for REQ-F-008 to REQ-F-010 and REQ-F-012 to REQ-F-014. They cover action processing, observations per round, visibility limits, relative object positions and exploration. All tests for these six requirements passed.

### Decisions

- Kept the vision radius at 2 cells and the protection radius at 1 cell for now, as specified in REQ-F-027. The DLL interface currently supports a fixed 5×5 field of view.
- Deferred testing REQ-F-011 and REQ-F-015 because they require the vision radius and protection radius to be configurable.

### Open Issues / Next Steps

- Clarify whether the radii in REQ-F-027 are fixed values or configurable defaults, then update the requirements and tests accordingly.

---

## Week 47 (16.11. – 20.11.2026)

### Activities

- Added five GoogleTest cases for REQ-F-002 to REQ-F-007. They check a wall cell, two-agent operation, DLL loading and unloading, the round counter, and what each agent sees when choosing a move.
- Updated the DLL adapter so the engine returns to WaitingForPlayers when either agent is unloaded. Reloading both agents lets the game resume.
- Four of the five new cases passed.
- Updated the Gantt-Charts according to the decisions.

### Decisions

- Allow one to two more weeks for core tests. Start the generator on 30 November if the tests pass, or on 7 December if fixes need another week.
- Generate asymmetric maps and use cost functions to assess fairness from the first version.

### Open Issues / Next Steps

- REQ-F-007 failed. When Agent 1 moves left from (4, 3), Agent 2 already sees that cell as empty. Build both views and collect both actions before applying either move.
- Test conflicting moves (REQ-F-008), sight boundaries, the protection radius and flag handling with two DLL agents. The representation of carried flags in the DLL snapshot is still open.

---

## Week 46 (09.11. – 13.11.2026)

### Activities

- Fixed the Windows build on 11 November by correcting errors in previously integrated LLM-generated code.
- Added GoogleTest-based engine tests with scripted agents and a dedicated test script.
- Passed the first three test cases for REQ-F-017–019: blocked movement with failure feedback, successful movement with success feedback, and deliberate waiting correctly replacing a previous failure.
- Implemented the missing one-cell protection radius around agents to prevent movement into directly adjacent cells, including diagonals.

### Decisions

- Link automated tests to requirement IDs and use scripted agents for reproducible scenarios.
- Keep the protection-radius fix pending verification until dedicated tests pass.

### Resolved Issues

- Resolved the failed Windows build carried over from Week 45.
- Established initial automated verification of movement handling and action feedback in the following round.

### Open Issues / Next Steps

- Test the protection radius, including diagonal adjacency, boundary distances, and movement by both agents.
- Complete verification of both renderer views and DLL integration under Windows, including flag pickup and placement with two DLL agents.
- Agree on how to distinguish carried flags from flags on the ground in the DLL snapshot.
- Extend automated test coverage beyond the first three movement and feedback scenarios.

---

## Week 45 (02.11. – 06.11.2026)

### Activities

- Reworked the map and 5×5 agent observation to use packed 5-bit cell codes.
- Updated flag handling, both renderer views, and the DLL snapshot conversion.

### Decisions

- Use 22 explicit cell states and reserve the remaining ten codes.
- Store flag ownership by team internally and translate it to own/enemy when building the DLL snapshot.

### Open Issues / Next Steps

- Resolve the failed Windows build, then verify both renderer views and DLL integration.
- Agree on how to distinguish carried flags from flags on the ground in the DLL snapshot.

---

## Week 44 (26.10. – 30.10.2026)

### Activities
- Updated the Gantt chart again to reflect the mathematical modeling and two-stage map generation milestones.
- Started with Literature Research for Fair Maze Generation. Paper planned of taking into account are listed below.

### Decisions
- Due to the research findings I decided to go with a two-step maze generator, as **Rupp, F., & Eckert, K. (2025)** stated, that this is the best way so the Optimization of the map will converge

### Open Issues / Next Steps
- Implement the graph-theoretic and entropy metrics ($S^{(r=2)}$, $\Omega_{ij}$, $H_{\text{deg}}$, $D_4$-asymmetry, and $|V_{\text{detect}}|$) in code.
- Implement the Stage 1 braided maze generator and Stage 2 Simulated Annealing optimization loop.
- Benchmark convergence times of the cost function $\mathcal{J}(G)$ across different grid sizes.
- Finalize the representation of flags, bases, and agent states and test the execution cycle with a reference agent.

### Literature & References

(I am far from finished reading and understanding)

#### 1. Search Information & Path Entropy
- **Rosvall, M., Trusina, A., Minnhagen, P., & Sneppen, K. (2005).** *Networks and cities: An information perspective.* Physical Review Letters, 94(2), 028701.  
  DOI: [10.1103/PhysRevLett.94.028701](https://doi.org/10.1103/PhysRevLett.94.028701)
- **Sneppen, K., Trusina, A., & Rosvall, M. (2005).** *Hide-and-seek on complex networks.* Europhysics Letters (EPL), 69(5), 853–859.  
  DOI: [10.1209/epl/i2004-10422-0](https://doi.org/10.1209/epl/i2004-10422-0)

#### 2. Effective Resistance Distance, Graph Laplacian & Random Walks
- **Chandra, A. K., Raghavan, P., Ruzzo, W. L., Smolensky, R., & Tiwari, P. (1989).** *The electrical resistance of a graph captures its commute and cover times.* Proceedings of the 21st Annual ACM Symposium on Theory of Computing (STOC), 574–586.  
  DOI: [10.1145/73007.73062](https://doi.org/10.1145/73007.73062)


#### 3. Graph Spanners & Local Stretch Factor (Sensor vs. Walking Metric)
- **Narasimhan, G., & Smid, M. (2007).** *Geometric Spanner Networks.* Cambridge University Press.  
  DOI: [10.1017/CBO9780511546884](https://doi.org/10.1017/CBO9780511546884)

#### 4. Occupancy Grid Shannon Entropy
- **Gabriely, Y., & Rimon, E. (2003).** *Competitive on-line coverage of grid environments by a mobile robot.* Computational Geometry, 24(3), 197–224.
  DOI: [10.1016/S0925-7721(02)00110-4](https://doi.org/10.1016/S0925-7721(02)00110-4)

#### 5. Structural Graph Entropy & Symmetry Orbits
- **Dehmer, M., & Mowshowitz, A. (2011).** *A history of graph entropy measures.* Information Sciences, 181(1), 57–78.  
  DOI: [10.1016/j.ins.2010.08.041](https://doi.org/10.1016/j.ins.2010.08.041)

#### 6. Two-Stage SBPCG & Asymmetric Map Balancing
- **Togelius, J., Yannakakis, G. N., Stanley, K. O., & Browne, C. (2011).** *Search-based procedural content generation: A taxonomy and survey.* IEEE Transactions on Computational Intelligence and AI in Games, 3(3), 172–186.  
  DOI: [10.1109/TCIAIG.2011.2148116](https://doi.org/10.1109/TCIAIG.2011.2148116)
- **Ashlock, D., Lee, C., & McGuinness, C. (2011).** *Search-based procedural generation of maze-like levels.* IEEE Transactions on Computational Intelligence and AI in Games, 3(3), 260–273.  
  DOI: [10.1109/TCIAIG.2011.2138707](https://doi.org/10.1109/TCIAIG.2011.2138707)

- **Rupp, F., & Eckert, K. (2025).** *Level the Level: Balancing game levels for asymmetric player archetypes with reinforcement learning.* Proceedings of the 20th International Conference on the Foundations of Digital Games (FDG).  
  DOI: [10.1145/3723498.3723747](https://doi.org/10.1145/3723498.3723747)

---

## Week 43 (19.10. – 23.10.2026)

### Activities
- Updated the project development plan and Gantt chart.
- Reworked the linear development phases into iterative, risk-driven cycles.
- Prepared the project status presentation.

### Decisions
- Use a spiral approach while retaining the existing milestones.

### Open Issues / Next Steps
- Complete the representation of flags, bases, and agent states.
- Test the execution cycle with a reference agent.
- Develop a map generator with fairness constraints.
- Improve the graphical user interface.

---

## Week 42 (12.10. – 16.10.2026)

### Activities
- Reviewed the existing framework architecture and agent interfaces.
- Prepared the project development plan and documentation.
- Planned integration testing using a simple reference agent.
- Reviewed the requirements for host-agent communication.
- Integration of given Agent Interface

### Decisions
- Adjusting current version to use the provided Agent Interface.

### Open Issues / Next Steps
- Verify game-state synchronization.
- Test the complete execution cycle with a reference agent.
- Test possibilities to transfer more fields between Host and Agent in the same amount of Bits

---

## Week 41 (05.10. – 09.10.2026)

### Activities
- Continued development of the observation system.
- Reviewed movement handling and agent interaction.
- Investigated the separation between game logic and rendering.

### Decisions
- Agents receive information only through the defined observation interface.
- Game logic and graphical rendering remain independent.

### Open Issues / Next Steps
- Validate the observation window near map boundaries.
- Complete the agent-specific visualization.
- Prepare interface tests.

---

## Week 40 (28.09. – 02.10.2026)

### Activities
- Implemented a compact map representation using four bits per cell.
- Implemented bitwise encoding and decoding of map cells.
- Introduced a 5x5 observation area for agents.
- Integrated graphical visualization using SFML.
- Fixed compilation and linker errors.

### Decisions
- Store two map cells per byte using `uint8_t`.
- Use a fixed observation radius of two cells.

### Problems
- Incorrect number of visible cells in the initial observation view.
- Multiple-definition linker error in movement helper functions.

### Next Steps
- Validate observation extraction.
- Continue agent interface integration.

---

## Week 39 (21.09. – 25.09.2026)

### Activities
- Established the modular C++ project structure.
- Implemented initial DLL plugin loading.
- Introduced PluginManager and GameEngine components.
- Created a build script using MSYS2.
- Resolved compilation and initialization errors.

### Decisions
- Separate game engine, plugin system, and renderer.
- Use DLL-based plugins for agent integration.

### Problems
- Incorrect header include paths.
- GameEngine constructor failed due to missing Map initialization.

### Next Steps
- Integrate map and agent interfaces.
- Implement observation handling.

---

## Week 38 (14.09. – 18.09.2026)

### Activities
- Analyzed functional and non-functional requirements.
- Developed the initial software architecture.
- Investigated communication between framework and agents.
- Defined preliminary module responsibilities.

### Decisions
- Implement the framework in C++.
- Keep agent implementations independent of the host.
- Separate game logic from visualization.

### Next Steps
- Establish the project structure.
- Implement dynamic plugin loading.


## Development Roadmap

The project estimate is 300 hours.

| When | Work | Review outcome or target |
|---|---|---|
| September – 23 October | Requirements, architecture and project planning | Project plan and agent interface prepared for the October review |
| October – 19 November | Framework prototype, DLL integration and first engine tests | Two DLL agents can leave and rejoin. Seven of eight recorded test cases pass. Round ordering is open. |
| 23–27 November, with 30 November–4 December if needed | Complete the core engine tests and rerun the affected cases | Both agents decide from the same round state. Conflicting actions, sight limits, the protection radius and DLL flag interactions have recorded results. |
| 7–18 December in the two-week plan | Generate asymmetric candidates, enforce connectivity and score fairness from the first version | Reproducible maps and a fairness score before and after optimisation for each seed |
| 4–29 January | Integrate generated maps, run benchmarks and regressions, complete the evaluation and developer guide | Evaluated generator by **29 January 2027** with recorded seeds, costs and runtimes |
| 1 February | Package the framework and hand it over | **1 February 2027** release target |

## Software Engineering

```mermaid
gantt
    title Software Engineering
    dateFormat YYYY-MM-DD
    axisFormat %d %b
    tickInterval 2week
    weekday monday
    todayMarker off

    section Framework
    Requirements and architecture        :done, se1, 2026-09-16, 30d
    Engine and agent API                 :done, se2, after se1, 27d

    section Tests
    Engine and DLL tests                 :active, se3, after se2, 18d
    Retests if needed                    :se4, after se3, 7d

    section Integration
    Map input and seed handling          :se5, after se4, 14d
    Year-end reserve                     :se6, after se5, 14d
    Map integration and replay           :se7, after se6, 14d

    section Release
    Regression tests and CI              :se8, after se7, 7d
    Developer guide and handover         :se9, after se8, 7d
    Framework release                    :milestone, se9m, after se9, 0d
```

## Algorithms

```mermaid
gantt
    title Algorithms
    dateFormat YYYY-MM-DD
    axisFormat %d %b
    tickInterval 2week
    weekday monday
    todayMarker off

    section Preparation
    Literature and initial fairness criteria :done, a1, 2026-10-01, 32d

    section Dependency
    Framework work and tests             :a2, after a1, 35d

    section Generator
    Asymmetric maps and fairness costs   :a3, after a2, 7d
    Optimise and check connectivity      :a4, after a3, 7d
    Year-end reserve                     :a5, after a4, 14d

    section Evaluation
    Runs with fixed seeds                :a6, after a5, 7d
    Benchmark costs and runtime          :a7, after a6, 14d
    Evaluate results                     :a8, after a7, 4d
    Evaluation complete                  :milestone, a8m, after a8, 0d
```

Structural fairness does not imply identical win rates.
Advanced agent development is reserved for future student cohorts.

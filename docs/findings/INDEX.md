# Findings index

Generated from the headers of `FINDINGS.md` as it stood at commit `5706b0c` (tag it with `pre-summary`). One line per section header: the chunk file under `docs/findings/` and the line inside it. Use `grep -n 'NNN' docs/findings/INDEX.md`, then read only that part of the chunk.

| header | file | line |
|---|---|---|
| 1. V1 worked, but "solved" needs care | 01_sections_001-017.md | 10 |
| 2. Parallelism and a real memory bug | 01_sections_001-017.md | 20 |
| 3. Sorting overfits badly on a naive instance set | 01_sections_001-017.md | 33 |
| 4. Generalization horizon > single SUCCESS/FAIL | 01_sections_001-017.md | 49 |
| 5. The core discovery: grammar prior >> population diversity | 01_sections_001-017.md | 69 |
| 6. Forensic structural analysis: why the bias works | 01_sections_001-017.md | 108 |
| 7. A single feature isn't independently causal -- the skeleton is | 01_sections_001-017.md | 129 |
| 8. Sorting: promising, but budget-mismatched so far | 01_sections_001-017.md | 161 |
| 9. Native Le/Ge/Ne close the mod/gcd "wall" -- at least once, honestly | 01_sections_001-017.md | 178 |
| Current defaults (as of this entry) | 01_sections_001-017.md | 265 |
| 10. Four new curriculum problems: count, average, reverse, power | 01_sections_001-017.md | 276 |
| 11. Consolidated 8 skeletons down to 6 | 01_sections_001-017.md | 421 |
| 12. Cross-skeleton study: does any problem converge on someone else's skeleton? | 01_sections_001-017.md | 466 |
| 13. Chasing better asymptotic complexity: gcd O(log n), is_prime O(sqrt n) -- both hit the same wall | 01_sections_001-017.md | 523 |
| 14. Sorting reaches O(n log n) -- heapsort, gated behind maxLoops=4 | 01_sections_001-017.md | 617 |
| 15. 3SUM: free search fails cold, a dedicated 3-index skeleton fixes it outright | 01_sections_001-017.md | 696 |
| 16. Where this sits relative to the academic/industrial state of the art | 01_sections_001-017.md | 772 |
| 17. Breaking the language ceiling for real: native Mul/Div/Mod/bitwise, plus two new problem families | 01_sections_001-017.md | 837 |
| 18. TSP, and the "middle ground" question: can capability grow without a human writing a new skeleton? | 02_sections_018-028.md | 1 |
| 19. DTW / Frechet-distance-shaped problem: a SETH-conjectured-optimal O(n^2), not just "best known" | 02_sections_018-028.md | 128 |
| 20. contains_ordered at a large budget + high diversity: still no binary search, matched A/B | 02_sections_018-028.md | 181 |
| 21. contains_ordered with ALL quota strategies + crossover + speed bonus: still no binary search | 02_sections_018-028.md | 229 |
| 22. Binary-search "ladder": does the tipping point arrive gradually, or all at once? | 02_sections_018-028.md | 303 |
| 23. Section 22's open question, answered: the skeleton never gets a chance to compete, regardless of speedBonusWeight | 02_sections_018-028.md | 391 |
| 24. Cataloguing the skeleton library: which primitives actually recur, and which are irreducible | 02_sections_018-028.md | 446 |
| Open threads, roughly in the order they were flagged as next steps | 02_sections_018-028.md | 538 |
| 25. Held-out discovery benchmark: three problems outside the skeleton library, and the baseline that freezes the starting line | 02_sections_018-028.md | 563 |
| 26. Divergence engine (Moção 1, Etapa 2): collects alternatives, still zero generalizers | 02_sections_018-028.md | 638 |
| 27. Composite primitives with binding (Moção 2, Etapa 3): the operator composes the shape, but the search never converges to the clean version | 02_sections_018-028.md | 687 |
| 28. Diversity battery: does the combination of both new mechanisms increase archived diversity across the ORIGINAL 21, and does it regress anything? | 02_sections_018-028.md | 798 |
| 29. Long-budget sorting run: real structural transition, inflated diversity counts, and a growth-corruption stall | 03_sections_029-038.md | 1 |
| 30. Why `genBinarySearchSkeletonBlock` never gets picked up unforced: two real generator bugs found and fixed, one probability wall left standing | 03_sections_029-038.md | 92 |
| 31. Substring isolation test: the gap is compositional (search), not expressive (VM), same two-phase protocol as TSP/DTW | 03_sections_029-038.md | 183 |
| 32. Scoped conjunction: adding the missing piece as a family capability, not a substring scaffold -- positive on two different problems | 03_sections_029-038.md | 272 |
| 33. Generation-time pruning of text-level trivia (phases 0+1): real junk, removing it is neutral | 03_sections_029-038.md | 391 |
| 34. Phase-3 go/no-go check: the bloat in a stalled sorting run is mostly live code, not dead weight -- phase 3 dropped | 03_sections_029-038.md | 481 |
| 35. Behavioral redundancy of generation: 70-98% of scored candidates behave exactly like something already seen | 03_sections_029-038.md | 551 |
| 36. Role-typed variables (idea C): new-behavior rate up 1.4-2.5x in the free grammar, crashes down; first gate passed, outcome not yet tested | 03_sections_029-038.md | 645 |
| 37. Vacuous SUCCESS at max_level, a metric correction, and the role-typed outcome A/B: no genuine gain | 03_sections_029-038.md | 722 |
| 38. Combinator algebra (idea B): 9 problems solved in isolation from a product of catalogued axes, one algorithm no skeleton contains -- and a second verification weakness | 03_sections_029-038.md | 844 |
| 39. Post-freeze test of the combinator algebra: 3 of 3 predicted-reachable new problems solved, 0 of 3 predicted-unreachable, and an exhaustive check in --benchmark | 04_sections_039-050.md | 1 |
| 40. Combinator v2: one new axis value (adjacent pairs) -- frozen, predictions registered BEFORE writing its test problems | 04_sections_039-050.md | 104 |
| 41. Idea A: filling the TSP pruning guard by exhaustive enumeration -- predictions registered before running | 04_sections_039-050.md | 132 |
| 40 (results). Combinator v2: every registered prediction held; plus search reaches beyond the v1 product occasionally | 04_sections_039-050.md | 209 |
| 42. Adjacent-pair axis promoted into the default combinator family (branch `combinator-adjacent-default`) -- test prepared, not yet run | 04_sections_039-050.md | 253 |
| 42 (results). Combinator on top of the skeleton library: every prediction held, no regression, two original problems improve | 04_sections_039-050.md | 285 |
| 43. TSP guard selection with per-evaluation soundness labels (branch `tsp-guard-soundness`) -- test prepared, not yet run | 04_sections_039-050.md | 316 |
| 43 (results). Soundness labels do NOT fix selection -- prediction 1 failed, for the reason caveat 3 anticipated | 04_sections_039-050.md | 355 |
| 44. Metamorphic weight scaling for TSP guard selection -- predictions registered before running | 04_sections_039-050.md | 389 |
| 45. Sorting diversity is skeleton diversity: with the three sort skeletons off, no general sort is found | 04_sections_039-050.md | 512 |
| 46. Sorting without sort skeletons, combinator on: 8/8 seeds solve, and bubble and gnome sort appear by composition | 04_sections_039-050.md | 582 |
| 47. Combinator as the default, against the TRUE current default -- predictions registered before running | 04_sections_039-050.md | 667 |
| 47 (results). Combinator vs the true default: no regression, 8 problems 0-4/15 -> 15/15, one registered bound missed | 04_sections_039-050.md | 701 |
| 48. Combinator on by default | 04_sections_039-050.md | 742 |
| 49. three_sum with high diversity and many seeds: only the skeleton, nothing without it | 04_sections_039-050.md | 767 |
| 50. Do solutions found on one problem become stepping stones for others? -- library frozen, 11 new problems, predictions registered before running | 04_sections_039-050.md | 806 |
| 50 (results, arms D and N). The falsifier fires: almost nothing solves even with a sort block, though composition after a block does happen | 04_sections_039-050.md | 869 |
| 51. Option (b): enumerating the small tail after a block -- predictions registered before running | 05_sections_051-063.md | 1 |
| 51 (results). Tail enumeration turns section 50's near misses into solutions: 0/15 -> 13/15, every prediction held | 05_sections_051-063.md | 39 |
| 52. Option (a): step axes in the combinator -- frozen, post-freeze problems written, predictions registered before running | 05_sections_051-063.md | 72 |
| 52 (results). Step axes: post-freeze problems 15/15, design targets reached by composing two blocks, no dilution | 05_sections_051-063.md | 113 |
| 53. Should `--tail-enum` and/or `--combinator-step` become defaults? -- predictions registered before running | 05_sections_051-063.md | 161 |
| 53 (results). `--combinator-step` becomes the default; `--tail-enum` does not (yet) | 05_sections_051-063.md | 190 |
| 54. `--tail-enum` on top of the new default -- predictions registered before running | 05_sections_051-063.md | 237 |
| 54 (results). `--tail-enum 10` becomes the default: median 0 -> 23/30, second_smallest 2 -> 15/30, no regression | 05_sections_051-063.md | 256 |
| 55. Stateful combinator pieces (Kadane, rain water, LIS) -- frozen, post-freeze problems written, predictions registered before running | 05_sections_051-063.md | 284 |
| 55 (results). Stateful pieces: every post-freeze problem and every design target solved, no dilution | 05_sections_051-063.md | 333 |
| 56. Stateful pieces as default + which hand-written skeletons are indispensable -- predictions registered before running | 05_sections_051-063.md | 371 |
| 56 (results). Isolation: 8 problems need their skeletons, 4 skeletons are removable; stateful default narrowly fails its rule | 05_sections_051-063.md | 415 |
| 57. Two skeletons removed: `counting` and `divideconquer` | 05_sections_051-063.md | 476 |
| 58. `--combinator-state` retest on its two near misses -- predictions registered before running | 05_sections_051-063.md | 502 |
| 58 (results). Not noise: `--combinator-state` halves graph_reachability, stays opt-in | 05_sections_051-063.md | 518 |
| 59. Adaptive family weights against dilution -- design and predictions registered before implementing | 05_sections_051-063.md | 544 |
| 59 (results, phase A). The bandit credits the right skeleton but does not fix the crowding; the 1/8 share does | 05_sections_051-063.md | 617 |
| 59 (results, phase B). ST8 solves every stateful target but misses no-regression again on graph_reachability | 05_sections_051-063.md | 660 |
| 60. A protected beam quota for skeleton lineages -- predictions registered before implementing | 05_sections_051-063.md | 705 |
| 60 (results). Quota refuted, and the regression it targeted is a step-limit artifact | 05_sections_051-063.md | 752 |
| 61. `--combinator-state` as the default, with the step limit corrected -- predictions registered before running | 05_sections_051-063.md | 803 |
| 61 (results). Success predictions hold; the 2x cost rule fails on sub-second problems, so the default does not change | 05_sections_051-063.md | 825 |
| 62. `--combinator-state` becomes the default by explicit decision, after section 61's data | 05_sections_051-063.md | 861 |
| 63. Section 22's binary-search ladder, stage 3, with the hole filled by enumeration -- predictions registered before implementing | 05_sections_051-063.md | 886 |
| 63 (results). Enumeration reaches binary search from stage 3; selection holds only by a tie-break, and the instance generator has a blind spot | 06_sections_063-073.md | 1 |
| 64. Stage 2: the found-check is a hole too -- predictions registered before running | 06_sections_063-073.md | 83 |
| 64 (results). Stage 2 reached: enumeration rebuilds the found-check and the decision together | 06_sections_063-073.md | 128 |
| 65. How much of each indispensable skeleton can enumeration rebuild? Single-hole ablation -- predictions registered before implementing | 06_sections_063-073.md | 166 |
| 65 (results). 100 of 112 skeleton sites are rebuilt by enumeration; what resists is compound array indexing, three-term sums, and selection on graph_reachability | 06_sections_063-073.md | 229 |
| 66. Shape-only skeletons + enumerative repair inside the search -- predictions registered before implementing | 06_sections_063-073.md | 301 |
| 66 (results). Shape alone does not compose: single-site repair from a scrambled skeleton reaches nothing; battery not run | 06_sections_063-073.md | 354 |
| 67. Joint enumeration of site pairs -- probe, prediction registered before running | 06_sections_063-073.md | 402 |
| 67 (results). Pairs move some climbs off zero but none reach a solution: 0/20 and 0/20 | 06_sections_063-073.md | 430 |
| 68. Filling all of a skeleton's holes at once with an SMT solver (sketching / CEGIS) -- pilot, predictions registered before implementing | 06_sections_063-073.md | 452 |
| 68 (results). The SMT encoding does not scale even to gcd's 7-hole sketch: 16/16 timeouts; pilot stopped for memory | 06_sections_063-073.md | 506 |
| 69. Closing the "shape vs fills" thread (sections 59-68), and the code clean-up | 06_sections_063-073.md | 556 |
| 70. Phase-1 reachability for the five never-solved problems -- prediction registered before running | 06_sections_063-073.md | 616 |
| 70 (results). All five are expressivity gaps: no sample of the default family solves any of them | 06_sections_063-073.md | 643 |
| 71. Nested aggregates and an absolute step -- design registered before implementing | 06_sections_063-073.md | 698 |
| 72. `--combinator-nested` becomes the default by explicit decision, after section 71's data | 06_sections_063-073.md | 845 |
| 73. Canonical outer tests for the nested aggregate -- predictions registered before implementing | 06_sections_063-073.md | 873 |
| 73 (results). count_unique 8 -> 10, but has_majority 8 -> 6: the no-regression rule fails by one | 07_sections_073-087.md | 1 |
| 74. Canonical tests: 30-seed retest of has_majority and count_unique -- predictions registered before running | 07_sections_073-087.md | 28 |
| 74 (results). Not noise: canonical tests cost has_majority 29 -> 22 of 30; they stay opt-in | 07_sections_073-087.md | 42 |
| 75. A frequency-table piece -- design registered before implementing | 07_sections_073-087.md | 72 |
| 76. Frequency piece: 30-seed retest of second_smallest -- prediction registered before running | 07_sections_073-087.md | 168 |
| 76 (results). Noise, as before: second_smallest 24 = 24 of 30; `--combinator-frequency` becomes the default | 07_sections_073-087.md | 180 |
| 77. A pointer-following piece -- design registered before implementing | 07_sections_073-087.md | 194 |
| 78. Follow piece: 30-seed retest of max_gap_sorted -- prediction registered before running | 07_sections_073-087.md | 299 |
| 78 (results). Not noise this time: max_gap_sorted 28 -> 23 of 30; `--combinator-follow` stays opt-in | 07_sections_073-087.md | 311 |
| 79. Gating the follow piece on pointer-like inputs -- predictions registered before running | 07_sections_073-087.md | 333 |
| 79 (results). The gate keeps every gain and removes the cost; `--follow-pointer-inputs` becomes the default | 07_sections_073-087.md | 372 |
| 80. Orthogonal modifiers: difference direction and absolute value as axes -- design registered before implementing | 07_sections_073-087.md | 406 |
| 81. `--combinator-orthogonal` becomes the default by explicit decision, after section 80's data | 07_sections_073-087.md | 505 |
| 82. Arg-best: returning *where* the best is, not its value -- design registered before implementing | 07_sections_073-087.md | 530 |
| 83. Arg-best: 30-seed retest of min_gap -- prediction registered before running | 07_sections_073-087.md | 628 |
| 83 (results). min_gap 22 -> 18 of 30: the bound is missed by one; arg-best stays opt-in | 07_sections_073-087.md | 640 |
| 84. Arg-best: 30-seed check of max_gap_sorted (diagnostic for section 83) -- prediction registered before running | 07_sections_073-087.md | 657 |
| 84 (results). max_gap_sorted 23 -> 24 of 30: no dilution of the shared recipe | 07_sections_073-087.md | 673 |
| 85. `--combinator-argbest` becomes the default by explicit decision, after sections 82-84 | 07_sections_073-087.md | 685 |
| 86. First-occurrence filter: counting values, not elements -- design registered before implementing | 07_sections_073-087.md | 705 |
| 87. Distinct counting, v2 -- design registered before implementing | 07_sections_073-087.md | 818 |
| 88. `--combinator-distinct` becomes the default by explicit decision, after section 87's investigation | 08_sections_088-100.md | 1 |
| 89. Correction to section 87's investigation, and a regression guard -- design registered before implementing | 08_sections_088-100.md | 28 |
| 89 (results). The guard removes every n = 1 rejection: min_gap 18 -> 30 of 30, no regression, no extra wall time; default | 08_sections_088-100.md | 71 |
| 90. Follow-piece extensions: trailing node and loop length -- design registered before implementing | 08_sections_088-100.md | 107 |
| 91. Cumulative time audit of the nine pieces promoted since section 61 -- design and expectations registered before running | 08_sections_088-100.md | 200 |
| 92. Long sorting run (5 h) after sections 45-91: heap sort in a minute, still two algorithm families, stall at N=37 | 08_sections_088-100.md | 287 |
| 93. Eight short sorting seeds beat one long run on algorithmic diversity | 08_sections_088-100.md | 334 |
| 94. `--restart-on-stall K` and `--wall-seconds S` (opt-in) -- implementation | 08_sections_088-100.md | 378 |
| 95. A/B: `--restart-on-stall` vs fixed short seeds -- design and predictions registered before running | 08_sections_088-100.md | 415 |
| 95 (results). Restarts reach heap sort in every run but add no family; stays opt-in | 08_sections_088-100.md | 444 |
| 96. Restart A/B on `max_subarray_sum` -- design and predictions registered before running | 08_sections_088-100.md | 480 |
| 96 (results). max_subarray_sum: only Kadane, in both arms; restarts multiply variants, not families | 08_sections_088-100.md | 518 |
| 97. `--confirm-reseed L` (opt-in): fresh-seed confirmation catches one of section 96's two control false positives | 08_sections_088-100.md | 562 |
| 98. Cost-profile novelty -- design registered before implementing | 08_sections_088-100.md | 602 |
| 97 (decision). `--confirm-reseed 12` is the default | 08_sections_088-100.md | 656 |
| 98 (implementation). `--profile-novelty W`, and the search pads to game it | 08_sections_088-100.md | 661 |
| 98 (results). Novelty compresses the archive 100x and finds heap sort in 8/8 seeds, but discovers no new family | 08_sections_088-100.md | 700 |
| 99. Skeleton re-isolation under the current default -- predictions registered before running | 08_sections_088-100.md | 759 |
| 99 (amended decision rule). Registered 2026-10-11 while the battery ran, before reading any result | 08_sections_088-100.md | 796 |
| 99 (results). No skeleton is removable: six drop to 0 without their skeleton, selectionsort fails by one seed | 08_sections_088-100.md | 827 |
| 100. Generic scalar-loop piece (`--scalar-loop`) -- design and predictions registered before implementing | 08_sections_088-100.md | 864 |
| 100 (implementation). `--scalar-loop`, and factorial's reference overflows past n = 12 | 09_sections_100-111.md | 1 |
| 100 (benchmark fix). factorial and power: exact 64-bit reference, overflow is out of domain | 09_sections_100-111.md | 34 |
| 100 (results). The scalar-loop piece replaces four of the five scalar skeletons at 10 seeds | 09_sections_100-111.md | 65 |
| 100 (confirmation). Four skeletons pass steps 3 and 5; joint battery launched | 09_sections_100-111.md | 107 |
| 100 (decision). Joint battery passes: `--scalar-loop` is default, four skeletons deleted | 09_sections_100-111.md | 139 |
| 101. Scalar-loop index range: can the piece replace `average`? -- design and predictions registered before implementing | 09_sections_100-111.md | 172 |
| 101 (results, part 1). Probe and 30-seed average A/B both pass | 09_sections_100-111.md | 211 |
| 101 (results, part 2). Joint battery passes; index range default, `average` deleted | 09_sections_100-111.md | 235 |
| 102. Nested placement piece (`--nested-place`): can the combinator replace `selectionsort`? -- design and predictions registered before implementing | 09_sections_100-111.md | 250 |
| 102 (results). Nested placement fails: min_gap 29 -> 21, selection family 30 -> 1; `selectionsort` kept | 09_sections_100-111.md | 287 |
| 102b. Placement as its own pair relation (`--nested-place-option`) -- design and predictions registered before implementing | 09_sections_100-111.md | 315 |
| 102b (results). Placement as its own relation still fails on min_gap (30 -> 21); `selectionsort` closed as indispensable | 09_sections_100-111.md | 342 |
| 103. Triple aggregate piece (`--combinator-triple`): can the combinator replace `threesum`? -- design and predictions registered before implementing | 09_sections_100-111.md | 370 |
| 103 (results, part 1). Probe and three_sum A/B pass | 09_sections_100-111.md | 399 |
| 103 (results, part 2). Joint battery passes; triple piece default, `threesum` deleted | 09_sections_100-111.md | 417 |
| 104. Matrix relaxation piece (`--combinator-relax`): can the combinator replace `graphreachability`? -- design and predictions registered before implementing | 09_sections_100-111.md | 429 |
| 104 (results, part 1). Probe and graph_reachability A/B pass | 09_sections_100-111.md | 465 |
| 104 (results, part 2). Joint battery passes; relax piece default, `graphreachability` deleted | 09_sections_100-111.md | 485 |
| 105. Does the relax piece also replace `shortestpath`? -- predictions registered before running | 09_sections_100-111.md | 505 |
| 105 (results). The `shortestpath` skeleton never solved its problem; deleted | 09_sections_100-111.md | 522 |
| 106. Winner diversity across the section 101/103/104 joint batteries (post-hoc analysis, no new runs) | 09_sections_100-111.md | 548 |
| 107. Isolation screening of the never-tested skeletons (dtw, tspbruteforce, tspbranchandbound) -- registered before running | 09_sections_100-111.md | 580 |
| 107 (results). dtw needs its skeleton; tsp is undecidable at this budget | 09_sections_100-111.md | 599 |
| 108. Isolation screening of binarysearch and heapsort; mergesort is inert in the default -- registered before running | 09_sections_100-111.md | 622 |
| 108 (results). binarysearch and heapsort contribute nothing visible in the default | 09_sections_100-111.md | 647 |
| 109. Grid DP piece (`--combinator-grid`): can the combinator replace `dtw`? -- design and predictions registered before implementing | 09_sections_100-111.md | 675 |
| 109 (results). Grid piece: dtw 30/30 without its skeleton; default, `dtw` deleted | 09_sections_100-111.md | 706 |
| 107b. tsp re-screen with a sufficient step limit -- registered before running | 09_sections_100-111.md | 727 |
| 107b (results). The search solves tsp in seconds; verification rejects every exact solver at n = 15 | 09_sections_100-111.md | 748 |
| 107c. tsp re-screen with verification capped at V <= 10 -- registered before running | 09_sections_100-111.md | 779 |
| 107c (results). Branch-and-bound alone matches base; brute force times out at V = 10 | 09_sections_100-111.md | 793 |
| 107d. tsp re-screen with verification capped at V <= 9 -- registered before running | 09_sections_100-111.md | 811 |
| 107d (results). At V <= 9 both tsp skeletons are independent routes | 09_sections_100-111.md | 822 |
| 110. Reference battery of the current main -- registered before running | 09_sections_100-111.md | 831 |
| 110 (results). Current main: 667/730, identical total to section 104 | 09_sections_100-111.md | 845 |
| 111. Per-term transform piece (`--combinator-transform`) -- registered before implementing | 09_sections_100-111.md | 861 |
| 111 (screen results). Every target 10/10, both rulers held | 09_sections_100-111.md | 893 |
| 111 (joint battery). Promoted: 687 vs 667, no other problem moved | 10_sections_111-121.md | 1 |
| 112. Distinct aggregate and parity filter (`--distinct-aggregate`) -- registered before implementing | 10_sections_111-121.md | 16 |
| 112 (screen results). Every target 10/10, both rulers held | 10_sections_111-121.md | 56 |
| 112 (joint battery). 703 vs 687, but two drops of >= 2: not promoted as is | 10_sections_111-121.md | 78 |
| 112b. Non-diluting redesign of `--distinct-aggregate` -- registered before running | 10_sections_111-121.md | 100 |
| 112b (results). Dilution fixed on the 73; max_repeated_value still 3 -> 0 | 10_sections_111-121.md | 121 |
| 112c. Diagnosis of the max_repeated_value loss: a deceptive attractor (logs only, no new runs) | 10_sections_111-121.md | 146 |
| 112d. Max aggregate on DistinctCount -- registered before running | 10_sections_111-121.md | 166 |
| 112d (results). Promoted: 704 vs 687, no drop >= 2, attractor gone | 10_sections_111-121.md | 188 |
| 113. Arg runs and sentinel guards (`--arg-sentinel`) -- registered before implementing | 10_sections_111-121.md | 213 |
| 113 (results). Promoted: 717 vs 704, no drop >= 2; guarded targets stay rare | 10_sections_111-121.md | 259 |
| 114. External held-out set: three problems from a public list -- registered before running | 10_sections_111-121.md | 288 |
| 114 (results). External set: 4 of 30; the calibration expectation failed | 10_sections_111-121.md | 322 |
| 115. Local comparison mutation (`--local-cond-mutation`) -- registered before running | 10_sections_111-121.md | 340 |
| 115 (results). Small, consistent gains; the guard prediction failed | 10_sections_111-121.md | 371 |
| 115b. 30-seed A/B of `--local-cond-mutation 0.3` -- registered before running | 10_sections_111-121.md | 396 |
| 115b (results). Promoted: 44 vs 21 of 150 | 10_sections_111-121.md | 408 |
| 116. Diagnosis of equilibrium_point (user request; it stops being an independent held-out problem) | 10_sections_111-121.md | 429 |
| 117. Closing section 116's two gaps (`--first-index`, `--prefix-split`) -- registered before implementing | 10_sections_111-121.md | 465 |
| 117 (results). Gaps closed in the screen; three regressions in the joint battery | 10_sections_111-121.md | 508 |
| 117b. Attribution A/B of the three drops -- registered before running | 10_sections_111-121.md | 541 |
| 117b (results). PrefixSplit, not FirstIndex, causes the frequent_mode_or_none drop | 10_sections_111-121.md | 553 |
| 118. Attractor ban (`--profile-ban`): diversity A/B -- registered before running | 10_sections_111-121.md | 575 |
| 118 (results). The ban adds at most two classes per seed, never a family; stays opt-in | 10_sections_111-121.md | 612 |
| 118b (results). Sorting without swap re-selects the hand-written merge sort skeleton | 10_sections_111-121.md | 654 |
| 118c (results). Sorting without swap and without the merge skeleton: 0 generalizing programs | 10_sections_111-121.md | 678 |
| 119. Generic divide-and-conquer shell (`--dc-shell`) -- design registered before implementing | 10_sections_111-121.md | 694 |
| 119 (amendment, before the A/B). The smoke run shows the loop wins the size race | 10_sections_111-121.md | 748 |
| 119 (results). The shell never produces a recursive reduction: prediction 1 falsified | 10_sections_111-121.md | 768 |
| 120. Open-specification problems: the checker is a property, not one reference answer -- design registered before running | 10_sections_111-121.md | 802 |
| 120 (amendment, before any valid result). Level 1 is trivial: rerun with `--start-level 2` | 10_sections_111-121.md | 837 |
| 120 (results). any_peak: 10/10 and six behavior classes; no sublinear peak; any_duplicate stalls | 10_sections_111-121.md | 847 |
| 121. One-call interval shell (`--dc-shell-search`) on any_peak -- design registered before running | 10_sections_111-121.md | 892 |
| 121 (results). The one-call shell finds binary-search peak in 9 of 10 seeds; the loop-free arm finds nothing | 11_sections_121-125.md | 1 |
| 121b. Second problem for the one-call shell -- predictions registered before running | 11_sections_121-125.md | 49 |
| 121b (results). contains_ordered 0 hits as predicted; any_valley 9/10 hits | 11_sections_121-125.md | 80 |
| 121c. Key-based interval shell (`--dc-shell-search-key`) -- design and predictions registered before running | 11_sections_121-125.md | 97 |
| 121c (results). Key mode assembles an O(log n) membership search in 5 of 10 seeds (8 by the engine's check) | 11_sections_121-125.md | 132 |
| 122. Step 1 of 3 toward a readable result: adversarial haystacks of every size -- registered before running | 11_sections_121-125.md | 187 |
| 122 (results). Prediction held: the engine now agrees with the outside check | 11_sections_121-125.md | 214 |
| 123. Step 2 of 3: a third search shape, the minimum of a rotated sorted array -- design registered before running | 11_sections_121-125.md | 223 |
| 123 (results). Negative: no hit on rotated_min; the claim stays at two specifications | 11_sections_121-125.md | 261 |
| 124. Step 3 of 3: joint battery with the interval piece on -- design registered before running | 11_sections_121-125.md | 289 |
| 124 (results). The piece costs nothing measurable and changes the selected solution on three problems | 11_sections_121-125.md | 318 |
| 125. Cleanup, group 1: redundant positive flags removed | 11_sections_121-125.md | 374 |
| 125b. Cleanup, group 2: six dead levers removed (and a correction to the proposal) | 11_sections_121-125.md | 388 |
| 125c. Cleanup, groups 3 and 4: four closed experiments removed, the rest kept on evidence | 11_sections_121-125.md | 410 |
| 126. PSB2, the comparable baseline -- design and predictions registered before running | 11_sections_121-125.md | 437 |
| 126r. PSB2 first full run: gcd 30/30 (contaminated), paired_digits 4/30, other five 0/30; fuel_cost gap vs PushGP | 11_sections_121-125.md | 456 |
| 126b. Fuel cost diagnosis: known solution passes, search never composes x/3-2 | 11_sections_121-125.md | 507 |
| 127. Term-expression piece (`--term-expr P`), opt-in; screen 4/8, predictions registered | 11_sections_121-125.md | 520 |
| 128. Other unsolved PSB2 problems: known solutions pass, search stuck on a plateau (diagnosis) | 11_sections_121-125.md | 532 |
| 128b. Prefix-crossing piece (`--prefix-cross P`), opt-in; basement 0/30 -> 30/30 | 11_sections_121-125.md | 550 |
| 129. Term run results (fuel_cost 29/30, paired_digits 2/30) and the joint battery, registered before running | 11_sections_121-125.md | 562 |
| 129r. Joint battery: 755/770 in both arms, no drop of 2+; pieces cost nothing on the suite | 11_sections_121-125.md | 581 |
| 129p. PSB2 with both pieces: gcd 30, fuel_cost 29, basement 30, paired_digits 2, rest 0 (91/210 vs 34/210) | 11_sections_121-125.md | 595 |
| 130. Promote term/prefix to default; new --pair-find and --parity-term pieces (find_pair 4/4, luhn 5/8 in screens) | 11_sections_121-125.md | 614 |
| 130r. Battery with parity/pair pieces: 755/755 but elements_twice 10 -> 8 (rule missed, not promoted); PSB2 119/210 vs 34/210 | 11_sections_121-125.md | 634 |
| 131. --sum-if and --radix pieces; pieces cost 29 -> 24/30 on elements_twice at high P, back to 29/30 at low P; battery and PSB2 registered | 11_sections_121-125.md | 659 |
| 131r. Four low-P pieces: battery 759 vs 755, no drop of 2+; PSB2 178/210 vs 34/210 (coin_sums 2/30, missed by one); promoted to default | 11_sections_121-125.md | 679 |
| 132. PSB2 problems not looked at (cut_vector, fizz_buzz, mastermind): adapter, ON/OFF protocol and predictions registered | 11_sections_121-125.md | 707 |
| 132r. Unseen PSB2: ON = OFF (cut_vector 30/30 both but degenerate: output1 always length 1; fizz_buzz, mastermind 0/30 both); no evidence either way | 11_sections_121-125.md | 737 |
| 133. Second unseen test: twitter, middle_character, solve_boolean, leaders; OFF screen (only middle_character 1/5); protocol and predictions registered | 11_sections_121-125.md | 760 |
| 133r. Unseen test 2: middle_character ON 2/20 vs OFF 0/20 (noise, base-grammar core), others 0/20 both; no evidence of generalization | 11_sections_121-125.md | 785 |
| 134. Third unseen test: ten PSB1-style problems (own generators), ON/OFF, predictions registered | 11_sections_121-125.md | 808 |
| 134r. PSB1-style: ON = OFF = 40/200 (2 problems at 20/20, 8 at 0/20); no information about the pieces | 11_sections_121-125.md | 829 |
| 135. Fourth unseen test: medium version of the ten PSB1-style problems; definition and predictions registered | 11_sections_121-125.md | 853 |
| 135r. Medium PSB1-style: OFF 65/200 vs ON 62/200; only 2 problems mid-range; no gain beyond noise on unseen problems | 11_sections_121-125.md | 877 |
| 136. Why count_odds and sum_of_squares stay at 0/20: CountIf never tests a term of the element; scalar-loop Fold lacks an i*i term; both expressible | 11_sections_121-125.md | 903 |
| 137. --count-term and --square-term (opt-in): reach sum_of_squares 10/10, count_odds 1/10; battery and unseen-set predictions registered | 11_sections_121-125.md | 926 |
| 137r. Battery 760 vs 758 (majority_value 5 -> 3, rule fails); unseen set: count_multiples_of_three 0/20 both arms, others within 2; options stay opt-in | 11_sections_121-125.md | 961 |
| 138. --count-mod (opt-in): narrow arr[i] % c ==/!= 0 CountIf; reach and sibling predictions registered | 11_sections_121-125.md | 995 |
| 138r. --count-mod 0.1: count_odds, multiples_of_three, evens, not_multiple_of_four BASE 0/80 -> MOD 63/80 (control 0/20); battery 758 vs 755, max drop 1; promoted to default | 11_sections_121-125.md | 1018 |
| 139. PSB2 integer subset, 100 seeds with current defaults; predictions registered | 11_sections_121-125.md | 1060 |
| 139r. PSB2 integer subset, 100 seeds: 595/700 (gcd, basement, find_pair, paired_digits 100; fuel_cost 91; luhn 90; coin_sums 14); total prediction failed | 11_sections_121-125.md | 1072 |
| 140. Why fuel_cost and luhn fail (plateau at 50/200, parity-term shape in fuel_cost; long solve-time tail); experiments E1/E2 registered | 11_sections_121-125.md | 1095 |
| 140r. luhn failures mostly budget (8/10 solve at 1800 s); parity-term 0 makes fuel_cost worse (81 vs 91, McNemar p=0.041): both predictions failed | 11_sections_121-125.md | 1114 |
| 141. fuel_cost and luhn at 1800 s (budget sensitivity); predictions registered | 11_sections_121-125.md | 1134 |
| 141r. 1800 s: fuel_cost 94, luhn 98 (fuel_cost prediction failed, other three met); six fuel_cost failures stop before the wall budget (cap) | 11_sections_121-125.md | 1148 |
| 142. Paper phase 2: stop reasons from logs (fuel_cost failures exhausted the size limit, not the cap) and six-pieces-off ablation at 100 seeds registered | 11_sections_121-125.md | 1170 |
| 142r. Six pieces off, 100 seeds: 113/700 vs 595/700 on, all seven predictions met | 11_sections_121-125.md | 1195 |
| 143. Paper phase 2: random-search baseline (no beam feedback) registered | 11_sections_121-125.md | 1215 |
| 143r. Random search with pieces on: 187/210 vs beam 183/210; six of seven random-on predictions failed; selection adds nothing measurable on PSB2 integer subset | 11_sections_121-125.md | 1230 |
| 144. Paper phase 2: fuel_cost failures with a size limit of 300, registered | 11_sections_121-125.md | 1255 |
| 144r. All six fuel_cost failures solve at size limit 300, needing 79-107M executions (above the 60M cap); prediction failed | 11_sections_121-125.md | 1262 |
| 145. Frozen held-out test: square_digits, bowling, camel_case, PSB1 median, registered before implementing | 11_sections_121-125.md | 1269 |
| 145r. Held-out: median 30/30 with and without pieces, random 0/30; the other three 0/30 in every arm; five of five predictions met | 11_sections_121-125.md | 1290 |
| 146. PushGP baseline rerun measured and judged not feasible: 190-277 s per generation for fuel_cost, 16-22 h per non-solving run | 11_sections_121-125.md | 1312 |
| 147. Leave-one-out of the six pieces on the final seeds (30 seeds, 270 runs), registered before running | 11_sections_121-125.md | 1325 |
| 147r. Leave-one-out: term-expr, prefix-cross, pair-find, parity-term, sum-if each indispensable for its problem; radix redundant for paired_digits (30/30); no interaction seen; prediction 5 half failed | 11_sections_121-125.md | 1339 |
| 147s. Clock check: the three Luhn seeds the beam lost at 900 s are solved at 392-447 s when alone with a 3000 s clock; random-control gap on Luhn was the clock | 11_sections_121-125.md | 1347 |
| 147t. Audit after external review: Cut Vector degenerate in the dataset (125,000 of 125,491 inputs of length 1); official PSB1 Median data exist and were not used; McNemar check; layout fixes | 11_sections_121-125.md | 1351 |
| 148. Median on the official PSB1 data files (beam on/off, random), registered before running | 11_sections_121-125.md | 1355 |
| 148r. Median on the official PSB1 files: beam on 30/30, off 29/30, random 0/30; same as on our generator, three of three predictions met | 11_sections_121-125.md | 1363 |
| 149. Learning-curve experiment: 30-problem pool, random draw into 3 batches of 10, protocol and predictions registered before implementing any problem | 11_sections_121-125.md | 1367 |
| 149r. Batch 1 of the learning curve: beam solves 3 of 10 (8, 3, 2 of 30 runs), random 0, pieces off 3; scalar loops 0 of 30; prediction 3 failed, 5 half failed | 11_sections_121-125.md | 1397 |
| 149c. Batch 1: the seven unsolved problems all have known solutions (23-41 nodes); six are missing pieces, balanced_parentheses also has an under-determined training set | 11_sections_121-125.md | 1414 |
| 150. Three generator pieces after batch 1 (digit loop, counter with modulus test, parity-signed sum); batch 2 predictions and encodings registered before implementing it | 11_sections_121-125.md | 1431 |
| 150r. Batch 2 of the learning curve: beam solves 6 of 10 (M1 3 -> 6, a rise by the rule); predictions 1, 4, 5 failed | 11_sections_121-125.md | 1460 |
| 150s. Batch 2: the four unsolved problems (adjacent_differences, lcm, josephus, matrix_transpose) have known solutions in the grammar (test) | 11_sections_121-125.md | 1468 |
| 151. Batch 3 of the learning curve: encodings and seven predictions registered before implementing it; library stays frozen at e118572 | 11_sections_121-125.md | 1472 |
| 151r. Batch 3 of the learning curve: beam solves 3 of 10 (M1 3, 6, 3: not monotone); predictions 1, 2, 3 failed, 5 half failed | 11_sections_121-125.md | 1487 |
| 152. Diagnosis after the learning curve: literals limited to 0..3; --max-const test, predictions registered before the run; corrects the error-share figure | 11_sections_121-125.md | 1495 |
| 152r. --max-const 10 does not solve digital_root (1 of 20; prediction failed); the search plateaus at the score of n % 9 (177 of 200); budget 20000/size does not move it | 11_sections_121-125.md | 1503 |
| 153. Per-case (lexicase) selection: new flag --lexicase-rate, design and four predictions registered before the run | 11_sections_121-125.md | 1511 |
| 153r. Lexicase R=0.25, 20 seeds: predictions 1 and 2 failed (digital_root 0/20); 40 vs 55 of 120 solved runs on six problems (p=0.064); confirmation on new seeds registered | 11_sections_121-125.md | 1518 |
| 153c. Lexicase confirmation (new seeds): +8 solved runs on six reachable problems (35 vs 27 of 180, p=0.33); no new problem reached; opt-in, closed for reach | 11_sections_121-125.md | 1525 |
| 154. Step 3 analysis: 11 of 14 key statements of the unsolved known solutions have support 0 in 90 problems' solved programs; the mined library is not built | 11_sections_121-125.md | 1531 |
| 155. Evaluation of a skeleton with enumerated update expression: fill spaces 9e4-8e9, four of eight problems enumerable if the skeleton is given; skeleton frequency unmeasured; not built | 11_sections_121-125.md | 1538 |
| 156. Skeleton frequency among fresh candidates: scalar-recurrence loop 9-13%, array-update loop 0.014%; the enumerated-update piece reaches at most 2 of 8 problems and needs staged evaluation; not built | 11_sections_121-125.md | 1545 |
| 157. Why sorting yields one or two algorithms: fresh sorters are one nested compare-swap template (0.08% with 8 variables, 0 otherwise); wrapping the adjacent pass in an outer repeat turns 8% of them into bubble sort | 11_sections_121-125.md | 1551 |
| 158. Outer-repeat move (--outer-repeat, opt-in): 24 bubble sorters in 600 000 fresh candidates (from 0), but 1 of 8 searches keeps one (predicted >= 4): the exchange template wins the beam at equal score | 11_sections_121-125.md | 1573 |
| 159. Nested adjacent pass (--adjacent-nested, opt-in): 21 insertion sorters in 600 000 fresh candidates; the search keeps insertion sort in 7 of 8 seeds (predicted <= 2); profile novelty adds nothing | 11_sections_121-125.md | 1593 |
| 160. Lever 3 funnel toward merge and quick sort: sibling split calls 1e-4, partition leaf <= 1.7e-5, merge take step 0; joint rate below 1e-9; no single wrapper can close it | 11_sections_121-125.md | 1606 |
| 161. Partition block (--partition, opt-in): 0 effective recursive sorters in 1.2M fresh candidates and in 8 searches; the calls never run on the sorting path; the shell (3b) is the missing part | 11_sections_121-125.md | 1631 |
| 162. Range-recursion shell (--range-shell, opt-in): 172 recursive sorters in 1.2M fresh candidates (predicted >= 300), 0 of 8 searches keep one; hypothesis: the cheaper exchange template (39 to 43 nodes) closes the levels before the shell's 53+ nodes are tried | 11_sections_121-125.md | 1648 |
| 163. Size-order control (--start-size 50, --range-shell 0.5): 7 of 8 searches keep a real quick sort once the cheap family cannot close the levels first (first reported as 0 of 8; corrected in 163b: triage files the depth-capped quick sort as ABORT_COST); 162 corrected to 2 of 8; seeded beam (163b) 5 of 8, no better than the control | 11_sections_121-125.md | 1656 |
| 164. Recursion cap 1000 (--max-recursion-depth): quick sorts triage as OK, exponent 1.12-1.13, 7 of 8 seeds, 76 programs vs 46 (single runs, suggestive) | 11_sections_121-125.md | 1682 |
| 165. Joint battery of the opt-in sorting moves, two rounds: ALL keeps 2.75 families per seed vs 1.00 for BASE (insertion 16/16, quick 8/16), predictions all hold, rounds agree; promotion candidate pending leave-one-out | 11_sections_121-125.md | 1693 |
| 166. Leave-one-out of the four sorting moves: outer repeat droppable, adjacent-nested and range-shell needed, partition ambiguous in both rounds (consistently positive, kept); without the adjacent pass quick sort is kept in 8 of 8 seeds | 11_sections_121-125.md | 1719 |
| 167. Cross-problem battery of the sorting moves: 757 vs 759 solved, 75 of 77 problems equal, aggregate rule not met, moves stay opt-in | 11_sections_121-125.md | 1749 |
| 170. Selection block and merge shell moves (opt-in); counting sort structurally unreachable | 11_sections_121-125.md | 1782 |
| 171. Calibration battery: five families reached by arm, merge 1 of 4 in the shared arm | 11_sections_121-125.md | 1790 |
| 172. Large families run: five families discovered, merge sort in 15 of 16 merge-arm seeds, quick in 10 of 10 quick-arm seeds | 11_sections_121-125.md | 1804 |
| 173. Transfer of the sorting moves to neighbouring problems: 0 solved | 11_sections_121-125.md | 1822 |
| 174. Fair transfer test with a seeded half: sort block is not the bottleneck | 11_sections_121-125.md | 1848 |
| 175. Adjacent pass alone: 0/50 with generic search, 50/50 with pieces | 11_sections_121-125.md | 1862 |
| 176. Free prefix + combinator block (`--prefix-combinator`): min_gap 1 -> 10 | 11_sections_121-125.md | 1887 |
| 177. Prefix composition without sorting skeletons: min_gap 0 -> 10, max_gap_sorted 1 -> 10 | 11_sections_121-125.md | 1911 |
| 178. Prefix with merge/quick, suite cost (755 vs 759, opt-in), sorter library composes 10/10 (178a/b/c) | 11_sections_121-125.md | 1932 |
| 179. Free recursive prefix with top-level guard: merge 10/10 and quick 7-9/10 compose with the pass, fixes 178a | 11_sections_121-125.md | 1995 |
| 180. Full sorting profile on the suite: 752 vs 759, promotion rule not met, stays opt-in | 11_sections_121-125.md | 2016 |
| 181. One sorting profile through min_gap/max_gap_sorted: 60/60 solved, two families (selection 46, merge 14), quick 0 | 11_sections_121-125.md | 2030 |
| 182. Retuned partition/range-shell: one profile reaches selection, merge and quick (P3: 38/14/9 of 60) | 11_sections_121-125.md | 2046 |
| 183. Suite cost of the retuned sorting profile: 745 vs 759, rule not met, opt-in switch | 11_sections_121-125.md | 2068 |
| 185. README results refreshed (759/770); gcd is O(log n), fitted O(1) is a benchmark-instance artifact | 11_sections_121-125.md | 2087 |
| 186. C superoptimizer prototype phases 0-1: C semantics (wrap), C import/export, round trip 15/15 | 11_sections_121-125.md | 2090 |
| 187. (registered) Phase 2: the C function as oracle (ReferenceProblem); unseeded rediscovery of 15 samples | 11_sections_121-125.md | 2097 |
| 187. (results) 13/45 rediscovered, all compiled-equivalent; scalar bit functions stall at level 1 within the size budget | 11_sections_121-125.md | 2105 |
| 188. (registered) Phase 3: superoptimizing from the reference with a weighted cost model; compiled speedup measurement | 11_sections_121-125.md | 2112 |
| 188. (results, first run) n = 0 hole gave one wrong result; verification, emitter-cost and timing-resolution defects fixed; is_pow2 1.23-1.31x | 11_sections_121-125.md | 2121 |
| 188b. (registered) Rerun after the fixes, seeds 4-6, inline timing for scalar functions | 11_sections_121-125.md | 2131 |
| 188b. (results) 45/45 equivalent; one gain (is_pow2 1.15-1.34x); model vs measured Spearman 0.12 | 11_sections_121-125.md | 2135 |
| 189. (registered) Phase 3b: compiled timing of candidates inside the superopt loop (--time-top) | 11_sections_121-125.md | 2149 |
| 189. (results) No regressions, 45/45 equivalent; is_pow2 1.2x and sign 1.64x (a gain the model cannot see) | 11_sections_121-125.md | 2156 |
| 190. (registered) Phase 3c: algorithmic moves (unroll, branch-free select, early exit, loop→if, strength reduction) A/B | 11_sections_121-125.md | 2170 |
| 190. (results) ON 7 gains vs 3, but 2 regressions: the 24-input in-loop timer let branches be memorized | 11_sections_121-125.md | 2180 |
| 190b. (registered) A/B rerun with a 512-input compiled timer | 11_sections_121-125.md | 2189 |
| 190b. (results) ON 7 vs OFF 4, no candidate regresses; algorithmic moves become the superopt default | 11_sections_121-125.md | 2195 |
| 191. (registered) Phase 4a: #define, inlined helpers, continue in any loop; superopt battery on real-style C | 11_sections_121-125.md | 2205 |
| 191. (results) 1 gain of 6 measurable (sum_abs_diff 1.14x); a slower re-emitted reference was returned (fixed: original text) | 11_sections_121-125.md | 2214 |
| 192. (registered) Phase 4b: census of musl/Lua functions the front end imports; superopt on them | 11_sections_121-125.md | 2222 |
| 192. (results) 0.6% musl / 0.1% Lua import; first run returned wrong is_leap code (overflow guard untested); boundary inputs + exhaustive unary check + domain-aware verification | 11_sections_121-125.md | 2231 |
| 192b. (registered) musl/Lua battery rerun with the fixes | 11_sections_121-125.md | 2242 |
| 192b. (results) is_leap 2.7-4.0x proved on all 2^32 arguments; 25 earlier unary gains re-proved | 11_sections_121-125.md | 2247 |
| 193. (registered) Character literals in the front end; census rerun and superopt on what opens | 11_sections_121-125.md | 2256 |
| 193. (results) +1 musl (isblank), +1 Lua (digit); isblank 1.20x proved, from codegen (`||` as `+`) | 11_sections_121-125.md | 2262 |
| 194. (registered) 32-bit `unsigned` in the front end (typed lowering, unsigned compares and `>>`, `u` literals); census and superopt | 11_sections_121-125.md | 2270 |
| 194. (first run, invalid) Stale ./algosearch (7 samples no output); wrong checkint winner as `tested`; exhaustive gate extended to references that may fail | 11_sections_121-125.md | 2289 |
| 194. (results) musl 13 → 32 import; 7/18 gain on random ints, isalpha/iscntrl/setup_salt/zeroinfnan hold on realistic workloads; setl-vs-setbe; setup_salt loop rewrite proved | 11_sections_121-125.md | 2297 |
| 195. (registered) `superopt --workload FILE`: timing and cost on the user's inputs; character samples, held-out eval workloads | 11_sections_121-125.md | 2318 |
| 195. (results) WL vs RAND on held-out character inputs: regressions gone (hexval 0.23x, isspace 0.78x), isspace 2.3-2.5x tuned to text; 4 vs 3 gaining samples | 11_sections_121-125.md | 2329 |
| 196. (registered) Unsigned `/` and `%` via signed division (Hacker's Delight 9-3) | 11_sections_121-125.md | 2345 |
| 196. (results) Correct (native test, round trip) but opens no new real function: census unchanged (musl 32, Lua 2) | 11_sections_121-125.md | 2357 |
| 197. (registered) `char`/`short` scalars (truncate on storage, promote in expressions), typed wrappers in the scripts | 11_sections_121-125.md | 2362 |
| 197. (results) musl 32 → 33 (pointer `char *` is the real gate); ascii_is_unsafe seed 11 won on the search's input sequence only (1.53x there, 0.57x held-out) → confirmation inputs | 11_sections_121-125.md | 2370 |
| 197b. (registered) Rerun with the confirmation split | 11_sections_121-125.md | 2382 |
| 197b. (results) No lucky winner (ascii_is_unsafe → reference); isalpha/iscntrl/isspace/ascii_to_bin keep 1.11-3.71x held-out | 11_sections_121-125.md | 2389 |
| 198. (registered) Ceiling: best hand version vs search on the 27 accepted samples | 11_sections_121-125.md | 2403 |
| 198. (deviation) 512 repeated inputs let the predictor learn branches (is_leap: original 1.9 vs 5.8 ns); rerun on 65,536 | 11_sections_121-125.md | 2434 |
| 198. (results) Gaps on 5/27, 3 expressible (filterpc 5.9, setup_salt 7.0, is_leap 1.3); a proved zeroinfnan winner is 5x slower → the timer is part of the bottleneck | 11_sections_121-125.md | 2448 |
| 198. (correction) Six workload rows were on 512 inputs; on 65,536: hexval table 21.7x, isspace 197b winners 0.39x/0.41x (learnt 1024-byte sequence) | 11_sections_121-125.md | 2495 |
| 198b. (registered) The 27 samples rerun with the 65,536-input in-loop timer, seeds 10-12 | 11_sections_121-125.md | 2520 |
| 198b. (results) 0/81 below 0.95 (old arm 4); filterpc 13.6x, ascii_is_unsafe 3.6x; gains on 11 samples vs 4; ratios differ 2x across sessions, re-measure baselines in-session | 11_sections_121-125.md | 2537 |
| 199. (registered) String pilot: strlen, atoi, strcmp, strcasecmp, memcmp, keyhash, sysv_hash, gnu_hash on int arrays | 11_sections_121-125.md | 2603 |
| 199. (deviation) Wrong strcasecmp code passed: CEGIS random arrays almost never in the string domain; counterexample search now scans the whole workload | 11_sections_121-125.md | 2627 |
| 199. (results) No valid gain on 8; all 3 strcasecmp winners wrong off the workload ((a\|32)==(b\|32), "[" vs "{"); string code needs in-domain off-workload counterexamples | 11_sections_121-125.md | 2639 |
| 199c. (registered) Array counterexamples off the workload: mutations in CEGIS + 200,000-mutation final check (`fuzzed`) | 11_sections_121-125.md | 2684 |
| 199c. (results) No wrong winner (6/6 pass byte fuzz); strcasecmp's 3 timed winners rejected in every run; strlen 1.10 (unroll) at the threshold; byte loops give ~1.1x at most | 11_sections_121-125.md | 2714 |
| 200. (registered) Census of zlib, lz4, SQLite, Mbed TLS, curl, libpng (11/5,766 import); 9 unseen real functions vs hand versions | 11_sections_121-125.md | 2754 |
| 200. (results) is_cr_or_lf 1.5-1.65x (early exit on text); memsys3Roundup gap 2.75; tables out of reach; int-array timing context misstates char functions (isalpha 1.8x -> 1.1x in a byte-buffer caller) | 11_sections_121-125.md | 2802 |
| 201. (registered) `--timing-context byte`: byte-buffer timing inside the search for byte-input unary functions; int vs byte on 9 samples, judged in c_byte_caller | 11_sections_121-125.md | 2865 |
| 201. (results) Byte context finds the same 4 gains as int, accepts hex_to_int 0.88x (1.15 in-loop); byte callers disagree up to 30%; stays opt-in; c_byte_caller position bias fixed | 11_sections_121-125.md | 2897 |
| 200. (correction) Byte-caller re-time had a position bias: isalpha 1.36 (not 1.10), ascii_to_bin byte-caller gain withdrawn | 11_sections_121-125.md | 2943 |
| 202. (registered) `--cross-context-confirm`: winners of byte-input unary functions must gain in both int and byte contexts; arms int / int+cross / byte+cross | 11_sections_121-125.md | 2952 |
| 202. (results) Cross-context confirm loses is_cr_or_lf, removes no regression; in-loop byte timer wrong both ways; stays opt-in; returned-original bug fixed | 11_sections_121-125.md | 2984 |
| 203. (registered) `--reach-moves`: branch merge + divisibility split + structural timing; memsys3Roundup/is_leap gaps; setup_salt out of scope (serial chain, needs bit-reversal idiom) | 11_sections_121-125.md | 3024 |
| 203. (results) memsys3Roundup closed (3.96x, 3/3 seeds), 12 vs 9 gains, no regression; swapc gain is inlining context; is_leap not reached; `--reach-moves` default | 11_sections_121-125.md | 3060 |
| 204. (registered) Scalar regions: census of 8 code bases (1,048 unique importable regions in 14,263 functions); 200 census denominator corrected (struct headers skipped); pilot on 40 regions | 11_sections_121-125.md | 3111 |
| 204. (results) 17/40 regions gain on uniform random inputs (16/30 branchy); wrong 2-input winner (pair boundaries + scalar fuzz added) and a hang (bounded domain sampling) fixed | 11_sections_121-125.md | 3164 |
| 204c. (registered) The 10 two-input regions rerun with the fixed checks | 11_sections_121-125.md | 3206 |
| 204c. (results) All 30 winners correct (12 fuzzed, 0 mismatches in 10^8 external pairs); corrected musl_7111 gains branch-free 1.21-1.25x; 18 valid gains of 40 | 11_sections_121-125.md | 3226 |
| 204b. (registered) Regions spliced back into SQLite: 25 hot regions (gcov), inputs recorded by instrumentation, speedtest1 base/wrap/opt; splitter #else fix (census 1,448 unique regions) | 11_sections_121-125.md | 3243 |
| 204b. (results) No end-to-end gain in SQLite (opt/wrap 1.001; hot regions < 1% of time); spliced winner corrupted the DB: emitter relied on -fwrapv, now emits + - * via unsigned | 11_sections_121-125.md | 3291 |
| 205. (registered) Benchmark chosen by extractable share (c_regions_share.py: libpng pngtest 9.5%, lz4 5.4%, zlib 3.3%, Lua 1.0%, Mbed TLS 0%); 6 hot libpng/zlib regions, base/wrap/opt | 11_sections_121-125.md | 3346 |
| 205. (results) libpng splice: opt/wrap 0.993, no end-to-end gain; slide_hash 16x isolated was cmov in the program (isolated harness branched); time regions in their program | 11_sections_121-125.md | 3394 |
| 206. (registered) `--program-timer`: candidates timed inside their program (scripts/program_timer.py: splice, rdtsc around enclosing functions); 205 slide_hash winner 0.68x in program; planted control 3.57x | 11_sections_121-125.md | 3437 |
| 206. (results) In-program timing: slide_hash false gain gone, planted control 3.6x on 3/3; Paeth winners 1.05x each but together 0.57x in the function, pngtest +10.8% (if-conversion lost); winners must be composed and timed jointly | 11_sections_121-125.md | 3468 |
| 207. (registered) Greedy composition of region winners, each set timed in its program per file (scripts/compose_regions.py); normal and planted-ctrl compositions, big.png end-to-end gate | 11_sections_121-125.md | 3526 |
| 207. (results) Composition: normal accepts nothing (206 regression blocked), ctrl keeps slide_hash 3.62x and pngtest 0.896 on 15/15; paired-wins rule needed | 11_sections_121-125.md | 3567 |
| 207. (findings) Region thread 200–207 consolidated: 13 measurement findings (harness codegen, non-composition, neighbour spelling, dilution, double counting, paired wins, wrap baseline, test-input share), correctness fixes, open items | 11_sections_121-125.md | 3619 |
| 209. gcc -E preprocessing slicer (scripts/c_preprocess.py), integer typedefs in the lexer; census 13 -> 37 of 7,007 on 5 bases | 11_sections_121-125.md | 3675 |
| 210. What-if census (all lifts 37 -> 71, 1.01%); byte/short arrays and wide32 (64-bit in 32 bits, compiled gate refuses 3); array fuzz from generated seeds; census 37 -> 45 | 11_sections_121-125.md | 3679 |
| 211. Battery on 45 real functions: 126 winners equivalent; c_speedup gross ratio; gains by context (28 call+inline, 21 inline only); key_type_is_raw_bytes is an LCP stall | 11_sections_121-125.md | 3693 |
| 212. Rosetta Code: 151/5,377 import; hidden array writes rejected, timed-out exhaustive check refutes; A/B idiom moves no effect on 81 functions | 11_sections_121-125.md | 3715 |
| 213. SWAR idiom move extended to while (x) and Kernighan loops: Rosetta count_bits 1.64x -> 12.4x (development functions, no held-out) | 11_sections_121-125.md | 3738 |
| 214. Held-out for the 213 move: MiBench/TACLeBench bitcount, Kernighan only; whole-program ceiling 2.7x over the port | 11_sections_121-125.md | 3755 |
| 215. Recipes and --cflags: 25 vs 16 functions gain, 0 worse; native-flag winners never lose by call | 11_sections_121-125.md | 3772 |
| 216. Larger recipe catalog: held-out matches 2 -> 10/52, no speed gain on them | 11_sections_121-125.md | 3795 |
| 217. Table/closed-form recipes match nothing: targets use 64-bit long, import is the limit | 11_sections_121-125.md | 3803 |
| 218. Rosetta A/B with recipes (12 -> 23 robust gains, 0 worse); _Bool import (+28 Rosetta, +6 TheAlgorithms) | 11_sections_121-125.md | 3809 |
| 219. 64-bit params in wide32; A/B on 94 new functions: 10 -> 31 robust gains with recipes, 1 loss | 11_sections_121-125.md | 3823 |
| 220. SQLite census: 10/2,528 import, no recipe match, nothing to splice | 11_sections_121-125.md | 3840 |
| 221. Real 64-bit (word64): 85/94 search, mul_mod 1.2-1.95x; 3 wrong winners -> related/lcm-multiple fuzz inputs | 11_sections_121-125.md | 3849 |
| 222. Rosetta census 233 -> 235 under word64; 218/219 32-bit winners all pass the new roundtrip | 11_sections_121-125.md | 3880 |

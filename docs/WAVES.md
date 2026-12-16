# Translation waves

One row per merged wave (the merge script appends rows). A wave is one or more translator slices gated together on all
five discs; "natives" counts the functions it added, "total" the native functions after the merge.

| Wave | Date | Slices (owner) | Natives | Gate | Total | Notes |
|---|---|---|---|---|---|---|
| t1+t2 | 2026-12-04 | t1 game, t2 common | 49 | L1 five discs, 0 mismatches | 610 | first Sonnet translator wave |
| I1, I2 | 2026-12-05 | infrastructure | - | full five-disc L1 + corrupt control | 610 | L0 replay; native indirect calls, C05302 without declines |
| t6 | 2026-12-05 | axl | 21 | L1 five discs, 0 mismatches | 632 | |
| t5 | 2026-12-05 | common | 23 | L1 five discs, 0 mismatches | 655 | |
| t4 | 2026-12-05 | game | 25 | L1 five discs, 0 mismatches (after per-disc offset fixes) | 680 | first gate: Game_AddressOf5C54 offset differs per disc |
| t3 | 2026-12-05 | game | 24 | L1 five discs, 0 mismatches (after per-disc offset fixes) | 704 | C02209 skipped (data absent on zettai) |
| w2 | 2026-12-05 | t7-t14 (game x5, common x2, axl) | 184 | L1 five discs, 2889 pass, 0 mismatches | 888 | first integration-tree gate; Common_SetWord4 name clash fixed |
| w3 | 2026-12-05 | t15-t18 (game x2, common, unknown) + fix | 96 | L1 five discs, 3118 pass, 0 mismatches | 984 | Game_SetRecordFlag* index made 64-bit |
| w4 | 2026-12-08 | t19-t22 (game, game, sce, unknown) | 98 | L1 five discs, 385 rows pass, 0 mismatches | 1082 | Five completed scenario receipts; wave coverage counts sampled entries. |
| w5 | 2026-12-08 | t23 and t24 (game handlers) | 50 | L1 five discs, 250 rows pass, 0 mismatches | 1132 | Five completed gameplay scenarios and unit suites; per-cluster L1 coverage records completed samples. |
| w6 | 2026-12-08 | t25 and t26 (game handlers) | 50 | L1 five discs, 250 rows pass, 0 mismatches | 1182 | Five completed gameplay scenarios and unit suites; per-cluster L1 coverage records completed samples. |
| w7-covered | 2026-12-10 | t27 and t28 subset | 29 | 130 applicable pairs passed gameplay and isolated replay | 1211 | Functions retain the tested implementations and registry entries. Remaining Wave 7 pairs stay open. |
| w7-map-blend | 2026-12-12 | map view and color blend | 2 | 10 gameplay checks and 10 isolated replays passed on five discs | 1213 | Original Zettai and composed Mugen and Eigou builds match the accepted functions, helpers and registrations. |
| w7-word-pair | 2026-12-12 | word pair setter | 1 | Five gameplay checks, five isolated replays and ten corrupt controls passed | 1214 | C01501 matches the source and generated bindings of the two measured builds. |
| milestone-events | 2026-12-13 | Event handlers, wrappers, stores and leaves | 241 | Offline suite passed, 100 prior L1 pairs rechecked | 1455 | 221 event functions await milestone gameplay. C04210 uses corrected branch state. |
| milestone-leaves | 2026-12-13 | Returns, accessors, scalar and memory helpers | 343 | 6,210,610 checks passed including 1,435 stock bindings | 1798 | 343 new implementations, C05158 corrected and its old gameplay receipts archived. |
| milestone-rtti | 2026-12-13 | Type initializers, RPC packet allocators and event wrappers | 129 | 6,211,015 checks and 4,849 stock comparisons passed | 1927 | 21 updated initializer handlers await fresh gameplay. |
| milestone-lib | 2026-12-13 | Memory allocation, terminal I/O, arithmetic, timers and SDK services | 88 | 6,229,176 checks per scheduler mode and 100 stock targets twice | 2015 | Four revised functions await fresh gameplay. |
| milestone-scenes | 2026-12-13 | Scene changes, geometry, slot animation and block operations | 83 | 6,250,852 checks twice, 110 geometry comparisons and three slot animation suites passed | 2098 | 14 revised functions await fresh gameplay. |
| milestone-leaf89 | 2026-12-13 | Short game, common, AXL and memory operations | 89 | 6,253,280 checks twice and 2,944 new stock comparisons with negative controls | 2187 | Gameplay deferred until 50%. |
| milestone-short | 2026-12-13 | 100 short functions and 66 memory and record functions | 166 | 6255440 checks twice, 3,224 new comparisons, 2,110 reference reruns and 893 saved calls | 2353 | Recheck nine updated functions at 50%. |
| milestone-recovery | 2026-12-13 | setup, lookup, projection, parsing, RTTI, timers and thread operations | 48 | 6298197 checks twice, 40 directed programs twice, 192 setup comparisons twice and 353 saved calls | 2401 | Recheck the three arithmetic helpers during the 50% batch. |
| milestone-next | 2026-12-14 | 58 guarded type initializers and 66 game and common routines | 124 | 6,308,203 checks twice, 6,059 direct comparisons twice and ten corruption controls | 2525 | No saved calls matched. Gameplay remains scheduled for 50%, 75% and 100%. |
| milestone-delta | 2026-12-15 | 38 Luna translations and five recovered routines | 43 | 6,315,030 checks twice, 1,600 direct and scheduler comparisons twice and ten corruption controls | 2568 | No saved calls matched. Gameplay remains scheduled for 50%, 75% and 100%. |
| milestone-echo | 2026-12-15 | 45 callers and 33 conditional cleanup routines | 78 | 6,321,629 checks twice, 3,215 new comparisons twice and ten corruption controls | 2646 | No saved calls matched. Gameplay remains scheduled for 50%, 75% and 100%. |
| milestone-foxtrot | 2026-12-15 | 13 allocation, bigint and parsing functions and 11 cleanup routines | 24 | 6,322,864 checks twice, 1,095 new comparisons twice and ten corruption controls | 2670 | No saved calls matched. Gameplay remains scheduled for 50%, 75% and 100%. |
| milestone-golf | 2026-12-15 | 37 native routines including split entries and recursive cleanup | 37 | 6,328,386 checks twice, 2,928 new comparisons twice and five corruption controls | 2707 | No saved calls matched. Gameplay remains scheduled for 50%, 75% and 100%. |
| milestone-hotel | 2026-12-15 | 12 timer, vector, matrix and formatting routines | 12 | 6,330,261 checks twice, 1,035 new comparisons twice and ten corruption controls | 2719 | No saved calls matched. Gameplay remains scheduled for 50%, 75% and 100%. |
| milestone-india | 2026-12-15 | 30 native routines for graphics, arrays and SDK calls | 30 | 6,332,189 checks twice, 2,112 new comparisons twice and five corruption controls | 2749 | No saved calls matched. Gameplay remains scheduled for 50%, 75% and 100%. |
| milestone-juliet | 2026-12-15 | 36 native routines for scene state, search and SDK calls | 36 | 6,334,308 checks twice, 2,496 new comparisons twice and five corruption controls | 2785 | No saved calls matched. Gameplay remains scheduled for 50%, 75% and 100%. |
| milestone-kilo | 2026-12-15 | 34 native routines for AXL packets, scene state and list operations | 34 | 6,338,881 checks twice, 2,464 new comparisons twice and five corruption controls | 2819 | No saved calls matched. Gameplay remains scheduled for 50%, 75% and 100%. |
| milestone-november | 2026-12-15 | 36 native routines for vector math, scene predicates, heap and semaphore calls | 36 | 6,346,856 checks twice, 2,368 new comparisons twice and five corruption controls | 2855 | No saved calls matched. Gameplay remains scheduled for 50%, 75% and 100%. |
| milestone-papa | 2026-12-15 | 20 native routines for scene control, RTTI, exceptions and strings | 20 | 6,350,020 checks twice, 1,600 new comparisons twice and five corruption controls | 2875 | No saved calls matched. Gameplay remains scheduled for 50%, 75% and 100%. |
| w15 | 2026-12-15 | t34, t35 and t37 (game x2, common): 70 natives - scene state, records, camera, heap lists, vectors, paths, idx parsing | 70 | Offline build and unit tests passed | 2945 | Gameplay follows the milestone schedule. |
| w16 | 2026-12-15 | t36 (unknown/common/game): 23 natives - repalloc STL containers: red-black tree inserts, vector insert and fill, FixString trees, refer managers, heap init, slot pool | 23 | Offline build and unit tests passed | 2968 | Gameplay follows the milestone schedule. |
| w17 | 2026-12-16 | t38, t39 and t40 (game, unknown, common): 56 natives - cameras, selectors, refer managers, prime tables, heap pages, paths, VU0 geometry, tree visits, Idx tables | 56 | Offline build and unit tests passed | 3024 | Gameplay follows the milestone schedule. |
| w18 | 2026-12-16 | t41, t42, t43 and the strtod fix (game, game, common, lib): 34 natives - reference updates, vector pushes, Idx and list helpers, Cg fades, random rows, swing targets, pool pages, plane intersection, ARZ open; Libc_strtod now parses typed arguments on native calls | 34 | Offline build and unit tests passed | 3058 | Gameplay follows the milestone schedule. |

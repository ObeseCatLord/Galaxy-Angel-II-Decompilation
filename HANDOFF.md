# Session handoff

Start here, then `AGENTS.md` (translator rules) and `docs/CONVENTIONS.md` (the full rules and the gate). Rewrite this
file at the end of every session and after every merged wave: state, not history. The progress block below and the
wave log (`docs/WAVES.md`) are refreshed by the merge script on every merge; the rest is written by the coordinator.

## Gameplay verification wave 401

A private diagnostic compared the active title scene's type with its base type. It used the game's constructors and dispatch tables to test type descriptors and temporary exception objects, then checked cleanup with deletion disabled. These assisted calls initialize type metadata and do not demonstrate a thrown exception during ordinary play. Three groups per disc separated callers from callees and shared an audited original with identical instrumentation and inputs. All 230 comparisons passed on repeat and the verifier detected all 230 injected errors. Timing, thread state, sampled memory hashes and final memory matched the instrumented originals.

Coverage is 22,323 of 32,393 pairs and 5,032 of 7,380 functions (68.18%).
76 distinct issues are recorded. Of 10,070 outstanding pairs, 9,181 have
no profile hit, 751 have incomplete returns, 43 have profile hits and
95 use host replacements. Private audit SHA-256
d6168dfefc7ed5de78935e3ef190b96ae32c80fa5c0146d8b083a44a7af92f56

## Gameplay verification wave 400

Private title replays initialized temporary 3D effect and material test scenes through the original constructors. The observer checked type information, an empty method and cleanup with no owned resources and deletion disabled. It checked that the framework retained its previous value and that cleanup restored the base scene table. A separate Eigou 1 replay checked the disc-change constructor observed in the prior batch. These assisted calls do not establish normal access to the test scenes or verify a disc swap. All 26 comparisons passed on repeat and the verifier detected all 26 injected errors. Timing, thread state, sampled memory hashes and final memory matched the references.

Coverage is 22,188 of 32,393 pairs and 5,005 of 7,380 functions (67.82%).
76 distinct issues are recorded. Of 10,205 outstanding pairs, 9,316 have
no profile hit, 751 have incomplete returns, 43 have profile hits and
95 use host replacements. Private audit SHA-256
c28ca8ba51bdcf36ff7316dca02be90e4781dcf21cb2db17c45530818db29f86

## Gameplay verification wave 399

During title updates, a private observer used the game's constructors to initialize temporary scene objects on the guest stack. It checked each virtual table before querying type information, calling empty methods or testing the skeleton scene destructor with deletion disabled. The observer restored the stack storage and registers before normal dispatch. These assisted tests cover the methods on initialized objects. They do not demonstrate playthroughs of the corresponding scenes. All 51 comparisons passed on repeat and all 51 injected errors were detected. Timing, thread state, sampled memory hashes and final memory matched the references.

Coverage is 22,162 of 32,393 pairs and 4,999 of 7,380 functions (67.74%).
76 distinct issues are recorded. Of 10,231 outstanding pairs, 9,341 have
no profile hit, 751 have incomplete returns, 44 have profile hits and
95 use host replacements. Private audit SHA-256
d8f5a8bcaf88d6bcf574cd083e913625c49d9b85cc579669a9b7a79ceebc4876

## Gameplay verification wave 398

During controller input and title scene dispatch, the private observer identified live objects by their virtual tables and checked the target slot. Disc metadata established the base class relationship. The observer explicitly called 11 controller and four scene base implementations per disc, restricted to immediate returns and constant zero results. These assisted calls exercise methods normally overridden by the derived classes. All 75 comparisons passed on repeat and the verifier detected all 75 injected errors. Timing, thread state, sampled memory hashes and final memory matched the references.

Coverage is 22,111 of 32,393 pairs and 4,986 of 7,380 functions (67.56%).
76 distinct issues are recorded. Of 10,282 outstanding pairs, 9,393 have
no profile hit, 751 have incomplete returns, 43 have profile hits and
95 use host replacements. Private audit SHA-256
9dd01989b90454a47a30cf1456dd3bed18689412f985209d361b8784ad45e3a9

## Gameplay verification wave 397

During graphics initialization on each disc, a private observer checked the live plugin table and queried six formats per selector. Two early attempts stopped when the dispatcher yielded at a jump table and were excluded. The corrected observer checked the selected address before resuming, validated the returned format and buffer size, and restored the temporary stack word and registers. Only the separately profiled return blocks received credit. Assisted queries do not establish that ordinary play selects these formats. All 65 comparisons passed on repeat, all 65 injected errors were detected, and timing, thread state, sampled memory hashes and final memory matched the references.

Coverage is 22,036 of 32,393 pairs and 4,971 of 7,380 functions (67.36%).
76 distinct issues are recorded. Of 10,357 outstanding pairs, 9,468 have
no profile hit, 751 have incomplete returns, 43 have profile hits and
95 use host replacements. Private audit SHA-256
479bfad0fd543a577588c72d92370653914c1423355cb1c62f94c0d8e19455ed

## Gameplay verification wave 396

Private replays used unlocked cards for bonus pages and settings windows and mission overlays for battles. An observer checked live object and dispatch table identities before calling type accessors and short virtual methods. These assisted calls do not establish how often retail play requests them. Twelve groups reused an audited original with the same inputs, observer, build and starting card. All 97 comparisons passed on repeat across 27 groups. The verifier caught all 97 injected errors. Timing, thread state, sampled memory hashes and final memory matched the references.

Coverage is 21,971 of 32,393 pairs and 4,918 of 7,380 functions (66.64%).
76 distinct issues are recorded. Of 10,422 outstanding pairs, 9,533 have
no profile hit, 751 have incomplete returns, 43 have profile hits and
95 use host replacements. Private audit SHA-256
0a92ab3e7698e11e5849668ba3107ff6d4e317f165613497ef9a2e53f78eb5bc

## Gameplay verification wave 395

Private settings menu replays queried type information on live objects and tested an immediate return through the scene's virtual table. Two early pilots inserted extra calls inside the function under comparison and were excluded. The corrected observer waited for the outer call to return and rechecked the descriptor's virtual table before making further queries. The assisted calls do not establish normal retail use of those methods. Three groups per disc used one audited reference after matching the inputs, build, observer and initial card state. All 43 comparisons passed on repeat and the verifier detected all 43 injected errors. Timing, thread state, sampled RAM hashes and final RAM matched each reference.

Coverage is 21,892 of 32,393 pairs and 4,901 of 7,380 functions (66.41%).
76 distinct issues are recorded. Of 10,501 outstanding pairs, 9,612 have
no profile hit, 751 have incomplete returns, 43 have profile hits and
95 use host replacements. Private audit SHA-256
ce1167f1e682b846548ea62963e7276e38f944f31940d2c9475370b485ccef5e

## Gameplay verification wave 394

Private battle replays called short virtual methods when the game installed a virtual table or dispatched a method on a live object. The observer checked each table entry and restricted calls to immediate returns, constants and simple address calculations. It checked calculated results against the object fields and only followed pointers during an existing virtual call. These assisted calls do not establish that retail gameplay normally selects those slots. All 129 comparisons passed on repeat, all 129 injected errors were detected, and timing, thread state, sampled RAM hashes and final RAM matched the reference with the same observer on all five discs.

Coverage is 21,859 of 32,393 pairs and 4,894 of 7,380 functions (66.31%).
76 distinct issues are recorded. Of 10,534 outstanding pairs, 9,645 have
no profile hit, 751 have incomplete returns, 43 have profile hits and
95 use host replacements. Private audit SHA-256
250a4e4b8fb8daf20d99bbe303f56e056291038de14a61fb8d7516fb7ffd1650

## Gameplay verification wave 393

Private battle scenarios on Mugen 1, Eigou 2 and Zettai exercised Old Crest initialization. The observer queried type information after the game installed a virtual table and checked the name against the disc metadata. These assisted tests do not establish normal retail use of the queries. A Mugen 1 fixture with a texture reference-count assertion was excluded. A separate mission reached the same types without the assertion. Six groups shared three audited references. All 39 comparisons passed on repeat, all 39 injected errors were detected, and timing, thread state, sampled RAM hashes and final RAM matched the corresponding reference.

Coverage is 21,730 of 32,393 pairs and 4,867 of 7,380 functions (65.95%).
76 distinct issues are recorded. Of 10,663 outstanding pairs, 9,774 have
no profile hit, 751 have incomplete returns, 43 have profile hits and
95 use host replacements. Private audit SHA-256
3d9b5040668367553f70debe29be3ad5cb5b0e8572521cffd4a631801caf8327

## Gameplay verification wave 392

The private observer queried the original type accessor after a game routine installed a new virtual table in an object. It checked the table and returned class name against the disc metadata. These assisted checks do not establish that retail gameplay normally requests this metadata. Two groups per disc shared a single audited reference with the same observer, game build, mission and inputs. All 135 comparisons passed on repeat and all 135 injected errors were detected. Timing, thread state, sampled RAM hashes and final RAM matched the reference in all ten groups.

Coverage is 21,706 of 32,393 pairs and 4,859 of 7,380 functions (65.84%).
76 distinct issues are recorded. Of 10,687 outstanding pairs, 9,798 have
no profile hit, 751 have incomplete returns, 43 have profile hits and
95 use host replacements. Private audit SHA-256
4dfea74fbe2cf9a868892bf7145c2f017a5e7d89bb76bf1f7e7b16d9a854e62c

## Gameplay verification wave 391

A private observer identified live objects from virtual calls and checked the dispatch target and slot before querying the original type accessor. Where a function referred to several strings, the returned class name still had to match the disc's class symbol exactly. These assisted tests cover the queries and their dependencies. They do not establish that retail gameplay normally requests this metadata. All 15 replays reproduced the observed objects and type records. All 139 comparisons passed on repeat and all 139 injected errors were detected. Timing, thread state, sampled RAM hashes and final RAM matched the reference with the same observer.

Coverage is 21,571 of 32,393 pairs and 4,828 of 7,380 functions (65.42%).
76 distinct issues are recorded. Of 10,822 outstanding pairs, 9,933 have
no profile hit, 751 have incomplete returns, 43 have profile hits and
95 use host replacements. Private audit SHA-256
1e62351337742c03c165230325c7c3dba157c1416d28666223ce9e7f196ad690

## Gameplay verification wave 390

A private observer queried the original type accessor when an existing virtual call identified a live object. It checked the dispatch slot and returned class name against the disc metadata. The reference and comparison runs used the same observer. These assisted checks cover type queries and their dependencies. They do not show that retail gameplay normally requests this metadata. Sixteen replays reproduced the same object, dispatch and type records. All 511 comparisons passed on repeat, all 511 injected errors were detected, and the timing, thread state, sampled RAM hashes and final RAM matched the reference. The accepted Eigou 2 runs used the 26 inputs that played before the stop point.

Coverage is 21,439 of 32,393 pairs and 4,793 of 7,380 functions (64.95%).
76 distinct issues are recorded. Of 10,954 outstanding pairs, 10,065 have
no profile hit, 751 have incomplete returns, 43 have profile hits and
95 use host replacements. Private audit SHA-256
eaf93e0651e6ff73368bdb0b0b179ac979e3d83590d62444a377a8756f4b2f2c

## Gameplay verification wave 389

A private fixture enlarged the settings scene allocation and selected the original 3D effect test handlers. The missing model and animation paths pointed to a paired icon model and animation on each disc. Both reference and comparison builds used the same fixture. Controller input activated the model. The update and draw routines matched on 1,594 completed calls and on repeat. All 1,594 injected errors were detected. Timing, thread state, sampled RAM hashes and final RAM matched the reference. The draw comparisons cover the idle path. The 168 interrupted draw calls after activation received no credit. This test makes no claim about the original missing effect, retail menu access or the modified factory and constructor.

Coverage is 21,119 of 32,393 pairs and 4,747 of 7,380 functions (64.32%).
76 distinct issues are recorded. Of 11,274 outstanding pairs, 10,385 have
no profile hit, 751 have incomplete returns, 43 have profile hits and
95 use host replacements. Private audit SHA-256
50e2fcea2a181bccc2be7b5e76732ca4580af10b670ece69c834ce0007dc3523

## Gameplay verification wave 388

A private test build redirected the settings constructor to the original material test handlers. Both the reference and comparison runs used this selector and a synthetic three-row list. The test establishes handler behavior under that setup. It does not establish retail menu access or verify the modified constructor. Fifteen replays reproduced 1,145 successful comparisons and detected all 1,145 injected errors. Timing, thread state, sampled RAM hashes and final RAM matched the reference. Three additional routines on Eigou 2 had memory mismatches in the initial tests and remain unverified.

Coverage is 21,109 of 32,393 pairs and 4,745 of 7,380 functions (64.30%).
76 distinct issues are recorded. Of 11,284 outstanding pairs, 10,395 have
no profile hit, 751 have incomplete returns, 43 have profile hits and
95 use host replacements. Private audit SHA-256
50aca692568fdb6014ce1e55c8803210889e2b0b38d87ad673ea80c67cf87aea

## Gameplay verification wave 387

A private battle shortcut on Eigou 2 requested movie index 43, absent from the disc's lookup table. A local table entry redirected the request to an existing clip on the same disc for both the stock and comparison runs. This assisted replay checks the movie and selection code only. It does not establish that the unmodified shortcut plays the intended clip. The four functions completed 244 comparisons, passed on repeat and detected all 244 injected errors. Timing, thread state, sampled RAM hashes and final RAM matched stock. Interrupted calls and two incomplete Mugen 1 decoder probes received no credit.

Coverage is 21,074 of 32,393 pairs and 4,738 of 7,380 functions (64.20%).
73 distinct issues are recorded. Of 11,319 outstanding pairs, 10,445 have
no profile hit, 751 have incomplete returns, 28 have profile hits and
95 use host replacements. Private audit SHA-256
2dbec95a792072f154770ff58ea6a297b01e82e530b0305b2f377c1bbd89b34c

## Gameplay verification wave 386

Four private battle shortcuts reached the end of the introductory movie on Zettai, Mugen 1, Mugen 2 and Eigou 1. Each replay completed one C01394 comparison. Eigou 1 also completed one C03212 comparison. All five passed on repeat and detected the injected errors. The four replays matched stock timing, thread state, sampled memory hashes and final memory. Calls that stopped before returning contributed nothing. The Eigou 2 pilot entered the movie scene without reaching C01394 and received no credit.

Coverage is 21,070 of 32,393 pairs and 4,734 of 7,380 functions (64.15%).
73 distinct issues are recorded. Of 11,323 outstanding pairs, 10,449 have
no profile hit, 751 have incomplete returns, 28 have profile hits and
95 use host replacements. Private audit SHA-256
f60edcccc0084060d6bdec487067ff43aa139fd794f883b2dc053a11bf2768b3

## Gameplay verification wave 385

Resetting sound options from the in-game menu reached Game_InitializeSceneBytes_C01567 on Mugen 1 and both Eigou discs. The Eigou 2 replay used a private title shortcut. Each disc completed one comparison, repeated it with the same trace and detected the injected error. All three matched stock timing, thread state, sampled RAM hashes and final RAM. The two additional extras-menu probes contributed no verification credit.

Coverage is 21,065 of 32,393 pairs and 4,734 of 7,380 functions (64.15%).
73 distinct issues are recorded. Of 11,328 outstanding pairs, 10,451 have
no profile hit, 756 have incomplete returns, 26 have profile hits and
95 use host replacements. Private audit SHA-256
6582f6a6dfc077789ba02055d94549ebfa6c4d616ece270375007a52436cd7dc

## Gameplay verification wave 384

Two GPU replays completed two interface functions on their last applicable disc. A restored guest revealed the route when a menu input changed from Down to Up. Both GPU replays used the same private title shortcut and chapter-eight save. The caller and callee ran in separate selections. Each completed one comparison, passed on repeat and detected its injected error. Both replays matched stock timing, thread state, sampled RAM hashes and final RAM. The guest supplied only the route. Incomplete memory-card and movie calls received no credit.

Coverage is 21,062 of 32,393 pairs and 4,733 of 7,380 functions (64.13%).
73 distinct issues are recorded. Of 11,331 outstanding pairs, 10,454 have
no profile hit, 756 have incomplete returns, 26 have profile hits and
95 use host replacements. Private audit SHA-256
d8029885baa90cb3c5d25924890e90235af32a064a42a7c589fe3b4dc9eda46b

## Gameplay verification wave 383

Five replays added five function–disc pairs and completed two functions across all applicable discs. Mugen 1 and Eigou 1 verified thumbnail generation. Three private mission variants exercised battle cleanup on Mugen 1, Zettai and Eigou 1. All five comparisons passed on repeat and detected the injected errors. Timing, thread state, sampled RAM hashes and final RAM matched the corresponding stock runs. A separate Eigou 1 model-slot test had seven indirect-call mismatches and received no credit. The checkpoint experiment and incomplete calls also received no credit.

Coverage is 21,060 of 32,393 pairs and 4,731 of 7,380 functions (64.11%).
73 distinct issues are recorded. Of 11,333 outstanding pairs, 10,456 have
no profile hit, 756 have incomplete returns, 26 have profile hits and
95 use host replacements. Private audit SHA-256
703d03069db8c18838a11c0b0ad2b28b7fdc732d2d2541d6ce1928b079e9a88b

## Gameplay verification wave 382

Eight replays added 11 pairs and completed eight functions across all applicable discs. All 316 comparisons passed on repeat and detected all 316 injected errors. Two Eigou 2 text routines sampled every hundredth call. The memory-card handler completed one of 1,022 calls. The other 1,021 and two incomplete Mugen 1 calls received no credit. A private shortcut returned Eigou 2 to its title screen before normal chapter play. All replays matched reference timing and thread state. Each sampled text replay had 79 intermediate EE RAM differences. Final differences of 89 and 33 bytes were confined to unused stack space below the stack pointer.

Coverage is 21,055 of 32,393 pairs and 4,729 of 7,380 functions (64.08%).
72 distinct issues are recorded. Of 11,338 outstanding pairs, 10,458 have
no profile hit, 760 have incomplete returns, 25 have profile hits and
95 use host replacements. Private audit SHA-256
c75e4b7fd2e732f305ccd483256e65fb7c1b69701d976981d46b0fd5e0e8d3e6

## Gameplay verification wave 381

Sixteen replays added 41 pairs and completed 30 functions across all applicable discs. All 144,791 completed comparisons passed on repeat and detected all injected errors. The two Eigou thumbnail runs excluded 174 incomplete calls. Four Eigou 1 replays used the same private fixture in both builds to request the port's battle skip and signal script completion after the win was recorded. These verify 23 results-screen functions, without establishing an unassisted victory. A skip-only pilot never reached results and received no credit. One assisted replay differed at eight intermediate EE RAM samples. All timing, thread states and final RAM images matched the corresponding reference.

Coverage is 21,044 of 32,393 pairs and 4,721 of 7,380 functions (63.97%).
72 distinct issues are recorded. Of 11,349 outstanding pairs, 10,463 have
no profile hit, 764 have incomplete returns, 27 have profile hits and
95 use host replacements. Private audit SHA-256
d134a06c697e07a9b1b8ce7345a7d0021c003ac15ca410b8d9265bbec0dcbede

## Gameplay verification wave 380

Nine accepted replays added 33 pairs and completed 19 functions on every applicable disc. All 46 comparisons passed on repeat and detected all 46 injected errors. A private scenario shortcut returned Eigou 2 to the title screen before entering normal story play. Two Eigou 2 replays differed from stock at one intermediate EE RAM sample each (vsync 7440). All nine matched stock timing, thread state and final RAM byte for byte. Two incomplete card operations and unsuccessful menu probes received no credit.

Coverage is 21,003 of 32,393 pairs and 4,691 of 7,380 functions (63.56%).
72 distinct issues are recorded. Of 11,390 outstanding pairs, 10,490 have
no profile hit, 764 have incomplete returns, 41 have profile hits and
95 use host replacements. Private audit SHA-256
abb19c3181c018c1de57c1c7f627a4a7456ff3ee7efd12cd8ee92aa6093b774d

## Gameplay verification wave 379

Eleven accepted save-menu replays verified 48 additional pairs. All 58,102 comparisons passed on repeat and detected all 58,102 injected errors. Each accepted run matched original timing, sampled memory hashes, final RAM and thread state. The checker skipped 63 incomplete colour-statistics calls and two packet calls that switched threads. An earlier sampled Mugen 2 thumbnail replay diverged from stock and remains excluded. The replacement used the original cycle counts and checked every completed call. Neither Eigou 2 pilot reached the intended capture path.

Coverage is 20,970 of 32,393 pairs and 4,672 of 7,380 functions (63.31%).
72 distinct issues are recorded. Of 11,423 outstanding pairs, 10,523 have
no profile hit, 764 have incomplete returns, 41 have profile hits and
95 use host replacements. Private audit SHA-256
f1c1320591d414b7377c3ed8435682139216efc876d6363c769e19a4e5f22a1c

## Gameplay verification wave 378

Seven private battle replays exercised background object lookup and marking on all five discs. A separate Mugen 2 replay verified screen capture when opening the save menu. All eleven comparisons passed on repeat and caught all eleven injected errors. Every run matched original timing, sampled memory hashes, final RAM and thread state. The additional functions observed in the save profile remain unverified.

Coverage is 20,922 of 32,393 pairs and 4,672 of 7,380 functions (63.31%).
71 distinct issues are recorded. Of 11,471 outstanding pairs, 10,574 have
no profile hit, 764 have incomplete returns, 38 have profile hits and
95 use host replacements. Private audit SHA-256
55c53ad224b4fda47e5d6bbe0f846540fbc4eb85f854985fae7103d3ad2a840f

## Gameplay verification wave 377

Four private battle replays on Mugen 1 and both Eigou discs verified 24 additional pairs and completed 21 functions. All 624 comparisons passed on repeat and detected all 624 injected errors. Original timing, sampled RAM hashes, final RAM and thread state matched throughout the accepted runs. Three isolated pilots using a different model slot again recorded incomplete returns for C02929 and received no credit.

Coverage is 20,911 of 32,393 pairs and 4,670 of 7,380 functions (63.28%).
71 distinct issues are recorded. Of 11,482 outstanding pairs, 10,607 have
no profile hit, 764 have incomplete returns, 16 have profile hits and
95 use host replacements. Private audit SHA-256
b8f61b153ae8f278ded38f58287750b78b4c763d992c53cefe0ddec8d00fb08d

## Gameplay verification wave 376

Twelve replays of private battle sequences added 71 verified pairs and completed 27 functions. Separate runs exercised the input wait, subsequent scene commands and their callees. All 3,688 comparisons passed on repeat and caught all 3,688 injected errors. Every accepted replay matched original timing, sampled RAM hashes, final RAM and thread state. Three pilots each recorded one incomplete return for C02929. They received no credit. Reruns verified the other targets while leaving C02929 open on Mugen 1 and both Eigou discs.

Coverage is 20,887 of 32,393 pairs and 4,649 of 7,380 functions (62.99%).
71 distinct issues are recorded. Of 11,506 outstanding pairs, 10,631 have
no profile hit, 764 have incomplete returns, 16 have profile hits and
95 use host replacements. Private audit SHA-256
d63c38984d8c728b36cad547966f489458298219925ab8895d82d1132a68f1a0

## Gameplay verification wave 375

Seven replays used private test missions to exercise battle sequence commands through the original dispatcher. They added 146 verified function and disc pairs and completed 59 functions on every applicable disc. All 201 comparisons passed on repeat and detected all 201 injected errors. No calls were incomplete. Each replay matched original timing, sampled RAM hashes, final RAM and thread state. Two shield tests reached no targets. One pilot missed five inputs and was excluded. Its replacement passed with a shorter controller sequence.

Coverage is 20,816 of 32,393 pairs and 4,622 of 7,380 functions (62.63%).
71 distinct issues are recorded. Of 11,577 outstanding pairs, 10,695 have
no profile hit, 761 have incomplete returns, 26 have profile hits and
95 use host replacements. Private audit SHA-256
f81a37f315a82c35618add4da276dfccde5ca2ba0b995900bea3a9db8650e1fd

## Gameplay verification wave 374

Private battle scenarios adjusted shields and enemy positions. On Eigou 1, the unit explosion setting exercised the alternate burst effect. All 1,577 comparisons passed on repeat and all injected errors were detected. The Eigou 1 replay checked every call with exact cycle accounting, including 1,264 calls to the corrected burst routine. The three replays matched reference timing, sampled RAM hashes, final RAM and thread state.

Coverage is 20,670 of 32,393 pairs and 4,563 of 7,380 functions (61.83%).
71 distinct issues are recorded. Of 11,723 outstanding pairs, 10,853 have
no profile hit, 761 have incomplete returns, 14 have profile hits and
95 use host replacements. Private audit SHA-256
f1e7a078e8b8d82bb759559637ae9879bd1d79d8efdc93fbe6826aa5c228a00e

## Gameplay verification wave 373

C02424 now multiplies the random draw before division and centers the burst by subtracting half the span. All six failing captures reproduced before the fix and passed afterward. The five-disc suite passed 32,159,500 checks. Repeating the two original battle scenarios with exact cycle accounting matched all 706 burst calls and both cleanup calls. The controls caught all 708 injected errors. Both replays matched reference timing, sampled RAM hashes, final RAM and thread state.

Coverage is 20,665 of 32,393 pairs and 4,560 of 7,380 functions (61.79%).
71 distinct issues are recorded. Of 11,728 outstanding pairs, 10,856 have
no profile hit, 761 have incomplete returns, 16 have profile hits and
95 use host replacements. Private audit SHA-256
ca26b5f87e43637c69f2e0347b87793d29c4e4ef7aa6dbd08ef7a0fea661b7db

## Gameplay verification wave 372

Six replays on Zettai, Mugen 1 and Mugen 2 passed 42 comparisons on repeat and detected all injected errors. Private scenarios used low shields and the extra battle setting to exercise unit effects. Controller shutdown was sampled every 101 calls. Timing, final RAM and thread state matched the reference in all six replays. Two intermediate RAM samples differed during the shutdown test. Separate burst-effect pilots failed three comparisons on each of two discs and were excluded.

Coverage is 20,661 of 32,393 pairs and 4,560 of 7,380 functions (61.79%).
73 distinct issues are recorded. Of 11,732 outstanding pairs, 10,856 have
no profile hit, 761 have incomplete returns, 20 have profile hits and
95 use host replacements. Private audit SHA-256
a8b28d7a2edd779378dafe3ef809d80784922e3cb96a91edb8d4fff531e32f94

## Gameplay verification wave 371

Private battle scenarios enabled camera and ability icon settings with local Mugen 2 resources, added a background object on Eigou 1 and triggered game over on both Eigou discs. Six replays passed 1,966 comparisons on repeat and detected all injected errors. The Eigou UI tests sampled every 101 calls. Mugen 1 used exact cycle accounting for four functions and tested the fifth separately. All six matched reference timing, final RAM and thread state. One Eigou 2 replay had three intermediate RAM hash differences. Three other runs diverged in timing and were excluded.

Coverage is 20,653 of 32,393 pairs and 4,560 of 7,380 functions (61.79%).
71 distinct issues are recorded. Of 11,740 outstanding pairs, 10,870 have
no profile hit, 761 have incomplete returns, 14 have profile hits and
95 use host replacements. Private audit SHA-256
3b8631ff266421fc522e419bb762b89ba4bbf2f766300c414993d1aac850fe99

## Gameplay verification wave 370

Five replays used private battle scenarios, including reduced flagship shields and repositioned enemies. All 762 completed comparisons passed on repeat and detected the injected errors. C01313 had 61 additional incomplete calls. Four cleanup functions used exact cycle charging. All five replays matched reference timing, final RAM and thread state. One had four intermediate RAM hash differences. Three other runs were excluded for final RAM or timing differences, including an isolated timing difference in C02044 on Eigou 1.

Coverage is 20,635 of 32,393 pairs and 4,553 of 7,380 functions (61.69%).
68 distinct issues are recorded. Of 11,758 outstanding pairs, 10,888 have
no profile hit, 761 have incomplete returns, 14 have profile hits and
95 use host replacements. Private audit SHA-256
b124ce4556bfad6eda73be994abc1984f8ac0c25f2d081d0c81aa932537e7b73

## Gameplay verification wave 369

Two replays used an artificial battle setup to trigger game over on Mugen 2. The tests separated unit cleanup functions from their shared callees. All 122 calls to the 11 selected functions matched on repeat, and the controls caught all 122 deliberate errors. Both replays matched the reference timing, sampled RAM hashes, final RAM and thread state.

Coverage is 20,622 of 32,393 pairs and 4,548 of 7,380 functions (61.63%).
65 distinct issues are recorded. Of 11,771 outstanding pairs, 10,901 have
no profile hit, 761 have incomplete returns, 14 have profile hits and
95 use host replacements. Private audit SHA-256
8db4cb7bf760a64ca9541d10f2ba5b6329e1148a4da9b772786426f498d6eb23

## Gameplay verification wave 368

Five replays added 18 pairs on Zettai and one on Mugen 2. Private mission variants reduced the flagship shield and moved enemies closer to trigger game over. All 191 completed comparisons passed on repeat and caught the injected errors. Two sampled calls did not return. Two replays had eight and five intermediate RAM differences respectively. All five matched reference timing, final RAM and thread state. A separate sampled run diverged and remains excluded. Its ten targets passed in two smaller replays that compared every call.

Coverage is 20,611 of 32,393 pairs and 4,547 of 7,380 functions (61.61%).
65 distinct issues are recorded. Of 11,782 outstanding pairs, 10,901 have
no profile hit, 761 have incomplete returns, 25 have profile hits and
95 use host replacements. Private audit SHA-256
15b4142dc4ca6411bb8d13205a971d137888e656db7de8f9aa8848461697412e

## Gameplay verification wave 367

Three private test builds routed selected direct tail jumps through the runtime function table. Five completed C00785 comparisons passed on repeat and all five corruption controls detected the injected errors. Six calls did not complete and received no credit. All three replays matched the unmodified builds in timing, sampled RAM hashes, final RAM and thread state. The two other selected functions were not observed.

Coverage is 20,592 of 32,393 pairs and 4,545 of 7,380 functions (61.59%).
64 distinct issues are recorded. Of 11,801 outstanding pairs, 10,932 have
no profile hit, 761 have incomplete returns, 13 have profile hits and
95 use host replacements. Private audit SHA-256
b9db15cd50602765ce90448073b4dd22fe7dfaf1c38d814ff9977085848ba14d

## Gameplay verification wave 366

Private test builds routed selected direct tail jumps through the runtime function table so the comparator could observe them. Seven replays matched the unchanged reference builds in timing, sampled RAM hashes, final RAM and thread state. All 86 completed comparisons passed on repeat, and every deliberate corruption was detected. One incomplete Mugen 2 dialogue call received no credit. The Eigou 2 texture test used a private scripted return to the load menu. A shorter attempt missed two inputs and was excluded.

Coverage is 20,589 of 32,393 pairs and 4,544 of 7,380 functions (61.57%).
64 distinct issues are recorded. Of 11,804 outstanding pairs, 10,935 have
no profile hit, 761 have incomplete returns, 13 have profile hits and
95 use host replacements. Private audit SHA-256
143176482f00a8e6dd89ffb11d4ef87283861242a77900ad6c77eea9e391d46d

## Gameplay verification wave 365

Six bonus menu replays on private copies of the system saves reached three previously unobserved functions on each disc. Repeated play and pause inputs exercised sound commands 0x65 and 0x66 and the queueing function for 0x66. All 14 comparisons passed on repeat and all 14 injected errors were detected. Timing, sampled RAM hashes, final RAM and thread state matched stock. No calls were dropped in the accepted replays. The Mugen 2 pilots did not reach their targets.

Coverage is 20,582 of 32,393 pairs and 4,543 of 7,380 functions (61.56%).
64 distinct issues are recorded. Of 11,811 outstanding pairs, 10,942 have
no profile hit, 761 have incomplete returns, 13 have profile hits and
95 use host replacements. Private audit SHA-256
9a7c18bc3894bee9d66b3455f70acff59a76b65ae54575f41a8ab4ffa59b4de5

## Gameplay verification wave 364

Isolating C00799 on Zettai and Mugen 2 completed its coverage on all five discs. Both runs matched stock timing, sampled RAM hashes, final RAM and thread state. Four completed comparisons passed on repeat and caught all four injected errors. Four incomplete calls received no credit. The earlier combined replays with C03212 remain excluded.

Coverage is 20,576 of 32,393 pairs and 4,543 of 7,380 functions (61.56%).
64 distinct issues are recorded. Of 11,817 outstanding pairs, 10,948 have
no profile hit, 761 have incomplete returns, 13 have profile hits and
95 use host replacements. Private audit SHA-256
f6c2c505aca0f60022e14543369695a017a84f0e6edc4fc1c44daa07fd00680e

## Gameplay verification wave 363

Six replays added nine function-disc pairs and completed C03377 and C03545 on every applicable disc. All 12 completed comparisons passed on repeat, and the controls caught all 12 injected errors. Nineteen incomplete calls earned no credit. One Eigou 2 replay differed at 49 intermediate RAM samples. All six matched stock timing, final RAM and thread state. Four other replays diverged from stock and remain excluded, as do pilots without completed comparisons and a route with an unresolved register mismatch.

Coverage is 20,574 of 32,393 pairs and 4,542 of 7,380 functions (61.54%).
64 distinct issues are recorded. Of 11,819 outstanding pairs, 10,948 have
no profile hit, 763 have incomplete returns, 13 have profile hits and
95 use host replacements. Private audit SHA-256
38b6285f095bbde9ca122c708ceade8b985a705a3d2886fa521b8c69026ad788

## Gameplay verification wave 362

C03376 now passes the embedded flag map to the save-bit setter. The offset is zero on Zettai, eight bytes on both Mugen discs and Eigou 1, and twelve on Eigou 2. The previous code wrote to the wrong word on four discs. A new regression failed on those four discs before the fix and passed on all five afterward. All 32,159,490 checks passed. Three previously failing Mugen 1 recordings now match, and separate live runs of C03974, C03982 and C04033 repeated their original controller inputs. All six comparisons passed with no dropped samples and all six corruption controls fired. Each 10,470-vsync run matched the full stock trace, final thread state and 32 MiB of final EE RAM. This completes C03982 across all five discs.

Coverage is 20,565 of 32,393 pairs and 4,540 of 7,380 functions (61.52%).
60 distinct issues are recorded. Of 11,828 outstanding pairs, 10,948 have
no profile hit, 772 have incomplete returns, 13 have profile hits and
95 use host replacements. Private audit SHA-256
a7c8a1f2833f3f363cfb7870e2dcc789f6ddb1b27f868f43559de1c3d3311359

## Gameplay verification wave 361

Three accepted runs added six pairs and completed C03239, C03645 and C03714 on every applicable disc. All seven completed comparisons passed and the checker detected all seven deliberate corruptions. Three calls had incomplete returns and contributed no comparisons. Final thread states and all 32 MiB of final EE RAM matched stock in each accepted run. Intermediate EE RAM hashes differed at 30 checkpoints on Eigou 2 and one on Mugen 1. Two separate C03217 runs passed 114 individual comparisons but diverged from stock, so neither earned credit. Mugen 1 C03974 reproduced the one-byte discrepancy previously seen through C03982 and C04033.

Coverage is 20,562 of 32,393 pairs and 4,539 of 7,380 functions (61.50%).
63 distinct issues are recorded. Of 11,831 outstanding pairs, 10,948 have
no profile hit, 774 have incomplete returns, 14 have profile hits and
95 use host replacements. Private audit SHA-256
2fcc4ec60488f3292450fb8b6f40378a8172ce127774fbea8a8c3e0f241fe58c

## Gameplay verification wave 360

Eight accepted dialogue history replays added nine pairs and completed C03727 and C03976 on every applicable disc. All 23 completed comparisons passed and the checker detected all 23 corruptions. Ten additional calls had incomplete returns and contributed no comparisons. All eight final thread states and 32 MiB EE RAM snapshots matched stock. Isolated C03974 on Eigou 2 had 30 intermediate RAM hash differences with matching timing and final memory. The grouped Eigou 2 selection diverged by one vsync and earned no credit. A Mugen 1 C03982 comparison reproduced the one-byte difference seen through C04033 and remains open.

Coverage is 20,556 of 32,393 pairs and 4,536 of 7,380 functions (61.46%).
60 distinct issues are recorded. Of 11,837 outstanding pairs, 10,948 have
no profile hit, 778 have incomplete returns, 16 have profile hits and
95 use host replacements. Private audit SHA-256
6a8e0d225e20b8bbaf8bec616ccee4e5092459e30802056ef40ecec7ccd72087

## Gameplay verification wave 359

Eight dialogue history replays added 14 function-disc pairs and completed C04038, C04525, C04539 and C04049 on every applicable disc. All 23 comparisons passed, and deliberate corruption triggered all 23 expected failures. Repeated runs reproduced the controller inputs and traces. Final thread state and all 32 MiB of final EE RAM matched stock in each accepted run. One Eigou 2 route differed at 30 intermediate RAM hashes. Two separate C04033 tests earned no credit. Mugen 1 had a one-byte mismatch and Eigou 2 diverged by one vsync at iteration 5,703 with different final RAM. A separate Mugen 1 run isolated and verified C04539.

Coverage is 20,547 of 32,393 pairs and 4,534 of 7,380 functions (61.44%).
58 distinct issues are recorded. Of 11,846 outstanding pairs, 10,948 have
no profile hit, 784 have incomplete returns, 19 have profile hits and
95 use host replacements. Private audit SHA-256
9bd6fc38cc94fcccc8379349ccabf147a6c757ae34b85e6122ada9de90685022

## Gameplay verification wave 358

Rewinding dialogue on Mugen 2 verified two calls to C04038 and one to Axl_ReleaseNodesFromIndex_C04525. Both 8,760-vsync runs reproduced every scripted input and trace sample. The stock replay matched the full trace, final thread state and all 32 MiB of final EE RAM. All three corruption controls failed as expected. The first Eigou 1 pilot stopped before its last three inputs and earned no credit. Mugen 1 and Eigou 2 reached gameplay without hitting either target.

Coverage is 20,533 of 32,393 pairs and 4,530 of 7,380 functions (61.38%).
56 distinct issues are recorded. Of 11,860 outstanding pairs, 10,963 have
no profile hit, 784 have incomplete returns, 18 have profile hits and
95 use host replacements. Private audit SHA-256
71d6a9caed83cf84d5030565cf1224874aa9a533974b644eb08de6be876617b9

## Gameplay verification wave 357

Rewinding dialogue on a scratch copy of a Zettai save verified two calls to C04038 and one to Axl_ReleaseNodesFromIndex_C04525. Two 10,440-vsync runs reproduced the same controller inputs and trace. The stock run matched every trace sample, final thread state and all 32 MiB of final EE RAM. The checker detected all three deliberately corrupted comparisons. The incomplete C04002 return and the profile hit for C04539 remain unverified.

Coverage is 20,531 of 32,393 pairs and 4,530 of 7,380 functions (61.38%).
56 distinct issues are recorded. Of 11,862 outstanding pairs, 10,970 have
no profile hit, 784 have incomplete returns, 13 have profile hits and
95 use host replacements. Private audit SHA-256
9dfa788ee4dfb7a899f9d1e3cb2852a7d16525fe693a09b7055041162fb355c6

## Gameplay verification wave 356

The Eigou 1 replay verified the last outstanding _sceMpegErrorBdec call across the five discs. The checker now accounts for one enabled channel 4 interrupt without a guest handler when IPU input DMA completes inside the logged 32-bit D_ENABLEW resume write. All 32,159,430 regression checks passed. Two 2,220-vsync runs reproduced the same inputs and trace, with 113 callback comparisons and one recovery comparison passing. Intentional corruption failed all 114 comparisons. The stock replay differed at one intermediate EE RAM hash. All other trace fields, final thread state and all 32 MiB of final EE RAM matched. Only the recovery pair adds coverage.

Coverage is 20,529 of 32,393 pairs and 4,530 of 7,380 functions (61.38%).
56 distinct issues are recorded. Of 11,864 outstanding pairs, 10,974 have
no profile hit, 783 have incomplete returns, 12 have profile hits and
95 use host replacements. Private audit SHA-256
d72e71ff5ceb642b98857e47636c32c8d8b09b47d6af9a1a55ccbe980404bdb8

## Gameplay verification wave 355

The checker now accounts for a synchronous IPU soft reset when the recorded control write matches and no interrupt handler ran. Selecting the restore callback exposed its command write for comparison. Seven calls to C05287 passed across Zettai, both Mugen discs and Eigou 2. Together with the restore callback, 546 calls matched and the controls caught all 546 injected errors. The full regression suite passed 32,159,430 checks. Pilot, repeat and corruption runs reproduced the same inputs and state traces on each accepted route. The original reference matched scene samples, timers and I/O memory. Full main memory hashes differed at 24 checkpoints. Final byte comparisons found only differences below the stack pointer, with identical thread snapshots. Eigou 1 remains open because its sampled error call crossed a scheduler boundary and the shorter replay did not reach it.

Coverage is 20,528 of 32,393 pairs and 4,529 of 7,380 functions (61.37%).
56 distinct issues are recorded. Of 11,865 outstanding pairs, 10,974 have
no profile hit, 783 have incomplete returns, 13 have profile hits and
95 use host replacements. Private audit SHA-256
4c6dc46d6e568ae8d5e5cbae63ed1c0ef61a3f0f11db90b29bb363f6fb415839

## MPEG conversion timing on all five discs

C05274 now uses the measured 184-cycle average, including callees. Its wait loop counts time the scheduler already spent processing DMA interrupts. Without that adjustment the profiled translation used 256 cycles per call. The new late-interrupt regression failed before the fix and passed afterward.

The five paired movie routes covered 343 conversions. All 5,094 scene samples and 133 I/O memory hashes matched. Main memory hashes differed at 36 checkpoints. At the end of each route the only differences were 10 bytes below the main thread's stack pointer. The full suite passed 32,159,430 checks. Lockstep discarded the suspended calls before comparison, so the corruption runs could not validate C05274. Coverage remains unchanged.

## Gameplay verification wave 353

Eight bonus menu replays on private copies of unlocked saves reproduced their recorded inputs and state traces. Nine sampled calls matched and the controls detected all nine injected errors. All nine function-disc pairs had lacked profile hits. C01151 passed on five discs, C01215 on Zettai and Eigou 2, and C01230 on Mugen 1 and Eigou 2. All three functions now have coverage on every applicable disc.

Coverage is 20,524 of 32,393 pairs and 4,529 of 7,380 functions (61.37%).
56 distinct issues are recorded. Of 11,869 outstanding pairs, 10,975 have
no profile hit, 783 have incomplete returns, 16 have profile hits and
95 use host replacements. Private audit SHA-256
d88e050798490c9c8a4f06e62435b4a0c71ef2e45451373c40f9b624e2926b79

## Gameplay verification wave 352

Eight staged battles and one stock Mugen 1 disc-transfer menu replay matched their input and state traces. All 2,415 sampled comparisons passed and controls detected every injected error. The 37 comparisons on new targets added 19 function-disc pairs and completed coverage for three functions. The menu test covers the calls observed during disc selection only.

Coverage is 20,515 of 32,393 pairs and 4,526 of 7,380 functions (61.33%).
56 distinct issues are recorded. Of 11,878 outstanding pairs, 10,984 have
no profile hit, 783 have incomplete returns, 16 have profile hits and
95 use host replacements. Private audit SHA-256
8ba256eb38a10e390b020cf0a6602f5dbe93d790500fda33f88d8d6539fb78f0

## Gameplay verification wave 351

Five staged battles and eight graphics startup scenarios passed repeat trace checks. The verifier matched 1,881 sampled calls and detected all 1,881 injected errors in the control runs. Of those comparisons, 43 covered 18 new function-disc pairs. Six functions reached coverage on every applicable disc.

Coverage is 20,496 of 32,393 pairs and 4,523 of 7,380 functions (61.29%).
53 distinct issues are recorded. Of 11,897 outstanding pairs, 10,987 have
no profile hit, 799 have incomplete returns, 16 have profile hits and
95 use host replacements. Private audit SHA-256
05d18ec570251d4973a6e97249c3fa0142c210c771133b4936a9804044047c21

## Gameplay verification wave 350

The verifier now replays changes that callbacks make to the upper half of t9. This resolved the vf5 discrepancy on Eigou 2 call 212. The battle trace matched the earlier run, and all 141 verifier tests and 32,159,425 regression checks passed.

Coverage is 20,478 of 32,393 pairs and 4,517 of 7,380 functions (61.21%).
53 distinct issues are recorded. Of 11,915 outstanding pairs, 10,987 have
no profile hit, 817 have incomplete returns, 16 have profile hits and
95 use host replacements. Private audit SHA-256
0020c7b616828e7a9045a6c089f08c130007ea6a1ce5eb9ad5d34070cfe3c33b

## Gameplay verification wave 349

Enabling the previously verified C04624 helper let both drawing routines return in an artificial battle. The repeat reproduced 68 controller inputs and the state trace. All 78 beam and 12 fading beam comparisons matched, and the control detected all 90 injected errors.

Coverage is 20,475 of 32,393 pairs and 4,516 of 7,380 functions (61.19%).
54 distinct issues are recorded. Of 11,918 outstanding pairs, 10,987 have
no profile hit, 820 have incomplete returns, 16 have profile hits and
95 use host replacements. Private audit SHA-256
85889afe2bdac47e5234c9bc54718c6a0866ac5eca938da3f6a4ebb470bee940

## Gameplay verification wave 348

Sampling every seventh call during an artificial battle yielded 22 complete comparisons for C07178. All matched on repeat and the control detected all 22 injected errors. The replay reproduced the pilot state trace and 210 controller events.

Coverage is 20,473 of 32,393 pairs and 4,514 of 7,380 functions (61.17%).
53 distinct issues are recorded. Of 11,920 outstanding pairs, 10,987 have
no profile hit, 822 have incomplete returns, 16 have profile hits and
95 use host replacements. Private audit SHA-256
2be8677473de3f67c42960c854fe816a2fe54f275c6eca41a191bbf42997f091

## Gameplay verification wave 347

C07177 now stores all three transformed endpoint coordinates before the collision probe. The original Mugen 2 failure passed isolated replay and all 32,159,425 regression checks passed.

Coverage is 20,472 of 32,393 pairs and 4,514 of 7,380 functions (61.17%).
53 distinct issues are recorded. Of 11,921 outstanding pairs, 10,987 have
no profile hit, 823 have incomplete returns, 16 have profile hits and
95 use host replacements. Private audit SHA-256
42fe0c93ac6f396e0e8a7c717e639ead88fc28ecd5d2ce58c86396837b139bfd

## Gameplay verification wave 346

Two artificial battle scenarios reproduced 195 and 210 controller events and their pilot state traces. Four sampled calls matched and all four injected errors were detected. Two functions reached coverage on every applicable disc.

Coverage is 20,470 of 32,393 pairs and 4,513 of 7,380 functions (61.15%).
54 distinct issues are recorded. Of 11,923 outstanding pairs, 10,988 have
no profile hit, 824 have incomplete returns, 16 have profile hits and
95 use host replacements. Private audit SHA-256
1b118cf4b86a10e5534c48d6354e5f08644def34645dea12cb36df568151789c

## Gameplay verification wave 345

Three battles on Eigou 1, Zettai and Mugen 2 selected all functions with no recorded profile hit on their respective discs. The scenarios used artificial starting positions and reduced charge requirements. The Zettai and Eigou 1 scenarios also lowered enemy shields. All repeats reproduced the pilot inputs and state traces. All 48 sampled calls matched and controls caught all 48 injected errors.

Coverage is 20,466 of 32,393 pairs and 4,511 of 7,380 functions (61.12%).
53 distinct issues are recorded. Of 11,927 outstanding pairs, 10,993 have
no profile hit, 823 have incomplete returns, 16 have profile hits and
95 use host replacements. Private audit SHA-256
1b4a025a01c5eee4d6965c46ed34d0eb01ac64d921ccff1b94b7eee7c221162b

## Gameplay verification wave 344

The extended Mugen 1 replay left battle and returned to combat. The remapped Eigou 2 run stayed in combat. A separate tutorial reproduced the controller sequence from a prior camera mismatch. Its saved failing case now passes and all three live tutorial calls matched. Each repeat reproduced its pilot trace and the controls caught all 23 injected errors.

Coverage is 20,443 of 32,393 pairs and 4,500 of 7,380 functions (60.98%).
53 distinct issues are recorded. Of 11,950 outstanding pairs, 11,019 have
no profile hit, 820 have incomplete returns, 16 have profile hits and
95 use host replacements. Private audit SHA-256
e152af2b51cbda8bd7b008d47a3255b9daf3a1163a413aaab827bcec9896ec56

## Gameplay verification wave 343

Three extended controller sequences added 13 distinct function and disc pairs. The Eigou 2 replay used a remapped Mugen 1 battle. Zettai and Eigou 1 used artificial starting positions, reduced charge requirements and lower enemy shields. The repeats reproduced all pilot inputs and state traces. All 33 sampled calls matched and the controls caught all 33 injected errors.

Coverage is 20,436 of 32,393 pairs and 4,496 of 7,380 functions (60.92%).
54 distinct issues are recorded. Of 11,957 outstanding pairs, 11,028 have
no profile hit, 818 have incomplete returns, 16 have profile hits and
95 use host replacements. Private audit SHA-256
09d2eb5b3ea575944ca7dbc47637572b2577f821576d21ba587aa6be0878c05f

## Gameplay verification wave 342

Zettai and Eigou 2 replays used a shortened mission timer, artificial starting positions and reduced charge requirements. The Eigou 2 scenario used a remapped Mugen 1 battle. Both repeats reproduced their pilot inputs and state traces and both controls detected the injected error.

Coverage is 20,423 of 32,393 pairs and 4,490 of 7,380 functions (60.84%).
54 distinct issues are recorded. Of 11,970 outstanding pairs, 11,041 have
no profile hit, 818 have incomplete returns, 16 have profile hits and
95 use host replacements. Private audit SHA-256
32f3588db92870d5eaf353f8ec744c570f56c8254ef790d30400f6c66df78c57

## Gameplay verification wave 341

Four replays across Mugen 1, Mugen 2 and Eigou 2 added 42 distinct function and disc pairs. The remapped Eigou 2 battle ran twice with different function selections. Removing the first 18 passes from the selection exposed seven additional functions. All four repeats reproduced their pilot inputs and state traces. All 76 sampled comparisons matched and controls caught all 76 injected errors.

Coverage is 20,421 of 32,393 pairs and 4,488 of 7,380 functions (60.81%).
54 distinct issues are recorded. Of 11,972 outstanding pairs, 11,043 have
no profile hit, 818 have incomplete returns, 16 have profile hits and
95 use host replacements. Private audit SHA-256
f45ed4511354a1344d6074c56d624f2c98293bbde728c1afb6c5d269886eda69

## Gameplay verification wave 340

Six battles across five discs used artificial starting distances and reduced special attack charge requirements. The Eigou 2 replay used a remapped Mugen 1 scenario. The second Zettai run excluded all twelve pairs verified in the first. Each repeat reproduced its pilot inputs and state trace. All 123 sampled calls matched and the controls detected all 123 injected errors.

Coverage is 20,379 of 32,393 pairs and 4,464 of 7,380 functions (60.49%).
54 distinct issues are recorded. Of 12,014 outstanding pairs, 11,085 have
no profile hit, 818 have incomplete returns, 16 have profile hits and
95 use host replacements. Private audit SHA-256
31dc03b23a7f0770e7842ddfd183249bbf5dbf9cfc66e77e1923ed54085f5348

## Gameplay verification wave 339

The distance calculation now preserves the anchor in vf4 and the accumulated squared distance vector in vf5. The previously failing capture matched after the fix. The full suite passed 32,159,401 checks, including register assertions on all five discs.

Coverage is 20,331 of 32,393 pairs and 4,450 of 7,380 functions (60.30%).
54 distinct issues are recorded. Of 12,062 outstanding pairs, 11,133 have
no profile hit, 818 have incomplete returns, 16 have profile hits and
95 use host replacements. Private audit SHA-256
85ed33d18afc488df3e71b20ca409f7600c0f78bea7ac6bada7350cf0b7d2b3a

## Gameplay verification wave 338

Five battles with six allies at staggered distances added 87 function and disc pairs. Each replay reproduced its pilot inputs and state trace. All 392 sampled calls matched and the controls detected all 392 injected errors. The Eigou 2 scenario used a remapped Mugen 1 battle. Six incomplete returns received no credit.

Coverage is 20,330 of 32,393 pairs and 4,450 of 7,380 functions (60.30%).
55 distinct issues are recorded. Of 12,063 outstanding pairs, 11,134 have
no profile hit, 818 have incomplete returns, 16 have profile hits and
95 use host replacements. Private audit SHA-256
50a8fe2e9cf89baccf4cde6f69ce8c763661a4ea0dc0c424e40a3a1bdea82ca3

## Gameplay verification wave 337

The moving effect now rerolls its own offsets instead of passing its target to C02022. C03041 preserves the scaled row in vf5 and C02086 normalizes the current direction by its length. All four archived register failures passed and both previous crash scenarios completed. The five-disc suite passed 32,159,391 checks. Eleven controlled battles repeated 49 comparisons and rejected all 49 deliberately corrupted results. Six previous issues closed.

Coverage is 20,243 of 32,393 pairs and 4,435 of 7,380 functions (60.09%).
54 distinct issues are recorded. Of 12,150 outstanding pairs, 11,227 have
no profile hit, 812 have incomplete returns, 16 have profile hits and
95 use host replacements. Private audit SHA-256
1c5145942d457b0894217889411c3ba76b5642db7ca2f2242d290062dbb293cd

## Gameplay verification wave 336

Six accepted battle runs added 164 function and disc pairs and completed 75 functions across applicable discs. Private scenarios changed starting orders, positions and charge thresholds. Both Eigou 2 runs used a Mugen 1 battle with remapped stage paths, one with additional combat settings. All 1,218 completed comparisons repeated with matching traces and all 1,218 deliberate errors were detected. Incomplete returns earned no credit. Earlier Zettai and Mugen 2 pilots exposed vector register mismatches in C03041 and C02086 and crashes in C02026 during C02019. Those pilots were excluded and the affected calls remain open.

Coverage is 20,216 of 32,393 pairs and 4,429 of 7,380 functions (60.01%).
60 distinct issues are recorded. Of 12,177 outstanding pairs, 11,254 have
no profile hit, 812 have incomplete returns, 16 have profile hits and
95 use host replacements. Private audit SHA-256
6357aaeaa814b1f04dd1220db2915162da13b00d97a9def78670d0f9e70f9347

## Gameplay verification wave 335

Seven private battle scenarios exercised all five discs using scripted commands, altered starting formations and lower special charge thresholds. Six scenarios on four discs passed repeat and corruption controls. They added 39 function and disc pairs and completed 20 functions across applicable discs, including salvo, counter and shot effects. All 583 completed comparisons passed and all 583 deliberate corruptions were detected. The Mugen 2 pilot yielded only incomplete returns and earned no credit.

Coverage is 20,052 of 32,393 pairs and 4,354 of 7,380 functions (59.00%).
54 distinct issues are recorded. Of 12,341 outstanding pairs, 11,422 have
no profile hit, 808 have incomplete returns, 16 have profile hits and
95 use host replacements. Private audit SHA-256
35f4d5110877903bff005ed3bcf4babe8984769811bfe4ee4613f9492242e8de

## Gameplay verification wave 334

Corrected the level-of-detail model calls in C03168 to use the signatures for virtual slots 5 and 7, the signed pointer adjustment and the original scratch registers. The archived Eigou 1 mismatch now passes. The five-disc suite passed 32,159,356 checks. The Eigou 1 battle passed all 298 completed comparisons. Private Eigou 2 and Mugen 1 scenarios changed starting orders, position and charge requirements, with an expanded weapon range on Mugen 1. They added seven sampled comparisons. All three battles repeated with matching traces and rejected all 305 deliberately corrupted comparisons. Incomplete returns earned no credit.

Coverage is 20,013 of 32,393 pairs and 4,334 of 7,380 functions (58.73%).
54 distinct issues are recorded. Of 12,380 outstanding pairs, 11,462 have
no profile hit, 807 have incomplete returns, 16 have profile hits and
95 use host replacements. Private audit SHA-256
10558615e0aa088e0d8829600f137f734c34fe0815a47ffc1999771a19c84cd2

## Gameplay verification wave 333

Eight private movie playlist routes on Zettai, Mugen 1 and both Eigou discs completed the remaining checks for C05051, C05288, C05289, C05841 and C05846. Each repeat reproduced the input recording and state trace. All 20 sampled comparisons matched and the controls detected all 20 injected errors.

Coverage is 20,006 of 32,393 pairs and 4,331 of 7,380 functions (58.69%).
55 distinct issues are recorded. Of 12,387 outstanding pairs, 11,471 have
no profile hit, 805 have incomplete returns, 16 have profile hits and
95 use host replacements. Private audit SHA-256
3cf4735ef2d317c59a53c9725fedafeed610b5738fe8d8feb1f101a8148c0589

## Gameplay verification wave 332

The diagnostic formatter now records the indirect character callback through its guest continuations. With the native formatter installed, sceSnprintf and _sceMpegError1 passed on Zettai and Mugen 2. All 32,159,282 regression checks passed. Four movie runs matched all ten completed comparisons and the controls detected all ten injected errors.

Coverage is 19,996 of 32,393 pairs and 4,326 of 7,380 functions (58.62%).
55 distinct issues are recorded. Of 12,397 outstanding pairs, 11,479 have
no profile hit, 808 have incomplete returns, 15 have profile hits and
95 use host replacements. Private audit SHA-256
1fa47e19408dedabfad05d7955e2e3f1abdcb9410652616a649715bc0d59e088

## Gameplay verification wave 331

The frame updater preserves the copied quadword in t9. Guided projectiles skip the lifetime update on impact and retain the original floating-point behavior during movement. All 32,159,282 regression checks and six archived failures passed. Mugen 1 matched 974 comparisons, including 12 for C03138. Mugen 2 matched 6,155 comparisons, including 119 for C07073 and 581 for C06844. Both controls caught every injected error.

Coverage is 19,992 of 32,393 pairs and 4,326 of 7,380 functions (58.62%).
58 distinct issues are recorded. Of 12,401 outstanding pairs, 11,483 have
no profile hit, 808 have incomplete returns, 15 have profile hits and
95 use host replacements. Private audit SHA-256
7b684d0116f03ae878b94ea3f1e44f4a2402d148862624463edefe7e7948cf00

## Gameplay verification wave 330

The collision update now passes the trail type in t0 and clears the alternate cost flag in t1. Both archived failures and all 32,159,273 regression checks passed. Two Mugen 2 battles matched on repeat, with 8,076 comparisons and 8,076 detected corruptions. The collision update accounted for 687 comparisons including the two historical call numbers.

Coverage is 19,991 of 32,393 pairs and 4,325 of 7,380 functions (58.60%).
59 distinct issues are recorded. Of 12,402 outstanding pairs, 11,484 have
no profile hit, 808 have incomplete returns, 15 have profile hits and
95 use host replacements. Private audit SHA-256
5255900a4fed05595b8443ef7d11a0db6396ff12e2ad03c7e2c9d7d03a1a9f64

## Gameplay verification wave 329

Combat effects now select the active scene through the scene array and use the separate vibration distance table. All 32,159,261 regression checks passed. The Mugen 1 pilot, repeat and corruption control reproduced 277 inputs and identical traces. All 534 sampled comparisons matched and the control caught every injected error. C02374 passed 35 comparisons. C01903 had incomplete returns and earned no credit.

Coverage is 19,990 of 32,393 pairs and 4,324 of 7,380 functions (58.59%).
59 distinct issues are recorded. Of 12,403 outstanding pairs, 11,485 have
no profile hit, 808 have incomplete returns, 15 have profile hits and
95 use host replacements. Private audit SHA-256
e1c36c0ea3acbf8244464ffd2748aada8c41cc0e194e66b249b79c9607def458

## Gameplay verification wave 328

The projectile update now preserves the first matrix row in t0 for the following sine calculation. All 32,159,243 regression checks and 16 archived failure cases passed. Two Eigou 1 battles repeated their controller inputs and traces on the rebuilt game. All 460 comparisons matched and the controls caught all 460 injected errors. Of these, 96 checked the projectile update, including all 64 calls that had previously failed. Six late RAM samples on the second route differed from the older build. The current runs agreed throughout.

Coverage is 19,989 of 32,393 pairs and 4,323 of 7,380 functions (58.58%).
60 distinct issues are recorded. Of 12,404 outstanding pairs, 11,486 have
no profile hit, 808 have incomplete returns, 15 have profile hits and
95 use host replacements. Private audit SHA-256
5083e940137308b90d65547d08cc93144e9303c2181291177cfa686469f09ad5

## Gameplay verification wave 327

Eight pilots covered battles on all five discs. The Mugen 2 battle reproduced 160 controller events and the original state trace. Its sampled model update dispatch matched on repeat and the control detected the injected error.

Coverage is 19,988 of 32,393 pairs and 4,323 of 7,380 functions (58.58%).
61 distinct issues are recorded. Of 12,405 outstanding pairs, 11,487 have
no profile hit, 808 have incomplete returns, 15 have profile hits and
95 use host replacements. Private audit SHA-256
a0fb725e28b68d90b49b68d579af650cd57021559fa42b42df77b0abf3fdf6b2

## Gameplay verification wave 326

Sixteen pilots yielded five routes with new comparisons across all five discs. Controller events and state traces repeated exactly. All 64 sampled comparisons matched and the controls detected all 64 injected errors. On Mugen 1 a change in battle inputs exposed 12 functions including model task creation, projected object filtering and rotated sprite drawing.

Coverage is 19,987 of 32,393 pairs and 4,322 of 7,380 functions (58.56%).
61 distinct issues are recorded. Of 12,406 outstanding pairs, 11,488 have
no profile hit, 808 have incomplete returns, 15 have profile hits and
95 use host replacements. Private audit SHA-256
fcc90b50cc81c1e6add3d9e0ab0306324ff602dc843298ca7b6193cda232f7fd

## Gameplay verification wave 325

Six battle routes screened previously unseen functions across all five discs. Four routes reproduced their recorded inputs and state traces. All 18 sampled comparisons passed, and the controls caught all 18 injected errors. The checks included team colour bars, timed effects, model updates and packet recording.

Coverage is 19,970 of 32,393 pairs and 4,315 of 7,380 functions (58.47%).
61 distinct issues are recorded. Of 12,423 outstanding pairs, 11,506 have
no profile hit, 807 have incomplete returns, 15 have profile hits and
95 use host replacements. Private audit SHA-256
f6cc41731e48d15e241e44233853c107e2c174353aad5634be3386aeba4269f9

## Gameplay verification wave 324

Five gameplay routes reproduced the original state traces and controller inputs. A private verifier followed registered sprite drawing blocks to the original caller. All 71 sampled calls matched on repeat, and the controls detected all 71 injected errors. Interpolation passed 61 comparisons on Mugen 1, four on Eigou 1 and one on Eigou 2. The unlock flag callback passed two comparisons on Zettai and three on Mugen 2.

Coverage is 19,957 of 32,393 pairs and 4,305 of 7,380 functions (58.33%).
61 distinct issues are recorded. Of 12,436 outstanding pairs, 11,522 have
no profile hit, 804 have incomplete returns, 15 have profile hits and
95 use host replacements. Private audit SHA-256
a651d891f4ad834c62013717a9f798f33a83f33c708b6db706075ca7f2d1a315

## Gameplay verification wave 323

Nine audited routes matched 185 sampled calls and detected all 185 injected errors. Five routes used a private verifier that followed the registered internal blocks of C02674 to the original caller. Controller recordings and traces matched the unchanged runtime on each disc. All 107 sampled lock-frame calls passed.

Coverage is 19,952 of 32,393 pairs and 4,303 of 7,380 functions (58.31%).
61 distinct issues are recorded. Of 12,441 outstanding pairs, 11,522 have
no profile hit, 809 have incomplete returns, 15 have profile hits and
95 use host replacements. Private audit SHA-256
3b72e73706f4ba4f11aa7cff958656caf9b34fdb8552bda5d599874ab343e08b

## Gameplay verification wave 322

Nine pilots tested longer button holds for battle controls. Six routes reproduced their controller inputs and game traces. All 50 comparisons matched and every injected error was detected. One Eigou 2 battle contributed 37 distinct pairs, including cockpit camera and targeting behavior.

Coverage is 19,916 of 32,393 pairs and 4,287 of 7,380 functions (58.09%).
61 distinct issues are recorded. Of 12,477 outstanding pairs, 11,554 have
no profile hit, 814 have incomplete returns, 14 have profile hits and
95 use host replacements. Private audit SHA-256
d819d2ca72b0f095b3effd8f3bba38e7cead0fb3ad2d349bb44d74f8acafc9cd

## Gameplay verification wave 321

Two Eigou 1 battle routes reproduced controller inputs and game traces. Five sampled calls matched, including the same narrow text drawing function on both routes. All five injected errors were detected. The four distinct pairs complete C01661, C01662 and C01713 on all applicable discs.

Coverage is 19,868 of 32,393 pairs and 4,253 of 7,380 functions (57.63%).
61 distinct issues are recorded. Of 12,525 outstanding pairs, 11,604 have
no profile hit, 813 have incomplete returns, 13 have profile hits and
95 use host replacements. Private audit SHA-256
64815aedf53138a7f8eb671c0d4ee28f0c50aa19591f0eda5589fa6ecf77e298

## Gameplay verification wave 320

Checked each proposed battle against its disc archive before running the eight eligible pilots. Five routes reproduced their controller inputs and traces across the pilot, repeat and injected-error runs. Zettai contributed 21 new pairs, Mugen 2 three and Eigou 2 two. The checker caught all 26 injected errors.

Coverage is 19,864 of 32,393 pairs and 4,250 of 7,380 functions (57.59%).
61 distinct issues are recorded. Of 12,529 outstanding pairs, 11,608 have
no profile hit, 813 have incomplete returns, 13 have profile hits and
95 use host replacements. Private audit SHA-256
c9bd9bcc9fb6b2b0a89c63e499a8dc58c983e025c0689e6aa0789cf258a6dfcc

## Gameplay verification wave 319

Six pilots led to three audited routes with 25 matching comparisons. Eigou 1 contributed eight new pairs, Eigou 2 seven and Zettai six. Matched controller inputs, repeat traces and injected-error checks confirmed each accepted route. The Zettai control finished independently after its controller exited and passed the same audit.

Coverage is 19,838 of 32,393 pairs and 4,243 of 7,380 functions (57.49%).
61 distinct issues are recorded. Of 12,555 outstanding pairs, 11,637 have
no profile hit, 810 have incomplete returns, 13 have profile hits and
95 use host replacements. Private audit SHA-256
f938f53c972e21a44c9b7eb7e64a16f62bd89f35b6c89fa22cb49374b1d6de69

## Gameplay verification wave 318

Six extended battle pilots across five discs led to four audited runs. Mugen 1 reached game-over and unit behaviors for 18 new pairs. Eigou 1 contributed four, Zettai three and Eigou 2 one. Each route reproduced its inputs and trace, and all 26 sampled comparisons passed their injected-error controls.

Coverage is 19,817 of 32,393 pairs and 4,237 of 7,380 functions (57.41%).
61 distinct issues are recorded. Of 12,576 outstanding pairs, 11,659 have
no profile hit, 809 have incomplete returns, 13 have profile hits and
95 use host replacements. Private audit SHA-256
da6beb47df098e100d13aabf20beb93327cf90556203d456cd3d4e5716161371

## Gameplay verification wave 317

Initialized the task position W to one, preserved the source W during vector addition and restored the mode-one selection clear in C02562. The five-disc build passed 32,159,225 checks. The Zettai and Eigou 1 routes reproduced their inputs and traces, matched both sampled calls and detected both injected errors.

Coverage is 19,791 of 32,393 pairs and 4,227 of 7,380 functions (57.28%).
61 distinct issues are recorded. Of 12,602 outstanding pairs, 11,686 have
no profile hit, 808 have incomplete returns, 13 have profile hits and
95 use host replacements. Private audit SHA-256
ca76519137e9797673e2d54f9c3e6e10d2adfe208763493dd5f147779fd0ca85

## Gameplay verification wave 316

Eleven pilots across five discs yielded three audited routes. Two Mugen 1 mission variants matched C01933 and C02840. The Eigou 1 route matched ten calls to C00503. All three repeated their inputs and traces and passed their corruption controls.

Coverage is 19,789 of 32,393 pairs and 4,225 of 7,380 functions (57.25%).
63 distinct issues are recorded. Of 12,604 outstanding pairs, 11,688 have
no profile hit, 808 have incomplete returns, 13 have profile hits and
95 use host replacements. Private audit SHA-256
83eac58c9681dee90b3af2a22fff19ed16ecbf280019ce55efc0fb8c33e33c9a

## Gameplay verification wave 315

Corrected voice indices in C02156 and C03066, preserved the vector accumulator and took the timer decrement from the parent task. Added timer regression checks for all three applicable discs. The five-disc build passed 32,159,155 checks. All three live routes reproduced controller inputs and game traces across the initial, repeat and corruption runs. All four sampled calls matched and the checker caught all four injected errors. The archived fixtures omit data needed to replay the corrected sound path offline.

Coverage is 19,786 of 32,393 pairs and 4,223 of 7,380 functions (57.22%).
63 distinct issues are recorded. Of 12,607 outstanding pairs, 11,692 have
no profile hit, 808 have incomplete returns, 12 have profile hits and
95 use host replacements. Private audit SHA-256
1798034c2745c03a2d8b6677fa6d0a544300f62fd882b21ff4dac912f8efc747

## Gameplay verification wave 314

Eight mission replays yielded four new pairs across three routes. The pilot, repeat and deliberate-error runs matched inputs and game traces on each accepted route. All four sampled calls matched and all four injected errors were detected. The builds match the tested baseline.

Coverage is 19,783 of 32,393 pairs and 4,222 of 7,380 functions (57.21%).
65 distinct issues are recorded. Of 12,610 outstanding pairs, 11,694 have
no profile hit, 808 have incomplete returns, 13 have profile hits and
95 use host replacements. Private audit SHA-256
1e4141dc68edb673e6890ff9f999e03147ad94671355fe2171c3d7f67a71ce18

## Gameplay verification wave 313

Screened eight missions and a separate timing variation. Zettai reproduced the same input and game trace on the pilot, repeat and corruption runs. The sampled collision effect matched, and the checker detected the injected error. The build matches the tested baseline.

Coverage is 19,779 of 32,393 pairs and 4,222 of 7,380 functions (57.21%).
65 distinct issues are recorded. Of 12,614 outstanding pairs, 11,699 have
no profile hit, 807 have incomplete returns, 13 have profile hits and
95 use host replacements. Private audit SHA-256
18bd55f3f2204d599f85016244ca8da814b01659d56698fd897a3837b103891b

## Gameplay verification wave 312

Eight mission replays screened previously unobserved functions. Three yielded new checks across Zettai, Mugen 2 and Eigou 2. Pilot, repeat and error-control runs reproduced the same controller input and game traces on each accepted route. All ten sampled calls matched and the checker detected all ten injected errors. The builds match the tested baseline.

Coverage is 19,778 of 32,393 pairs and 4,222 of 7,380 functions (57.21%).
64 distinct issues are recorded. Of 12,615 outstanding pairs, 11,701 have
no profile hit, 807 have incomplete returns, 12 have profile hits and
95 use host replacements. Private audit SHA-256
d35cce1f0926b2694c93727c2b79042b6ad243d575a33c71e04063e35372ab90

## Gameplay verification wave 311

Screened seven saved-game routes and six mission replays for previously unobserved functions. Six routes produced new matches. Repeated inputs and game traces matched across the initial, repeat and deliberate corruption runs. All 22 sampled comparisons passed and all 22 deliberate errors were detected. The five builds match the tested baseline.

Coverage is 19,771 of 32,393 pairs and 4,219 of 7,380 functions (57.17%).
64 distinct issues are recorded. Of 12,622 outstanding pairs, 11,708 have
no profile hit, 807 have incomplete returns, 12 have profile hits and
95 use host replacements. Private audit SHA-256
57fd7b318172276a638de5403d36be7449244716093d6da320bda0cdfb6a4119

## Gameplay verification wave 310

The Eigou 1 gallery replay checked all 2,092 calls to C01231. Its pilot, repeat and corruption control matched the stock trace and all 19 controller presses through 8,640 vertical syncs. Three blank-card battles added ten sampled comparisons on Zettai and both Mugen discs. The controls detected all 2,102 injected errors. The five-disc binaries match the previously tested suite.

Coverage is 19,751 of 32,393 pairs and 4,216 of 7,380 functions (57.13%).
64 distinct issues are recorded. Of 12,642 outstanding pairs, 11,737 have
no profile hit, 798 have incomplete returns, 12 have profile hits and
95 use host replacements. Private audit SHA-256
7c8b8b38eb61e624096f27a3512f3acbed8e62d9bbc8e656544e4abac8155dd8

## Gameplay verification wave 309

Six blank-card mission replays verified camera updates on both Eigou discs, texture loading on Zettai and Eigou 2, and projectile creation and cleanup on Zettai. Each pilot, repeat and error control matched on state traces and controller inputs. The repeats passed 39 sampled comparisons and the controls detected all 39 injected errors. The five-disc binaries match the previously tested suite.

Coverage is 19,740 of 32,393 pairs and 4,214 of 7,380 functions (57.10%).
62 distinct issues are recorded. Of 12,653 outstanding pairs, 11,751 have
no profile hit, 795 have incomplete returns, 12 have profile hits and
95 use host replacements. Private audit SHA-256
3ae9a13c227ecaf55ad30a9aafc43b06735ac14bd4e1e75336b2350c363ab30c

## Gameplay verification wave 308

Six blank-card missions compared 167 completed calls in the repeat runs. Each pilot, repeat and corruption control agreed on the controller inputs and state trace. The controls detected all 167 injected errors. Axl_BeginPrimitive now has gameplay coverage on all five discs. The same four new drawing routes also checked Axl_BuildMultitexBlock on Zettai and Mugen 2. The binaries match the previous five-disc test suite.

Coverage is 19,713 of 32,393 pairs and 4,202 of 7,380 functions (56.94%).
62 distinct issues are recorded. Of 12,680 outstanding pairs, 11,778 have
no profile hit, 795 have incomplete returns, 12 have profile hits and
95 use host replacements. Private audit SHA-256
1bfe16f6d7d89f392d1bdb1aa0489abecd448d0d275e2808f80dc3ca96a22a55

## Gameplay verification wave 307

Three blank-card replays of an Eigou 1 mission matched through 13,300 vertical syncs and 100 controller presses. The repeat passed all 19 completed comparisons across eight functions. The control detected all 19 injected errors. Of 1,320 calls to Axl_BeginPrimitive, the first was sampled and matched. The other four discs still need coverage for this function. The binaries match the previous five-disc test suite.

Coverage is 19,693 of 32,393 pairs and 4,190 of 7,380 functions (56.78%).
62 distinct issues are recorded. Of 12,700 outstanding pairs, 11,794 have
no profile hit, 799 have incomplete returns, 12 have profile hits and
95 use host replacements. Private audit SHA-256
a39ee410f4ab6e7a3d8c5b3d3285212debb082870dc48654a1c242028b95ce99

## Gameplay verification wave 306

An Eigou 1 prebattle save reached the tree cleanup and texture cache calls. The three sampled runs matched on state traces and 257 controller presses through battle entry at 22,080 vertical syncs. All 12 completed comparisons passed and the control detected 12 injected errors. The 39 incomplete returns were excluded. The Eigou 2 movie replay checked one stream state update. The reference, repeat, pilot and corruption control matched through 9,000 vertical syncs, and the injected error was detected. The executable hashes match the previous five-disc suite.

Coverage is 19,692 of 32,393 pairs and 4,190 of 7,380 functions (56.78%).
61 distinct issues are recorded. Of 12,701 outstanding pairs, 11,796 have
no profile hit, 799 have incomplete returns, 11 have profile hits and
95 use host replacements. Private audit SHA-256
c8d38c48e41169d645653bc3cfa94ec5f5235455336d5f2d359d3cbd1e793deb

## Gameplay verification wave 305

A successful forward-facing spawn clears the delta register before the cooldown subtraction. Preserving the full cooldown on this path fixed the recorded memory mismatch. The regression test reproduced six failures on the three applicable discs before the fix. All 690 focused checks, the full five-disc suite and the historical snapshot passed afterward. The previous broad run sampled 15 of 15,628 calls. Each focused live run checked all 15,632 calls on its own route, and the control detected all 15,632 injected errors. The reference, both comparisons and the control matched on state traces and controller inputs through 12,540 vertical syncs.

Coverage is 19,689 of 32,393 pairs and 4,188 of 7,380 functions (56.75%).
59 distinct issues are recorded. Of 12,704 outstanding pairs, 11,797 have
no profile hit, 801 have incomplete returns, 11 have profile hits and
95 use host replacements. Private audit SHA-256
0c362b0cabed6faafe4ed8c859376cc1e35947f011f96e5290b7cc84b4d7876e

## Gameplay verification wave 304

The directed shot now receives the target object as its third argument. The previous call passed the shooter's position address. The regression test caught six failures across three applicable discs. All 130 focused checks and the full five-disc suite passed after the fix. The original failing snapshot also passed. Both live comparisons matched all 60 calls and the corruption control detected all 60 injected errors. The reference, both comparisons and the control recorded identical state traces and controller inputs through 10,860 vertical syncs.

Coverage is 19,688 of 32,393 pairs and 4,188 of 7,380 functions (56.75%).
60 distinct issues are recorded. Of 12,705 outstanding pairs, 11,798 have
no profile hit, 801 have incomplete returns, 11 have profile hits and
95 use host replacements. Private audit SHA-256
dc83e4feb6e1a85f9804b90bca78672b61ce7d9635003a013b3bea66d77fb104

## Gameplay verification wave 303

The nested compare call now supplies its own return address when the timer code updates ErrorEPC. The regression test caught 80 wrong values across five discs before the change. All 5,755 focused checks and the full suite passed afterward. Two historical failures passed on replay. One alarm snapshot could not reproduce the original state and was excluded. Fresh Eigou 2 movie runs reproduced all three register mismatches before the fix. Afterward, each of three selections matched its repeated trace and controller inputs through 1,920 vertical syncs, including the corruption control. All 53 sampled comparisons passed and all 53 injected errors were detected. Incomplete returns received no credit.

Coverage is 19,687 of 32,393 pairs and 4,188 of 7,380 functions (56.75%).
61 distinct issues are recorded. Of 12,706 outstanding pairs, 11,799 have
no profile hit, 801 have incomplete returns, 11 have profile hits and
95 use host replacements. Private audit SHA-256
7b30c0ade05c81cc02c3ca80f7392cf333436b1d47aa64d819157684bc6d49bd

## Gameplay verification wave 302

The marked mode 3 sequence now starts its sound only when it initializes the vectors, and passes zero for the paired task flag. The new test caught six wrong flags across the three applicable discs before the fix. All 1,883 focused checks and the five-disc suite passed afterward. Two live Mugen 1 battle runs each matched 12,851 completed effect updates, with 27 incomplete calls excluded. All 12,851 injected errors were detected. The four state traces and input logs matched through 13,200 vertical syncs. A separate run supplied 96 replayable snapshots, including 24 held-out cases. Six prior failures passed on replay. One older snapshot could not reproduce its recorded state under the original game and was excluded. Sparse runs with differing traces received no credit.

Coverage is 19,678 of 32,393 pairs and 4,188 of 7,380 functions (56.75%).
64 distinct issues are recorded. Of 12,715 outstanding pairs, 11,812 have
no profile hit, 797 have incomplete returns, 11 have profile hits and
95 use host replacements. Private audit SHA-256
3c40d11930595996c89e76bccebce6ba41ab7f28e16be53063dc3cbd9d7ef77d

## Gameplay verification wave 301

Two effect types now check the unscaled distance limit. Mode 3 resets both shot counters when the target leaves range. The historical Eigou 1 failure passed on replay, along with 250 focused checks and the five-disc test suite. During the first battle, the pilot and independent repeat each matched 1,364 completed effect updates. Two incomplete calls earned no credit. The verifier caught all 1,364 injected errors. Controller inputs and state traces matched the reference through 8,340 vertical syncs in all four runs. Mugen 1 remains open because its replay diverged from the archived battle.

Coverage is 19,677 of 32,393 pairs and 4,187 of 7,380 functions (56.73%).
65 distinct issues are recorded. Of 12,716 outstanding pairs, 11,813 have
no profile hit, 797 have incomplete returns, 11 have profile hits and
95 use host replacements. Private audit SHA-256
e0b8ecccb70d9c6bb9dec0b8e4200c20e96e66e85c337d7b2245e48d9523dcf0

## Gameplay verification wave 300

The shot constructor now reads the Eigou 1 owner matrix at offset 0x870. The other two applicable discs use 0x780. Four previously failing saved calls passed after the repair, as did all 140 focused checks and the five-disc test suite. In a battle on a blank scratch card, both live comparison runs matched all three completed calls. The verifier excluded one incomplete invocation and caught all three injected errors. The reference, pilot, repeat and corruption runs matched the original route's controller input and state trace through 8,340 vertical syncs. The separate effect update C01926 remains open.

Coverage is 19,676 of 32,393 pairs and 4,187 of 7,380 functions (56.73%).
66 distinct issues are recorded. Of 12,717 outstanding pairs, 11,813 have
no profile hit, 797 have incomplete returns, 12 have profile hits and
95 use host replacements. Private audit SHA-256
ce52c6d75ab79a2e83d1b37c2facb27a2915dae4f2ad82fbcd5f99163f8e3c29

## Gameplay verification wave 299

The private verifier followed the registered blocks of the channel 3 DMA handler until the original interrupt returned to the scheduler. Each accepted call reached the zero return address assigned by the interrupt dispatcher. Movie and battle introduction scripts on blank scratch cards yielded 38 comparisons on Zettai, 16 on Mugen 1, 37 on Mugen 2, 30 on Eigou 1 and 16 on Eigou 2. All five state traces and controller logs matched across reference, pilot, repeat and corruption runs. The controls caught all 137 injected errors at the same completed calls. The other 137 invocations stopped before the return and earned no credit.

Coverage is 19,675 of 32,393 pairs and 4,186 of 7,380 functions (56.72%).
67 distinct issues are recorded. Of 12,718 outstanding pairs, 11,813 have
no profile hit, 797 have incomplete returns, 13 have profile hits and
95 use host replacements. Private audit SHA-256
6fcfc6644d9dc8a82d15bb21f81f80f41cfa2b893d84424bcce613ea0ed187b9

## Gameplay verification wave 298

The private verifier followed two registered continuations of the original picture coding extension routine and returned through the guest dispatcher. The earlier inline return changed four Zettai state samples and earned no credit. Six accepted movie and battle introduction routes on blank scratch cards matched their reference traces and controller events in pilot, repeat and corruption runs. Zettai passed 129 calls, Mugen 1 passed 17 and 95, Mugen 2 passed 128, Eigou 1 passed 91 and Eigou 2 passed 395. Every comparison reached the original return address. Controls detected all 855 injected errors. Two additional Eigou probes with incomplete returns earned no credit.

Coverage is 19,670 of 32,393 pairs and 4,185 of 7,380 functions (56.71%).
67 distinct issues are recorded. Of 12,723 outstanding pairs, 11,815 have
no profile hit, 802 have incomplete returns, 11 have profile hits and
95 use host replacements. Private audit SHA-256
f6e6c2dc7ef5f6f64716d0fb7078f5b82623427b7b25d3b2fd99b00e3f3b9dc3

## Gameplay verification wave 297

An isolated startup script and blank scratch card exercised the missing-file retry loop during fleet loading through frame 2,304. Disc layer searches and stream opening each passed 190 comparisons with checkpoint and IOP holds disabled. State traces and controller events matched across the reference, pilot, repeat and corruption runs. Controls detected all 380 injected errors. One incomplete stream call was excluded. The separate movie-path probe had one incomplete return and one thread switch, so neither call earned credit. These checks cover file handling during retries only.

Coverage is 19,665 of 32,393 pairs and 4,184 of 7,380 functions (56.69%).
67 distinct issues are recorded. Of 12,728 outstanding pairs, 11,816 have
no profile hit, 806 have incomplete returns, 11 have profile hits and
95 use host replacements. Private audit SHA-256
9ee27560549cb656fe5f649ba8a61d2e95940fc24a7feaaec766e3e3fa38150e

## Gameplay verification wave 296

Private startup scripts used blank scratch cards with checkpoint and IOP holds disabled. Movie event handling passed 16 comparisons on Mugen 1, 28 on Mugen 2 and 16 on Eigou 2 through frame 1,920. One incomplete return per disc was excluded. Eigou 2 passed 190 file searches through frame 2,304 during fleet loading. This checks startup only. State traces and controller events matched across the reference, pilot, repeat and corruption runs for each route. Controls detected all 250 injected errors. A separate grouped Mugen 2 test crashed in heap release. Neither isolated replay reproduced the crash or returned a comparable result. The issue remains open and those tests earned no credit.

Coverage is 19,663 of 32,393 pairs and 4,184 of 7,380 functions (56.69%).
67 distinct issues are recorded. Of 12,730 outstanding pairs, 11,816 have
no profile hit, 805 have incomplete returns, 14 have profile hits and
95 use host replacements. Private audit SHA-256
5c3ca24f7da140757deb4cbc2ef6ee01f1e5460ceff67e691cea97ed0d8896d7

## Gameplay verification wave 295

Private startup scripts and blank scratch cards reached one completed movie release per disc. The Zettai battle load used exact cycle charging. The Eigou 2 movie route ran with checkpoint and IOP holds disabled, still sampling every call. With exact charging enabled the same inputs reproduced a RAM divergence at frame 1,260. That diagnostic received no credit. On the accepted routes the reference, pilot, repeat and corruption runs matched in state traces and controller events through 3,600 and 1,920 frames respectively. Both corruption controls detected the injected change. One incomplete return on each disc was excluded.

Coverage is 19,659 of 32,393 pairs and 4,183 of 7,380 functions (56.68%).
66 distinct issues are recorded. Of 12,734 outstanding pairs, 11,816 have
no profile hit, 808 have incomplete returns, 15 have profile hits and
95 use host replacements. Private audit SHA-256
3a3884b928af1604784c12718e1e25263ea3b1f6fe7807e4fcbc15a7a2c37b13

## Gameplay verification wave 294

Three battle replays used private startup script shortcuts and blank scratch cards. The reference, pilot, repeat and corruption runs matched in controller input and state traces on each route. Mugen 1 passed 280 display-state calls, 274 vector calculations and five movie checks. Mugen 2 passed 640 display-state calls and 214 vector calculations. Eigou 1 passed 274 vector calculations. The controls detected all 1,687 injected changes. The accepted runs excluded 599 incomplete picture-header calls and 460 DMA calls interrupted by thread switches. An Eigou 2 diagnostic stalled during loading and was stopped. No diagnostic run earned credit.

Coverage is 19,657 of 32,393 pairs and 4,182 of 7,380 functions (56.67%).
66 distinct issues are recorded. Of 12,736 outstanding pairs, 11,819 have
no profile hit, 806 have incomplete returns, 16 have profile hits and
95 use host replacements. Private audit SHA-256
8be81fda32d0a88ad11e3f302dd88372412dd47e72f144dd2bfb9c4619f17722

## Gameplay verification wave 293

Eight private loading replays used disc-specific startup script shortcuts and blank scratch cards. Controller events and state traces matched the corresponding reference runs. The 2,400-frame Eigou 1 file test recorded one button press during loading, identical in all four runs. Four sound bank waits passed across Zettai, Mugen 1, Mugen 2 and Eigou 1. The Eigou 1 sound check used a longer 4,800-frame route. Twelve file opens passed across Zettai, Mugen 1 and both Eigou discs. Eigou 2 also passed one formatted output call. Controls caught all 17 injected changes. The audit excluded 948 incomplete returns. A separate diagnostic traced the last incomplete return in each of 11 Eigou 2 functions to a thread pause inside the original. That probe earned no credit.

Coverage is 19,651 of 32,393 pairs and 4,182 of 7,380 functions (56.67%).
66 distinct issues are recorded. Of 12,742 outstanding pairs, 11,829 have
no profile hit, 804 have incomplete returns, 14 have profile hits and
95 use host replacements. Private audit SHA-256
049f6bac435ecc84e98fc73630b1f918df4dac0d1b2b61c397187cb13d3ad42a

## Gameplay verification wave 292

A private harness exposed the tutorial menu option on a copied unlock save and selected stage 030300 at the loading transition because Eigou 2 lacks stage 010100. The original game file and battle routines stayed unchanged. The reference and monitored runs used the same setup. All 3,600 frames of trace data, controller events and saves matched across the four runs. One sound wait and seven model color comparisons passed. The controls caught all eight injected changes. The audit excluded 31 incomplete returns, including all calls to five other functions. This verifies the completed calls on the substituted stage only. The intended tutorial battle remains unverified.

Coverage is 19,642 of 32,393 pairs and 4,179 of 7,380 functions (56.63%).
66 distinct issues are recorded. Of 12,751 outstanding pairs, 11,829 have
no profile hit, 813 have incomplete returns, 14 have profile hits and
95 use host replacements. Private audit SHA-256
6ec09c702be019abd9b7d136024d5c91baec7845715d0fab601fec012cc1851c

## Gameplay verification wave 291

The original Eigou 2 title handler supports the tutorial action but its menu table omits it. A private test harness changed one menu byte in memory on both sides and used an unlocked scratch card. The original boot file and tutorial code were unchanged. The 2,520-frame runs reached scene 13 through the title screen. State traces, controller inputs and save files matched. The scene initializer passed once and two scene callbacks passed 546 times each. All 1,093 negative controls detected the injected changes. A longer probe requested a missing battle stage file and received no credit. This verifies the tutorial scene only, without establishing ordinary menu access or battle completion.

Coverage is 19,640 of 32,393 pairs and 4,178 of 7,380 functions (56.61%).
66 distinct issues are recorded. Of 12,753 outstanding pairs, 11,829 have
no profile hit, 815 have incomplete returns, 14 have profile hits and
95 use host replacements. Private audit SHA-256
dd60246af75d3a9b673b1e9768b1c9c5b4dacec3162148f76a741660892f9fd6

## Gameplay verification wave 290

Successive voice commands now use the argument registers left by the preceding blocking sound request. All 32,156,707 regression checks and three saved Eigou 2 calls passed, including both former failures. A private movie shortcut reached both calls live. The 1,920-frame Eigou 2 state trace and inputs matched stock, and both corruption controls failed as expected. Supplementary runs matched both calls on Mugen 1, Mugen 2 and Zettai. Both Mugen traces matched stock. On Zettai, three sound position readings differed by three units at frame 960. That difference persisted with checkpoint holding enabled. No supplementary run earned new credit.

Coverage is 19,637 of 32,393 pairs and 4,175 of 7,380 functions (56.57%).
66 distinct issues are recorded. Of 12,756 outstanding pairs, 11,832 have
no profile hit, 815 have incomplete returns, 14 have profile hits and
95 use host replacements. Private audit SHA-256
69893b55f89b1c8af3b59bb3fa687c9238e62349bb4064b60b48dd5f6efc6779

## Gameplay verification wave 289

Private movie shortcuts tested the 20 remaining profiled targets across five discs. Zettai reference display matched the stock trace and controller inputs through frame 1,920. One call completed and its corruption control failed as expected. The audit excluded 27 incomplete returns and a separate decoder thread switch. Four other pairs had only incomplete returns. The Eigou 2 sound buffer discrepancy from wave 177 reproduced on call two and again in isolated snapshot replay with the same replacement hooks. The separate Eigou 2 movie release test diverged from stock at frame 1,260 with checkpoint holding both enabled and disabled. Neither Eigou 2 result received credit.

Coverage is 19,636 of 32,393 pairs and 4,174 of 7,380 functions (56.56%).
66 distinct issues are recorded. Of 12,757 outstanding pairs, 11,832 have
no profile hit, 815 have incomplete returns, 15 have profile hits and
95 use host replacements. Private audit SHA-256
7e31bc0996e795a6b79650724d907dee48cc6f1ebd5f5c0081b7be673df9855b

## Gameplay verification wave 288

Seven replays matched stock state traces and controller inputs with checkpoints enabled throughout. Private mission shortcuts reached movie playback on Mugen 1 and Eigou 2 and resource loading on Mugen 1. The other runs covered heap and file cache activity on Eigou 1 and loading on Mugen 2 and Zettai. All 720 completed comparisons passed and the negative controls detected all 720 injected changes. The audit excluded 35 incomplete calls. Separate map probes had no complete returns. The Eigou 1 save test used a copied test card and diverged at frame 8,760 with both graphics configurations. Slot 01 differed in both tests, so neither received credit.

Coverage is 19,635 of 32,393 pairs and 4,174 of 7,380 functions (56.56%).
66 distinct issues are recorded. Of 12,758 outstanding pairs, 11,832 have
no profile hit, 811 have incomplete returns, 20 have profile hits and
95 use host replacements. Private audit SHA-256
f63065caedf82f9294c227451fcb05c50b613288b58128dbb5244120fc73f56d

## Gameplay verification wave 287

A character resource moving between slots must check the source slot before requesting another load. All five disc builds now test cases where only one slot matches. The full suite passed 32,156,707 checks. The original Eigou 1 dialogue mismatch reproduced on calls 38, 40 and 43. After the fix, eight saved dialogue snapshots and one Eigou 2 slot snapshot passed. Holding checkpoints changed a stack byte at frame 1,560, so that replay received no credit. With checkpoints enabled throughout, the 5,400-frame state trace and controller inputs matched stock. All 51 completed comparisons passed, including the three former failures. Corruption controls detected all 51 changes. Six incomplete calls received no credit.

Coverage is 19,626 of 32,393 pairs and 4,169 of 7,380 functions (56.49%).
68 distinct issues remain. Of 12,767 outstanding pairs, 11,836 have
no profile hit, 816 have incomplete returns, 20 have profile hits and
95 use host replacements. Private audit SHA-256
310d6d3a01638ac7315e5eedbe98914b9bcb0cabe8fdcd1fcfcd92af8a48d3f8

## Gameplay verification wave 286

Five replays matched the reference state traces and controller recordings. Private effect sequences on both Mugen discs checked 240 sound command calls. The stock Mugen 1 disc-transfer menu checked 2,323 calls, and two shorter runs checked 652 nested calls separately. Corruption controls detected all 3,215 deliberate changes. Five incomplete calls received no credit, including the only call to C01435. The menu tests do not establish a successful physical disc swap. The effect sequences on Zettai and both Eigou discs produced no new checks, and the Eigou 1 startup did not reach the same menu.

Coverage is 19,625 of 32,393 pairs and 4,168 of 7,380 functions (56.48%).
69 distinct issues remain. Of 12,768 outstanding pairs, 11,837 have
no profile hit, 816 have incomplete returns, 20 have profile hits and
95 use host replacements. Private audit SHA-256
6c258b9970d1166abff218fadf11ef42327e6b6497387372046e4cd94079547d

## Gameplay verification wave 285

Eight controlled replays matched the reference state traces and controller inputs. Eigou 1 ship movement passed 247 comparisons. Eigou 2 map and deck routes passed 16, including four comparisons on pairs also exercised by the other route. Mugen 2 floor changes and room selections passed 141 comparisons. Repeated hits counted only once toward coverage. All 404 deliberate corruptions were detected. These tests launched ship events directly. Eigou 2 used private test overlays with event scripts checked byte for byte against Mugen 1. The results cover the functions exercised under those conditions and do not establish normal story progression. Two earlier deck probes with missing dependencies received no credit.

Coverage is 19,612 of 32,393 pairs and 4,167 of 7,380 functions (56.46%).
69 distinct issues remain. Of 12,781 outstanding pairs, 11,851 have
no profile hit, 815 have incomplete returns, 20 have profile hits and
95 use host replacements. Private audit SHA-256
6743c23b228d61da2393eb7e9fbc8c93555cfd68ea1a842b027ea31eeac81a3b

## Gameplay verification wave 284

Three isolated gameplay routes matched the stock state traces and controller recordings. The Eigou 1 resource loader completed three comparisons, the Eigou 2 combat update completed 300, and two Mugen 1 deck functions completed seven. Corruption controls caught all 310 changes. Six incomplete load calls and one incomplete combat call received no credit. The longer Eigou 1 selection and isolated heap startup showed timing and memory discrepancies. Two resource loader probes on Zettai and Mugen 2 also differed from stock. These four selections remain excluded, as do Eigou 2 map and deck routes that requested scripts missing from that disc.

Coverage is 19,594 of 32,393 pairs and 4,159 of 7,380 functions (56.36%).
69 distinct issues remain. Of 12,799 outstanding pairs, 11,869 have
no profile hit, 815 have incomplete returns, 20 have profile hits and
95 use host replacements. Private audit SHA-256
4f8509d553d97622e060bc72f09ecd37668ddeb50c4f514187e17607d1d5602e

## Gameplay verification wave 283

The corrected replay clock verified the Zettai history transition that had failed exact cycle accounting. The 10,200-frame run reproduced the earlier trace and inputs. On Zettai and Mugen 2, separate settings replays checked one vibration command and six controller writes per disc. Private instrumentation exposed direct tail jumps to the verifier. All five cases matched stock traces and input logs, and the negative controls caught all 15 corruptions. The Mugen 1 history transition still lacks a complete comparison.

Coverage is 19,590 of 32,393 pairs and 4,158 of 7,380 functions (56.34%).
65 distinct issues remain. Of 12,803 outstanding pairs, 11,871 have
no profile hit, 817 have incomplete returns, 20 have profile hits and
95 use host replacements. Private audit SHA-256
472ddab90d6eed6c5ebeb1c01a76dd2f9e7305ea759d0b955c8f16125dbb8bda

## Gameplay verification wave 282

The private verifier was charging guest time twice when a native replay dispatched a host replacement. A narrow change keeps the original charge and still checks the replayed effects. With the old verifier, all 42 startup checks across Zettai and Mugen 1 failed. The corrected five-disc batch verified five heap initialization calls and 40 Mugen 1 controller writes. Each repeat matched the uninstrumented stock trace and input log through frame 1,800. Corruption controls caught all 45 changes. The combined Mugen 1 battle now matches stock with exact charging and detects all 36 corruptions. Ordinary timing still differs at frame 2,760, so that run remains excluded.

Coverage is 19,585 of 32,393 pairs and 4,156 of 7,380 functions (56.31%).
66 distinct issues remain. Of 12,808 outstanding pairs, 11,876 have
no profile hit, 817 have incomplete returns, 20 have profile hits and
95 use host replacements. Private audit SHA-256
6527abc27d25cea79d9b67673220835cae0a0f3ce5efe584a77e1b7711421495

## Gameplay verification wave 281

Six combat profiles across five discs led to a Mugen 1 callback that read a host result from a void display handler. Preserving the guest return register cleared 23 of 36 mismatches. With the original handler, the wrapper passed all 36 calls in two runs through frame 4,800 and matched the stock trace and inputs. The control detected all 36 corruptions. With both natives installed, the earlier tutorial route matched stock twice and caught all six corruptions. The combined battle still differed in two RAM bytes at frame 2,760. Exact timing restored the trace but reported 24 extra EE cycles on the first call. Both combined battle runs are excluded. All 32,156,677 regression checks passed.

Coverage is 19,579 of 32,393 pairs and 4,155 of 7,380 functions (56.30%).
67 distinct issues remain. Of 12,814 outstanding pairs, 11,882 have
no profile hit, 817 have incomplete returns, 20 have profile hits and
95 use host replacements. Private audit SHA-256
c336aac2091ca4784f16404b524b1f592122a167d87766f2a6a186c6d9cfbf01

## Gameplay verification wave 280

Five movie replays exposed 17 previously unprofiled function-disc pairs. Isolated Common_CallbackStart checks passed twice per disc on Mugen 1 and Eigou 2. Repeat runs matched stock traces and input recordings, and the controls detected all four corrupted results. Decoder probes lost samples to thread switches on three discs. A combined Eigou 2 probe and an Eigou 1 heap probe diverged from stock. An extended Eigou 1 replay with skip inputs produced no callback sample. These diagnostics earned no credit.

Coverage is 19,578 of 32,393 pairs and 4,154 of 7,380 functions (56.29%).
67 distinct issues remain. Of 12,815 outstanding pairs, 11,883 have
no profile hit, 817 have incomplete returns, 20 have profile hits and
95 use host replacements. Private audit SHA-256
00e1096291cf99d5590d5b44bd3db52bd1593630f4d92826e7938c23970b9839

## Gameplay verification wave 279

The movie startup replay exercised Sce_RpcCallWord three times. Both positive runs matched stock state and recorded inputs, and the negative control caught all three altered results. This covers the helper during startup only. A separate two-argument battle fixture requested a null movie filename. Restoring the original three-argument battle command took the replay into combat and matched stock through 2,650 frames. Neither diagnostic route earned additional credit.

Coverage is 19,576 of 32,393 pairs and 4,154 of 7,380 functions (56.29%).
67 distinct issues remain. Of 12,817 outstanding pairs, 11,900 have
no profile hit, 817 have incomplete returns, 5 have profile hits and
95 use host replacements. Private audit SHA-256
f3802bd3fdd251fc3e6ab6fb43e21d0fbba7893b1f1c0137a0527ba1d3b0efff

## Gameplay verification wave 278

A new Eigou 1 battle replay checked 60 STSF relocations. Movie setup ran once each on Mugen 1 and Eigou 2, and the Eigou 2 startup path yielded 382 character searches. All 444 comparisons passed. Each accepted replay matched its stock state trace and recorded inputs, and the corruption controls caught all 444 altered results. The Eigou 2 startup tests cover initialization and path handling only. Three other startup probes differed from stock and one dropped all samples on thread switches. Additional profiling exposed ten previously unobserved function-disc pairs. Profile hits alone earned no verification credit.

Coverage is 19,575 of 32,393 pairs and 4,153 of 7,380 functions (56.27%).
67 distinct issues remain. Of 12,818 outstanding pairs, 11,900 have
no profile hit, 817 have incomplete returns, 6 have profile hits and
95 use host replacements. Private audit SHA-256
e314a56d04f83b1a7e5b6f35a42d0489515d449f33053b97e6d528800778928b

## Gameplay verification wave 277

The private verifier routed the Zettai bit update at the actual entry following its leading no-op and checked 256 calls, completing this function across five discs. Two map routes each checked 21 record comparisons at a stride of 101. Battle routes checked every file-set relocation on Zettai (65), Mugen 2 (73) and Eigou 2 (83). All 519 comparisons passed. Each accepted replay matched its stock input recording and state trace, and the corruption controls detected all altered results. Seven other probes differed from stock and received no credit. Eigou 1 file relocation remains open. Its last battle probe diverged at the same iteration with and without the checkpoint hold.

Coverage is 19,571 of 32,393 pairs and 4,151 of 7,380 functions (56.25%).
67 distinct issues remain. Of 12,822 outstanding pairs, 11,911 have
no profile hit, 816 have incomplete returns, 0 have profile hits and
95 use host replacements. Private audit SHA-256
ca3eea73d9083dc70cc0df0826a0c00f11cde611f40227e7d0866127fcec63c4

## Gameplay verification wave 276

The private harness followed the original guest blocks to their actual returns for 256 bit updates on each Mugen and Eigou disc and 64 STSF file-set relocations in the Mugen 1 options replay. All 1,088 comparisons passed. Repeat replays matched stock input recordings and state traces, and every deliberately altered result was detected. A separate 66-call Mugen 1 menu replay was excluded because the sample at vsync 2,100 differed from stock by eight EE cycles and one IOP cycle. The excluded trace and control evidence are retained privately.

Coverage is 19,565 of 32,393 pairs and 4,150 of 7,380 functions (56.23%).
67 distinct issues remain. Of 12,828 outstanding pairs, 11,912 have
no profile hit, 821 have incomplete returns, 0 have profile hits and
95 use host replacements. Private audit SHA-256
aeb444ea9c1528baab1dd8f4e3f10a284bcfb47e996028888c28fd20bcb3c003

## Gameplay verification wave 275

In the initial Zettai replay, all 79 observed VM word writes stopped at an internal block boundary. The private comparison harness now follows the original guest continuation for this function under the same thread and recording guards. It requires a real return to the caller. The five audited scene replays checked 402 calls, 86 on Eigou 1 and 79 on each other disc. Each repeat matched its probe, stock input recording and state trace. The corruption controls caught all 402 altered results. Calls that parked their thread in the broader diagnostic runs received no credit.

Coverage is 19,560 of 32,393 pairs and 4,150 of 7,380 functions (56.23%).
67 distinct issues remain. Of 12,833 outstanding pairs, 11,912 have
no profile hit, 826 have incomplete returns, 0 have profile hits and
95 use host replacements. Private audit SHA-256
b59c0c9438678ed28f8007298ad918c39a064fd4771a30e6da721032131f1425

## Gameplay verification wave 274

Across five discs, 27 probes yielded 20 accepted replay groups. Accepted groups requested comparison on every call. Two Zettai buffer flushes crossed thread switches and were dropped, leaving 569 checked flushes on that disc. All 20,723 comparisons passed, and corruption controls detected every altered result. Each accepted replay matched its stock input recording and full state trace. Scripted scenes exercised model construction, character effects, screen shake and history records with active sound channels. Isolated playback checks covered image processor synchronization, buffer flushing and two ring-buffer helpers. Together the two ring-buffer helpers accounted for 9,974 calls on Mugen 1 and 9,974 on Eigou 2. Five broader playback probes and a separate Eigou 2 transfer probe differed from stock and were excluded. The Eigou 2 battle probe reached combat without exercising any selected helper.

Coverage is 19,555 of 32,393 pairs and 4,149 of 7,380 functions (56.22%).
67 distinct issues remain. Of 12,838 outstanding pairs, 11,912 have
no profile hit, 831 have incomplete returns, 0 have profile hits and
95 use host replacements. Private audit SHA-256
f59878640605552eb4a5ef413608d20c919c1400161dbf0041c9753539845684

## Gameplay verification wave 273

Across all five discs, 33 probes yielded 17 accepted replay groups. All 13,233 comparisons passed and the corruption controls detected every altered result. Private builds routed selected direct tail calls through the existing dispatch table. Every checked call in the isolated dialogue and state-clearing groups was compared, and their input recordings and full traces matched the stock controls. Speaker, character and text-formatting replays sampled every 1,009 calls. The combined selection changed RAM and timing checkpoints on all five discs and was excluded. On Zettai, the two startup calls reproduced the full discrepancy. Heap initialization charged eight extra EE cycles during the exact-charge check and remains unverified.

Coverage is 19,517 of 32,393 pairs and 4,139 of 7,380 functions (56.08%).
61 distinct issues remain. Of 12,876 outstanding pairs, 11,950 have
no profile hit, 831 have incomplete returns, 0 have profile hits and
95 use host replacements. Private audit SHA-256
cba2341a750c85e299da0484eb7e2489c1b115ba7f21d05b7a6c55c3b5e44260

## Gameplay verification wave 272

Across all five discs, 28 probes used private event scripts and blank scratch cards. The 20 accepted replay groups passed 79 comparisons and detected every deliberately corrupted result. Opening dialogue history after choosing answers reached text, icon and list helpers. Longer input windows let slower scenes receive the same controls. The combined Mugen 1 scene showed a guest RAM difference at vsync 1380 under both sparse and full sampling. Both combined runs were excluded. Separate full checks of the cache wrapper and material effects matched the reference trace, as did a separate file cancellation replay. Other accepted groups sampled every 1,009 calls. The combined discrepancy remains open.

Coverage is 19,483 of 32,393 pairs and 4,132 of 7,380 functions (55.99%).
55 distinct issues remain. Of 12,910 outstanding pairs, 11,984 have
no profile hit, 831 have incomplete returns, 0 have profile hits and
95 use host replacements. Private audit SHA-256
b0ae40f2dbeee425120d0b2f3763f26f699811a7853ae6680117981a454fae46

## Gameplay verification wave 271

Thirty-one probes used private event scripts and blank scratch cards across five discs. Twenty-four replay groups contributed 1,267 comparisons. All matched, and the corruption controls caught every altered result. Reordering events and checking their helpers separately reached additional sound, panel, particle and menu functions. The two Eigou menu handlers were compared on every call, 1,202 on disc 1 and 17 on disc 2. Both full traces and the separate menu lookup replays matched the replacement-only references. The two sparse menu-handler runs differed in guest RAM and were excluded. Those discrepancies remain open. Other accepted routes sampled every 1,009 calls.

Coverage is 19,423 of 32,393 pairs and 4,101 of 7,380 functions (55.57%).
54 distinct issues remain. Of 12,970 outstanding pairs, 12,044 have
no profile hit, 831 have incomplete returns, 0 have profile hits and
95 use host replacements. Private audit SHA-256
152bed5c4b966ca0801a24a7b9893916ab1daf1061eefa83c31c7d0f4340d8ef

## Gameplay verification wave 270

Twenty-nine probes used private launch scripts and scratch cards across all five discs. Thirteen replay groups passed 596 comparisons and caught all 596 altered results in corruption controls. These included every call in a 137-flag test and all 435 animated-bar calls across two discs. Those animated-bar runs matched reference traces with just the required host replacements. Sparse checks of that routine had transient RAM differences at seven checkpoints on Eigou 2 and two on Zettai. Both discrepancies remain open and the sparse runs were excluded. Other groups sampled every 1,009 calls. Repeating the Eigou 2 transition without the outer routine exposed six more drawing helpers. Three incomplete returns received no credit.

Coverage is 19,374 of 32,393 pairs and 4,079 of 7,380 functions (55.27%).
52 distinct issues remain. Of 13,019 outstanding pairs, 12,093 have
no profile hit, 831 have incomplete returns, 0 have profile hits and
95 use host replacements. Private audit SHA-256
2505ae66e6297bf8e4d5ab513cb4b954d41b069de7571a2d9c5fc72efed93e20

## Gameplay verification wave 269

Sixteen probes across all five discs used private launch scripts and blank scratch cards. Four routes yielded new comparisons. The two Mugen 1 battles exercised a memory copy and a model-slot move. Screen transitions reached material lookup on Mugen 2 and Eigou 1 and background-model cleanup on Eigou 1. Sampling every 1,009 calls yielded 53 matching comparisons. Repeats matched the probe traces and controller recordings, and the corruption controls caught all 53 altered results. Three other probes reached routines with incomplete returns. Those received no credit. The model-slot move remains unverified on Eigou 2.

Coverage is 19,347 of 32,393 pairs and 4,068 of 7,380 functions (55.12%).
50 distinct issues remain. Of 13,046 outstanding pairs, 12,123 have
no profile hit, 828 have incomplete returns, 0 have profile hits and
95 use host replacements. Private audit SHA-256
1568d51c810b8d81761517f968569a51ec222dae47f9bf1082cedea9164e7a46

## Gameplay verification wave 268

Two MPEG reference routines now perform their 64-bit scratchpad reads through the runtime in guest instruction order. All 32,156,647 regression checks passed. Five scripted playback groups matched stock traces after the private verifier accounted for eight scheduler cycles at each resumed loop block. Two additional groups exercised volume controls on Zettai and Mugen 2. Sampling was every 1,009 calls except for the Eigou 1 image replay, which used 10,009. Negative controls detected all 25 altered results. Fourteen comparisons earned new credit. Eleven other comparisons came from two Eigou 1 routines that still diverge when sampled more frequently. These and a separate Eigou 2 interaction remain open.

Coverage is 19,342 of 32,393 pairs and 4,065 of 7,380 functions (55.08%).
50 distinct issues remain. Of 13,051 outstanding pairs, 12,131 have
no profile hit, 825 have incomplete returns, 0 have profile hits and
95 use host replacements. Private audit SHA-256
bd6d1050d78ff4212cd3c487591a5e32683950c372531700e34eaa4b94e704fb

## Gameplay verification wave 267

Eighteen scripted playback groups passed 74 sampled comparisons and detected all 74 deliberately altered results. Picture and slice decoding passed on all five discs. Fifteen groups matched stock controls, including two separate Eigou 2 image checks. Three broader groups reproduced the same input recordings and state traces on repeat runs. The private boot override entered movie playback directly. Sampling was every 1,009 invocations except for the Eigou 1 slice replay, which sampled one of 7,710 calls at an interval of 10,009. Seven later samples dropped in a separate run remain unverified. Combined image checks diverged from stock on both Eigou discs. Both isolated Eigou 1 checks also diverged. Those runs and two Mugen 1 scratchpad read mismatches earned no credit.

Coverage is 19,330 of 32,393 pairs and 4,061 of 7,380 functions (55.03%).
52 distinct issues remain. Of 13,063 outstanding pairs, 12,141 have
no profile hit, 827 have incomplete returns, 0 have profile hits and
95 use host replacements. Private audit SHA-256
031ec94180320a6c3136f71e6baf428c5297b06758a7f177e1919958f7707157

## Gameplay verification wave 266

Eleven scripted replay groups across five discs passed 407 comparisons with sampling every 1,009 invocations. Each group reproduced its input recording and state trace with the same selection of functions. Five decoder groups also matched stock runtime controls. Negative controls detected all 407 deliberately altered results. The private boot override entered movie playback directly. Nine incomplete returns earned no credit. Separate runs exposed a missing MPEG error callback on Zettai and Mugen 2 and register differences in three Eigou 2 timer functions. All five discrepancies remain open.

Coverage is 19,301 of 32,393 pairs and 4,050 of 7,380 functions (54.88%).
47 distinct issues remain. Of 13,092 outstanding pairs, 12,167 have
no profile hit, 830 have incomplete returns, 0 have profile hits and
95 use host replacements. Private audit SHA-256
3a97ff1428bb27cff9f55d5cd0c59ba0bb157b4ae5008c4bfcb323ae05af95ae

## Gameplay verification wave 265

The IPU idle wait now reserves the original 160-byte guest stack frame so the no-data callback receives its argument at the correct address. In a Mugen 1 comparison the only final RAM difference between builds was a saved return address in an unused stack slot. The rebuilt game passed 32,156,647 regression checks and 2,309 separate sampled wait comparisons. The private verifier followed four original dispatch steps to the header reader’s return on every disc. Five header replays and two broader playback runs passed 451 comparisons. All matched their same-build control traces and input recordings. Negative controls detected 447 altered results. Sampling every 1,009 invocations covers only the observed calls.

Coverage is 19,248 of 32,393 pairs and 4,026 of 7,380 functions (54.55%).
42 distinct issues remain. Of 13,145 outstanding pairs, 12,224 have
no profile hit, 826 have incomplete returns, 0 have profile hits and
95 use host replacements. Private audit SHA-256
15986b98812f749cf330e4a8166b4180a196cb8d31435d562d1f046bc1875e41

## Gameplay verification wave 264

Twenty scripted playback replays passed 37 sampled comparisons across five discs. Each matched its paired stock control recording and state trace byte for byte. Private instrumentation accounted for synchronous IPU and DMA notifications during recorded effects. Three Eigou 1 samples with additional command values were dropped and received credit only on separate completed runs. Three negative controls rejected all five changed results. The sample interval was 1,009 invocations. A separate header-reader diagnostic exposed a callback stack pointer discrepancy. That experiment and its candidate fix are excluded from these totals.

Coverage is 19,172 of 32,393 pairs and 3,982 of 7,380 functions (53.96%).
42 distinct issues remain. Of 13,221 outstanding pairs, 12,298 have
no profile hit, 826 have incomplete returns, 2 have profile hits and
95 use host replacements. Private audit SHA-256
870877569be420165ad8a8e6795edfc2566c277ea015f21d2860833efa7ac13c

## Gameplay verification wave 263

Fourteen private scripted playback runs passed 101 sampled comparisons. The movie opening routine ran separately from its callees on all five discs. Three further groups on Mugen 1, Zettai and Eigou 2 checked preparation, decoder setup, sound transfer and playback. Each replay matched its stock control input recording and state trace byte for byte. The verifier compared transfer descriptors and payloads of 2,048, 3,072 or 7,168 bytes. Two samples with extra notifications were excluded and the affected function passed in separate runs. Negative controls on Mugen 1 and Zettai detected all 23 deliberate changes. Sampling every 1,009 invocations establishes agreement for those calls only.

Coverage is 19,142 of 32,393 pairs and 3,976 of 7,380 functions (53.88%).
42 distinct issues remain. Of 13,251 outstanding pairs, 12,316 have
no profile hit, 826 have incomplete returns, 14 have profile hits and
95 use host replacements. Private audit SHA-256
54e24415ba6dd7a2f02a8ddd99f2b01fe17f91b14236f65ed81646d679cd3e14

## Gameplay verification wave 262

Six paired replays on Mugen 2 and Eigou 1 passed 1,346 comparisons, including 1,320 reference image transfers. Private boot scripts started movie playback with sampling every 1,009 invocations. The verifier accounted for synchronous IPU and DMA notifications during recorded effects and compared sound transfer descriptors and payloads. All six input recordings and state traces matched their stock controls. One Eigou 1 sample with an extra interrupt was excluded. A separate replay checked that function. Three negative controls detected all 44 deliberately changed results.

Coverage is 19,099 of 32,393 pairs and 3,962 of 7,380 functions (53.69%).
42 distinct issues remain. Of 13,294 outstanding pairs, 12,358 have
no profile hit, 826 have incomplete returns, 15 have profile hits and
95 use host replacements. Private audit SHA-256
5fca150e729d1f47d4082458195bd0639ddf9a8c774c7b6803c5ff7b3464b076

## Gameplay verification wave 261

Twenty-five paired startup replays checked the reset transfer, reset and reboot callers, module loading and controller startup. The private verifier compared each descriptor and all 104 packet bytes and checked that the masked channel 5 notification remained pending at replay. Replaying an already recorded host call no longer charged a second dispatch. The zero-argument sceSifStopDma entry still uses the runtime's unimplemented syscall fallback, so these comparisons establish agreement with that runtime only. All accepted controller recordings and state traces matched their controls. Zettai negative runs detected four changed returns, a changed memory byte and a separate change to the last recorded packet byte. Preliminary diagnostics were excluded.

Coverage is 19,074 of 32,393 pairs and 3,962 of 7,380 functions (53.69%).
42 distinct issues remain. Of 13,319 outstanding pairs, 12,358 have
no profile hit, 826 have incomplete returns, 40 have profile hits and
95 use host replacements. Private audit SHA-256
17dc03102ee31baa8b76ed7f84dcc0c137b6f90aa53259c9f35b385670c581c1

## Gameplay verification wave 260

Thirty paired startup and title replays verified the texture manager and its caller, graphics setup, DMA sends, queued graphics lists and display flips. The private verifier followed terminal callbacks and checked the GS finish interrupt in the enclosing initialization call. It attributed handler-free graphics transfer notifications only to the corresponding recorded channel start. For the VIF1 transfers it checked that the same interrupt stayed queued across each comparison. All accepted recordings and state traces matched the stock controls. Six Zettai negative controls detected 905 altered returns or saved registers. Short trials with too few recorded inputs and the separate display-system initialization probe were excluded.

Coverage is 19,049 of 32,393 pairs and 3,957 of 7,380 functions (53.62%).
42 distinct issues remain. Of 13,344 outstanding pairs, 12,358 have
no profile hit, 826 have incomplete returns, 65 have profile hits and
95 use host replacements. Private audit SHA-256
0a805facda653b9d7dbec263cbfff61706e99e2b819433feafffd76137233f1c

## Gameplay verification wave 259

Thirty paired startup replays checked two terminal writes per selection on each of five discs. The private verifier followed both guest callbacks, kept the parent memory comparison open across the child calls and checked the return through each selected layer. For fflush the indirect stream write had to reach its caller before recording its result. The number of suspended continuations varied by disc. The accepted runs matched stock controller recordings, state traces and terminal messages. Six Zettai negative controls detected all twelve altered return values. These checks cover the observed startup writes only. Preliminary verifier trials were excluded.

Coverage is 19,019 of 32,393 pairs and 3,951 of 7,380 functions (53.54%).
42 distinct issues remain. Of 13,374 outstanding pairs, 12,358 have
no profile hit, 837 have incomplete returns, 84 have profile hits and
95 use host replacements. Private audit SHA-256
73813ac76a2f6983e446a7e5e12fc49d94eb1fff01c154c28279caf41231f412

## Gameplay verification wave 258

Ten paired replays verified InitSystemCallTableAddress, InitAlarm, InitTLBFunctions and _InitSys on all five discs. The private verifier followed each suspended call through its guest handler and checked the final return and effects. The parent routine recorded 56 effects per disc, including five guest overrides. An initial comparison counted an unused register as a second argument to GetOsdConfigParam. Both display configuration handlers take one pointer. The corrected verifier detected a deliberate pointer change, three altered memory writes and an altered return. All accepted controller recordings and state traces matched their controls. Preliminary runs with mixed selections were excluded.

Coverage is 18,989 of 32,393 pairs and 3,945 of 7,380 functions (53.46%).
42 distinct issues remain. Of 13,404 outstanding pairs, 12,358 have
no profile hit, 867 have incomplete returns, 84 have profile hits and
95 use host replacements. Private audit SHA-256
6846df4ab605d75269d44111462f23eb293a5da721a94cc8b965a48e0ce9a5c9

## Gameplay verification wave 257

Five paired startup replays checked ten FindAddress calls and fifteen calls to the two Sce_Copy wrappers. The verifier followed the guest syscall override through suspension, recorded its effects once and replayed them for the native caller. It checked the first matching address for each lookup and compared the destination bytes with the source for each copy. The live return registers, memory, controller inputs and state traces matched their controls. All five deliberate return errors were detected on Zettai. Only the three callers received credit.

Coverage is 18,969 of 32,393 pairs and 3,941 of 7,380 functions (53.40%).
42 distinct issues remain. Of 13,424 outstanding pairs, 12,358 have
no profile hit, 887 have incomplete returns, 84 have profile hits and
95 use host replacements. Private audit SHA-256
565b7de600dde4ba456b6e3006d8a74c246586fbef4d25189492407a1a0144b9

## Gameplay verification wave 256

Five paired replays checked 1,062 successful memory-card calls across all discs. These included 986 sceMcGetInfo calls, 49 sceMcGetDir calls, nine sceMcChdir calls and 18 sceMcGetEntSpace calls. The verifier compared outgoing buffers, callback effects, live return registers and memory. Controller recordings and state traces matched all five controls. Two deliberate-error runs revealed that saving failure examples charged the game clock again. The corrected verifier checks that the clock stays fixed during evidence collection. It detected all 283 deliberate return errors on Zettai and preserved the reference trace. Repeated runs and the host RPC implementation received no additional credit.

Coverage is 18,954 of 32,393 pairs and 3,938 of 7,380 functions (53.36%).
42 distinct issues remain. Of 13,439 outstanding pairs, 12,358 have
no profile hit, 902 have incomplete returns, 84 have profile hits and
95 use host replacements. Private audit SHA-256
3500d4857ba28a1f76ce8693e5259fe85cfe97bcd1476759a89a1f35ab162d2f

## Gameplay verification wave 255

Five paired replays checked 99 completed calls across C05345, sceMcRead and sceMcClose. A private verifier tracked each parent through its RPC callback, compared the outgoing buffer and replayed the recorded effects. It checked the copied return against the live registers and memory. An initial Zettai diagnostic double-counted eight cycles on each replayed dispatch. Restricting that charge to the original dispatch removed the discrepancy. All five controller recordings and state traces matched their controls, including the extended Eigou 2 route. All 24 deliberate return corruptions were detected. These checks cover successful calls with the host RPC service. The host service itself received no credit.

Coverage is 18,934 of 32,393 pairs and 3,934 of 7,380 functions (53.31%).
42 distinct issues remain. Of 13,459 outstanding pairs, 12,358 have
no profile hit, 922 have incomplete returns, 84 have profile hits and
95 use host replacements. Private audit SHA-256
c4cc280ad2317fe8a8de9966e3d5aef87b2b439e123457475943543e6b64d46e

## Gameplay verification wave 254

Verified 33 memory-card read alignment callbacks (C05349) across all five discs, including an extended Eigou 2 replay. These calls exercised only zero-length alignment copies. The verifier caught all eight deliberate corruptions. Restored the DMA interrupt handler's dispatcher boundary and recorded the measured zero internal cycle charge on each disc. With comparison disabled, the corrected handler matched reference inputs and state traces for 1,200 frames on each disc and 3,600 frames on Mugen 1 and Eigou 2. Separate comparisons passed for 875 DMA calls and all 33 card callbacks. The five disc suites passed 32,156,647 checks. All 898 runtime tests and the sound suite passed. Repeat runs earned no extra credit.

Coverage is 18,919 of 32,393 pairs and 3,931 of 7,380 functions (53.27%).
42 distinct issues remain. Of 13,474 outstanding pairs, 12,358 have
no profile hit, 937 have incomplete returns, 84 have profile hits and
95 use host replacements. Private audit SHA-256
9067d76c7ff991ab5d618ffc4ad66de1a48b4a6ba6445404b0fd4c6c0bd8f8c8

## Gameplay verification wave 253

Five paired startup replays verified 875 calls to Common_DmaTagInterrupt_C04572 in exact-charge mode. The verifier recorded the separate continuation's hardware store without applying it, checked the native body's effects and return link, then matched the actual live write and callback return. All controller and state traces matched the stock controls. All 87 deliberate return corruptions were detected. Separate diagnostics found that the native body leaves the program counter at its entry until the wrapper returns, and that the full stock wrapper uses the fallback 16-cycle charge. The original handler spent zero cycles internally. An isolated Zettai wrapper with the measured zero charge passed 175 comparisons and matched its control. The stock mean charge remains unchanged. This batch verifies the exact-charge path only. Eight newly reached memory-card pairs returned incompletely and received no credit.

Coverage is 18,914 of 32,393 pairs and 3,930 of 7,380 functions (53.25%).
42 distinct issues remain. Of 13,479 outstanding pairs, 12,358 have
no profile hit, 942 have incomplete returns, 84 have profile hits and
95 use host replacements. Private audit SHA-256
77226a555f4d6cd095424739768fd52dada15047df954b3d20c9afdbe0870250

## Gameplay verification wave 252

Ten paired startup replays verified 25 calls to Common_KCopy_C05986, Common_KCopy_C06045 and Sce_kFindAddress_C05964. The private verifier ran the original loop blocks on temporary state, checked native registers at each dispatcher boundary, and restored the original entry block's output before the live scheduler continued. On each live callback return, registers, copied bytes and loop checkpoint counts matched the temporary execution. Totals were 3,390 words copied and 188,470 taken loop back edges. Controller recordings and state traces matched the stock controls on every disc. Two negative runs detected all four deliberately altered return values. The observed searches found both addresses. Empty copies and unsuccessful searches remain outside this batch.

Coverage is 18,909 of 32,393 pairs and 3,929 of 7,380 functions (53.24%).
42 distinct issues remain. Of 13,484 outstanding pairs, 12,366 have
no profile hit, 939 have incomplete returns, 84 have profile hits and
95 use host replacements. Private audit SHA-256
6347e037edf2116f45c21cc7e3b385ec8f4348b44b66fd347ea03437dd35b81c

## Gameplay verification wave 251

Five paired startup replays verified seven calls to Axl_MapPluginSelector_C04936 on the path returning 4. A private verifier recorded the original eight-cycle checkpoint, replayed its result once, compared the register state at the dispatch boundary and checked the separate return block on a register copy. The live game retained its original dispatcher passes. All five controller recordings and state traces matched their stock controls. Deliberately changing the return value to 5 produced a mismatch. The first diagnostic verifier double-charged the checkpoint and was excluded. A short input recording on Eigou 2 was repeated with earlier inputs. Other selector values remain untested by this batch.

Coverage is 18,894 of 32,393 pairs and 3,926 of 7,380 functions (53.20%).
42 distinct issues remain. Of 13,499 outstanding pairs, 12,366 have
no profile hit, 954 have incomplete returns, 84 have profile hits and
95 use host replacements. Private audit SHA-256
9ee1f4251934bcac7fd27011ff41dc9bf2c79e7bea11264bedf514695fd7d3c6

## Gameplay verification wave 250

Five paired replays verified 1,336 calls to C00822. A private verifier executed the separately registered return instruction on a register copy while the live game continued through the original dispatcher. The same stock game binaries and controller scripts produced identical full state traces with the regular verifier. Eigou 2 used a private script shortcut. A negative control caught all three deliberate memory differences. Earlier experiments that changed scheduling or aborted were excluded. The separate benchmark combined 13 compatible startup runs into five and reproduced all 66 previously checked calls across 16 pairs without adding duplicate credit. Historical route indexing identified 841 candidate pairs across 187 routes for follow-up. Prior hits alone receive no credit.

Coverage is 18,889 of 32,393 pairs and 3,925 of 7,380 functions (53.18%).
42 distinct issues remain. Of 13,504 outstanding pairs, 12,366 have
no profile hit, 959 have incomplete returns, 84 have profile hits and
95 use host replacements. Private audit SHA-256
d2158abf0006232ac2d36083855f49dea2d4d1ca3f2edce7cf72317b882f1a9b

## Gameplay verification wave 249

Fourteen stock replays passed 75 comparisons across five discs. Of 2,250 calls in these replays, 2,175 had incomplete returns and received no credit. The longer Eigou 1 story route completed nine resource load comparisons. Eigou 2 memory card stepping remained incomplete on alternate cards and a script-assisted save route. All diagnostic builds were excluded, including a stalled Eigou 2 scan. In separate voice-enabled Eigou 1 tests, all ten history calls paused during the sound RPC. Native and original replays differed at one of 167 RAM checkpoints. Paired snapshots localized the difference to four bytes below the main thread stack pointer at vsync 9,720. Voice-enabled playback remains open. The stock binary and runtime hashes matched the previous regression run of 32,156,647 checks.

Coverage is 18,884 of 32,393 pairs and 3,924 of 7,380 functions (53.17%).
42 distinct issues remain. Of 13,509 outstanding pairs, 12,366 have
no profile hit, 964 have incomplete returns, 84 have profile hits and
95 use host replacements. Private audit SHA-256
421766422d3d2babbb132c95508bbab760aea666394c56b982d0ea278019f596

## Gameplay verification wave 248

Two private replays passed 20 comparisons. On a copied Eigou 1 save with the voice setting disabled, C03642 returned and matched ten times. The first recorded sample confirmed the setting in guest memory. The control omitted C03642 from the comparison set and matched the full state trace and all 38 inputs. The original voice-enabled route still has incomplete returns and audible playback remains unverified. The stock binary and runtime hashes matched the previous regression run of 32,156,647 checks.

Coverage is 18,867 of 32,393 pairs and 3,919 of 7,380 functions (53.10%).
41 distinct issues remain. Of 13,526 outstanding pairs, 12,366 have
no profile hit, 981 have incomplete returns, 84 have profile hits and
95 use host replacements. Private audit SHA-256
f05d8e5e3d5fb61c8fc6c6bb11fe5b58f690b65d1600bf7ad91a2305fd5ee677

## Gameplay verification wave 247

Five replays on copied saves passed 10,383 comparisons. Zettai reached the history playback routine. Both Eigou discs verified the scrolling helper on two routes each, counting each disc once. Twelve Eigou 1 playback calls across two runs had incomplete returns and received no credit. Two other attempts recorded no target calls and were excluded. The stock binary and runtime hashes matched the previous regression run of 32,156,647 checks.

Coverage is 18,866 of 32,393 pairs and 3,918 of 7,380 functions (53.09%).
41 distinct issues remain. Of 13,527 outstanding pairs, 12,366 have
no profile hit, 982 have incomplete returns, 84 have profile hits and
95 use host replacements. Private audit SHA-256
25cf2b69ec508c3e4a4cd875398896dd366098d6ca7d024398eafe01398447f4

## Gameplay verification wave 246

Seven replays across four discs passed 11,538 comparisons. Two pairs of Zettai history runs matched while opening and scrolling on a copied save. Private dispatch builds matched their stock controls in Eigou 1 and Eigou 2 battles reached by script shortcuts and in Mugen 1 Score Attack on a copied save. Two incomplete calls received no credit. Excluded diagnostics exposed a Zettai history transition timing mismatch, one Mugen 1 battle RAM difference, and an Eigou 1 save thumbnail difference against two identical stock controls. The menu-only control matched without saving. The stock binary and runtime hashes matched the previous regression run of 32,156,647 checks.

Coverage is 18,863 of 32,393 pairs and 3,917 of 7,380 functions (53.08%).
41 distinct issues remain. Of 13,530 outstanding pairs, 12,369 have
no profile hit, 982 have incomplete returns, 84 have profile hits and
95 use host replacements. Private audit SHA-256
5fa7dc90af5371f1ccb786f3abf9b20ac803bd4d320b155afea56668e39f71ba

## Gameplay verification wave 245

Twelve replays on five discs passed 45,096 comparisons, including 40,311 for newly verified pairs. Eight story runs used private builds that routed selected direct tail calls through the existing dispatch table. Each matched its stock control trace and recorded inputs byte for byte. The longer Mugen 2 run completed 2,876 C05686 checks and dropped three incomplete calls. The other four runs covered Eigou 1 combat cleanup on a copied save, Mugen 1 battle 9-2 and movie playback on Mugen 2 and Eigou 1. The latter three used private boot script shortcuts. Rejected runs exposed an Eigou 1 C03751 memory mismatch, a Mugen 1 C05004 cycle mismatch and an Eigou 1 C00725 RAM trace difference. All three remain open. The stock binaries and runtime hashes matched the previous regression run of 32,156,647 checks.

Coverage is 18,849 of 32,393 pairs and 3,906 of 7,380 functions (52.93%).
38 distinct issues remain. Of 13,544 outstanding pairs, 12,381 have
no profile hit, 984 have incomplete returns, 84 have profile hits and
95 use host replacements. Private audit SHA-256
463ae0dd66208c8137274bc9aeb9b8fdbafbb05c348a260776f14559f2f3d86d

## Gameplay verification wave 244

Eight replays on five discs passed 122 comparisons. Eigou 2 reached results and entered another battle without a skip. Eigou 1 returned directly to the bonus menu. Zettai used a battle skip and the port settings overlay to reach the rematch. Mugen 2 also exercised the stock story on a blank card. Ten incomplete returns received no credit. Separate Mugen 1 tutorial diagnostics were excluded because enabling C00584 changed RAM snapshots despite matching local comparisons for C02613. Exact timing restored the control trace but yielded no completed checks for that routine. Runtime and executable hashes matched the preceding regression run of 32,156,647 checks.

Coverage is 18,798 of 32,393 pairs and 3,893 of 7,380 functions (52.75%).
35 distinct issues remain. Of 13,595 outstanding pairs, 12,424 have
no profile hit, 989 have incomplete returns, 87 have profile hits and
95 use host replacements. Private audit SHA-256
a86550555819253884d80352e87ba7fec5274b4d286591026523046e0ec271c0

## Gameplay verification wave 243

Five replays on copied saves passed 1,080 comparisons without battle skips. Both Eigou 2 replays entered results at vsync 15,962 and verified additional score display routines. The transition alone does not establish a victory. Eigou 1 and both Mugen discs covered combat effects, collision checks and rendering. The private audit matched each passing pair to its runtime count and saved sample. Five incomplete returns received no credit. A Zettai run yielded no new comparisons and was excluded. Runtime and executable hashes matched the preceding regression run of 32,156,647 checks.

Coverage is 18,751 of 32,393 pairs and 3,870 of 7,380 functions (52.44%).
34 distinct issues remain. Of 13,642 outstanding pairs, 12,481 have
no profile hit, 979 have incomplete returns, 87 have profile hits and
95 use host replacements. Private audit SHA-256
1c1a5cac9eb21986eabbdf2a4a72e6941a22649b25bed5d52272dfcab889be33

## Gameplay verification wave 242

Nine replays on copied saves passed 3,973 comparisons. Five used controller scripts without a battle skip, one on each disc. Eigou 2 progressed from combat to results at vsync 15,962 without a skip. The trace does not establish a victory. These runs covered camera movement, projectile and impact effects, rendering, and object cleanup. Three additional runs used the battle skip and settings overlay to check results on Zettai and both Mugen discs. A separate Eigou 2 skip attempt stayed in combat. Fourteen incomplete returns received no credit. A startup probe lost all samples to thread switches and was excluded. Runtime and executable hashes matched the preceding regression run of 32,156,647 checks.

Coverage is 18,661 of 32,393 pairs and 3,843 of 7,380 functions (52.07%).
34 distinct issues remain. Of 13,732 outstanding pairs, 12,576 have
no profile hit, 974 have incomplete returns, 87 have profile hits and
95 use host replacements. Private audit SHA-256
96678ee288dc7b43b38250ab203ec408555ca0b739ff8e7f7113ca2a7d75ebc0

## Gameplay verification wave 241

Three replays on copied saves passed 727 comparisons. Zettai and both Mugen discs reached Score Attack results after a battle skip with the port settings overlay open during the transition. Pausing controller input let the Mugen score counters run through their animations. The checks also covered model cleanup, camera calculations and controller routines. One incomplete return received no credit. No normal victory is claimed. Eigou attempts produced no new comparisons and a Mugen display startup failure was excluded. Runtime and executable hashes matched the preceding regression run of 32,156,647 checks.

Coverage is 18,515 of 32,393 pairs and 3,789 of 7,380 functions (51.34%).
34 distinct issues remain. Of 13,878 outstanding pairs, 12,736 have
no profile hit, 960 have incomplete returns, 87 have profile hits and
95 use host replacements. Private audit SHA-256
e83abdaa0e9f27a4683012dcc2d468c6da729a1ee638463bf65cff50946d5c5f

## Gameplay verification wave 240

Five replays on copied saves passed 306 comparisons. Both Mugen discs reached the Score Attack results screen and returned to selection after a battle skip. A second pass on each disc exposed calls inside previously checked routines. The port settings overlay was open during the transition. Eigou 1 entered combat after pilot confirmation and added one selection routine. Neither Eigou disc reached results, and no normal victory is claimed. Twelve unverified pairs received no credit. Runtime and executable hashes matched the preceding regression run of 32,156,647 checks.

Coverage is 18,495 of 32,393 pairs and 3,782 of 7,380 functions (51.25%).
34 distinct issues remain. Of 13,898 outstanding pairs, 12,757 have
no profile hit, 959 have incomplete returns, 87 have profile hits and
95 use host replacements. Private audit SHA-256
4b5f2fef2aeccdb3927baae0cf36311a74af946aa5f5af420acfa653040bc90d

## Gameplay verification wave 239

Five replays on copied saves passed 334 comparisons. Three Zettai runs reached the Score Attack results screen and returned to selection after a battle skip. Opening the port settings during the transition avoided a crash in the host overlay. Eigou 2 covered controller input and beam effects without a skip. The focused beam replay ended before a rendering assertion seen in a longer attempt. These runs do not establish a normal victory. Excluded runs included the stalled Eigou 2 attempt, three host crashes and a Zettai battle manager mismatch in C01642. Twelve unverified pairs in accepted runs received no credit. Runtime and executable hashes matched the preceding regression run of 32,156,647 checks.

Coverage is 18,401 of 32,393 pairs and 3,761 of 7,380 functions (50.96%).
34 distinct issues remain. Of 13,992 outstanding pairs, 12,863 have
no profile hit, 947 have incomplete returns, 87 have profile hits and
95 use host replacements. Private audit SHA-256
11c37fc1cc6f9dfd89adc92f8a18c525a6429f2d6169b9204e0f3876c0484e2b

## Gameplay verification wave 238

Six replays on four discs passed 146 comparisons. Direct battle scripts exercised effects and model updates. Zettai returned to story dialogue. A copied save unlocked the Eigou 2 bonus menu and reached Score Attack combat. The replays used the battle skip command, so they provide no evidence of a normal victory or the Score Attack results screen. A separate script verified a flag update. Four incomplete returns received no credit. The runtime and executable hashes matched the previous regression run of 32,156,647 checks.

Coverage is 18,293 of 32,393 pairs and 3,754 of 7,380 functions (50.87%).
33 distinct issues remain. Of 14,100 outstanding pairs, 12,983 have
no profile hit, 935 have incomplete returns, 87 have profile hits and
95 use host replacements. Private audit SHA-256
2fbfe616f0acbb65576248117727352f49b6e6afba2d68674f63cd4dd7c7321f

## Gameplay verification wave 237

The gallery now checks the pending selection before polling the child, finishes exhausted selections on the following tick, and only starts music for a valid selection. The original failing Mugen 1 snapshot now passes. Live capture confirmed the same state transition on call 57 instead of 83. Thirteen accepted replays matched 914 calls, including gallery updates on all five discs, save-slot naming and music fades. Separate offline diagnostics replayed 56 of 57 Mugen 1 calls. One needed a game callback and received no offline credit. Two incomplete filter tests were excluded. The rebuilt suite passed 32,156,647 checks across all discs.

Coverage is 18,265 of 32,393 pairs and 3,745 of 7,380 functions (50.75%).
33 distinct issues remain. Of 14,128 outstanding pairs, 13,015 have
no profile hit, 931 have incomplete returns, 87 have profile hits and
95 use host replacements. Private audit SHA-256
fc92a23233fc56d8f58d295fd528e3e730b497aaa7b037749caeeb15914b0010

## Gameplay verification wave 236

Ten accepted replays across five discs matched 61 calls during gallery transitions and character effect positioning. The initial Mugen 1 gallery run exposed a mismatch in C01348 on call 83. It was excluded and the transition was retested with that routine handled by the original game. A filter route with a missing scene script and a material animation run with no new checks contributed no coverage. Unchanged sources and matching build hashes support reuse of the prior 32,156,637 passing regression checks.

Coverage is 18,254 of 32,393 pairs and 3,742 of 7,380 functions (50.70%).
34 distinct issues remain. Of 14,139 outstanding pairs, 13,026 have
no profile hit, 931 have incomplete returns, 87 have profile hits and
95 use host replacements. Private audit SHA-256
7eb9f21bf9b95dd3f549a20d00cd809e99263dc6f55aef802f9db4d0910829e4

## Gameplay verification wave 235

Across all five discs, 31 live replays matched 264 calls. Private scripts exercised random ranges, volume fades, scene flags, input settings, and interface start and polling. A replay that requested a missing scene script was excluded. Separate clean runs verified its successful calls. Post-effect selection (C04044) had incomplete returns on all five discs and received no credit. Unchanged sources and matching build hashes support reuse of the prior 32,156,637 passing regression checks.

Coverage is 18,209 of 32,393 pairs and 3,730 of 7,380 functions (50.54%).
33 distinct issues remain. Of 14,184 outstanding pairs, 13,071 have
no profile hit, 931 have incomplete returns, 87 have profile hits and
95 use host replacements. Private audit SHA-256
59231c4e61c34f9ae3b53cd7452021359e491b5b3060a0ce3902bb26fea14b79

## Gameplay verification wave 234

Across all five discs, 35 live replays matched 1,772 calls. Private test scripts invoked chapter endings, moved scrolling and transition events earlier, and shortened waits to reach cleanup. Separate replays checked nested text measurement and vector destruction. These targeted tests do not cover uninterrupted endings. Runtime and native sources were unchanged, so the prior 32,156,637 passing regression checks were reused after checking build hashes.

Coverage is 18,137 of 32,393 pairs and 3,713 of 7,380 functions (50.31%).
33 distinct issues remain. Of 14,256 outstanding pairs, 13,143 have
no profile hit, 931 have incomplete returns, 87 have profile hits and
95 use host replacements. Private audit SHA-256
8f5fbeb785b5e589b1bb1f370e1936aded3d7bc93086a7ae213b6888a8a60a2a

## Gameplay verification wave 233

Gameplay verification passed 50% across all applicable discs. Thirty accepted runs produced 1,392 matching comparisons on the five discs. The tests exercised story choices, system menus, chapter-ending events, text parsing and drawing, and sound commands. Successive runs selected the routines called by previously checked functions. Three captures without the chapter script name in recorded guest memory were excluded, and their repeat runs supplied that evidence. Thirteen pairs without a completed comparison received no credit. The executable hashes match the build that passed 32,156,637 regression checks.

Coverage is 18,067 of 32,393 pairs and 3,699 of 7,380 functions (50.12%).
33 distinct issues remain. Of 14,326 outstanding pairs, 13,213 have
no profile hit, 931 have incomplete returns, 87 have profile hits and
95 use host replacements. Private audit SHA-256
cd265de4cb0ce39a4a44dc179ca41ba7f58ed74c4018dbb1db3faf299d5d3f61

## Gameplay verification wave 232

Eight live replays across all five discs produced 379 matching comparisons. The tests exercised ship-map navigation, floor changes and choice menus. An alternate destination covered map object construction, texture lookup and updates on Mugen 2 and Eigou 1. C03912 did not complete a comparison on either disc and received no credit. The executable hashes match the preceding build that passed 32,156,637 regression checks.

Coverage is 17,846 of 32,393 pairs and 3,646 of 7,380 functions (49.40%).
33 distinct issues remain. Of 14,547 outstanding pairs, 13,447 have
no profile hit, 918 have incomplete returns, 87 have profile hits and
95 use host replacements. Private audit SHA-256
6a64c1d1a8214ca68721c5edadb631b58ef6a7a667906948d1c6eba657a0fefa

## Gameplay verification wave 231

The rebuilt executables passed 32,156,637 regression checks. The route loader now preserves the PS2 vector registers used to calculate link distances. All five discs passed live comparisons. The Mugen 2 replay matched the earlier failing case's final link vectors and Q transition from zero to 20. Seven accepted runs produced 26 matching comparisons, including navigation on Mugen 1 and Eigou 2. The Eigou 2 navigation check ended before the scene transition. Runs that requested missing scenes were excluded.

Coverage is 17,810 of 32,393 pairs and 3,635 of 7,380 functions (49.25%).
33 distinct issues remain. Of 14,583 outstanding pairs, 13,485 have
no profile hit, 916 have incomplete returns, 87 have profile hits and
95 use host replacements. Private audit SHA-256
c77235a265a53bec71a51675332072322dac2fc7202ce5998d86fc992ebf60b5

## Gameplay verification wave 230

The rebuilt executables passed 32,156,627 regression checks. All five discs passed focused original-code tests and live ship-map comparisons for C03940. The update now reads the page flags for each disc layout, uses the packed entry fields and sends group changes to the interface panel. Replaying the original Eigou 2 failure with the same selection and input cleared its mismatch. Five reviewed runs produced 977 matching comparisons. C03930 did not return within the Eigou 2 capture and received no credit.

Coverage is 17,787 of 32,393 pairs and 3,633 of 7,380 functions (49.23%).
34 distinct issues remain. Of 14,606 outstanding pairs, 13,503 have
no profile hit, 921 have incomplete returns, 87 have profile hits and
95 use host replacements. Private audit SHA-256
91bef711b5d759a2ea4629af9e42b479bebc44ac842a4d838ebf1ad0b89e5ac7

## Gameplay verification wave 229

The rebuilt executables passed 32,156,617 regression checks. Focused comparisons against the originals covered the active model slot, texture selection and restoration, and controller dispatch. Fourteen gameplay replays produced 1,126 matching comparisons, including 90 for newly covered pairs. Replaying the failing routes and isolating the model draw cleared nine previous mismatches across C03914, C03917 and C03934. The Eigou 2 ship-map update C03940 remains open.

Coverage is 17,783 of 32,393 pairs and 3,632 of 7,380 functions (49.21%).
35 distinct issues remain. Of 14,610 outstanding pairs, 13,507 have
no profile hit, 921 have incomplete returns, 87 have profile hits and
95 use host replacements. Private audit SHA-256
bfae012b078b2638e9d0f67f8ea076007a1b138c9acd42ffa9d80bad893ce6aa

## Gameplay verification wave 228

58 accepted replays on the unchanged build yielded 19,973 matching comparisons eligible for credit. Private routes exercised ship movement, character display, rankings, chapter titles, sound controls and fades. Ten function and disc combinations produced mismatches in other runs across C03914, C03917, C03934 and C03940. Those combinations were excluded even when another route passed. Experimental builds were kept separate.

Coverage is 17,736 of 32,393 pairs and 3,611 of 7,380 functions (48.93%).
44 distinct issues remain. Of 14,657 outstanding pairs, 13,554 have
no profile hit, 921 have incomplete returns, 87 have profile hits and
95 use host replacements. Private audit SHA-256
c7e85f827efb5f36c2d364ed40aefe6b673faa0ff8f37bae39b348af75849483

## Gameplay verification wave 227

59 controlled gameplay replays across five discs produced 6,815 matching comparisons. Private test routes used commands and arguments from each disc’s story and test scripts to exercise particles, screen effects, character placement, overlays and background models. Repeated runs isolated nested calls. Only complete matching returns received credit. Eleven attempted pairs remain unverified. The native code and runtime were unchanged.

Coverage is 17,361 of 32,393 pairs and 3,526 of 7,380 functions (47.78%).
34 distinct issues remain. Of 15,032 outstanding pairs, 13,950 have
no profile hit, 900 have incomplete returns, 87 have profile hits and
95 use host replacements. Private audit SHA-256
da5666aaf09d9f05498205b1f796e0abd3cd6ab5c5242e8eb614f31545d261bc

## Gameplay verification wave 226

Eighteen replays on all five discs passed 3,711 comparisons. Copied saves with recalculated checksums enabled gallery selection, image switching, chapter selection and score screens. Repeating paths with previously covered functions disabled exposed nested calls. Three incomplete pairs and two runs without comparisons received no credit. The executable and runtime hashes matched the previous five-disc regression run.

Coverage is 17,052 of 32,393 pairs and 3,441 of 7,380 functions (46.63%).
34 distinct issues remain. Of 15,341 outstanding pairs, 14,270 have
no profile hit, 889 have incomplete returns, 87 have profile hits and
95 use host replacements. Private audit SHA-256
e0d3aa0ebfedf1951526ef1c959d4bb8de60a9253e4e90918d345974bf86c812

## Gameplay verification wave 225

The bonus menu now uses the three-choice navigation table from Eigou 2. All 1,508 selector calls matched on identical inputs, including the five previous failures. A longer replay matched the reference scene transitions through loading. Only the shorter completed route counted toward coverage. Six accepted replays passed 7,900 comparisons and the five-disc suite passed 32,156,557 checks.

Coverage is 16,966 of 32,393 pairs and 3,409 of 7,380 functions (46.19%).
34 distinct issues remain. Of 15,427 outstanding pairs, 14,359 have
no profile hit, 886 have incomplete returns, 87 have profile hits and
95 use host replacements. Private audit SHA-256
7c908b54476064c488e6d30945b749ac9f8508dbee1cac200c10feea75df61ac

## Gameplay verification wave 224

Five replays passed 1,887 comparisons. For out-of-range shots, deferring the facing calculation preserved the displacement registers. The previously failing Mugen 1 call and all 453 sampled targeting calls now match. The three affected discs passed 168 focused checks and all five passed 32,156,557 regression checks. Separate every-call testing exposed five Eigou 2 C01103 menu navigation mismatches. Both that replay and the divergent menu route were excluded.

Coverage is 16,939 of 32,393 pairs and 3,396 of 7,380 functions (46.02%).
35 distinct issues remain. Of 15,454 outstanding pairs, 14,389 have
no profile hit, 883 have incomplete returns, 87 have profile hits and
95 use host replacements. Private audit SHA-256
05a5af6d5a53120031013bdd4b0faa60a77a10d9954f840a5a7e438ddffbb805

## Gameplay verification wave 223

Four replays passed 79 comparisons and closed 13 pairs. Both Extra Route returns now match all 15 sampled title calls, including seven previous mismatches. Two additional runs used a copied save with the clear flag set to exercise menu navigation. Six incomplete pairs received no credit. All 400 focused checks and 32,156,437 regression checks passed.

Coverage is 16,917 of 32,393 pairs and 3,379 of 7,380 functions (45.79%).
35 distinct issues remain. Of 15,476 outstanding pairs, 14,412 have
no profile hit, 882 have incomplete returns, 87 have profile hits and
95 use host replacements. Private audit SHA-256
253497a005c72803a10dd2030bc34396b6e94f05c3e0e2048e9b941d38528f42

## Gameplay verification wave 222

Seven replays passed 1,101 comparisons. The Extra Route title, system save and load menus accounted for 24 new pairs. Mugen 1 targeting C02003 differed in vector register 4 and Eigou 2 C01013 made extra input calls. Both remain open. The Eigou 2 stage 3-8 loading stall also occurred with only required host replacements enabled. The original story command reached battle.

Coverage is 16,904 of 32,393 pairs and 3,368 of 7,380 functions (45.64%).
36 distinct issues remain. Of 15,489 outstanding pairs, 14,431 have
no profile hit, 876 have incomplete returns, 87 have profile hits and
95 use host replacements. Private audit SHA-256
71b95d15c06d59703c1ffd7c49b12aa361b3c2381100d58ab81f12f9a8137d43

## Gameplay verification wave 221

Corrected standard and battle window selection on Mugen 1 and both Eigou discs. All 260 focused checks against the five originals and 32,156,429 full-suite checks passed. The Mugen 1 flight mission passed 182 comparisons and two settings replays passed 130 repeat comparisons. On Eigou 2, selecting C01046 and C01043 together stalled at vsync 3450 with scheduler hold on or off. At the same every-call sampling rate, exact charge with original nested calls reached vsync 5399. Neither initializer earned gameplay credit.

Coverage is 16,864 of 32,393 pairs and 3,349 of 7,380 functions (45.38%).
34 distinct issues remain. Of 15,529 outstanding pairs, 14,472 have
no profile hit, 875 have incomplete returns, 87 have profile hits and
95 use host replacements. Private audit SHA-256
39840e933929bf65251dd41e89039a108bdf31ec235286702b36397f0b2811ef

## Gameplay verification wave 220

Eleven private replays passed 363 comparisons. Switching to the sound panel reached C01075 on all five discs. A dedicated Eigou 1 tutorial replay passed 67 checks. Two separate Eigou 2 diagnostics stopped advancing at the same settings transition. The isolated initializers had no completed comparisons and remain open.

Coverage is 16,854 of 32,393 pairs and 3,348 of 7,380 functions (45.37%).
34 distinct issues remain. Of 15,539 outstanding pairs, 14,483 have
no profile hit, 874 have incomplete returns, 87 have profile hits and
95 use host replacements. Private audit SHA-256
903e5c3b28092844edcdf41bd9f3e946f5ffb40d6db92c9e5d51880ce851eb39

## Gameplay verification wave 219

Twelve private replays on Zettai, Mugen 1, Mugen 2 and Eigou 1 passed 212 comparisons. Repeating the same input with the original parent routines exposed the page destructors and scene cleanup calls. The runs added 50 pairs and completed five functions across all applicable discs. Thirteen incomplete pairs received no credit. A separate Eigou 2 settings replay produced no completed comparisons and was excluded.

Coverage is 16,804 of 32,393 pairs and 3,316 of 7,380 functions (44.93%).
33 distinct issues remain. Of 15,589 outstanding pairs, 14,543 have
no profile hit, 864 have incomplete returns, 87 have profile hits and
95 use host replacements. Private audit SHA-256
b5bf6e9042b49c81346e4a8dc2f7bb32f46bf8e8274d7aff8e47d24516c39c01

## Gameplay verification wave 218

Four Eigou 1 replays passed 269 comparisons. The delegate that previously failed 22 of 23 comparisons passed 23 twice. The chapter update passed 62 twice. Both original crash routes finished after correcting page selection, retirement and callback arguments. A separate scene trace passed 2,261 comparisons with three incomplete returns excluded. The chapter visibility callback C01173 was not observed on the repaired routes and remains open. All five disc suites passed 32,156,389 checks.

Coverage is 16,754 of 32,393 pairs and 3,311 of 7,380 functions (44.86%).
33 distinct issues remain. Of 15,639 outstanding pairs, 14,606 have
no profile hit, 851 have incomplete returns, 87 have profile hits and
95 use host replacements. Private audit SHA-256
952423261f5aaa9689218789f2f674cf07e9a606f5233ea25988fe0d7921735c

## Gameplay verification wave 217

Seven runs on private copies of the system saves exercised bonus-menu paths on Zettai, both Mugen discs and Eigou 1. All 358 completed comparisons in the accepted runs passed. A separate Eigou 1 run found 22 return-register mismatches in C06267. Only a clean repeat of the passing subset was counted. An isolated chapter-selection diagnostic reached C01107 but did not exercise C01173 or resolve either previous crash. Both remain open.

Coverage is 16,752 of 32,393 pairs and 3,310 of 7,380 functions (44.85%).
35 distinct issues remain. Of 15,641 outstanding pairs, 14,609 have
no profile hit, 850 have incomplete returns, 87 have profile hits and
95 use host replacements. Private audit SHA-256
99d1c98ec72e77f9eaddd5bad129b9cc5c81a0c6be10fead1e69abfca8e41a22

## Gameplay verification wave 216

Nine private runs used copies of game-written memory cards with the bonus-menu flag set and the system save checksum updated. Controller input reached scene 10 on four discs. All 343 completed comparisons passed. The 25 incomplete pairs received no credit. Separate trials that stalled during loading, two Eigou 1 chapter-selection crashes and Eigou 2 runs that entered the story were excluded. C01173 and C01107 remain open on Eigou 1. No saved game or local capture is included in the public export.

Coverage is 16,660 of 32,393 pairs and 3,298 of 7,380 functions (44.69%).
34 distinct issues remain. Of 15,733 outstanding pairs, 14,701 have
no profile hit, 850 have incomplete returns, 87 have profile hits and
95 use host replacements. Private audit SHA-256
c05dddfc572b30b551b82de2d56d0f42f775cb99b6a48240e602b46f776a65d4

## Gameplay verification wave 215

The original collision probe repeats X for all three endpoint coordinates on these two discs. The visible model still moves in three dimensions. All 139 focused checks and 32,156,235 full-suite checks passed. Six private battle 10-4 runs passed 750 live comparisons, including 12 Zettai and seven Mugen 2 callbacks to the previously disputed targets. Seven of ten archived failures now replay offline. Three lack a virtual table entry. Diagnostic copies with the missing entry and executor initialization still differ in cop0_status. Of 738 fresh recordings, 719 replayed offline and all 19 callbacks required the game. Only live comparisons count toward coverage. Eigou 2 remains outstanding for this function.

Coverage is 16,563 of 32,393 pairs and 3,295 of 7,380 functions (44.65%).
32 distinct issues remain. Of 15,830 outstanding pairs, 14,823 have
no profile hit, 825 have incomplete returns, 87 have profile hits and
95 use host replacements. Private audit SHA-256
30895db165cb03478d0a675c3d1aedcce4bdadbbe4d3d8b7b2a9b21a462f0d2e

## Gameplay verification wave 214

Private launch scripts entered Mugen 1 battle 10-1, Zettai and Mugen 2 battle 10-4, Eigou 1 battles 10-2 and 13-5, and Eigou 2 battle 3-3. Scripted controller input exercised the battle menus. All 796 sampled comparisons passed with no incomplete calls. Previously disputed pairs were excluded.

Coverage is 16,561 of 32,393 pairs and 3,295 of 7,380 functions (44.65%).
34 distinct issues remain. Of 15,832 outstanding pairs, 14,825 have
no profile hit, 825 have incomplete returns, 87 have profile hits and
95 use host replacements. Private audit SHA-256
cd87172f538ce33fd476ce8d1efb8c3ca309606472c88c608eeb9e2881fffc27

## Gameplay verification wave 213

All five original implementations branch to model creation when the stored handle equals the sentinel. The previous early return skipped that work. New tests initialize the model pool and check the resulting task through its handle. The focused suite passed 372 checks and the full suite passed 32,156,219. Six private runs on Zettai, Mugen 1, Mugen 2 and Eigou 1 passed 14 live comparisons. The old standalone captures still produced six failures and one timeout. Fresh recordings of the same seven call numbers contained additional memory pages and passed standalone replay. These are separate recordings with different memory snapshots. Coverage comes from live comparisons, with repeat recordings counted only once per disc. Eigou 2 remains unverified for this function.

Coverage is 16,464 of 32,393 pairs and 3,274 of 7,380 functions (44.36%).
34 distinct issues remain. Of 15,929 outstanding pairs, 14,922 have
no profile hit, 825 have incomplete returns, 87 have profile hits and
95 use host replacements. Private audit SHA-256
1eacfe82812dfe97d72f035a3b5b0b33653179e45b1795c3b513c8c105dabebe

## Gameplay verification wave 212

Five accepted private stage replays passed 262 comparisons. Menu sequences covered Zettai 5-1, Mugen 2 2-1, Eigou 1 0-6 and Eigou 2 9-2. The movement sequence covered Eigou 1 13-6. Together they added 59 pairs and completed 24 functions across their applicable discs. Two incomplete returns on Mugen 2 and a Mugen 1 run without comparisons received no credit.

Coverage is 16,460 of 32,393 pairs and 3,274 of 7,380 functions (44.36%).
38 distinct issues remain. Of 15,933 outstanding pairs, 14,926 have
no profile hit, 825 have incomplete returns, 87 have profile hits and
95 use host replacements. Private audit SHA-256
f2f35a0d5220d4c9d98066cc0fa97fd5979b4657de5c040a5427cf1e7eb714dd

## Gameplay verification wave 211

Selection panels have 39 entries per group. The displayed row selects the marker and bars, while the mapping table selects the node within that group. A nonzero group and remapped row exposed both indexing errors. All 64 selection checks agreed with the three originals after repair, the focused suite passed 214 checks and the full suite passed 32,156,201. Private replays of the three previously crashing routes used the same input scripts, sample intervals and stop frames. Eleven sampled calls passed across Eigou 1 battle 0-5, Eigou 2 battle 9-1 and Mugen 1 battle 1-5.

Coverage is 16,401 of 32,393 pairs and 3,250 of 7,380 functions (44.04%).
38 distinct issues remain. Of 15,992 outstanding pairs, 14,987 have
no profile hit, 823 have incomplete returns, 87 have profile hits and
95 use host replacements. Private audit SHA-256
cdf0e1ee11bcc389615a3b8cfdde6e0319c1f60bb51978f037f6937f0341a1db

## Gameplay verification wave 210

Private launches used movement, shoulder buttons and menu inputs on all five discs. Ten accepted runs yielded 239 completed comparisons and 139 new pairs, completing 34 functions across all applicable discs. Thirteen incomplete returns remain open. Selection indicators crashed on both Eigou discs. Both crashes are recorded separately, and only clean replays with the affected function and its immediate callers excluded earned credit on those routes.

Coverage is 16,398 of 32,393 pairs and 3,249 of 7,380 functions (44.02%).
41 distinct issues remain. Of 15,995 outstanding pairs, 14,990 have
no profile hit, 823 have incomplete returns, 87 have profile hits and
95 use host replacements. Private audit SHA-256
7efb158e1ebb5a8a1f803c391bffdcbc458783407f98178952d4f72d52efaa4b

## Gameplay verification wave 209

Negative angles suppress movement while the camera retains the input and continues reducing each angle. The new cases reproduced the previous error on all five discs. After the repair, 170 focused checks agreed with the originals and all 32,156,189 full-suite checks passed. The Mugen 1 lesson passed three comparisons including call 351. Three regression replays on Zettai, Mugen 2 and Eigou 1 each passed one comparison. Eigou 2 battles 9-1 and 9-2 did not reach the target and received no credit.

Coverage is 16,259 of 32,393 pairs and 3,215 of 7,380 functions (43.56%).
39 distinct issues remain. Of 16,134 outstanding pairs, 15,142 have
no profile hit, 810 have incomplete returns, 87 have profile hits and
95 use host replacements. Private audit SHA-256
eeac58090755a8175e1fbb0bc048b43dcac7d43dd770afb1803696e165a6ca55

## Gameplay verification wave 208

The original camera transition calls sinf and subtracts 400 times its result from 400. Both endpoints now agree across five discs, with 120 focused checks and 32,156,139 full-suite checks passing. Private direct launches verified the first camera call in battle 2-1 on Zettai and Mugen 2 and battle 0-5 on Eigou 1. The Mugen 1 lesson now passed the first call but still differed at call 351. That run received no credit.

Coverage is 16,258 of 32,393 pairs and 3,215 of 7,380 functions (43.56%).
40 distinct issues remain. Of 16,135 outstanding pairs, 15,143 have
no profile hit, 810 have incomplete returns, 87 have profile hits and
95 use host replacements. Private audit SHA-256
48e83117053b6aef32e40e14656a9811270d5b260fdc387f44182fa2413e0e62

## Gameplay verification wave 207

Private stage launches on Mugen 2 (1-1 and 3-1), Mugen 1 (9-1) and Eigou 1 (13-3, 13-4, 0-4 and 0-5) added 80 pairs from 217 completed comparisons. Nineteen functions reached coverage on every applicable disc. Eigou 1 battle 0-5 exposed a camera memory discrepancy on the first call. The failed run was excluded and a separate replay verified eight other functions. Two incomplete returns and three launches without comparison results received no credit.

Coverage is 16,255 of 32,393 pairs and 3,215 of 7,380 functions (43.56%).
43 distinct issues remain. Of 16,138 outstanding pairs, 15,146 have
no profile hit, 810 have incomplete returns, 87 have profile hits and
95 use host replacements. Private audit SHA-256
760be016144896a1a0361f492ce4e16782939f69f3da850da8b007c611ea8b00

## Gameplay verification wave 206

Eigou 1 skips two extra input dispatches. On Mugen 1 and both Eigou discs, either positive response sets the rear-view flag and the first positive response ends the query. The first repair still failed on call 802 in battle 0-6. Expanded tests reproduced the flag error on all three affected discs. After the second fix, all 80 focused checks agreed with the originals and the full suite passed 32,156,099 checks. A private direct launch of Eigou 1 battle 0-6 with the same recorded inputs passed both sampled calls. Mugen 1 battle 1-6 passed two regression comparisons without adding duplicate credit.

Coverage is 16,175 of 32,393 pairs and 3,196 of 7,380 functions (43.31%).
42 distinct issues remain. Of 16,218 outstanding pairs, 15,228 have
no profile hit, 808 have incomplete returns, 87 have profile hits and
95 use host replacements. Private audit SHA-256
4aea14afb1563ed0deee9a91848b08dd1053601f79d50cf4a2dbae8eab45d068

## Gameplay verification wave 205

C02622 now asks for the two rear-view controller states through virtual slot +8. The previous code dispatched key events through slot +16. The new regression case exposed the difference on Mugen 1 and both Eigou discs. After repair all 54 focused checks passed natively and against the originals. The full suite passed 32,156,073 checks. A private launch of Mugen 1 battle 1-6 matched both sampled calls. The Eigou 1 battle 0-6 replay still diverged in the active rear-view branch and received no credit.

Coverage is 16,174 of 32,393 pairs and 3,196 of 7,380 functions (43.31%).
43 distinct issues remain. Of 16,219 outstanding pairs, 15,229 have
no profile hit, 808 have incomplete returns, 87 have profile hits and
95 use host replacements. Private audit SHA-256
aa14776fc394b17f1b58d1204e651bc612a2e226465b7a5a4bee0a5a4acb2ce8

## Gameplay verification wave 204

Six clean runs matched 248 calls across 123 new pairs. Private scripts launched battle stages selected from the archives. Fresh replays excluded C02622 and C03168 on Eigou 1 and the camera callback C02707 on both Zettai and Mugen 2 after the initial runs showed mismatches. No results from those initial runs were counted. Mugen 1 stage 1-4 and Zettai stage 5-1 added no coverage.

Coverage is 16,173 of 32,393 pairs and 3,196 of 7,380 functions (43.31%).
44 distinct issues remain. Of 16,220 outstanding pairs, 15,230 have
no profile hit, 808 have incomplete returns, 87 have profile hits and
95 use host replacements. Private audit SHA-256
af9e27f84dd198d9cb8919ff3e6aca8341d02cf20192d7dcb3107e64649e1cb3

## Gameplay verification wave 203

Nine clean battle runs matched 1,638 calls across 158 new pairs. Private launch scripts selected stage numbers from the disc archives. These shortcuts do not establish natural story progression. Independent replays of Mugen 1 stages 1-6 and 10-1 verified 109 pairs after excluding runs with discrepancies in C02622, C02374 and C03032. Neither two-argument Eigou 2 stage 3-6 attempt returned from the streaming scene. The original three-argument story command reached battle without recording a new match. All three Eigou 2 runs were excluded.

Coverage is 16,050 of 32,393 pairs and 3,168 of 7,380 functions (42.93%).
40 distinct issues remain. Of 16,343 outstanding pairs, 15,353 have
no profile hit, 808 have incomplete returns, 87 have profile hits and
95 use host replacements. Private audit SHA-256
12900c86969a3b43e76207d6e2c78b618d21cce4053cd79eee67a9c25763aa06

## Gameplay verification wave 202

Seven accepted runs matched 1,348 calls for 68 new pairs. Private scripts launched battles with stage numbers selected from each disc's archive. The checks confirmed loading, initialization, texture and sound groups, the loaded boot script, battle entry and a completed game loop. These shortcuts do not demonstrate natural story progression. Four incomplete returns received no credit. The first Mugen 2 shortcut targeted the wrong startup script and exposed a mismatch in sceSnprintf. Both attempts that missed battle were excluded. The corrected shortcut reached battle 0-1. A Mugen 1 battle 1-5 run crashed in Game_SetCgListVisible under C03190. Only an independent replay excluding C03190 contributed results from that route.

Coverage is 15,892 of 32,393 pairs and 3,158 of 7,380 functions (42.79%).
37 distinct issues remain. Of 16,501 outstanding pairs, 15,511 have
no profile hit, 808 have incomplete returns, 87 have profile hits and
95 use host replacements. Private audit SHA-256
51fd285f230ee6032433a939fc0e8bf9ac34b775dc6dfd9e90f3fe8f05383053

## Gameplay verification wave 201

Six accepted runs matched 2,407 calls across 29 new pairs. Private battle shortcuts used the test menu for Mugen 1 battle 4-1 and Eigou 2 battle 9-2. The story routes checked the original commands and corresponding stage loading groups in the disc archives for Mugen 1 battle 8-1, Eigou 2 battle 3-4 and Eigou 1 battles 11-1 and 11-2. Initial Eigou 1 runs showed a memory difference in C02157 and an indirect call difference in C02498. Both runs were excluded. Independent clean replays matched 2,377 calls across 14 other routines. One incomplete return and an Eigou 2 battle 3-5 run without completed comparisons received no credit.

Coverage is 15,824 of 32,393 pairs and 3,144 of 7,380 functions (42.60%).
35 distinct issues remain. Of 16,569 outstanding pairs, 15,583 have
no profile hit, 804 have incomplete returns, 87 have profile hits and
95 use host replacements. Private audit SHA-256
e5f3857a8200bb0566f5554812ac0decd9975d6533a280b1fea959981c584f4f

## Gameplay verification wave 200

Five accepted runs matched 233 comparisons for 55 new pairs. Private boot shortcuts used the original story commands for Mugen 1 battles 3-1 and 3-2 and Eigou 1 battles 1-2 and 8-1. Script round trips matched all 451 Mugen 1 and 622 Eigou 1 scripts. Eigou 2 battle 9-1 used the two-argument command from the disc test menu and reached the battle through the preparation screen. Three incomplete returns received no credit. The initial Mugen 1 battle 3-2 run exposed a mismatch in C02492 and was excluded. A fresh replay verified nine other routines. Eigou 2 battle 3-1 stalled on a missing stage table and was excluded, as was an Eigou 1 run without completed comparisons.

Coverage is 15,795 of 32,393 pairs and 3,131 of 7,380 functions (42.43%).
33 distinct issues remain. Of 16,598 outstanding pairs, 15,613 have
no profile hit, 803 have incomplete returns, 87 have profile hits and
95 use host replacements. Private audit SHA-256
23fffbb6d5c888a22cdbd691888955e1331f145768dd0d12510c231a54a2223a

## Gameplay verification wave 199

Four accepted battle runs matched 1,040 calls across 31 new pairs. Private boot shortcuts used commands from the original missions. Mugen 1 battles 7-1 and 6-1 added four pairs, including 205 comparisons for the two beam drawing routines. Initial runs of Mugen 1 battle 9-2 and Eigou 1 battle 10-2 exposed mismatches in C02156 on Mugen 1 and C02163 and C03032 on Eigou 1. Neither run received credit. Independent clean replays excluding those routines verified 27 pairs. Seventeen incomplete comparisons and two runs without completed comparisons added no coverage. The native source and instrumented builds are unchanged from the preceding wave.

Coverage is 15,740 of 32,393 pairs and 3,115 of 7,380 functions (42.21%).
32 distinct issues remain. Of 16,653 outstanding pairs, 15,671 have
no profile hit, 800 have incomplete returns, 87 have profile hits and
95 use host replacements. Private audit SHA-256
b36fceae046375bc98f1b75f58dcab0c6d8bf6586bd85949da41f1745cb75335

## Gameplay verification wave 198

Four accepted runs produced 24 matching comparisons and seven new pairs. Copied story saves reached cache and scene event calls on Eigou 1 and a separate Mugen 1 replay matched 13 cache copies. Private battle shortcuts reached model and effect calls on Zettai and Mugen 2. The comparison control detected all 34 deliberately corrupted results. The early game loop stop on the first Mugen 1 story attempt, runs without completed comparisons and 41 incomplete pairs in accepted runs received no credit. The unchanged native build passed 32,156,049 checks.

Coverage is 15,709 of 32,393 pairs and 3,099 of 7,380 functions (41.99%).
29 distinct issues remain. Of 16,684 outstanding pairs, 15,700 have
no profile hit, 802 have incomplete returns, 87 have profile hits and
95 use host replacements. Private audit SHA-256
0286842818098b2c0102e05be1f587daa328f342a29242db7076cb8516a49a87

## Gameplay verification wave 197

The model collection routines now use the global game object for the status and model pools while keeping the scene drawing list separate. Tests with distinct objects reproduced the defect before repair. All 664 focused checks passed both natively and against the original across five discs, and the full suite passed 32,156,049 checks. The private Eigou 1 battle shortcut reproduced the original failure and then passed with identical input and state traces after repair. Two Mugen 2 prebattle save runs reached the constructor and matched four calls in total. Three accepted runs yielded 673 completed comparisons, including five for the two newly covered pairs. The shorter isolated attempt with no calls, standalone fixtures requiring live dependencies and 13 incomplete comparisons received no new credit.

Coverage is 15,702 of 32,393 pairs and 3,095 of 7,380 functions (41.94%).
29 distinct issues remain. Of 16,691 outstanding pairs, 15,701 have
no profile hit, 808 have incomplete returns, 87 have profile hits and
95 use host replacements. Private audit SHA-256
7b9cfd2bc643fd356a74a3407f6952c1fa19f8d6bf36c1d7f6eea390eb7d8769

## Gameplay verification wave 196

Five combat runs with private boot shortcuts and one run with a copied
Zettai save passed 60 comparisons. The instrumented builds followed
original matrix return paths. The negative control detected 34 injected
errors. Twenty pairs gained coverage and five functions reached every
applicable disc. The 22 incomplete pairs and a separate reproduction
of the known Eigou 1 C02486 mismatch earned no credit.

Coverage is 15,700 of 32,393 pairs and 3,095 of 7,380 functions (41.94%).
31 distinct issues remain. Of 16,693 outstanding pairs, 15,702 have
no profile hit, 809 have incomplete returns, 87 have profile hits and
95 use host replacements. Private audit SHA-256
6be7d2aedc7d70aec58cbe1296697fee00113caebbdd0596014b5e2d6cb3931d

## Gameplay verification wave 195

C07106 now leaves the rotated matrix rows in vf4 through vf7 and the
local point in vf8. Both rotation branches passed the original-code
tests on Zettai and Mugen 2. All 32,156,039 suite checks passed.
Private instrumented builds followed recursive matrix return paths
in battle 10-3 using boot shortcuts. Four Mugen 2 and six Zettai calls
matched with no drops. Two prior failures and two fresh captures passed
standalone replay.

Coverage is 15,680 of 32,393 pairs and 3,090 of 7,380 functions (41.87%).
31 distinct issues remain. Of 16,713 outstanding pairs, 15,702 have
no profile hit, 829 have incomplete returns, 87 have profile hits and
95 use host replacements. Private audit SHA-256
21db514cc64ba6eed4f728e5e3a2993e2b2ac6af5fe0452543d7147797c3c46e

## Gameplay verification wave 194

Private builds followed original return paths in both matrix routines.
Six combat runs using private boot shortcuts passed 42 comparisons
and added 19 pairs. Five functions gained full disc coverage.
The negative control detected all 34 deliberate errors. No credit
was given for 42 incomplete pairs, the C07106 failures on Zettai and
Mugen 2, the C02486 failure on Eigou 1 or the Zettai C03652 sound
command stall. Only clean reruns contributed after a mismatch.

Coverage is 15,678 of 32,393 pairs and 3,089 of 7,380 functions (41.86%).
33 distinct issues remain. Of 16,715 outstanding pairs, 15,702 have
no profile hit, 831 have incomplete returns, 87 have profile hits and
95 use host replacements. Private audit SHA-256
56ecff8c328a7259765da91937c17db58715865a322e281bfe3d26dff64cd917

## Gameplay verification wave 193

Private builds followed generated blocks within seven original functions
until the caller resumed. The usual return, memory and register checks
remained active. A negative control caught all 34 deliberate errors.
Eleven combat runs with private boot shortcuts passed 13,309 comparisons
and added 71 pairs. C00992 and C04624 passed on all five discs. In total
24 more functions reached coverage on every applicable disc.
Excluded 102 incomplete pairs, a Zettai run missing battle, a Mugen 2
heap crash under C04504 and a Mugen 2 C03889 vector Q mismatch. Only
C03244 passed the separate repeat of the last run's candidate successes.

Coverage is 15,659 of 32,393 pairs and 3,084 of 7,380 functions (41.79%).
29 distinct issues remain. Of 16,734 outstanding pairs, 15,702 have
no profile hit, 850 have incomplete returns, 87 have profile hits and
95 use host replacements. Private audit SHA-256
98c4cc1297e5da122fff4a32b27ce145614c1ea352cce598fa97bab4a7a06640

## Gameplay verification wave 192

Spaced samples on Zettai, Eigou 1 and Mugen 2 passed 73 live comparisons.
C02256 and C01732 now have coverage on every applicable disc. C01441
gained Mugen 2 coverage. The three recordings call game code unavailable
to standalone replay. Only the live comparisons earned credit. Private
battle shortcuts were used. Two stopped trials, one diagnostic run and
100 incomplete results from the accepted runs were excluded.

Coverage is 15,588 of 32,393 pairs and 3,060 of 7,380 functions (41.46%).
27 distinct issues remain. Of 16,805 outstanding pairs, 15,702 have
no profile hit, 921 have incomplete returns, 87 have profile hits and
95 use host replacements. Private audit SHA-256
f3b1bd7e0fb453e017c961b0ae4c0cae3fbfd239239eddf6386f9789b1e0820b

## Gameplay verification wave 191

Private boot shortcuts entered combat directly. Zettai added one pair
and Eigou 1 added 18, with 252 comparisons passing. Two more functions
are now verified on every applicable disc. Nine incomplete returns and
four other runs without checked targets earned no credit.

Coverage is 15,585 of 32,393 pairs and 3,058 of 7,380 functions (41.44%).
27 distinct issues remain. Of 16,808 outstanding pairs, 15,702 have
no profile hit, 924 have incomplete returns, 87 have profile hits and
95 use host replacements. Private audit SHA-256
58db06c217844504d09f526b247be68647151b767e086abb2c2e0dcd27d31a50

## Gameplay verification wave 190

C06957 now preserves the transform accumulator and C06970 reads
position data from the correct slot offsets. Both selector branches
were tested. The original-code checks passed on Zettai and Mugen 2.
The full five-disc suite passed 32,155,999 checks. Private boot
shortcuts entered battle 10-4 on both discs. All 62 live comparisons
passed along with four prior failures and four fresh recording replays.

Coverage is 15,566 of 32,393 pairs and 3,056 of 7,380 functions (41.41%).
27 distinct issues remain. Of 16,827 outstanding pairs, 15,730 have
no profile hit, 915 have incomplete returns, 87 have profile hits and
95 use host replacements. Private audit SHA-256
ee214fe8aaf36e1ba6a6fcf4d0d1efffc9279056aac824981aa12252eaa40b4e

## Gameplay verification wave 189

Four combat runs passed 428 comparisons and added 62 distinct pairs.
Eleven functions gained coverage on every applicable disc. Private
boot shortcuts entered battles directly. Seven incomplete returns in
the accepted runs earned no credit. Two other runs produced no passes.

Coverage is 15,562 of 32,393 pairs and 3,054 of 7,380 functions (41.38%).
31 distinct issues remain. Of 16,831 outstanding pairs, 15,734 have
no profile hit, 915 have incomplete returns, 87 have profile hits and
95 use host replacements. Private audit SHA-256
c65c506b3ea394b487b49b42908577a25847a8b31f1042bb67284d07c55d7354

## Gameplay verification wave 188

C03141 copies all six input vectors and reads the transform from the
source object. C07058 retains parent orientation and W while replacing
XYZ with the shot position. Regression tests distinguish these inputs.
The focused tests passed 1,795 checks against the originals and the
full suite passed 32,155,983 checks.

Five clean combat runs passed 330 live comparisons. Mugen 1 and both
Eigou discs covered C03141. Zettai and Mugen 2 covered C07058. All five
fresh recordings passed replay. Three older C07058 failures also passed.
The three old C03141 captures omitted the source matrix and still fail
offline. They earned no credit. Private shortcuts were used for Mugen 1
and Zettai, with prebattle saves on the other discs.

Coverage is 15,500 of 32,393 pairs and 3,043 of 7,380 functions (41.23%).
31 distinct issues remain. Of 16,893 outstanding pairs, 15,803 have
no profile hit, 908 have incomplete returns, 87 have profile hits and
95 use host replacements. Private audit SHA-256
327108e13996d40ef3b1176dfbc2a0870e95951ed4b2cee5b481ede79875a3df

## Gameplay verification wave 187

Seven combat runs passed 212 comparisons and added 94 distinct pairs.
23 functions gained coverage on every applicable disc. Coverage is now
15,495 of 32,393 pairs and 3,041 of 7,380 functions (41.21%).

Private boot shortcuts and the wave 186 dispatch builds reached Mugen 2
4-2, 7-1 and 10-4, Eigou 1 4-1 and 8-2, Eigou 2 9-2 and Zettai 3-1.
Eigou 1 8-2 used its story command because the test menu omitted it.
The wider Mugen 2 finale and Eigou 2 runs exposed six discrepancies.
Only the clean repeats contributed credit for those missions.

36 distinct issues remain. Of 16,898 outstanding pairs, 15,808 have
no profile hit, 908 have incomplete returns, 87 have profile hits and
95 use host replacements. Private audit SHA-256
bf7a4282379f499cd41788592b413c6ad190e1254c0530a47ac1c89d422ea3e3

## Gameplay verification wave 186

Five combat runs passed 59,271 comparisons. They added 251 pairs and
completed 54 functions across discs. Coverage is 15,401 of 32,393 pairs
and 3,018 of 7,380 functions (40.89%).

Private builds routed selected direct tail jumps from previously verified
callers through the existing dispatch table. Only independent comparisons
earned credit. Boot shortcuts reached Zettai 4-2, Mugen 1 and Eigou 1
7-1, Mugen 2 9-2 and Eigou 2 9-1. The first Mugen 2 attempt missed the
active opening script and was excluded. Nineteen pairs in the accepted
runs had no complete return and remain unverified.

30 distinct issues remain. Of 16,992 outstanding pairs, 15,905 have
no profile hit, 905 have incomplete returns, 87 have profile hits and
95 use host replacements. Private audit SHA-256
d4a817a2061f8ff89a615618a5e441f5b590fd49013fa15cfad40493a3b51ec7

## Gameplay verification wave 185

C02459 now passes the model to both frame updates, passes its position
to audio and stores the tag after the call. C02462 releases its stack
frame before the tail jump. A one-bone regression catches both missed
updates. The full suite passed 32,155,487 checks.

Mugen 1 and both Eigou discs passed 1,074 live comparisons across six
runs. Private test builds routed the direct tail jump through the existing
dispatch table for separate C02459 comparisons. Each pair of runs had
identical traces and recorded inputs. Three earlier runs with no separate
receipt got no credit. The original failure recordings omitted data needed
by the corrected path. All six fresh recordings passed offline replay.

Coverage is 15,150 of 32,393 pairs and 2,964 of 7,380 functions (40.16%).
30 distinct issues remain. Of 17,243 outstanding pairs, 16,175 have
no profile hit, 886 have incomplete returns, 87 have profile hits and
95 use host replacements. Private audit SHA-256
a0d496648fe6ff707a8adf6d603b034bb366b50763f23ba6d415afd36a9e8df0

## Gameplay verification wave 184

Five clean combat runs passed 2,464 comparisons. They added 89 distinct
pairs and completed 45 functions across discs. Coverage is 15,144 of
32,393 pairs and 2,962 of 7,380 functions (40.14%).

Private boot scripts launched Mugen 1 missions 2-1 and 5-1, Eigou 1
missions 5-1 and 6-1, and Zettai mission 10-1. Four wider runs exposed
C03141 on Mugen 1, C03071 on Eigou 1 and C07058 on Zettai. Only clean
runs contributed credit. Eleven incomplete returns remain unverified.

33 distinct issues remain. Of 17,249 outstanding pairs, 16,181 have
no profile hit, 886 have incomplete returns, 87 have profile hits and
95 use host replacements. Private audit SHA-256
90d1f95e710172fe7ffe9b22d027aea1969d819de93eaf816beb7aa0e9b1e6b1

## Gameplay verification wave 183

Five clean runs passed 3,226 comparisons, adding 93 distinct pairs
and completing 65 functions across discs. Coverage is 15,055 of 32,393
pairs and 2,917 of 7,380 functions (39.53%).

Private boot scripts launched Zettai missions 4-2, 6-1 and 9-2 and
mission 7-1 on Mugen 1 and Eigou 1. All accepted runs reached combat.
Two Eigou 1 attempts that stopped at Angel Select earned no credit.
The wider Mugen 1 attempt exposed discrepancies in C01926 and C02462.
A clean repeat excluding both passed 888 comparisons.

30 distinct issues remain. Of 17,338 outstanding pairs, 16,281 have
no profile hit, 875 have incomplete returns, 87 have profile hits and
95 use host replacements. Private audit SHA-256
be7139fbacd22b054388c60ce109168278508f0fae5390269574b47bde35488d

## Gameplay verification wave 182

Beam updates (C02391) passed 151 live comparisons across Mugen 1
and both Eigou discs, including the private Mugen 1 mission shortcut.
Coverage is 14,962 of 32,393 pairs and 2,852 of 7,380 functions (38.64%).

The animation wrapper now returns its nested frame count directly.
Reading the guest return register lost the count when a native caller
retained its own program counter. A new regression test covers that
case. The fix passed 12 saved failures and 32,155,475 suite checks.

28 distinct issues remain. Of 17,431 outstanding pairs, 16,379 have
no profile hit, 869 have incomplete returns, 88 have profile hits and
95 use host replacements. Private audit SHA-256
9216f65c9d1fe8fd5ab2feaf603bebfa418c514cd9ed34d834c4099c81207412

## Gameplay verification wave 181

Recorded projectile updates (C03174) passed 61 sampled calls across
Mugen 1 and both Eigou discs. The Mugen 1 run used the private 3-2
story shortcut. Coverage is 14,959 of 32,393 pairs and 2,851 of 7,380
functions (38.63%).

The original only advances the random timer during a turn. It also
aligns the shot with the direction to the target. Correcting the timer
alone passed the first 24 saved failures but failed live comparisons.
The final change passed all 46 saved cases, 126 focused checks and
32,155,465 suite checks. The intermediate runs earned no credit.

31 distinct issues remain. Of 17,434 outstanding pairs, 16,382 have
no profile hit, 869 have incomplete returns, 88 have profile hits and
95 use host replacements. Private audit SHA-256
e42a081738e89e227f2bd5a7d05ee356182a7e598d61d0a995005efcab52a7b3

## Gameplay verification wave 180

Four clean runs passed 1,399 comparisons, adding 242 pairs and
completing 147 functions across discs. Coverage is 14,956 of 32,393
pairs and 2,850 of 7,380 functions (38.62%).

An extended Eigou 2 route added five pairs. Private boot script
shortcuts reached Mugen 1 mission 3-2 through its story scene and
launched Zettai missions 7-1 and 10-4 with the game's battle commands.
These runs verify calls during play. They do not establish normal story
progression. Broader runs exposed three discrepancies on Mugen 1 and
five on Zettai. Only clean replays contributed credit.

34 distinct issues remain. Of 17,437 outstanding pairs, 16,385 have
no profile hit, 869 have incomplete returns, 88 have profile hits and
95 use host replacements. Private audit SHA-256
2aee357bd90fc3ba9277b34954646401e1baab3a31749d41a52cee8384fa0229

## Gameplay verification wave 179

Camera teardown (C01836) passed live on all five discs, including
the previously failing Mugen 1 tutorial and Eigou 1 battle exit.
Coverage is 2,703 of 7,380 functions (36.63%) and 14,714 of 32,393
function-disc pairs.

The second camera list has five entries on every disc. Applying the
first list's six-entry limit to both lists on family B overwrote the
next heap header. Regression tests check the last valid entry and the
guard after each list. All five original implementations agreed with
the corrected bounds. The full suite passed 32,155,405 checks.

26 distinct issues remain. Of 17,679 outstanding pairs, 16,625 have
no profile hit, 871 have incomplete returns, 88 have profile hits and
95 use host replacements. Private audit SHA-256
10a4ad740e20e9ff9c6188041343016291dd8d07b67c677397791bf7cd60e673

## Gameplay verification wave 178

Six clean runs passed 2,298 comparisons. The 128 new pairs bring
coverage to 14,709 of 32,393. Another 65 functions passed on every
applicable disc, bringing the total to 2,702 of 7,380 (36.61%).

Two extended battle routes covered Mugen 2 and Eigou 2. Four Eigou 2
runs used a private boot script shortcut to exercise movie playback
and story calls with unchanged game code. The broader story run
exposed a C07269 memory discrepancy. It and a replay that missed
the final game-loop checkpoint were excluded. A fresh shorter run
passed 939 comparisons without selecting the failing function.

28 distinct issues remain. Of 17,684 outstanding pairs, 16,630 have
no profile hit, 871 have incomplete returns, 88 have profile hits and
95 use host replacements. Private audit SHA-256
9ec9c4745c181e07ac08f12124c5788d12e211e9494d0eca7b7d5204822dad32

## Gameplay verification wave 177

Eight clean movie runs passed 1,246 comparisons on Zettai, Mugen 1,
Mugen 2 and Eigou 1. The 43 new pairs bring coverage to 14,581 of
32,393. All-disc coverage remains 2,637 of 7,380 (35.73%). Eigou 2
still needs a playback route. No new discrepancy was recorded.

Private runtime 3d57952 accounts for synchronous IPU command stores
with an unmasked notification and no matching handler. Other interrupts
still discard the sample. All 898 runtime tests passed. On Mugen 2,
the same inputs and game binary produced identical sampled traces
before and after the change and in the corruption control. The checker
caught all 17 deliberate changes to C05303. The control earned no credit.

27 distinct diagnostic issues remain. Of 17,812 outstanding pairs,
16,760 have no profile hit, 867 have incomplete returns, 90 have profile
hits and 95 use host replacements. Private audit SHA-256
6e8ad93a0c761015c8ab2811598f33026e4dd2d3850a871201bd1318dee5ddb8

## Gameplay verification wave 176

Ten clean runs passed 143 comparisons on five discs. Battle exits,
controller initialization and disc reads added 79 pairs for 14,538
of 32,393. Thirteen more functions passed on every applicable disc,
bringing coverage to 2,637 of 7,380 (35.73%).

Mugen 2 C01642 and Eigou 1 C01836 remain open. Separate diagnostic
runs found unhandled IPU interrupts during decoder calls. No diagnostic
runs or dropped comparisons earned credit. There are 27 distinct
issues. Of 17,855 remaining pairs, 16,785 have no profile hit, 863 have
incomplete returns, 112 have profile hits and 95 use host replacements.
Private audit SHA-256
9555d71d1316db705af17fe34aed82ca65943e030ce20f54a7a8697d2138c6a3

## Gameplay verification wave 175

Six clean runs on five discs passed 539 comparisons. Adding 150 seconds
of inputs per route and checking nested calls on Eigou 1 verified 185
new pairs. Coverage is 14,459 of 32,393 pairs and 2,624 of 7,380
functions across all applicable discs (35.56%). Twenty more functions
passed on every required disc. Game and runtime code are unchanged.

Eigou 1 reached scene 6 after battle. C01642, C01703 and C04971
failed and remain open. The two clean Eigou 1 runs verified 68 and
64 pairs respectively. There are 25 distinct diagnostic issues.
Of 17,934 remaining pairs, 16,862 have no profile hit, 858 have
incomplete returns, 119 have profile hits and 95 use host replacements.
Private audit SHA-256
2bdaae94facb0a6cd3140ee325524fb7cc918ab12674f2d55b7e89e324e8e311

## Gameplay verification wave 174

Ten clean live runs on five discs passed 4,973 comparisons. Extending
the battle inputs and removing previously reached callers in a second
pass added 301 pairs. Coverage is 14,274 of 32,393 pairs and 2,604 of
7,380 functions across all applicable discs (35.28%). The 47 newly
completed functions include only live passes. Game and runtime code
are unchanged from wave 173.

Keep Mugen 2 C03006 and C07000 and Eigou 1 C01926, C02391, C02462,
C03126, C03141 and C03174 open. Only clean reruns of passing subsets
earned credit. There are 22 distinct diagnostic issues. Of 18,119
unverified pairs, 17,056 have no profile hit, 849 have incomplete
returns, 119 have profile hits and 95 use host replacements.
Private audit SHA-256
079830a57a15770b46939eb95f3b1a18b986c684aa95b68aa4fcd6dcba96fe74

## Gameplay verification wave 173

C02738 now uses the first callback for part 1. The two-part test
exposed the shifted lookup on all five discs. The fix passed 358
focused checks, comparisons against all five originals and the full
32,155,385 checks. Offline fixtures require live guest code. Replaying
the two prebattle saves passed the previously failing calls on Zettai
and Mugen 2. The other three discs still need live coverage.

13,973 of 32,393 pairs passed. The all-disc count remains 2,557 of
7,380 (34.65%). Fourteen pairs have diagnostic issues, including
Eigou 1 C01663. Of 18,420 remaining pairs, 17,329 have no profile hit,
877 have incomplete returns, 119 have profile hits and 95 are host
replacements. Private audit SHA-256
793f9754e4d4b1d92dd407f1e43c233bcfb595eb500e43e1ee8aa0805f4ba7a4

## Gameplay verification wave 172

Seven clean runs on five discs passed 1,174 comparisons. After removing
duplicates, 45 new pairs bring coverage to 13,971 of 32,393. Nine more
functions passed on every applicable disc for 2,557 of 7,380 (34.65%).
All 32,155,345 suite checks passed.

Private runtime 44f56e6 narrows memory snapshots around IPU writes.
All 897 runtime tests passed. The two Eigou 1 confirmation runs had
identical recorded inputs and sampled state traces. Mugen 2 used
different function selections and had different timings and traces.
Each run passed its own input and comparison checks.

Keep the Zettai C02738 part callback and Eigou 1 C01663 processor
status discrepancies open. Sixteen distinct pairs have diagnostic
issues. Of 18,422 remaining pairs, 17,329 have no profile hit.
Private audit SHA-256
2785d3ddbf9d2f2e69f795cdf15ccaf5a2ee38ef94d2d5c07aeb1a99713fbd8c

## Gameplay verification wave 171

Fourteen live runs passed 11,518 comparisons on five discs. The 95 new
pairs bring coverage to 13,926 of 32,393. Another 21 functions passed on
all required discs for 2,548 of 7,380 (34.53%). All 32,155,345 suite
checks passed.

Private runtime 46efd8d keeps a held callback open across guest
fragments. A new regression test passed with all 896 runtime tests.
The short Eigou 1 rendering test passed 101 comparisons and caught
all 101 deliberate corruptions. The full battle passed 415 C04862
comparisons. Inputs and state traces matched the respective reference
runs byte for byte. Only the full battle earned credit. The standalone
checker could not replay 12 short fixtures without guest code.

Private post171 cards.py copies game-written saves into isolated first
slots. File access logs confirm reads on all four cards. Zettai loaded
Apricot's room on the map. Displayed and headless runs matched on
game-loop traces, input and results, with different whole-memory hashes.
The alternate Mugen 2 card returned to the title screen. The separate
menu test earned credit. Two runs missing the story scene did not.

C02557 missed a callback on Eigou 1. Eigou 2 stalled in the same
function during chunk submission. Both remain open. Runs excluding
that function passed. Fourteen distinct issues remain. Of 18,467
outstanding pairs, 923 had incomplete returns, 120 had profile hits,
95 use host replacements and 17,329 had no initial profile hit.
Private audit c2cd30ce02b273c579a9cd5d29806f4201e6a47eae2dbb07b08ec5ffd5cf2b07.

## Gameplay verification wave 170

Thirteen live runs across five discs passed 52,216 comparisons. The
76 new pairs bring coverage to 13,831 of 32,393. Another 29 functions
passed on every required disc for 2,527 of 7,380 (34.24%).

C03306 now clears both texture banks. C03187 uses the correct Eigou 1
display callbacks. Original checks passed across all applicable discs
and the full suite passed 32,155,345 checks. The repaired Eigou 1
calls passed live, including C03412 call 10 and C03187 call 1. All
seven fresh offline fixtures still report a missing syscall or timer
read. Only successful live comparisons contributed to the ledger.

The private post170 nested callback experiment completed 101 comparisons
and detected all 101 corruptions with identical short state traces.
The long Eigou 1 run passed 415 comparisons. These results remain
outside the ledger pending review of dispatcher and callback boundaries.
The superseded outer-only experiment failed all 101 comparisons.
W95 keeps diagnostic logging on codex/incomplete170. The standard
runtime is unchanged. The timed-out Zettai run received no credit.

Twelve discrepancies remain. The 18,562 outstanding pairs include
986 incomplete returns, 124 profile hits, 95 host replacements and
17,357 without profile hits. See the private post170 plan and issues.
Private audit 775a7e7dea0d53fff723790d49db78c99402f5d94dd8a1462d95c1011265d30e.

## Gameplay verification wave 169

Ten reviewed replays passed 1,329 comparisons. The 32 new pairs bring
coverage to 13,755 of 32,393. All 32 still need at least one other disc.
Full-disc coverage remains 2,498 of 7,380 (33.85%).

C04127 now joins the base and indexed filename and uses the correct
request slot. The fixture seeds stdio and checks the joined name.
The original passed 200 checks across five discs without stand-ins.
The suite passed 32,155,081 checks. Fresh first calls passed live for
C04127 and C04128 on Mugen 2 and Eigou 2 and C07219 on Eigou 2. This
includes the new Mugen 2 caller failure found before the fix. All five
fresh captures require callbacks unavailable to offline replay.

Zettai's ship map and the conversation outside Kazuya's room contributed
27 pairs. The displayed and headless map runs matched on comparison
results, inputs by script and game-loop traces. Whole-RAM hashes and
some timer values differed. A failed display startup and runs without
comparisons contributed no credit. The private post169 red.pad reaches
the room with short movements after loading mc-zettai-map.

Twelve discrepancies remain. Of 18,638 outstanding pairs, 126 had profile
hits, 1,030 were incomplete, 95 use host replacements and 17,387 lacked
initial profile hits. See the private post169 plan and issue list.
Private audit c893812b4a49a088dce89584333b4c63f9193167b05943ec742d7efabe3e4550.

## Gameplay verification wave 168

Five clean menu and combat replays passed 171 comparisons. Another 22
function-disc pairs bring coverage to 13,723 of 32,393. Thirteen more
functions passed on all applicable discs for 2,498 of 7,380 (33.85%).
Two short or late-loading runs were excluded.

C03376 now retires panels before releasing the old node in mode zero,
promotes waiting panels during animated transitions and ends mode zero
in state 7 on Eigou 1. Original comparisons passed on all five discs.
The Eigou 1 scene test now expects 7 after 62 original checks through
C03974, C03393 and C03376. The suite passed 32,155,061 checks.

The old C03393 fixture passed. Two C03376 fixtures required callbacks
from the running game. Both discs passed live. The held Eigou 1 run
completed one comparison and dropped eight incomplete calls. A separate
unheld replay recorded a passing first call with the same arguments as
the old failure. No incomplete call contributed a check.

Sixteen discrepancies remain. Of 18,670 outstanding pairs, 130 had
profile hits, 1,026 were incomplete, 95 are host replacements and 17,419
lacked initial profile hits. See the private post168 plan and issue list.
Private audit 3c7a6016e349e5370d44559c58cbd0ec10623d076596ffc7739e5ce46ace3195.

## Gameplay verification wave 167

Twelve clean runs passed 1,424 comparisons, including 456 for 106 new
function-disc pairs. Coverage is 13,701 of 32,393 pairs and 2,485 of 7,380
functions on every applicable disc (33.67%). Seven more functions closed.
The failed Eigou 1 menu run and a Mugen 1 run with no receipts contributed
nothing. Nineteen incomplete pairs from clean runs remain open.

C06775 and C01474 now retain absent selections and update each group's
own references and indicators. Original tests passed on all five discs
without stand-ins. All three failing C01496 captures passed offline and
the original tutorial and battle inputs and selections passed live on
Mugen 1, Mugen 2 and Eigou 2. The suite passed 32,155,031 checks.

Of 18,692 remaining pairs, 133 had profile hits, 1,032 were incomplete,
95 use host replacements and 17,432 lacked initial profile hits. Nineteen
discrepancies remain. Investigate the new Eigou 1 C03393 mismatch with
C03376 on Zettai and Eigou 1. The private post167 transition patch needs
testing against the original, old fixtures and live routes.
Private audit bac01a7208c29b27d1d12794f0ffd979904005318154d9cd78889c6303f056a9.

## Gameplay verification wave 166

Across the five discs, 34 clean replays passed 11,662 comparisons. The
679 additional pairs bring coverage to 13,595 of 32,393. Another 195
functions passed on every applicable disc, bringing the total to 2,478
of 7,380 (33.58%). The routes included story menus, returns to title,
the Mugen 1 tutorial and extended battles. Held comparisons only establish
completed calls. No auxiliary or mismatching run contributed coverage.

C02671 now skips drawing on inclusive cursor overlap. C06808 selects the
queue by manager state. In Mugen 2, the hit counter, task index, distance
initialization and transformed effect inputs were corrected. Original
comparisons passed for all six edited functions on their applicable discs
with no stand-ins. The final suite passed 32,154,991 checks.

Zettai passed the 40 previously failing comparisons. The corrected trace
repeated byte for byte including on the final build. Against the failing
build, 96 whole-RAM hashes differed. Inputs, game-loop ranges, scenes and
clocks matched. Some old offline captures lack pages read by the fixes or
need live callbacks. All six targeted fresh captures passed offline. The
Mugen 2 call counts varied by run. Its second auxiliary selection still
failed C07058 and was excluded.

Of the remaining 18,798 pairs, 134 have initial profile hits, 1,018 are
incomplete, 95 use host replacements and 17,551 lack initial profile hits.
There are 21 open discrepancies including C01496 on three discs, C03141
on Eigou 2 and C06844 and C07058 on Mugen 2. The private post166 directory
contains the issue list and isolated display runner for a full /tmp quota.
Private audit 40b0879656fadd5d9e036cd2b7dde10145f914d55dd1fdb35b97732b491f574d.

## Gameplay verification wave 165

Across all five discs, 22 clean replays passed 1,469 comparisons. The 367
new pairs bring coverage to 12,916 of 32,393. Another 55 functions passed
on every applicable disc, bringing the total to 2,283 of 7,380 (30.93%).

C01926 now reloads both vector registers before projection. It passed 16
live checks on Eigou 2. Mugen 1 and both Eigou discs each passed 50 original
checks with no stand-ins. The native suite passed 32,154,917 checks.

Private runtime 343de9a tracks full callback stores even when some output
bytes match the initial scratch contents. All 895 tests passed. C04037
passed on Zettai, both Eigou discs and Mugen 2. C04004 passed on Mugen 2
and Eigou 2. Zettai reproduced the earlier input recording and frame trace.
Held replays count completed comparisons only and cannot establish timing.

Of 19,477 remaining pairs, 196 have profile hits, 880 are incomplete, 95
use host replacements and 18,306 lack initial profile hits. Sixteen pairs
have outstanding discrepancies including Mugen 1 C01642 and C01836.
Private audit 4530e0f49189bdef8b42fccbdec4e691ec975363004a2731cf96f280685e1f65.

## Gameplay verification wave 164

Twenty clean replays across all five discs passed 1,313 comparisons. The
179 additional pairs bring coverage to 12,549 of 32,393. Another 16 functions
passed on every applicable disc, bringing that total to 2,228 of 7,380 (30.19%).

Eigou 1 C03575 now preserves the word at offset 0x60, as do Mugen 1 and
Eigou 2. Only the two family A versions clear it. The original and native
constructors each passed 90 checks. The saved Eigou 1 scene passed and the
full suite passed 32,154,905 checks.

Private runtime eaa8c6b records the original controller alignment stub when
called by a direct jump. All 893 runtime tests passed. The Mugen 1 negative
control detected both deliberately altered return values. All five discs
passed the clean comparison twice. The held-checkpoint replays contributed
completed comparisons only and are unsuitable as timing references.

The remaining 19,844 pairs include 290 with profile hits, 840 incomplete,
95 host replacements and 18,619 absent from the initial profiles. Thirteen
discrepancies remain in the private issue list. For C04037 selector 5,
inspect the indirect callback writes in the Zettai and Eigou 1 fixtures.
The original stores a word but the effect log retains only changed bytes.
No credit was taken for these mismatches.

Private final audit SHA-256 `7abcfa7505564d95acc4fced38a754a1cd368028291d0e6b74b3873a7c255be7`

## Gameplay verification wave 163

Nine clean runs passed 59,921 live comparisons. They added 391 distinct
function-disc pairs and completed 152 functions across all applicable discs.
Coverage is 2,212 of 7,380 functions (29.97%) and 12,370 of 32,393 pairs.

Mugen 1 C02212 and Eigou 2 C01647 passed after correcting the negative
sentinels in the two weapon parameter loops. Zettai C06983 passed in combat
after correcting its model counter address. Only the fixed build contributed
that pair. The separate prebattle replay ended in scene 8 and earned no
combat credit. Runs with mismatches and both zero-check probes were excluded.
Original comparisons passed on the three weapon and two counter variants.
The final five-disc unit suite passed 32,154,895 checks.

Open discrepancies are Mugen 1 C01496, C01824 and C05003, Zettai C03376 and
C05003, and Eigou 2 C02391, C02462 and C03174. Of 20,023 outstanding pairs,
419 had profile hits, 800 had incomplete comparisons, 95 are host replacements
and 18,709 had no initial profile hit.

Private final audit SHA-256 `5f8afcc5d32077bf7db51771658004e85779707c79f7627d87e352c4dbb8b180`

## Gameplay verification wave 162

Twenty-two runs across five discs passed 9,668 live comparisons. They added
506 distinct pairs, closing 173 functions on every applicable disc. Coverage
is 2,060 of 7,380 functions (27.91%) and 11,979 of 32,393 pairs.

The Mugen 1 tutorial reaches scene 13 and then battle. Repeating it with
previously measured callers removed from the selection exposed more callees.
The accepted tutorial passes added 67, 107, 69 and 74 pairs respectively.
Zettai and both Mugen discs reached settings. Title-only and story runs
were reviewed against the scenes reached and received no settings credit.
The Eigou 1 sound command passed 77 comparisons with a copied save. The
aborted run, five runs with truncated game-loop traces and the tutorial run
with three mismatches were excluded. No native source changed this wave.

Open discrepancies are Eigou 2 C01647 and Mugen 1 C01824, C02212 and C05003.
The private post162 issue list identifies logs and first differences. Of the
20,414 outstanding pairs, 442 had profile hits, 710 are incomplete, 95 use
host replacements and 19,167 were absent from the five initial profiles.

Private evidence manifest SHA-256 `e8c3e3966f56305c99fa1ab4901a9390b4cb31d4141e8cca618a3cf1e8f7e773`

## Gameplay verification wave 161

Six accepted Zettai, Mugen 1 and Eigou runs passed 18,754 completed
comparisons. They added 343 new L1 pairs, closing 23 functions across all
applicable discs. Coverage is 1,887 of 7,380 functions (25.57%) and 11,473
of 32,393 pairs. Failed probes and rows without completed checks were excluded.

Eigou 1 targeting now holds position below one frame of angular travel
and subtracts translations from zero. All 8,221 live comparisons passed.
Eigou 2 model movement now updates the position record. Its extended replay
passed 344 comparisons and dropped two incomplete calls. The Zettai segment
intersection now preserves the packed dot product and plane in vf4 and vf5.
All four live checks passed. The final CPU-renderer suites passed 32,154,849
checks across all five discs.

Eigou 2 C01647 remains open. The private route plan lists 20,920 outstanding
pairs, including 618 with profile hits, 526 incomplete, 95 host replacements
and 19,681 absent from the five initial profiles.

Private evidence manifest SHA-256 `a3a50b93af38c658167168f289aedcbf30bce976a2ab7ed09e99110d04ac551e`

## Gameplay verification wave 160

Five Mugen 2 and Eigou runs passed 8,863 completed comparisons. The 290
new L1 pairs bring coverage to 11,130 of 32,393 pairs and 1,864 of 7,380
functions on every applicable disc (25.26%). No incomplete rows or runs
with mismatches received credit.

Corrected voice offsets, texture visibility, battle animation timing,
target lookup and movie allocation. Eigou 2 C02311 passed 11 live checks.
Eigou 1 C02326 still differs on 19 targeting calls after the lookup fix.
Reproduce with the saved call 30401 before the next live retry. Eigou 2
C01647 and C03086 also need investigation. Offline fixtures with missing
pages or unsupported syscalls do not count as gameplay evidence.

The private route plan groups 21,263 outstanding pairs by evidence.
740 had profile hits, 495 are incomplete, 95 use host replacements and
19,933 did not appear in the five sampled profiles.

Private evidence manifest SHA-256 `20693972434e48784cce598357e82dc284d3ea926b4707cd6da435e53c066ed2`

## Gameplay verification wave 159

Six Mugen and Eigou load and story runs passed 4,060 live comparisons.
They added 41 L1 function-disc pairs, including 24 on Eigou disc 2.
Coverage reached 1,856 functions on all applicable discs (25.15%) and
10,840 verified pairs. There are 21,553 pairs left.

Mugen disc 1 now distinguishes whole-slot loads from chapter selection.
Its confirmation dialog and the Eigou disc 2 dialog skip part index 2
when counting choices. The Mugen chapter replay previously failed on
C01349 call 1,317. The same inputs and state trace now pass 863 completed
comparisons. A separate run passed all four C01530 calls. The standalone
fixture could not replay syscall 0x45 and received no credit. The two
affected disc suites passed 13,242,312 checks. Focused original-code tests
passed on all five discs.

Private evidence manifest SHA-256 `05355abb8de8c7d85f210cc0ab433f4d1ad79c439cb41bbd8830578befde6ba4`

## Gameplay verification wave 158

The extended Zettai battle, ship map and save-menu routes added 248 L1
function-disc pairs across ten accepted runs. All 32,626 comparisons passed.
Coverage reached 1,833 functions on all their discs (24.84%) and 10,799
function-disc pairs. There are 21,594 pairs still to verify.

The ship map exposed a missing graphics frame mask reset on an empty model
list. All 59 C03917 comparisons passed after the fix. Mugen disc 1 needed
the original controller dispatch for confirmation and the common CG update
on save menu exits. The first retry dropped every C01355 sample. Separate
runs checked C01355 and C01349 66 times each without a mismatch. Neither
aborted nor incomplete comparisons earn credit. The five offline suites
passed 32,154,603 checks, including the new Mugen menu regression.

Private evidence manifest SHA-256 `91a818d40252beac9bcdeca1282c704afb21c86ec525e234fb58148658749ded`

## Additional gameplay verification on 2026-12-28

Zettai story, Mugen disc 1 and Zettai battle added 36, 49 and 21 L1 passes
respectively. Across the three completed runs, 9,672 checked calls passed with
zero mismatches. The battle replay reached scene 3. No interrupted run received
credit. A separate Mugen disc 1 attempt aborted when C05450 parked its thread
during lockstep replay. The successful retry excluded that routine and its
Mugen disc 1 result remains open.

The ledger now covers 10,551 of 32,393 function-disc pairs. Another 22 functions
passed on every applicable disc, bringing the total to 1,809 (24.51%).
There are 21,842 outstanding pairs. The original milestone records remain unchanged.

Private evidence manifest SHA-256 `062ba43df479eed03c4bec4f6da6109a8116e0160ebb9d453437e29251988ac3`

## Final implementation milestone completed on 2026-12-28

All 7,380 functions and 2,112,176 tracked code bytes have native implementations.
All three scheduled gameplay batches are complete. Wave 156 passed 32,154,591 unit
checks, 893 runtime tests and the sound tests. No native has a decline path.

The 100% batch covered five disc scenarios and the Zettai saved map with all natives
enabled, plus 48 runs grouped by call depth. The first pass identified 24 disputed
function-disc pairs. All 24 passed after corrections and 13 targeted reruns.
The final six all-native traces matched the first sweep on input, scene transitions,
iteration timing and final guest clocks. The deliberate error produced 96 mismatches.
The accepted comparisons had zero mismatches. The manifest digest is in
`db/gameplay_batches.tsv`. The underlying evidence remains private.

The batch verified 7,669 distinct pairs, including 735 new ones. Across all batches,
10,445 of 32,393 pairs passed. This completes all applicable discs for 1,787 functions
(24.21%, up from 1,698). Of the remaining 21,948 pairs, 483 had incomplete comparisons
in this batch and 21,465 were unobserved. Further coverage needs new scenarios and
saved states. Regenerate the gap list with `python3 -IB tools/progress.py --gaps gaps.tsv`.
These scripted checks do not establish full playthrough coverage or PC port readiness.

## History of the 100% regression

Initial timer-only
traces had no game-loop iterations. Reject those traces. With checkpoint hold disabled, the Zettai run
exposed a save/load option written into the next dialog's node table. Wave 115 corrected the five
save/load variants and passed 1,632 checks each against native and original code and 32,143,133 full
offline checks. The crash cleared but the all-native run stayed in scene 9. Wave 116 now forwards the
scene index to the virtual factory. All five originals retain the index in a1 at the call. The full suite
passed 32,143,263 checks. The original comparison accounts for the 16-byte native callout gap.
The factory warning cleared. Zettai still waited at the first title option after receiving Circle.
Wave 117 corrected the title confirmation branch, including the Mugen-2 fade and state selection.
The five-disc suite passed 32,143,503 checks. The focused suite passed 392 checks on both sides.
Zettai then accepted Circle but stalled loading the map. Wave 118 restricted automatic links to
matching kind-3 routes on adjacent floors, restored kind-4 lookup and corrected coordinates and
link distances. All 480 focused checks passed on each side. The full suite passed 32,143,673 checks.
Wave 118 Zettai new game reached scene 2 and completed 5,200 vsyncs. Review found 72 passes,
26 incomplete and zero mismatches. The corrupt control caught 96 mismatches. No receipts imported.
The saved map reached scene 2 but stalled opening an adventure script. Mugen 2 stayed on title.
Mugen 1 and both Eigou discs reached the timer limit with no game loop. With only the original
process entry substituted, Mugen 1 reached title and then crashed during save screen setup.
Wave 119 restored alternate part references on Mugen 1 and Eigou 2. All 722 focused checks passed
on each side. The full suite passed 32,143,673 checks. Recheck the Mugen 1 rendering mismatches separately.
Wave 119 Mugen 1 diagnostic replay with original process entry reached the end without the
save screen crash. It stayed on title and still had rendering differences. No gameplay credit.
Wave 120 follows save buffer pointers, copies full tails, and gates system writes on state changes.
All 860 focused checks passed on both native and original code. The full suite passed 32,144,001 checks.
The Zettai map stall is a packed selection passed whole as the second filename argument in C03930.
Wave 121 splits the packed selection into two halfwords, fixes the disc-specific list layout,
and reads all three pairs per slot up to the first missing entry. The loader rejection cases
passed 70 checks and the reader suite passed 540 on both sides. Full suite passed 32,144,061 checks.
Verify valid selection via the saved map replay. Do not import timer-only or diagnostic results.
Wave 121 saved map reached scene 2, then finished 6,500 vsyncs with 6,411 iterations,
74 passes, 26 incomplete and no measured mismatch. Review the texture release assertion
and the C06281 to C01262 floating argument warning separately. No receipts imported.
Mugen 1 returned from the startup epilogue at 0x294c28 to zero. Wave 122 preserves both
guest frames and the search continuation registers during kernel callback transfers.
All 460 focused checks passed against native and original code. Full suite passed 32,144,296 checks.
Wave 122 Mugen 1 now starts, enters scene 2 at vsync 1,638 and finishes 5,200 vsyncs with
5,115 iterations. All 502 mismatches were in C04947. Wave 123 forwards saved registers to texture
and object callback routines. The focused suite passed 1,402 checks on both sides, including
callback frame contents, and the full suite passed 32,144,566 checks. Verify the matrix packet in gameplay.
Wave 123 Mugen 1 replay reached scene 2 and all 502 C04947 samples passed. The null sink
timed out during removal after the last frame. The temporary sink and display were cleaned
up separately. Exclude this incomplete run record and replay. Mugen 2 stayed in scene 9.
Wave 124 restores the load command on normal slot confirmation and separates page movement
from category changes. Focused checks passed 908 on both sides. Full suite passed 32,144,614 checks.
Wave 124 Mugen 1 reached scene 2 with 5,115 iterations and clean shutdown. There were
72 passes, 26 incomplete and zero measured mismatches. Mugen 2 remained in title scene 9.
C01013 waited for an intro that C01012 never started. Wave 125 starts the separate intro
and selects the correct five-entry menu row. The fixture now uses distinct animation objects.
All 238 focused checks passed on both sides. Full suite passed 32,144,618 checks.
Wave 125 Mugen 2 reached scene 2 at vsync 4,367. Both Mugen 2 and Eigou 2 stayed in scene 2
without reaching battle. No credit. A separate Mugen 2 diagnostic traced script error 9 to
a failed allocation. The path lookup returned the first metadata word instead of the third.
Wave 126 corrects the destination for the four-word record and the Mugen 2 and Eigou 2
ASN allocation labels. Focused checks passed 675 on each side. Full suite passed 32,144,648 checks.
Wave 126 Mugen 2 loaded the script. The measured run stalled during loading and was
terminated with no credit. A diagnostic traced the condition vector cleanup loop to C07230
using stale a0 rather than the list supplied by C03930. Wave 127 initializes the supplied
list and tests the direct and guest paths on dirty storage. All 564 focused checks passed
on both sides. Full suite passed 32,144,672 checks.
Wave 127 Mugen 2 entered scene 2 and stalled on a stale file handle. The measured run
was terminated with no credit. A diagnostic showed C00151 closing a cached file, then
the next read reusing the closed handle. Wave 128 checks the handle at offset 0x80 of
each filename record in C00150, C00151 and C00152. First and last cache slots tested.
All 495 focused checks passed on both sides. Full suite passed 32,144,792 checks.
Wave 128 Mugen 2 completed 16,500 frames but stayed in scene 2. Eigou 2 stopped
advancing after iteration 4,120. Neither qualified. Mugen 2 layers 46 through 64
reported six mismatches in five functions. Wave 129 corrects the texture frame in
C00191, initial phase in C01341, retained index in C01351, route fields in C03888
and the first word of condition records in C04105. All 1,467 focused checks passed
on each side across five discs. Full suite passed 32,144,888 checks. Offline replay passed
C01341, C03888 and C04105. Both C00191 captures had invalid original return PCs
and C01351 lacked an indirect-call effect. No credit for these invalid replays.
Wave 129 cleared all six mismatches on Mugen 2 layers 46 through 64 (48 passes),
but that selection still stayed in scene 2. Layer 0 reached battle at vsync 12,955.
The battle comparison exposed a lost argument register during the unit scan and
missing vector state in the collision response. Wave 130 restores the indexed base
in C01689 and C06884 and the VU distance in C06864. The 303 focused checks passed
on both sides. Full suite passed 32,144,925 checks. The 15 battle captures
all returned an invalid original PC offline. Replay layer 0 live before crediting.
Wave 130 cleared the earlier argument error but exposed differences in VU Q for
C06879 and C06864. The C06879 capture left both collision centres on the stack.
Their distance matched the original Q. Wave 131 restores steering and separation
for non-player units in C06884 and the missing C01977 path update in C06864.
All 317 focused checks passed on each side. Full suite passed 32,144,939 checks. The 15 saved calls were
invalid offline (original PC zero). Require live comparison before any credit.
Wave 131 Mugen 2 layer 0 completed 16,500 vsyncs and 15,316 iterations through battle.
Review passed 909 pairs with 27 incomplete and zero mismatches. C06864 matched all
7 samples and C06879 all 34. No receipts imported. All-native Zettai new game
crashed in C03349 through C03760. Wave 132 restores the background object's
handle at event table index 0, separate from the resource cache at index 1.
All 168 focused checks passed on both sides. Full suite passed 32,144,949 checks.
Wave 132 Zettai new game and saved map each passed 74 comparisons with 27 incomplete.
Mugen 1 passed 75 with 25 incomplete. No mismatches. The corrupt control detected
96 mismatches. Mugen 2 did not reach battle. No receipts imported.
Saved-map diagnostics showed the same texture queued twice, by scene teardown
and by its parent. Wave 133 retains the root at scene +4 and looks up each part
from it. All five originals agree. The new cached-texture fixture distinguishes
the root from a missing child. All 1,454 focused checks passed on each side.
Full suite passed 32,145,681 checks. Check for texture assertions as well as scene coverage.
Wave 133 cleared the texture asserts in Zettai and Mugen 2. Both Zettai runs and
Mugen 1 passed review. Corrupt control detected 96 mismatches. Mugen 2 stayed
in scene 2 and Eigou 1 in scene 9. Eigou 2 stopped after iteration 4,120 with
253 open failures. No receipts imported. A trace showed C03418 requesting a
stale stack path for key 998, word -1. Wave 134 restores the missing-name
branches and the three separate filename buffers. All 240 focused checks
passed on both sides and the full suite passed 32,145,791 checks.
Wave 134 Eigou 2 reached scene 3 at iteration 18,575 but stopped during battle
initialization. C01641 passed invalid voice strings to C00651. Wave 135 corrects
the Eigou 2 filename and path and the Mugen 1 resource pointer. Verified the
three addresses against all five original call sites and checked both strings.
All 320 focused checks passed per side (busy resource). Full suite passed 32,145,801
checks. Eigou 1 reached title state 6, choice 1 and continued polling the card.
Investigate the nested save/load scene. No receipts imported.
Wave 135 eliminated all 84 voice file open failures. Eigou 2 then crashed
loading the second battle gauge. All three applicable discs use one key for
all three slots in C03189. Eigou 1 remained on card state 8 in the category
view. C01349 now accepts valid categories directly as in the original and
checks the saved ordinal and slot only in page view. Wave 136 passed 96 gauge
and 956 save selection checks per side. Full suite passed 32,145,873 checks.
No receipts imported.
Wave 136 Eigou 1 passed load confirmation and reached scene 2. Mugen 2 and
Eigou 1 both missed battle. The Eigou 2 gauge crash cleared. Its first battle
update skipped the default sound matrix with flag 0x40 set, then a voice
callback jumped inside C02089. Wave 137 publishes the default matrix on
masked frames on every disc and uses registered C01876 and C01877 addresses.
205 callback and 1,240 matrix checks passed per side. Full suite passed 32,145,923
checks. The captured C01646 call was invalid offline (PC zero). Require live
comparison before credit. No receipts imported.
Wave 137 Eigou 2 reached battle and completed 21,500 vsyncs, 21,331
iterations. The C01646 sample passed. C02545 mismatched 16 times and C02580
twice. Wave 138 queues the effect itself, separates opacity selection from the
fade state, and tracks the target from the saved view with the original camera
height limit. The focused suites passed 330 checks per side on five discs and
the full suite passed 32,146,133 checks. All ten visible saved calls had an invalid
original PC offline. Require fresh gameplay evidence. No receipts imported.
Wave 138 Eigou 2 finished all 21,500 vsyncs with 93 passes, 28 incomplete
and zero mismatches. C02545 and C02580 passed seven samples each. Mugen 2
layer 64 cleared dialogue but crashed loading enemy bounds. The sorted list
contained zeroes followed by float bits in place of model addresses. Wave 139
preserves the insertion position as the move source in direct calls to all 18
word insertion functions. All 3,960 focused checks passed per side on five
discs, plus 32,150,093 full checks. No saved call for the crash. Rerun layer 64.
No receipts imported.
Wave 139 Mugen 2 layer 64 cleared the enemy loading crash and finished
16,500 vsyncs. C02332 returned incompletely. Seven C06884 samples mismatched.
Layers 54 through 59 stayed in scene 2 and C00313 mismatched. Wave 138 layers
60 through 63 completed battle with three mismatches. Wave 140 restores the
save flag offsets for C01010, resolves the model owner through the correct
pointer for C02297, and restricts the final special action and repair checks
in C06853 to unit IDs 3 and 55. The focused suites passed 1,048 checks per
side. Full suite passed 32,150,131 checks. C01010 matched offline. C02297 had an invalid
return PC and C06853 lacked the indirect call effect. Require live reruns. No receipts imported.
Wave 140 Mugen 2 layers 60 through 63 finished all 16,500 vsyncs with
58 passes, 20 incomplete and no mismatches. C01010 and C02297 passed once
each and C06853 passed 180 samples. Wave 141 sets the projection dimensions
from the screen width and height, corrects horizontal scaling and uses the
pending unit flags to start the timers. All 669 focused checks passed on
each side. Full suite passed 32,150,199 checks. The seven timer snapshots and one projection snapshot were invalid offline and require live comparison. Mugen 2 layers 54 through 56 in wave 140 stayed in dialogue. No receipts imported.
Wave 141 Mugen 2 layer 64 reached battle with zero mismatches and 407 matching
timer comparisons. Layer 54 reached battle alone. Layer 56 stayed in dialogue.
Layer 59 reached battle and exposed an additional C00313 difference in the
sound bank template copied from the guest stack. Keep that comparison open.
Wave 142 combines pad masks and advances directional repeat using elapsed
frames, the correct threshold table and per-port phase index. All 280 checks
passed on each side. Full suite passed 32,150,269 checks. No receipts imported.
Wave 142 Mugen 2 all-native aborted at 185 seconds on a sprite callback.
Wave 143 resolves both C01276 callbacks from registered delegate addresses.
Mugen 2 uses 0x288218 and 0x288290. The original addiu sign-extends the
low half of each address. All 166 focused checks passed on each side.
Full suite passed 32,150,289 checks. The selected part can be absent in the synthetic
fixture, so verify the sprite callback in gameplay. No receipts imported.
Wave 143 Mugen 2 all-native entered scene 4, clearing the delegate abort.
The movie release then crashed at 188 seconds in Common_SizeTreeInsert.
Wave 144 corrects the Mugen 1 resource callback to 0x2184f8 and exercises
state 3 on all discs with a busy slot. All 252 checks matched each side.
Full suite passed 32,150,309 checks. No gameplay receipts imported.
Wave 144 Mugen 1 finished 5,200 vsyncs with 75 passes, 25 incomplete and
no mismatches. A Mugen 2 trace caught a movie transfer overwriting the next
heap block. Wave 145 restores the 0x2800 bytes reserved before alignment.
The 640 by 480 request is 0x2b0880. All 5,030 allocation sizes matched
the arithmetic instructions from the original discs. Both focused suites
passed 365 checks in total. Full suite passed 32,150,314 checks. No receipts imported.
Wave 145 Mugen 2 got past movie release. Loading screen text used an
uninitialized name pointer at +0x3c. Wave 146 restores the conditional
name index, stage section and six lines on family A and corrects family B
section selection and variant lookup. All 300 focused checks passed on
each side with empty readers. Full suite passed 32,150,454 checks.
Retest with real stage data. No receipts imported.
Wave 146 Mugen 2 reached scene 11. The first group reference still held
0xcdcdcdcd. Wave 147 restores the five-slot layout, heart resources and
sprite callbacks for Mugen 2 and Zettai. Missing group and cached texture
cases passed 3,584 checks on each side. Full suite passed 32,153,742 checks.
Exercise populated parts in battle. No receipts imported.
Wave 147 Mugen 2 cleared the missing group references. Effect placement
then queried x=32.13 on a map with half-width 24. Wave 148 uses the
original 1000 world units per grid unit for both axes on family A.
The focused suite passed 988 checks on each side including native
boundary checks. It does not replay the populated effect section.
Full suite passed 32,153,748 checks. No receipts imported.
Wave 148 cleared the scene 11 grid crash, then Mugen 2 tried to draw a
gauge using Zettai's callback. Wave 149 uses the disc-specific gauge and
marker entries and restores the original marker ranges. The handle-table
constructor and task group resize now preserve stack writes through
release and coalescing. The first differing sound bank word corresponds
to the saved release line. Recheck C00313 in layer 59. Focused checks
passed 3,120 on each side, including synthetic frame and missing-resource
cases. Full suite passed 32,153,793 checks. No receipts imported.
Wave 149 reached scene 3 in Mugen 2. A shot kept updating a freed
thruster and overwrote another effect's handler. The weapon loader had
changed a type 1 record to type 2 on an append with spare capacity.
Wave 150 restores the model pointer store in the branch delay slot.
Growing and reserved vectors passed 384 checks on each side. Full
suite passed 32,154,009 checks. Layer 59 C00313 first differs at
0x008b3e40 now. No receipts imported.
Wave 150 completed Mugen-2 battle at vsync 16500 with 110 passes,
32 incomplete and no mismatches. Eigou-1 crashed in scene 2 at vsync
13019. Wave 151 restores the panel manager indirection, six indexed
AXO slots, panel strides and per-row limits. Focused suite passed 184
checks per side and full suite passed 32,154,027 checks. No receipts
imported. Mugen-2 layer 59 remains open.
Wave 151 finished all six full-native scenarios without a mismatch.
The corrupt control reported 96 mismatches. Mugen-2's outer wrapper
exited early, but the game finished, and direct review of its exit
record, trace, hashes and receipts passed. Across the six scenarios
462 distinct pairs passed, including 84 new candidates. No imports.
Mugen-2 layer 59 still differed in C00313. A watchpoint traced the
copied word to the C00416 to C06145 allocation. Wave 152 restores
the guest frames there and in C00801. 9,010 checks matched per side.
Full suite passed 32,154,087 checks. Recheck layer 59 before sealing.
Wave 152 moved the first C00313 difference to 0x008b3e58. Watchpoints
identified the projection matrix, BGM allocation, voice angles and
sound commands as writers of the copied stack record. Wave 153 covers
these paths. The twelve functions passed 26,437 checks on each side
on five discs. Full suite passed 32,154,357 checks. No imports.
Wave 153 completed all six all-native scenarios without mismatches.
The corrupt control caught 96 errors. The first 48 layered runs found
24 disputed function-disc pairs and no conflict with historical passes.
Wave 154 corrected enemy dispatch and skipped sound transfers. Wave 155
corrected the CG slot scan, the targeting range and the release effect.
Wave 156 preserves save fields, publishes the event registers at VM entry
and follows the leader's selected target for the model update. Runtime
e77c6b4 also records controller calls made by direct jumps, with missing
and incorrect calls covered by negative tests. All 893 runtime tests passed.
The 13 reruns and the all-native sweep passed. Only reviewed L1 passes were imported.
The user approved five further attempts for C03929. The first passed after scoping the display callbacks to each
fixture. Keep the prior failure record. Use Luna workers in parallel for individual review tasks.
The controller hold list still serves the private comparison adapter.

## Current workflow

Follow docs/MILESTONES.md. This schedule supersedes earlier instructions to run gameplay before
each merge. Use Luna workers for parallel translation and offline testing. Use coord/implementation.sh
for ordinary source waves and coord/milestone.sh for live verification at 50%, 75% and 100%.
Keep the sealed low-level harness unchanged. Do not launch legacy gameplay queues between milestones.
The main measure is merged native functions. Preserve all gaps until valid L1 evidence is reviewed.

## Previous milestone at 75% gameplay batch (complete)

Measured on 5,539 of 7,380 natives (decomp a325c4bb, reruns on 0b8d0778) with the five comparison scripts, each played to its
end on a hidden display without sound: zA:20 m1A:20 m2A:100 e2A:400 e1A:800. A corrupt control (HandleTable_GetValue on zA)
gave 96 mismatches, so the comparison catches a wrong native. 5,338 (cluster, disc) pairs passed; only passes were imported:
`db/verified.tsv` has 9,710 pass rows and the all-disc verified meter went from 1,284 to 1,698 functions (23.0%). 31,689,818 unit
checks with 0 failures. The manifest's SHA-256 is in `db/gameplay_batches.tsv`. Next batch: 100%.

- **Layered runs:** a native called from another native in C++ gets no receipt. `coord/layers.py <tree> <gate dir> <out>`
  splits the natives by call depth and `coord/layer_run.sh <lane> <percent> <first> <last> <id:sample>...` runs one group with
  the rest as the original code. Include every `replaced` function for the disc in each selection.
- **One decomp fault found:** C01947, C02893 and C02919 used Mugen 1's game object address on Eigou 2 (their test too).
  `coord/literalcheck.py [tree]` compares every plain address in the sources with each disc's code; no question is left.
- **Two faults in the comparison, fixed in the runtime (f1c006d):** kernel calls the recompiled code makes by a direct jump to
  the port's handler were not logged (C05036, C05049, C05090, C05098, C05104, C05119, C05356 failed for that; all pass now),
  and five kernel calls were logged with a wrong argument count.
- **Differences without an effect in play (no receipt):** C05073, C05075, C07269 (leftover registers sent to the sound driver);
  C04947 and C00557 on mugen-1, eigou-1, eigou-2 (a matrix row that is never set); C02909 on mugen-2 (the reference drops a
  store at 0x1c0000).
- **Coverage is the limit:** 1,561 natives (28%) got a pass in this batch. Of the 88 functions on the "check in the 75%
  batch" lists below only seven ran (C01838, C01977, C02211, C03426, C03480, C05294, C05352; no failure). The rest, the saves
  and C04241's wait stay open for the 100% batch, which needs scripts that go further into the games.

## First game boots of the 75% code

The unit tests passed, but the 5,539 natives did not start in the game. Fixed here (no new functions; needs the runtime of
`coord/runtime_base.txt`). 31,689,818 unit checks with 0 failures; all five discs play their comparison script to the end:

- **Startup hang:** natives call each other directly in C++ and so went around the functions the port replaces after the
  program table is built (SIF RPC, CD init, LoadExec). Such rows carry the flag `replaced` in `db/names.tsv` (CONVENTIONS);
  the native starts with `if (::ga2::native::replaced(kAddr_X)) return callout…`.
- **Calls by address (`ga2::call`)** go through the target's own argument decoding now (registers loaded, result read back):
  63 natives read their arguments from guest registers, and a caller may know a narrower type than the callee.
- **C04541 (child list walk) never ended** for an even depth: a misread branch. The w_t90 test for C04006 had relied on it.
- **A dropped argument in C06915 and C02211** (found by the comparison on mugen-2): slot 0x48 (`CLODModel::GetAddr68Elem`)
  takes an index in a1, the listing passes 0, the natives passed nothing, so a word went to a wrong address. The unit tests'
  reference had the same mistake. Two checks for this kind of error: `[native] short call` lines on stderr (a call by address
  that sets fewer argument registers than its native target takes; once per place; judge by hand, `addr2line` on the offsets),
  and `coord/jalrargs.py <tree>` (listing against source; its 41 rows are judged, none is an error). The game runs printed nine, all harmless: Game_CallMemberDelegate_C06289
  and CObjBase::vfn_2 are forwarders that leave f12 as it came in, as the originals do.
- **`ga2_fixture_check` has a function table now**: before, it refused every fixture of a disc with opaque functions. It still
  cannot follow a native that calls another function by address.
- **Judge a game run by the last `I iter=… vsync=…` line of its trace** and by VU1 runs per second: the vsync count goes on
  and the exit code is 0 when the main loop is frozen.
- **Comparison (GA2_DIFF):** a sample whose thread goes to sleep in the original is given up at once (it held the IOP clock
  for good); unused kernel call arguments are not compared; a result passed on from a function that returns nothing is not
  compared, using it is caught; VU0 registers a logged callee changes are replayed (not stored in fixtures).
- **Two game runs at a time:** `gamerun.sh` has a second slot when 9 GB are available.
- **New check scripts** in `coord/`: `regonly.py` (natives that read registers), `delayloops.py` (loops without an exit),
  `fxdump.py` (what a recorded call did).
- **AddressSanitizer:** all five discs clean at a1ccb704 (31,665,578 checks). It needs `ulimit -s 262144`.
- **Differences without an effect in play (no receipt possible):** C05073, C05075, C07269 (leftover registers sent to the sound
  driver, which does not read them); C04947 and C00557 on mugen-1, eigou-1, eigou-2 (C04929 sends a matrix whose last row was never set).
- **Port hooks wrap about 40 natives** (listed at the start of each comparison run). Native callers go past them in C++, so
  the hooked feature does not apply there: C00448 loses the wide view of Common_SetViewScreenFromObject. Runs for evidence
  use GA2_WIDESCREEN_3D=0 (with it C00448 passes). Has to be solved before the port moves to this code.

## Implementation milestone

Wave 114 adds C03929, C01255 and C01259 for rambling and ADV startup. Native and original runs each
passed 15,402 checks across all 15 function and disc pairs. All suites finished without stand-in calls.
The combined run retained every graphics packet assertion. No saved fixtures matched these three routines.
The full offline suite passed 32,142,773 checks. Gameplay and L1 proof counts are unchanged.

## Previous offline integration

Wave 113 adds C01007, C01148, C01154, C03698 and C03706 for the title, gallery and particle systems.
Native and original runs each passed 10,112 checks across 25 function and disc pairs. No suite stopped early
or used a stand-in runtime. The saved fixture inventory had no entries for these five functions.
The full offline suite passed 32,127,371 checks. Gameplay and L1 proof counts are unchanged.

## Previous offline integration

Wave 112 adds the C03915 floor loader and corrects C03336's resource allocation to prevent a
112-byte overrun on Zettai and Mugen 2. Native and original runs each passed 3,206 checks across
10 function and disc pairs. No suite stopped early or used a stand-in runtime.
The full offline suite passed 32,117,259 checks. Gameplay and L1 proof counts are unchanged.

## Previous offline integration

Wave 111 adds 4 routines across 16 applicable function and disc pairs. Native and original runs
each passed 2,178 checks. No suite stopped early or used a stand-in runtime.
The full offline suite passed 32,116,449 checks. Gameplay and L1 proof counts are unchanged.

## Previous offline integration

Wave 110 adds 11 routines across 55 applicable function and disc pairs. Native and original runs
each passed 2,290 checks. No suite stopped early or used a stand-in runtime.
The exception cases check the restored context at the synthetic return address.
The full offline suite passed 32,114,271 checks. Gameplay and L1 proof counts are unchanged.

## Previous offline integration

Wave 109 adds 10 routines across 44 applicable function and disc pairs. Native and original runs
each passed 3,486 checks. No suite stopped early or used a stand-in runtime.
The full offline suite passed 32,111,981 checks. Gameplay and L1 proof counts are unchanged.

## Previous offline integration

Wave 108 adds 17 routines across 80 applicable function and disc pairs. Native and original runs
each passed 7,292 checks. No suite stopped early or used a stand-in runtime.
The full offline suite passed 32,108,495 checks. Gameplay and L1 proof counts are unchanged.

## Previous offline integration

Wave 107 adds 16 routines across 74 applicable function and disc pairs. Native and original runs
each passed 9,632 checks. No suite stopped early or used a stand-in runtime.
The full offline suite passed 32,101,203 checks. Gameplay and L1 proof counts are unchanged.

## Previous offline integration

Wave 106 adds 56 routines across 249 applicable function and disc pairs. Native and original runs
each passed 27,434 checks. No suite stopped early or used a stand-in runtime.
C07220 also passed 48 checks per mode across four discs. The full offline suite passed 32,091,571 checks. Gameplay and L1 proof counts are unchanged.

## Previous offline integration

Wave 105 adds 58 routines across 242 applicable function and disc pairs. Native and original runs
each passed 28,342 checks. No suite stopped early or used a stand-in runtime.
The full offline suite passed 32,064,137 checks. Gameplay and L1 proof counts are unchanged.

## Previous offline integration

Wave 104 adds t584 through t604. All 21 routines passed 17,904 checks per run across 65 applicable
function and disc pairs. Separate original comparisons exercised C04528, C04005 and C04035.
No suite stopped early or used a stand-in runtime. The full offline suite passed 32,035,795 checks.
Gameplay and L1 proof counts are unchanged.

## Previous offline integration

Wave 103 adds t564 through t583. All 20 routines passed 27,000 checks per run across 79 applicable
function and disc pairs. The comparison included the original C04528 allocator to preserve its return
register. No suite stopped early or used a stand-in runtime. The tests cover CG lists, model replacement,
aligned resource records and VM termination. The full offline suite passed 32,017,861 checks.
Gameplay and L1 proof counts are unchanged.

## Previous offline integration

Wave 102 adds t542 through t562. All 21 routines passed 6,798 checks in each of the original and
native runs across 102 applicable function and disc pairs. No suite stopped early or used a stand-in runtime.
The comparisons caught a missing texture returning the wrong value, a viewer request cleared on dispatch
failure, and the three empty entries Eigou 1 appends when motion is absent. The index loader now reads its
format and key pointers from the disc globals and handles both row groups. No matching L0 snapshots were available.
The full offline suite passed 31,990,861 checks. Gameplay and L1 proof counts are unchanged.

## Previous offline integration

Wave 101 adds C04494 and t521 through t541. All 22 routines passed 19,230 checks in each of the original and
native runs across 98 applicable function and disc pairs. No suite stopped early or used a stand-in runtime.
The batch includes the VM dispatcher, six camera destructors, configuration updates, nested model and broadcast
calls, scene record merging and stream positioning. The comparisons caught disc-specific offsets, guest register
saves visible to callbacks and a missing pointer load. No matching L0 snapshots were available.
The full offline suite passed 31,984,063 checks. Gameplay and L1 proof counts are unchanged.

## Previous offline integration

Wave 100 adds 21 routines from t441 through t520. The original and native runs each passed 10,369 checks
across 103 applicable function and disc pairs. No suite stopped early or used a stand-in runtime.
C03981 releases its stack frame before tail dispatch. The tests exercise all thirteen selectors and the
different stack layouts left by their callees. C01482 covers missing sections, failed loads and cached resources.
No matching L0 snapshots were available.
The full offline suite passed 31,964,833 checks. Gameplay and L1 proof counts are unchanged.

## Previous offline integration

Wave 99 adds 22 routines from t450 through t502. The original and native runs each passed 9,514 checks
across 89 applicable function and disc pairs. No suite stopped early or used a stand-in runtime.
C02796 clears the stream on a dispatch miss. C02188 checks distance separately from the cone angle and emission
interval. C02145 uses the previous target's count when deciding whether to retarget.
No matching L0 snapshots were available.
The full offline suite passed 31,954,464 checks. Gameplay and L1 proof counts are unchanged.

## Previous offline integration

Wave 98 adds 29 routines from t437 through t483. The original and native runs each passed 12,936 checks
across 119 applicable function and disc pairs. No suite stopped early or used a stand-in runtime.
C03935 updates the timer through a scene pointer. C01661 selects the CG slot and C01353 releases the save/load scene.
No matching L0 snapshots were available.
The full offline suite passed 31,944,950 checks. Gameplay and L1 proof counts are unchanged.

## Previous offline integration

Wave 97 adds 14 routines from t431 through t448. The original and native runs each passed 3,931 checks
across 41 applicable function and disc pairs. No suite stopped early or used a stand-in runtime.
C01959 computes the distance between two positions. C07177 reads position and orientation from
the transform, and C01135 reads the embedded scene flags used to draw gallery rows.
No matching L0 snapshots were available.
The full offline suite passed 31,932,014 checks. Gameplay and L1 proof counts are unchanged.

## Previous offline integration

Wave 96 adds 19 routines from t425 through t430. The original and native runs each passed 7,797 checks
across 90 applicable function and disc pairs. No suite stopped early or used a stand-in runtime.
C01957 now follows the aim update after the distance comparison. C07171 keeps scaled coordinates
on the inactive path, and C02697 clears the group flag on the key 0x17 path.
No matching L0 snapshots were available.
The full offline suite passed 31,928,083 checks. Gameplay and L1 proof counts are unchanged.

## Previous offline integration

Wave 95 adds 16 routines from t425 through t430. The original and native runs each passed 4,049 checks
across 62 applicable function and disc pairs. No suite stopped early or used a stand-in runtime.
C06857 preserves the Crest mode-3 branch. Collision tests now reach C03025 on all five discs.
No matching L0 snapshots were available.
The full offline suite passed 31,920,286 checks. Gameplay and L1 proof counts are unchanged.

## Previous offline integration

Wave 94 adds 24 routines from t419 through t424. The original and native runs each passed 3,315 checks
across 81 applicable function and disc pairs. No suite stopped early or used a stand-in runtime.
C02069 still checks the attack timeout when its record list is empty. The tests now exercise empty lists
on both sides of the timeout and check the callback. No matching L0 snapshots were available.
The full offline suite passed 31,916,237 checks. Gameplay and L1 proof counts are unchanged.

## Previous offline integration

Wave 93 adds 26 routines from t412 through t418. All 84 applicable function and disc pairs ran
against the original code, with 9,708 checks on each side and no interrupted suites or stand-in runtime.
The comparisons exposed a timer update on an active model. Tests now check the matrix copy and
timer separately, along with overlapping stack saves in C03042. The two dispatch entries C04090
and C04682 were exercised directly on all five discs.
The full offline suite passed 31,912,922 checks. Gameplay and L1 proof counts are unchanged.

## Previous offline integration

Wave 92 adds 24 routines from t406 through t411. All 87 applicable function and disc pairs ran
against the original code, with 4,646 checks on each side and no interrupted suites or stand-in runtime.
Tests cover the event and dialog updates, unit callbacks, title displays, projectile effects and
both animation callback sequences for an attached projectile.
The full offline suite passed 31,903,214 checks. Gameplay and L1 proof counts are unchanged.

## Previous offline integration

Wave 91 adds 24 routines from t400 through t405. All 76 applicable function and disc pairs ran
against the original code, with 5,843 checks on each side and no interrupted suites or stand-in runtime.
The comparison caught an overlapping dialog write that changes a saved register. Tests cover
empty and populated selection panels, projectile collisions and motion, and the return register
of the earlier C01693 collision probe.
The full offline suite passed 31,898,568 checks. Gameplay and L1 proof counts are unchanged.

## Previous offline integration

Wave 90 adds 24 routines from t394 through t399. All 106 applicable function and disc pairs ran
against the original code, with 5,452 checks on each side and no interrupted suites or stand-in runtime.
The comparison corrected an Eigou-2 scene callback argument. Tests cover map destination selection,
fade completion, target range boundaries, text box updates and scene transitions.
The full offline suite passed 31,892,895 checks. Gameplay and L1 proof counts are unchanged.

## Previous offline integration

Waves 88 and 89 add 48 routines from t382 through t393. All 157 applicable function and disc pairs ran
against the original code, with 2,166 checks on each side and no interrupted suites or stand-in runtime.
The comparison includes the title sound settings follow-up. It exposed a four-byte offset error in the
second Eigou-2 selection record. The corrected implementation preserves adjacent entries and stores both
selection metadata fields. The event resource fixture now checks both pending states.
The full offline suite passed 31,887,443 checks. Gameplay and L1 proof counts are unchanged.

## Previous offline integration

Wave 87 adds 24 routines from t376 through t381. All 83 applicable function and disc pairs ran
against the original code, with 7,942 checks on each side and no interrupted suites or stand-in runtime.
Coverage includes repair targets, scene settings, chapter parsing, effect transitions, virtual callbacks
and Eigou-1 title initialization. Out-of-range repair targets retain steering without spending ticks.
The full offline suite passed 31,885,327 checks. Gameplay and L1 proof counts are unchanged.

## Previous offline integration

Wave 86 adds 18 routines from t370 through t375. All 66 applicable function and disc pairs ran
against the original code, with 1,990 checks on each side and no interrupted suites or stand-in runtime.
Coverage includes panel initialization, quoted titles, HUD projection and selection, and scene markers.
Comparisons corrected unit vector initialization, texture cache keys, Eigou-2 selection and the color count clamp.
The full offline suite passed 31,877,385 checks. Gameplay and L1 proof counts are unchanged.

## Previous offline integration

Wave 85 adds 22 routines from t364 through t369. All 81 applicable function and disc pairs ran
against the original code, with 1,202 checks on each side and no interrupted suites or stand-in runtime.
Coverage includes scene diagnostics, unit motion, collision timers, render targets and indexed names.
Comparisons corrected movement scaling, callback dispatch, timer behavior and disc-specific scene startup.
The full offline suite passed 31,875,395 checks. Gameplay and L1 proof counts are unchanged.

## Previous offline integration

Wave 84 adds 24 routines from t358 through t363. All 100 applicable function and disc pairs ran
against the original code, with 1,470 checks on each side and no interrupted suites or stand-in runtime.
Coverage includes scene resources, ranked selection, save flags, material selection and event timers.
Comparisons corrected the ranking eligibility test, Zettai flag offset and Mugen-2 material address.
The full offline suite passed 31,874,193 checks. Gameplay and L1 proof counts are unchanged.

## Previous offline integration

Wave 83 adds 24 routines from t352 through t357. All 96 applicable function and disc pairs ran
against the original code, with 1,052 checks on each side and no interrupted suites or stand-in runtime.
Coverage includes panel transitions, texture records, material selection, scene targeting and render order.
Comparisons corrected the transition argument order, the scene word table, the Mugen 2 slot manager,
stable depth ties, scene claim codes and behavior at progress and flag boundaries.
The full offline suite passed 31,872,723 checks. Gameplay and L1 proof counts are unchanged.

## Previous offline integration

Wave 82 adds 24 routines from t346 through t351. All 92 applicable function and disc pairs ran
against the original code, with 1,994 checks on each side and no interrupted suites or stand-in runtime.
The tests cover scene groups, interface events, staff roll state, sound settings and scene flags.
Comparisons corrected a scene-byte lookup, the unmatched selection path, and the status comparison
and progress thresholds when scene timing is disabled. Sound tests also check the queued commands.
The full offline suite passed 31,871,671 checks. Gameplay and L1 proof counts are unchanged.

## Previous offline integration

Wave 81 adds 24 routines from t340 through t345. All 89 applicable function and disc pairs ran
against the original code, with 1,674 checks on each side and no interrupted suites or stand-in runtime.
The tests cover collision effects, scene transitions and command retirement, record selection,
display updates and model indicators. A separate comparison of four earlier functions passed all
15 applicable pairs and 234 checks per side, including the C01675 sparse search and its bounds.
The test runner now reports failed assertions even when a suite returns zero.
The full offline suite passed 31,869,677 checks. Gameplay and L1 proof counts are unchanged.

## Previous offline integration

Wave 80 adds 24 routines from t334 through t339. All 96 applicable function and disc pairs ran
against the original code, with 1,726 checks on each side and no interrupted suites or stand-in runtime.
Coverage includes event slots, scene and background models, staff roll requests, record totals
and scene handle updates. Comparisons corrected per-disc counts, source arrays and entry offsets,
the event completion write, the signed handle index and the staff roll list order.
The full offline suite passed 31,868,225 checks. Gameplay and L1 proof counts are unchanged.

## Previous offline integration

Wave 79 adds 20 routines from t328 through t333. All 93 applicable function and disc pairs ran
against the original code, with 3,286 checks on each side and no interrupted suites or stand-in runtime.
Coverage includes scene parts, model snapshots, texture loading, event commands, archive requests,
thumbnail lists and collision cursors. The comparison identified the Eigou 1 parts array at +0x60
and work area at +0x68. The frame audit now reads individual disc sizes for shorter variants.
The full offline suite passed 31,866,499 checks. Gameplay and L1 proof counts are unchanged.

## Previous offline integration

Wave 78 adds 26 routines from t322 through t327. All 111 applicable function and disc pairs ran
against the original code, with 2,147 checks on each side and no interrupted suites or stand-in runtime.
Coverage includes effects, model lists, cameras, staff roll resources, adventure interface state,
archive and cache operations, particles and scene setup. C00986 runs on the EE scheduler with
synthetic memory card responses and plugin callbacks and exercises the missing bank path.
The full offline suite passed 31,863,213 checks. Gameplay and L1 proof counts are unchanged.

## Previous offline integration

Wave 77 adds 32 routines from t316 through t321. All 124 applicable function and disc pairs ran
against the original code, with 1,616 checks on each side and no interrupted suites or stand-in runtime.
Coverage includes scene transitions, title release, file requests, event setup, list operations, slot
transfers and range emitters. The effect tests in the next batch exposed a missing pointer lookup
in the existing model constructors. The shared fix passed 168 checks per side across all 12 applicable
constructor and disc pairs.
The full offline suite passed 31,861,066 checks. Gameplay and L1 proof counts are unchanged.

## Previous offline integration

Wave 76 adds 34 routines from t310 through t315. All 157 applicable function and disc pairs ran
against the original code, with 3,136 checks on each side and no interrupted suites or stand-in runtime.
Coverage includes the staff roll, camera and movie scenes, model queues, palette parsing, event
conditions, cache and bank handling. All five discs passed both insertion and shrinking of condition
vectors. The private comparison build now uses the stock-size test registry for high text addresses.
The full offline suite passed 31,859,450 checks. Gameplay and L1 proof counts are unchanged.

## Previous offline integration

Wave 75 adds 31 routines from t305 through t309. All 139 applicable function and disc pairs ran
against the original code with 1,656 checks on each side, no interrupted suites and no stand-in runtime.
Coverage includes cache preservation, model and texture loading, event key dispatch and CG layout.
C00468 reaches IPU setup and the cold framework CD bind. Opening and playing a movie remain
for the gameplay batch at 100%.
The full offline suite passed 31,856,314 checks. Gameplay and L1 proof counts are unchanged.

## Previous offline integration

Wave 74 adds 38 routines from t298 through t304. All 158 applicable function and disc pairs ran
against the original code, with 2,785 checks on each path and no interrupted suites.
Coverage includes common file loading, resource maps, gallery and model operations and movie controls.
C00296 is checked through the initial CD service wait on all five discs. Later framework startup
and full boot remain for gameplay verification at 100%.
The full offline suite passed 31,854,658 checks. Gameplay and L1 proof counts are unchanged.

## Previous offline integration

Wave 73 adds 31 routines from t293 through t297. All 138 applicable function and disc pairs ran
against the original code, with 2,963 checks on each path and no interrupted suites.
Coverage includes controller and IOP startup, cache insertion, synchronous file loading,
map and model loading, movie commands and the manager destructor. The manager test gives
the audio and cleanup globals distinct objects on each disc.
The full offline suite passed 31,852,323 checks. Gameplay and L1 proof counts are unchanged.

## Previous offline integration

Wave 72 adds 29 routines from t287, t288 and t290 through t292. All 112 applicable function and
disc pairs ran against the original code, with 2,166 checks on each path and no interrupted suites.
Tests exercise menu effects, controller packets, record insertion, handle selection and unit dispatch.
The offset-shot checks distinguish the position from the direction. Turning shots interpolate using
elapsed time with the correct duration address on Eigou 1.
The full offline suite passed 31,849,360 checks. Gameplay and L1 proof counts are unchanged.

## Previous offline integration

Wave 71 adds 29 routines from t283 through t286 and t289, including model collection constructors,
placed shots, common requests, controller setup and SDK initialization. All 114 applicable function
and disc pairs ran against the original code, with 4,063 checks on each path and no interrupted suites.
Coverage includes the per-disc model transforms, live callback registers, inline collection fields,
and the model slot offset used by both placed-shot variants.
The full offline suite passed 31,847,194 checks. Gameplay and L1 proof counts are unchanged.

## Previous offline integration

Wave 70 adds 14 group, model, voice and effect routines from t281 and t282. All 35 applicable function
and disc pairs ran against the original code, with 1,091 checks on each path and no interrupted suites.
The synthetic task queue binds CTaskBase_vfn_3 to the corresponding guest table slot. Model allocation
tests distinguish the inline model field from the draw record and check floating-point restoration.
The full offline suite passed 31,843,131 checks. Gameplay and L1 proof counts are unchanged.

## Previous offline integration

Wave 69 adds 31 group, aiming, model and shot routines from t275, t277, t278 and t280.
All 92 applicable function and disc pairs ran against the original code, including the formerly
unreached guest entry calls. The native and original runs each passed 1,850 checks.
Review of the six frame warnings confirmed the save loops and helper layouts. The aiming tests
distinguish the child from the target and exercise live floating-point registers in a callback.
The constructors use disc-specific matrix and budget fields and skip both optional models in zero mode.
The full offline suite passed 31,842,040 checks. Gameplay and L1 proof counts are unchanged.

## Previous offline integration

Wave 68 adds 21 functions from t273, t274, t276 and t279. The frame review passed and the data audit
checked 24,558 uses. All 100 applicable function and disc pairs ran against the original code.
Each path passed 864 checks. The controller tests distinguish alignment and direct-command buffers,
exercise distinct slot counts and check the successful close return. The file callback receives a
sign-extended word. The effect budget and amount use different records. C05967 now runs on a fresh
emulated kernel for each search order and verifies the returned address and both installed handlers.
The full offline suite passed 31,840,190 checks. Gameplay and L1 proof counts are unchanged.

## Previous offline integration

Wave 67 adds 19 functions across t265 to t267 and t272. They cover scene, CG and voice updates,
streaming, thread suspension and TLB setup. The two difficult exception entries stay out of the count.
The comparison exercised all 79 applicable function and disc pairs. Each path passed 1,313 checks.
The tests cover the per-disc interface fields, the signed Eigou 1 addresses and the register
written by the disabled queue's branch delay slot. The frame review checked the shared save loop
against each original prologue. No port changes were required.
The full offline suite passed 31,839,326 checks. Gameplay and L1 proof counts are unchanged.

## Previous offline integration

Wave 66 adds 13 controller routines from t268 through t270 and host binding tests from t271.
Runtime 2926261 keeps its controller handlers when installed. The offline tests cover all, selective and
disabled native installation. No runtime files changed. The data audit checked 24,413 uses.
The generated reference functions are port stubs. The private comparison rebuilt 65 reference bodies
from the five original ELFs and checked their instruction words. Native and original paths each passed
1,705 checks. Host routing passed 1,380 further checks across the five discs.
The full offline suite passed 31,838,013 checks. Gameplay and L1 proof counts are unchanged.

## Previous offline integration

Wave 65 adds 36 functions from t262 through t264. They cover queue and draw callbacks, sound commands,
exception records, display lists and library functions. The runtime remains 2926261.
All 36 passed the frame audit. The data audit checked 24,373 uses. The generated bindings matched on five discs.
Fifteen targeted runs passed 4,624 checks. Comparison reached all 173 applicable function and disc pairs.
Native and original paths each passed 4,624 checks with no interrupted suites or stand-in runtimes.
The six queue wrappers save the nested link at entry + 0x10. C05589 dereferences the active exception pointer
before adding eight. The C01290 fixture checks both pool records and their backing allocations.
The full offline suite passed 31,834,928 checks. Gameplay and L1 proof counts are unchanged.

## Previous offline integration

Wave 64 adds 82 functions from t256 through t261, including dialog controls, scene and model callbacks,
multistream requests, exception handling and SCREAM commands. The runtime remains 2926261.
The data audit checked 24,368 uses. The frame scan covered 82 functions. C01529 saves s0, s1 and ra in 0x20 bytes.
The scanner includes the following prologue on Eigou disc 1. The last delay slot is at 0x161374.
Generated bindings matched on five discs. Targeted runs passed 4,252 checks, including 765 from the older
C04259 suite selected by the numeric filter. W259 alone passed 115 checks per disc.
The comparison reached all 381 applicable function and disc pairs. Native and original paths each passed 3,487
checks with no interrupted suites or stand-in runtimes. C05402 sends two words. C05538 advances before its
first handler lookup. C01529 checks both selection and count on Mugen disc 1 and both Eigou discs.
The full offline suite passed 31,830,304 checks. Gameplay and L1 proof counts are unchanged.

## Previous offline integration

Wave 63 adds 77 functions from t250 through t255, including scene callbacks, graphics packets, SCREAM commands,
file service and interrupt wrappers, table traversal and exception helpers. The runtime remains 2926261.
The frame audit covered 77 functions and the data audit checked 24,296 uses. Generated bindings matched on five discs.
The 30 targeted runs passed 4,356 checks. The comparison reached all 351 applicable function and disc pairs.
Native and original paths each passed 4,356 checks with no interrupted suites or stand-in runtimes.
Use ORIGCHECK_CALLEES=C05132 so the original DMA lookup sees the entire index register. A high word can make
the index invalid even when the low word is 3. C04612 and C04613 store the tagged second word below the first.
The full offline suite passed 31,826,817 checks. Gameplay and L1 proof counts are unchanged.

## Previous offline integration

Wave 62 adds 96 functions from t244 through t249. These cover multistream I/O, AXL packets, model and scene
cleanup, sound management, callbacks, stack unwinding and SCREAM. The port runtime is 2926261 with the
0.14.3 graphics dependency at 051b645. The frame audit covered all 96 functions. The data audit checked
24,185 uses and the generated bindings matched on all five discs.
All 30 targeted runs passed 5,750 checks. The comparison reached all 416 applicable function and disc pairs,
with 6,630 checks each on the native and original paths, zero failures and no interrupted suites.
The comparison harness supplied a runtime for 30 calls per disc in t244. The stream tests simulate IOP
completion on vertical sync. C04832 stores the semaphore at handler + 4. C00561 and C00562 pass the manager's
first word as the callback context. C03549 destroys both voice slot arrays before calling the base destructor.
The full offline suite passed 31,822,461 checks. Gameplay and L1 proof counts are unchanged.

## Previous offline integration

Wave w61 adds 156 functions from six slices: t238 (releases of models and effects, fading panels, scenes), t239 (clump effect
releases, scene and frame set-up), t240 (model effects, event commands), t241 (GS packets, atomic drawing, the sound RPC thread,
exception contexts, SCREAM commands, deleting destructors), t242 (the sound source classes and their per-frame updates, voice
slots, the movie manager, font textures) and t243 (SDK: CD, DMA, file and kernel calls); their functions are the `w_t238_*` to
`w_t243_*` rows of `db/names.tsv`. Every function was read against its original listing before the first build.
The offline comparison ran every applicable original function on each disc (678 function and disc pairs).
The native and original runs each passed 35,770 checks, with no interrupted suites or stand-in runtimes.
For reproduction use ORIGCHECK_CALLEES="C00646 C00849 C00850 C00878 C00904 C04826 C05574" to include the original
clump release, pool free, sound constructors and type-info constructor. C03125 now preserves the previous return
register when the heap block is null. The original sound constructors test the whole flag register. Older typed
helpers narrow it to 32 bits, so the new callers normalize it first. Checkpoint injection is tested in the normal
native suite. The original RTTI comparison exercises cold and warm guest state without injecting a scheduler stop.
Gate scan, data address audit, five-disc binding comparison and 31,816,711 unit checks with 0 failures on runtime 2926261.

- **Audit of the older functions with two bodies, finished** (one body for recompiled callers, which lockstep checks, and one for
  C++ callers). `src/axl` and `src/common`: two faults, both corrected here with tests of the C++ body. C02916 flagged
  memory inside the manager instead of the object it points to; C02223 did nothing (it now takes output and count, as the
  original passes a1 and a2 on to C02355). Neither had a C++ caller. About 45 of these ~570 functions were compared only with their
  guest path, not with a listing; in `src/game`, `src/lib` and `src/sdk` only 45 were compared with a listing.
- **No C++ body, or one that ignores its arguments:** C05607, C05516, C05806, C05807, C06389, C06785, C07230, C04898, C03052,
  C03266, C05088, C05089; C06406 and C06409 ignore typed arguments. Write the body before a native calls one of them.
- **Not covered by tests:** C01328 with a negative number; event commands with only one singleton missing; the table stores a base
  destructor overwrites (OCSharp, OCLucky, UnitFriend, C06358, C06594, C06619, C06633); sceDmaWatch with limit 0; the arguments of
  C05522's last indirect call; C05569 with a description that starts after pc; C00284 with only the second word 0; the limits of
  C00854's second block.
- **Routines without a cluster of their own, still recompiled:** behind C02692, C02771, C05952, C05256 and C00558 (zettai 0x120730).

## Previous offline integration

Wave w60 adds 156 functions from six slices: t232 (background music, the history panel, placed models, scenes), t233 (model
sets and caches, cameras, scenes, labels), t234 (model effects and window destructors), t235 (sound commands, movie opening, the
exception frame search, static destructors), t236 (SIF, DMA, pad, memory card and file calls) and t237 (voice slots, the sound
service manager, sound sources, the file request queue, the movie release, the image store thread); their functions are the
`w_t232_*` to `w_t237_*` rows of `db/names.tsv`. The functions
also ran as the original code under the same tests on five discs (`coord/origcheck.py`): all 138 or 139 of a disc were reached
and no difference is left.
Gate scan, data address audit, five-disc binding comparison and 31,781,208 unit checks with 0 failures on runtime 2926261.

- **First wave on the runtime `native-rt60`** (2926261, `P/generated53`): function ends, delay slots, raw-bit VU MAX/MINI, DMA and
  IOP cases. `include/ga2/vu0.h` compares max and min the same way (sign and magnitude of the raw bits).
- **One fault found by the comparison with the originals, in an older function:** the C++ path of C03526 (is a particle emitter
  finished?) returned the live count instead of 0 while the emitter still has lifetime. Its guest path was right, so lockstep
  never saw it; only C++ callers (C03511, now C03513) were affected. `runW233Misc` now covers the lifetimes.
- **Older functions with two bodies are a blind spot.** About 300 test `ctx->pc` and have one body for recompiled callers, which
  lockstep checks, and one for C++ callers, which only their unit tests check. The files in `src/game`, `src/lib` and `src/sdk` were
  read once: no fault, but only 45 functions against a listing. `src/axl` and `src/common` are still being read. Fragile:
  C05697, C05687, C03812, C03835 and C03838 take values from guest registers instead of parameters (their present C++ callers set
  them); `rd::vectorInsertAux` copies the value earlier than the original; C01554 converts NaN by another routine.
- **Set-ups that misled the new tests:** the SCREAM send buffer holds 0x1000 bytes (seed the free word with 0xff0); the arctangent
  needs its constants (`kData_AtanTable`); `kData_V2ce420_C04239_t160` is the mode word itself, not a pointer; a task from the base
  constructor has no function at +0x18 of its table; a call-out runs the callee 0x10 below the native's frame. For origcheck: a
  test that compares memory images must call `::origcheck::readOnlyData()`, a function passed by address is not redirected (wrap
  it in a lambda), and the original sees the game's own gp. The value C00060 leaves in v0 is a timer count: never compare it.
- **Test corrected:** t230's clump pool was initialised with 8 bytes; the third argument of `AxlFixedMemPool_Init` is the size of
  the memory in bytes, not a count.
- **Routines without a cluster of their own, still recompiled** (they are not in the 7,380): behind C04368 and C04381 (+0x88),
  behind C04389 (+0x18, sound command 0x27) and C04391 (+0x18), zettai 0x157350 (second callback C06774 passes for C06776), zettai
  0x200510, 0x200538, 0x200548 and 0x200558 (behind C04095), and those behind C02582, C02711, C02855 and C03049.
- **Not covered by tests:** C05565 with a null first list and with a sortable array of lists; C05020's bit 1; the managers C03649
  creates when missing; C07157 and C02855 with an invalid script index; the table stores of CLogWin, CRmbPhase and
  CSLGEffectFlip; C00155 with a name record whose handle is 0; C00399 with a change of light set or view object.

## Previous offline integration

Wave w59 adds 130 functions from five slices: t227 (voices, background music fades, the movie player, exception frames, file
read, event drawing), t228 (events, sprites, model drawing, list screens, gauges, sound stream control, CMatEffect), t229
(model parts and followers, atomics, screen capture, sound slots and commands, memory card and sound driver calls), t230 (model
atomics, colour points, labels, panels, window destructors, SIF calls) and t231 (sound commands, MPEG and memory card
calls, sound bank load, tasks and scenes); their functions are the `w_t227_*` to `w_t231_*` rows of `db/names.tsv`. The functions also
ran as the original code under the same tests on five discs (`coord/origcheck.py`): no difference is left.
Gate scan, data address audit, five-disc binding comparison and 31,739,058 unit checks with 0 failures on runtime f1c006d.

- **One fault found in review:** `Sce_StreamStep_C05052` left out two calls in mode 2, the original only the padding.
  Fixed, with tests of state 1.
- **One fault found by the comparison with the originals:** `Game_AdvancePanel_C03391` made the event mode object 0x100 bytes
  on Mugen 2, the original 0xf8 (its test had the same size). All other places that make this object were checked. The message
  for an unaligned buffer in `AxlMsFileRead` gets no argument in the original; the text has no placeholder.
- **C04303 and C04335 are sound commands** (number 0x17, and SOUND_StartCommand), not a queue of sound ids as first named.
  The code was right; names, notes and test are corrected. `Game_SoundEndCommand_C04224` stages the command behind the used
  part of the buffer and clears the pending number and count, so a test must look at the staged record.
- **Test set-ups that misled the new tests:** a t169 `World` runs its scheduler once (reset it before a second run); a native
  called directly inside `world.run` needs `g_env.ctx`; `t181test::freedCg` gives nodes whose own words are links by then
  (compare with the fixed addresses). `same()` in `tests/w_t213_support.h` prints the first eight words that differ.
- **Not covered by tests:** which text `_quantMatrixExtension` hands to its first error report.
- **Runtime for the next wave:** branch `native-rt60` has the port's fixes of 2026-12-23 (function ends, delay slots, raw-bit
  VU MAX/MINI, DMA and IOP cases) and needs the newer generated code; `mkwork.sh` picks the set that fits a tree's runtime.

## Previous offline integration

Wave w58 adds 138 functions from seven slices: t220 and t221 (homing, cross, clipped, flash and model beams), t222 (labels,
units, sprite and clump drawing, sound entries, CD and file calls), t223 (glow effects, object release, sound reset, file
calls), t224 (task and model objects, hash tables, shots, file calls), t225 (textures, units, colour levels, file calls) and
t226 (objects, texture pairs, streams, sound and file calls); their functions are the `w_t220_*` to `w_t226_*` rows of
`db/names.tsv`. The 138 functions also ran as the original code under the same tests on five discs (`coord/origcheck.py`).
Gate scan, data address audit, five-disc binding comparison and 31,665,578 unit checks with 0 failures on runtime affa147.

- **The comparison with the originals found one fault:** `sceLseek64` (C05923) asked for an 8 byte reply, the original for 4
  (the test had the same mistake; the requests of all other callers of C05887 were compared and match). C04296 printed 0
  where the original prints its argument. Now no difference is left on any disc.
- **All-natives comparison on mugen-1 is judged too:** no fault with an effect. `Game_GetRecordFlag1` (C06796) tests the
  limit first now, as the original does. Left: mugen-2, eigou-2 and the rest of zettai's list.
- **`Libc_fflush` also corrects `__srefill` (C05651):** a stream with flag bit 3 and no buffer returned -1 (end of input);
  now it gets a buffer and reads. The t127 test had the same mistake.
- **Waits in comparison runs:** `tests/w_t176_support.h` hands a due checkpoint on to the scheduler there. Without that an
  original stops at its first checkpoint for good. The scheduler resumes a thread only at an address with a function: the
  test registers one there, else the thread is dropped and the test ends at its time limit on both sides (C04831).
- **Known harmless difference:** the bank load wait (C05381, C05383) prints "collision" on every round. The native makes one
  round per scheduler event, the original hundreds, so the original prints the line more often.
- **Ten text checks of t222 / t226 fail on both sides** of a comparison: the game's own messages replace the test's there.
  The printed text was compared and is identical on every disc.
- **All-natives comparison on eigou-1 is finished** (`coord/origcheck.py` with ORIGCHECK_ALL=1): seven faults in older code,
  six fixed in w57, the last here: `Libc_fflush` (C05619) returns 0 for a stream without a buffer (it returned 8). C01610
  also sign-extends its index now. Two "harmless" rows were judged without their listings: sceGsExecStoreImage and C05275.
- **`sceFsSifCallRpc` (C05887) returns 0 or 1, never a negative value:** its callers' `bgez` is always taken, so a request
  that finds no free packet goes on with the old reply word, and waits when that word is not 0. Their failed-call paths
  cannot run.
- **Test gap closed:** every primitive writes its vertices at the same address, so the beam and shot tests of t213, t220 and
  t221 compared only the last one. `tests/w_t213_support.h` now logs the vertices of each primitive.
- **Tests need `GA2_GS=cpu`:** without it runW206Sdk fails or crashes. The gate sets it now.
- **Not covered by tests:** C07044's uncut path; the exact edges of C02367's cone and fades; C03094's other modes; C04296's
  prints for bank mode 1; C04272's wait loop; C05214's failed bind and fallback; C05942 unbound; handle table allocation in
  C03095 and C03183; C02084's rejection on zettai and mugen-2; C01958 and C02144 without an owner word; C07020 and C02677
  with a zero total; the file system start in C05925, C05926, C05905 and C05897; C04442's second round; C00095 returning 0;
  the zero bucket counts in t224 and C07233; C05870's -2 and -3; a reply that is already there in C05381, C05383, C05385 and
  C05387; the leftover arguments C05236 passes to sceSdRemote.
- **Check in the 75% batch:** the list above and the lists in the earlier sections below, C04241's wait, and saves
  (C00946 changed in w57).
- **Pad functions the runtime replaces (decide by about 90%):** C05167, C05172, C05173, C05175, C05176, C05178 to C05183,
  C05185 and C05186 (`coord/hold.tsv`); about 670 other functions wait behind them.
- **Frontier after this wave:** 5,539 of 7,380 functions are native (75.05%). Also stuck: C05967 and what waits for it,
  C05528, the INTC_STAT fix (C05794, C05795) and C05295.

## Previous offline integration

Wave w57 adds 116 functions from five slices: t215 (exception helpers, voice entries, sound start-up and streams, SDK), t216
(game events, maps, movie stream start, IOP start-up, file calls), t217 (map lines, menus, text, sound commands), t218 (model
drawing and cloning, bars, strips, textures, sound flush) and t219 (sound allocation, model and effect drawing, file calls);
their functions are the `w_t215_*` to `w_t219_*` rows of `db/names.tsv`. The 116 functions also ran as the original code under the same tests on five discs (`coord/origcheck.py`); the faults it found are fixed (below). Gate scan, data address audit, five-disc
binding comparison and 31,601,892 unit checks with 0 failures on runtime affa147.

- **Fault fixed in older code:** `CLODModel::vfn_5` (C01782) ignored its index argument and used register a1. C02330 and
  C02343 (mugen-1, eigou-1, eigou-2) pass 0 from C++, so the entry depended on what a1 held. Both tests now leave 1 in a1.
- **Faults the comparison with the originals found (tests had the same mistakes):** C01283 read its second array at +0x100,
  not +0x108, on mugen-1 and eigou-2; C02309 hid a label on eigou-1 that the original draws; C02606, C03132 and C06973 used
  0.001 rounded (0x3a83126f), the original has 0x3a83126e. In older code: C00083 returned 4 for an object already queued (the
  original returns 1), C03714 had its mode test the wrong way round, C01799 ended its range at the last entry and not at the
  first score above the threshold, C03074 cleared a word for events other than 1, C00946 overwrote the state word 0x39
  after a save record difference (the code that writes save files), C04991 returned 1 without its chunk (original 0). The other differences are effects of the test world (C04271, C02671, the CUnitOC
  constructors).
- **New check, `coord/floatcheck.py <decomp tree> [tNNN]`:** decimal literals that C++ rounds to another value than the
  original has. Clean over all natives after the fixes above.
- **Two wrong callees in this wave:** C01364 called C06709, which only zettai has; the others call C00705. C02615 used the
  accessor of mugen-1 and eigou-2 on eigou-1 (harmless: both read the same word there, so no test can tell them apart).
- **New check, `coord/callcheck.py <decomp tree> [tNNN|cluster] [k/n]`:** compares the direct calls of each disc's code with
  the functions the source names there. A call through a landed helper is listed as MISSING; look at each.
- **New check, `coord/argcheck.py <decomp tree>`:** natives that read an argument register their C++ parameter should give.
  A C++ caller must load the register for them (C04686, C02022).
- **New script, `coord/suites.sh <wN> <slice number> ...`:** builds in the quick lane and runs the slices' suites on five
  discs; it stops on a build failure. `precheck.py` now skips files that passed and did not change.
- **VU0 field masks:** write `vu0::X | vu0::Y`, never a number (X=1, Y=2, Z=4, W=8). Two numbers were wrong in t219.
- **Handed back:** C05295 (`_sceMpegPictureData0`), which loops on IPU, GIF and DMA registers.
- **Not covered by tests:** C00624's SIF handshake after a reboot; C05329's abort flag while skipping; C04413's assertion;
  C01412's extra instructions at zettai 0x155450; C00375's number formatting (the test's format is `%lx`); C05904's -11 path;
  C07004's model reload; C04093's trap for zero rows and its limit of 20; C04884's assertions; C04271's initial wait; C04291
  with a full buffer; C02526's vtable stores; C05917's call that is not sent; the draw state of C01289, C04696 and C02642.
- **Check in the 75% batch:** the list above and the lists in the earlier sections below; also a sound flush that waits inside
  C04241 (in a test the scheduler looked for the caller's return address instead of a native's entry). Rerun `coord/ASAN.md`
  first; four of the five discs never ran under the address sanitizer.
- **Pad functions the runtime replaces (decide by about 90%):** C05167, C05172, C05173, C05175, C05176, C05178 to C05183,
  C05185 and C05186 (`coord/hold.tsv`); about 670 other functions wait behind them.
- **Frontier after this wave:** 5,401 of 7,380 functions are native (73.2%); 134 more reach 75%. Also stuck: C05967 and what
  waits for it, C05528 and the INTC_STAT fix (C05794, C05795).

## Previous offline integration

Wave w56 adds 118 functions from five slices: t210 (thrusters, beams, game objects, SDK exit and file calls), t211 (draw
callbacks, markers, scenes and screens), t212 (trails, the target marker, the ending), t213 (lines, homing shots, shots and
destructors) and t214 (clump and gauge drawing, state steps, sound); their functions are the `w_t210_*` to `w_t214_*` rows of
`db/names.tsv`. All 118 sources were read against the listings, and their tests also pass with the recompiled original on all
five discs. Gate scan, data address audit, five-disc binding comparison and 31,575,277 unit checks with 0 failures on runtime
affa147.

- **Two eigou-1 faults fixed:** C03026 (this wave) chose the beam colour by kind 0x37 on every disc; eigou-1 has 0x41. C03287
  (landed in wave t35) used the forced states 0xb to 0xe on every disc; eigou-1 has 0xd to 0x12. The old test of C03287 had
  the same wrong range, so it passed. A test's numbers must come from the listing of each disc, not from the native.
- **New check, `coord/constcheck.py <decomp tree> [tNNN|cluster] [--offsets]`:** lists natives whose machine code has a number
  on some disc that the source never names. Most hits are computed values, address halves or code behind the function; each
  needs a look. Run it on every slice before its review.
- **New check, `coord/famcheck.py <decomp tree> [path part]`:** eigou-1 is family C, not B. `#if GA2_FAMILY_IS(B) ... #else`
  gives it the zettai branch, and constcheck cannot see that. Its hits in older code are being read for wave 57.
- **Handlers called through a pointer:** `replay` records such a call without running it, but the original runs it. Register
  every handler the test installs (`original200` in `tests/w_t200_sdk_tests.cpp`), or the whole suite aborts in origcheck.
- **Not covered by tests:** C01904 and C06838 after the first GS call; C01902's matrix ring refill and range check; C03922 with
  its rambling objects set; VU0 state in C02302 and C02407; C03372's call of C03353; C07017's point drawing; C02676's divide by
  zero; C02085's model task; the zero length guards of the t213 lines and beams, its sprite effect slot result, and a homing
  shot with only its head out of camera range.
- **Check in the 75% batch:** the list above and the lists in the earlier sections below. Rerun `coord/ASAN.md` first; four of
  the five discs never ran under the address sanitizer.
- **Pad functions the runtime replaces (decide by about 90%):** C05167, C05172, C05173, C05175, C05176, C05178 to C05183,
  C05185 and C05186 (`coord/hold.tsv`); about 670 other functions wait behind them.
- **Frontier after this wave:** 5,285 of 7,380 functions are native (71.6%); 250 more reach 75%. Also stuck: C05967 and what
  waits for it, C05528, the INTC_STAT fix (C05794, C05795) and the mutual pair C00542/C00585.

## Previous offline integration

Wave w55 adds 122 functions from five slices: t205 (units, effects, drawing, the frame end, the movie slice decoder, Scream
and stream file calls), t206 (models, shots, the module loader, the sound thread, SIF and Scream calls), t207 (CD reads,
memory card, movie decoder and text), t208 (display start, the board, panels, list pools, the ring and quad drawing) and t209
(sound commands and the stream wait, models, CG and sprite objects, tasks); their functions are the `w_t205_*` to `w_t209_*`
rows of `db/names.tsv`. All 122 sources were read against the listings with every per-disc number, and every test also passes
with the recompiled original on all five discs. Gate scan, data address audit, five-disc binding comparison and 31,536,090 unit
checks with 0 failures on runtime affa147.

- **One build for the wave:** the slices are merged into one shared tree and tested there; a slice fixes its files in its own
  tree, merges and rebuilds in the quick lane. Only finished files belong in the shared tree.
- **Mistakes found:** C05110 passed a wrong bank count to `sceCdStInit` on four discs (review); C04274 called
  `Libc_printf` instead of the buffered print C05848 (origcheck, missed in the review). `coord/printcheck.py` now checks which
  print function a native calls; no other native has this fault.
- **Crash dumps filled the disk twice:** a crashing test program writes several GB before the dump is packed, and five discs
  crashed at once. `tests/main.cpp` turns dumps off (`GA2T_CORE=1` keeps them); the stack trace is still in the journal.
- **Test worlds:** a view object needs a callable vtable slot, rotation needs libvu0's sine constants, and a busy wait needs
  someone who answers it. Answer every send, not one per vertical sync wait: C04262 sends commands of its own.
- **origcheck with a changed `tests/main.cpp`:** the script has its own main and now skips that file. An origcheck context also
  needs vf0 = (0, 0, 0, 1) when the original draws or builds matrices; natives do not read it.
- **Not covered by tests:** C05109's successful CD search and stream start, C05117's non-disc read after an open, C04656's
  failed store, `_slice0`'s stop and skipped-macroblock paths, failed allocations in t209's constructors.
- **Check in the 75% batch:** the lists in the earlier sections below still apply. Rerun `coord/ASAN.md` first; four of the
  five discs never ran under the address sanitizer.
- **Pad functions the runtime replaces (decide by about 90%):** C05167, C05172, C05173, C05175, C05176, C05178 to C05183,
  C05185 and C05186 (`coord/hold.tsv`); about 670 other functions wait behind them.
- **Frontier after this wave:** 5,167 of 7,380 functions are native (70.0%); 368 more reach 75%. Also stuck: C05967 and what
  waits for it, C05528, the INTC_STAT fix (C05794, C05795) and the mutual pair C00542/C00585.

## Previous offline integration

Wave w54 adds 100 functions from five slices: t200 (the portrait window, sprite objects, markers, music volume pairs,
`sceWrite`, the movie decoder's extension walk), t201 (`sceOpen`, `sceClose`, `AxlMsFileOpen`, sound managers, panel, hexagon
and quad drawing, shot tasks), t202 (`sceRead`, `sceLseek`, CD read and stream start, timed sounds, the movie slice reader, the
unit path state machine C01977), t203 (CUnitEnemy's and CAdvCtrl's constructors, direction lines, aligned text, shot effects,
unit aim) and t204 (task constructors, the sound stream, sprite record and ripple drawing, `_decMB0`); their functions are the
`w_t200_*` to `w_t204_*` rows of `db/names.tsv`. All 100 sources were read against the listings with every per-disc number, and
every test also passes with the recompiled original on all five discs. Gate scan, data address audit, five-disc binding
comparison and 31,471,017 unit checks with 0 failures on runtime affa147.

- **Mistakes the review found before the tests ran:** C00529 had its two tail calls swapped and dropped its second argument;
  C01977 passed the unit instead of its target in state 2 on mugen-1 and eigou. The test of C01977 held the same mistake.
- **Saved registers:** C00548, `sceOpen` and `sceClose` were written without the original's register saves and got them before
  the merge. origcheck does not see this; the new `coord/frames.py <slice>` does. Run it before a slice is accepted. About
  1,500 functions of older waves have no frame or no saves either (the rule then was: only where something reads the frame).
  That changes leftover stack contents only; add them when a file is worked on.
- **`bnel` and the other likely branches:** the delay slot runs only when the branch is taken. A register it would set keeps
  its old value on the fall-through path; check which object a call after it receives.
- **Tests must load the math tables:** `atanf`, `Axl_Sin` and `Axl_Cos` read coefficient tables. A fixture that does not seed
  them gets wrong angles for some inputs only.
- **Small rebuilds:** when the quick lane is held by a full recompile, use the idle long lane (`BUILD_LANE=long`).
- **C04312's "sound state" word** is the pending sound command's number, and the word below it that command's length.
- **Comments:** the last 28 wrong `// orig` addresses of older files were corrected with `coord/origcomments.py --fix`.
- **origcheck over all landed natives, zettai (third run):** 71 differences left, not all judged. Its native baseline has 17
  failed checks and 9 suites that break off but pass in the normal full run; the cause is not known yet. Later: the suites
  that hit the time limit, functions not reached, and the other four discs.
- **Check in the 75% batch, added:** C01977 (a unit closing on its target and flying past it, on both code versions).
- **Second functions behind translated entries, not counted:** C00958 (a setter), C05074 on eigou-1 (0x26c7f8) and C06700
  (zettai 0x128110); see also the list of w53: C00688 +0x248 and the bodies behind C02314, C02648, C02687, C02768, C00393,
  C05892, C00672 and C00709.
- **Pad functions the runtime replaces (decide by about 90%):** C05167, C05172, C05173, C05175, C05176, C05178 to C05183,
  C05185 and C05186 (`coord/hold.tsv`); about 670 other functions wait behind them.
- **Frontier after this wave:** 5,045 of 7,380 functions are native (68.4%); 490 more reach 75%. Also stuck: C05967 and what
  waits for it, C05528, the INTC_STAT fix (C05794, C05795) and the mutual pair C00542/C00585.

## Previous offline integration

Wave w53 adds 98 functions from five slices: t195 (load-file calls, CD status and stream, `scePadSetReqState`, CUnit's
constructor and destructor, sprite objects, the frame buffer copy texture), t196 (the portrait, text run and ripple drawing,
model tasks, panel slides, tail volume, the movie decoder's creation), t197 (display list size, text, cross fade, wave and
billboard drawing, scene releases), t198 (ELF loading, disc search, number and quad drawing, effect objects) and t199 (display
and transfer calls, voice switches, task constructors, the salvo); their functions are the `w_t195_*` to `w_t199_*` rows of
`db/names.tsv`. The 98 sources were read against the listings, usually on one disc; every test also passes with the recompiled
original on all five. Gate scan, data address audit, five-disc binding comparison and 31,419,778 unit checks with 0 failures on
runtime affa147.

- **Two landed natives fixed:** C01838 (camera vibration) used a pointer word as the header array itself; the original loads the
  pointer and reloads it for each push. C04209 (is a story node active) read its table 0x10000 too high on mugen-1. In both
  cases the test held the same mistake.
- **`coord/audit_data.py` had a blind spot:** a wrong per-disc address with no built address within 0x200 was not reported. It is
  now. Reviewed exceptions are listed per disc (`KNOWN`). It needs the PATH of a tree: a bare slice name checks 0 uses. It does
  not check file-level addresses or code addresses written as constants, and base addresses only for consistency.
- **Read every per-disc number, not one disc's listing:** C03308 had three wrong eigou-2 addresses that the review (mugen-1) and
  the slice's own tests missed; only origcheck showed them.
- **origcheck and read-only data:** the original's run gets the game's read-only data. A test that compares two runs must load it
  in both (`#ifdef runNative` / `::origcheck::readOnlyData()`); never drop those blocks from the comparison.
- **origcheck over all landed natives, zettai (third run):** 2,689 of 4,104 functions reached; 71 differences left after the
  filter, not all judged yet. C01838 is the only real mistake found. Later: suites that hit the time limit, functions not
  reached, and the other four discs.
- **Faster tree set-up:** the recompiled sources are compiled from shared ready-made batches (`generated52-bundles`, written by
  `coord/make_bundles.py`; `GA2_BUNDLE_ROOT`, passed by `mkwork.sh`). Run it again whenever a `sources.txt` changes; a stale
  batch list is refused.
- **Check in the 75% batch:** camera vibration (C01838), story node state on mugen-1 (C04209), C02950's manager pointer, the
  model updates of C03147 and C07082 with real animation, the vector registers C03051 leaves behind, C00688's zero fade, and
  C00276/C00282's texture word.
- **Left for wave 54:** C01977 (different code per disc) and C03290 (4,140 bytes).
- **Code behind translated entries that stays recompiled:** C00688 +0x248 (unreferenced), the bodies behind C02314, C02648,
  C02687, C02768, C00393, C05892, C00672 and C00709.
- **Pad functions the runtime replaces (decide by about 90%):** C05167, C05172, C05173, C05175, C05176, C05178 to C05183, C05185
  and C05186 (`coord/hold.tsv`); about 660 other functions wait behind them. C05177 is ordinary code and is now native.
- **Frontier after this wave:** 4,945 of 7,380 functions are native (67.0%); 590 more reach 75%. Also stuck: C05967 and what waits
  for it, C05528, the INTC_STAT fix (C05794, C05795) and the mutual pair C00542/C00585.

## Previous offline integration

Wave w52 adds 100 functions from five slices: t190 (model motion C00398, panels, `sceFsInit`, `_lf_bind`, the CD prechecks,
sound resets), t191 (`sceMpegCreate`, the motion vector decoder, the memory card start, sound streams, the save/load scene
release), t192 (the GS list kick, layer search, disk ready, `sceMcMkdir`, sound commands, scene releases), t193 (`_dispRefImage`
and its field form, the sound command and ring functions) and t194 (`sceCdInit`, the SPU transfer interrupt, sound start-up,
display set-up); their functions are the `w_t190_*` to `w_t194_*` rows of `db/names.tsv`. All 100 sources were compared with
the listings, and every test also passes when the recompiled original runs in place of the native (see origcheck below).
Gate scan, data address audit, five-disc binding comparison and 31,341,864 unit checks with 0 failures on runtime affa147.

- **New required check, `coord/origcheck.py <tree> [disc ...]`:** runs a slice's tests twice from one binary, with the natives and
  with the recompiled originals. A failure only with the original means the native and its test share a misreading, or the test
  asserts something the game does not define. A failure in both is a test fault. It found most of this wave's test faults; review
  found the two real ones (C00398's skipped matrix steps, C04238's inverted size test). It is part of the translator brief.
- **origcheck over all landed natives** (`ORIGCHECK_ALL=1`): in progress for zettai. Older suites were not written for it, so many
  stop on a missing fixture or loop until the time limit; judge value differences first, always from the listing.
- **Third build lane ("quick"):** rebuilds of a slice that already has a test binary no longer wait for first builds.
- **Not compared with the original:** a silently refused bind in C05205 (the original waits for ever in the test world);
  the divide traps in C05069; the heap release line numbers in C01343 (read against all five listings instead).
- **Callbacks without a native:** `sceMpegCreate` stores zettai 0x24f390 (+0x24) and 0x24f3b8 (+0x30) in the decoder record.
- **Pad functions the runtime replaces (decide by about 90%):** the recompiled program does not contain the SDK code of 13 pad
  functions; it calls the runtime's own pad code: scePadInit (C05167), PortOpen (C05172), PortClose (C05173), Read (C05175),
  GetState (C05176), GetReqState (C05178), InfoAct (C05179), InfoMode (C05180), SetMainMode (C05181), SetActDirect (C05182),
  SetActAlign (C05183), InfoPressMode (C05185), EnterPressMode (C05186). A literal native would bypass that code and could
  break controller input. They are on `coord/hold.tsv`, and about 660 other functions wait behind them. Likely answer: thin
  natives that forward to the runtime's pad functions. `scePadInit2` and `scePadSetDmaCallback` are ordinary recompiled code.
- **Set aside:** C05528 (`__sjthrow`) loads the stack and frame pointers from a saved context and jumps into another function's
  handler; natives have no mechanism for that transfer.
- **Second function in a range:** the RPC call request handler at +0x150 of C05874 (zettai 0x2733a0) is translated and tested as
  `Sce_RpcRequestCall_C05874`, but has no names row or registered address, so the game does not use it yet.
- **Uncounted pieces seen:** zettai 0x100250, 0x1e0d98, 0x1e0da8, 0x153c40, 0x231800, 0x24b750, 0x25cdc0, 0x10bd00, 0x24a8a0 (behind
  C05174), 0x24c5d0 (behind C05211), 0x212920 (behind C04300; no static caller found for these three), 0x246088 and 0x246090
  (behind C05075).
- **Frontier after this wave:** 4,847 of 7,380 functions are native (65.7%); 688 more reach 75%. Also stuck: C05967 and what waits
  for it, C05528, the INTC_STAT fix (C05794, C05795) and the mutual pair C00542/C00585.

## Previous offline integration

Wave w51 adds 98 functions from five slices: t185 (the sound command group C04224/C04231/C04241, the task base constructor and
destructor, the two animation updates, `sceSdRemote`, `sceSifBindRpc`, the CLUT manager's raster use, the exit stub), t186
(clump and scene releases, `sceMpegReset`, the IPU colour conversion, timer set-up, light matrices), t187 (`sceSifInitRpc`,
primitive start, model object drawing, thumbnail commands, unit retargeting), t188 (the memory card calls, display set-up,
end of a C++ catch, `scePadInit2`) and t189 (releases, SDK calls, parameters and draws); their functions are the `w_t185_*`
to `w_t189_*` rows of `db/names.tsv`. All 98 sources were compared with the listings and with the differences between discs.
Gate scan, data address audit, five-disc binding comparison and 31,252,244 unit checks with 0 failures on runtime affa147.

- **Pad functions the runtime replaces (decide by about 90%):** the recompiled program does not contain the SDK code of 13 pad
  functions; it calls the runtime's own pad code: scePadInit (C05167), PortOpen (C05172), PortClose (C05173), Read (C05175),
  GetState (C05176), GetReqState (C05178), InfoAct (C05179), InfoMode (C05180), SetMainMode (C05181), SetActDirect (C05182),
  SetActAlign (C05183), InfoPressMode (C05185), EnterPressMode (C05186). A literal native would bypass that code and could
  break controller input. They are on `coord/hold.tsv`, and about 660 other functions wait behind them. Likely answer: thin
  natives that forward to the runtime's pad functions. `scePadInit2` and `scePadSetDmaCallback` are ordinary recompiled code.
- **Kept from the original:** an animation channel with a single quaternion key (C04889, C00638) stores its four values 0x10
  bytes apart. In C04885 and C00642 the target is object +0x40, so the last three land in the next 0x50 byte object of an array.
- **Set aside:** C05528 (`__sjthrow`) loads the stack and frame pointers from a saved context and jumps into another function's
  handler; natives have no mechanism for that transfer.
- **Checked only against the listing:** whether the table word is read before (C07247) or after (C04510) the first store into the
  new record; the registers C04647 sets around its warnings, and whether its own `break` fires for a zero width (C04643 breaks
  too); C03485's loop that never ends when the distance is not a multiple of 0x100; C00484's second read of the thread id
  after the sequence-end call; C05275 with a negative block count (the device model never finishes that transfer).
- **Second function in a range:** the RPC call request handler at +0x150 of C05874 (zettai 0x2733a0) is translated and tested as
  `Sce_RpcRequestCall_C05874`, but has no names row or registered address, so the game does not use it yet.
- **Uncounted pieces seen:** zettai 0x100250 (ExitThread, behind C00002; threads start with ra = 0 on this runtime, so it is never
  reached there), 0x1e0d98 and 0x1e0da8 (behind C03605), 0x153c40,
  0x231800 (behind C04765), 0x24b750 (behind C05192), 0x25cdc0 (behind C05451), 0x10bd00 (behind C00198).
- **Frontier after this wave:** 4,747 of 7,380 functions are native (64.3%). 6,708 are reachable without the pad functions
  (enough for 75%), 7,371 with them; 698 are in the first level. Also stuck: C05967 and what waits for it, C05528, the
  INTC_STAT fix (C05794, C05795) and the mutual pair C00542/C00585.

## Previous offline integration

Wave w50 adds 88 functions from five slices: t180 (texture pair and CLUT set-up, texture release, `AxlAddMatrix`, scene and
thumbnail releases), t181 (start-up steps, entry texture load, strip vertex writer, page releases), t182 (model pools and
clone, CLUT attach, ring writers, batch sprite, screen flash), t183 (image loading job, clump texture records, cleared
render targets, scene release, `InitThread`, the path utilities' self test) and t184 (the frontier's blockers: the GS
environment block builder C04643, `InitTLB32MB`, `InitTLB`, `Exit` and the three C++ handler callers); their functions are
the `w_t180_*` to `w_t184_*` rows of `db/names.tsv`. All 88 sources were compared with the listings and with the
differences between discs. Gate scan, data address audit, five-disc binding comparison and 31,205,125 unit checks with
0 failures on runtime affa147.

- **Calls that do not return:** C05515, C05586 and C05588 call the C++ terminate and unexpected handlers. A handler that
  returns stops the native with a fatal error. Their tests abort in a forked child; the child turns core dumps off
  (`PR_SET_DUMPABLE`), because each dump cost about five seconds.
- **Kernel call 0x56 (runtime follow-up):** the runtime treats it as `WaitEventFlag`, but `InitTLB32MB` passes an index and
  the four words of a TLB table entry, so it is probably SetTLBEntry (the number was not checked against a kernel
  reference). Today the call fails the event flag's argument checks and returns an error, which is harmless. C06049's
  native carries the event-flag name and takes four of the five arguments; `InitTLB32MB` puts the fifth in t0. The
  lockstep log does not compare t0. Handle it together with the INTC_STAT fix.
- **Thread priority 0 (runtime follow-up):** `InitThread` returns -1 on the current runtime, because its `CreateThread` refuses
  the priority 0 that the function asks for. The success path is tested with `CreateThread` overridden.
- **Not translated on purpose:** the TLB exception handlers behind `InitTLB32MB`'s `jr ra` (only the kernel enters them) and
  the unreferenced ExecPS2 wrapper at C05980 +8.
- **Kept from the original:** the path utilities' self test (C04821) reports one error of its own, at line 565: C04819 puts a
  backslash behind `cdrom0:` and the expected string has none. C01001 with selector 1 reads its clump pointers from the words
  it also uses as turning speeds.
- **Arms checked only against the listing:** the owner passed to the CG node release in the release functions; the two
  discarded reads of C00918; C04553's argument order (its callers are still recompiled); C04175 and C02274 are compared as
  memory, not as a picture.
- **Outside the 7,380 list:** blocks behind C04748 and C04738, and two character-search leaves behind C04821 (zettai
  0x236ec0, 0x236f18), have no call or pointer. They belong to the uncounted-pieces question.
- **Frontier after this wave:** 7,345 of 7,380 functions are reachable (6,773 before), 427 of them in the first level. The 35
  stuck ones wait for C00002 (own kernel call, holds up 26), C05967 (needs a model of the kernel image, 2) and the INTC_STAT
  fix (C05794, C05795). Two groups of functions that call each other are left: C04224/C04231/C04241 and C00542/C00585.

## Previous offline integration

Wave w49 adds 64 functions from five slices: t175 (`sceSifCallRpc`, timer and DMAC handlers, hash table inserts, unit
aim), t176 (SIF command set-up and request execution, IPU waits and restarts, channel quaternions), t177 (`InitTimer`,
`sceGsResetGraph`, boundary steering, history overlay), t178 (packet helpers, IPU and ring feeds, sound transfer to the
IOP, event atomics) and t179 (`_sceSDC`, `iWakeupThread`, `InitTLBFunctions`, motion compensation, the SIF0 interrupt
handler, both store-image transfers); their functions are the `w_t175_*` to `w_t179_*` rows of `db/names.tsv`. All 64
sources were compared with the zettai listing and with the differences between discs. Gate scan, data address audit,
five-disc binding comparison and 31,160,221 unit checks with 0 failures on runtime affa147.

- **Likely branches:** the delay slot of `beql`, `bnel` and the like runs only when the branch is taken. `sceSifExecRequest`
  cleared packet +0x18 on both paths until review. After that all 278 merged functions with a store or float arithmetic
  in such a slot (606 places) were read against their listings: no further case. About 960 functions whose likely slots
  hold only loads or integer operations were not checked. Tests of a likely branch must seed the target word with a value
  that is not neutral and look at it on both paths.
- **Stack pointer of indirect calls:** `ga2::call` enters the callee 0x10 below the native's frame, where the original
  passes the frame itself. Tests of callees must expect the gap; only dead stack differs.
- **Kept from the original:** C06886's fourth aim word, C04550's compared pair and C04935's large rows come from stack
  words the function never writes.
- **Overruns of the original:** C06859 and C01962 write past their candidate list beyond 8 entries (C01962: 12, 16 on eigou-1),
  into saved registers that the native does not reload; C03892's heap can keep a stale position after a removal. No test
  reaches either.
- **Arms checked only against the listing:** handler addresses and causes of C04565 and C04579; the write-back branches of
  `sceSifCallRpc`; divide traps of the hash inserts; `DIntr`/`EIntr` order and retry delay of `sceSifExecRequest`; the
  bucket count reload of C04473; negative slice sizes of `mceExtractSliceData`; a non-zero flag in C03687's log line;
  the window recheck of C04007.
- **For the 75% batch:** C04256's two wait loops never repeat in the unit tests.
- **Outside the 7,380 list:** more small leaves sit inside cluster ranges (C04473's last 16 words; C04548's `return 0`,
  which a data word on every disc refers to; C04550; C04637; and zettai 0x101ec0, 0x101fd8, 0x1030c8, 0x1030f8, 0x10ccc0,
  0x10cd48, 0x116398, 0x1163b0, 0x1653f0, 0x1ce6d8, 0x220ec8). They belong to the uncounted-pieces question.
- **Debt:** `getPacket176` sets a0 and ra for the register-reading `Sce_RpcGetFPacket` pair and restores pc by hand.
- **Next blocker:** C04643 (it reads its own unwritten frame slots) frees 550 functions; use the decision taken for C02632:
  allocate the same guest frame and read the same guest bytes.

## Previous offline integration

Wave w48 adds 56 functions from four slices of 14: t171 (packet pools, render parameters, texture manager and AGI loader),
t172 (GS registers and state packets, texture allocation, clump load and copy, create animation), t173 (render queues,
texture heap, CG node release, `l_CloneClump`, CD sync, `StartThread`, IPU feed) and t174; their functions are the
`w_t171_*` to `w_t174_*` rows of `db/names.tsv`. All 56 sources were compared with the zettai listing and with the
differences between discs. Gate scan, data address audit, five-disc binding comparison and 31,058,403 unit checks with
0 failures on runtime affa147.

- **Typed arguments were ignored in three wrappers:** C00028, C00229 and C00878 (`w_call_i1.cpp`) read a0.. from the
  registers whenever a context existed, also when called by name from C++. Fixed with `ga2/native_entry.h`; the new tests
  point the registers at a decoy object. The other files with an `if (!ctx)` arm were checked and tell the two kinds of
  call apart, except C05688 (`w_printf_exponent.cpp`), which stays on the register-only list below.
- **Name:** C04633 is `Gs_SetScissorValue` (takes the packed value); C04635 is `Gs_SetScissor` (four operands).
- **Runtime question (batch with INTC_STAT):** `_StartThread` returns 0 in the test runtime. Check what a real kernel
  returns; C05827 `StartThread` passes it through.
- **Arms checked only against the listing:** C04687's copied palette data, 24-bit and 4-bit sizes and most page-count modes;
  C04823's wrapping size * count; the assertion arms of C04846, C04845 and C04883 that normal state cannot reach; missing
  model chunks of C04845 other than CBBX; the index assertions of C03350, C03911 and C00639 (zettai, mugen-2); C00477's
  real park and wake; a failing second allocator install in C00298; more than one turn of the CD sync waits.
- **Debt:** `t171ReleaseBlockRange` passes arguments to C04686 through guest registers and restores ctx->pc by hand.

## Previous offline integration

Wave w47 adds 81 functions from six slices: t165, t166, t167 (14 each), t168 (13), t169 (14, the hardware pilot: IPU and
DMA controller) and t170 (12 that had been blocked: `sceGsSyncPath`, `cbTimerHandler`, `_ch4dma`, `mceDecEccAll`, the VIF1 tag
interrupt, the cockpit camera, matrix to quaternion); their functions are the `w_t165_*` to `w_t170_*` rows of
`db/names.tsv`. Gate scan, data address audit, five-disc binding comparison and 31,016,973 unit checks with 0 failures on
runtime affa147.

- **Hardware functions can be tested now:** `tests/w_t169_support.h` has a `World` with `record()` (live devices, ordered
  access log), `replay()` (scripted register history) and `run()` (a waiter and a writer thread, 20 s limit, one World per
  run). It cannot see interrupt masking order, `sync`, or the order of RAM stores against register accesses. Next for it:
  C05292, C00937 (VIF1 and GS FIFO) and the other device waits in `db/wave/*.difficult.tsv`.
- **Branch targets and neutral test values:** the review found a multiply that the original's `bc1tl` skips, in the push-apart
  helper of `w_t167_push.cpp`; its test used a time step of 1.0 and could not see it. Fixed before the merge, with a test that
  fails on the old code. Compute every branch target, and never test with a factor of 1, an offset of 0 or equal inputs.
  Natives merged earlier have not been searched for the same mistake.
- **Open question for 100%:** the recompiler's output has 1,273 (zettai) to 1,404 (eigou-1) pieces per disc that start at no
  address in `db/functions-<disc>.tsv` (`coord/uncounted.py`). Most look like continuations or padding, but zettai 0x2178f0,
  0x217930 and 0x217970 are real functions. Sort them before claiming 100%.
- **Runtime change wanted (batch it with others):** INTC_STAT 0x1000f000 needs write-one-to-clear and the vblank bits 2 and 3.
  It unblocks C05794 `VSync` and C05795 `VSync2`.
- **Can be retried:** C02632 (rear view camera; four stack bytes nobody writes reach the output: read the same guest bytes),
  C05859 (its own `ei`; the helper exists).
- **Arms checked only against the listing:** `DIntr` in DisableIntc and EnableIntc, the tiny-divisor arm (C00067, C06891),
  C04573's bus error return, C06000's third overflow block, C05122's channel 2 timeout, C02329 with a queued model, final VU0
  registers of t168's functions.
- **Program counter by hand:** C04290 joins the four files listed under w46.

## Previous offline integration

Wave w46 adds 54 functions from four slices and completes the last 47 fast-path natives: t161 (14 waits and status reads:
`DelayThread`, `InitAlarm`, `vsprintf`, the to-IPU DMA refill, ring spans, packet slot wait and restart, `_PlgDefCreatePacket`,
clump copies), t162, t163 (13 each) and t164 (14); their functions are the `w_t161_*` to `w_t164_*` rows of `db/names.tsv`. **No native hands a call back
to the recompiled code any more:** no `fastpath` flags and no `ga2::decline` calls remain, so callers of those functions can be
translated. Gate scan, data address audit, five-disc binding comparison and 30,885,016 unit checks with 0 failures on
runtime affa147.

- **Runtime base is affa147** (`coord/runtime_base.txt`, branch native-base): a retired guest context stays alive until its
  fiber has unwound, and lockstep replay answers every kernel call from the log. The hold on C00941 and C05199 is lifted.
- **Header split (docs/MILESTONES.md, "Header base"):** `ga2gen.h` holds the rows of the base revision, `ga2gen_slice.h`
  the rows since. The base is now the w46 merge. It moves only by its own commit on master, after the full suite passed on a
  build that sees every name; the gate refuses it inside a wave. After a base move, merge the integration branch into open
  slices, or they share no compiler cache with it.
- **Test fixes:** two older tests read or wrote outside their buffers (slot tables on eigou-1, the block range model).
- **Program counter after a break:** a native that leaves `ctx->pc` behind a `break` can lose its thread at a later
  checkpoint. Use `include/ga2/assert_trap.h`, which puts it back. Eleven older files were corrected. Still to examine,
  because they keep the pc by hand: `w_scene_dispatch.cpp`, `w_bigint_alloc.cpp`, `n6f_libgcc.cpp`, `w_rpc_packet_allocator.cpp`.
- **Faster slices:** `precheck.py <T>` syntax-checks a slice's new files on five discs without the build lane.
- **Check in the 75% batch:** the w45 list (C05072's repeat arm, `_iSuspendThread` inside an interrupt, C05352's parked
  wait, the index assertion in `AxlClumpRender`'s loop), plus C04479's write path and C05233's wait, which no test reaches.
  Rerun the eigou-1 memory-checker recipe (`coord/ASAN.md`) first; the other four discs have never run under it.
- **Arms checked only against the listing:** the path splitter's length assertions, `AxlMsAudioInit`'s assertion,
  `Axl_CalcClumpSize`'s index assertion, the null-header assertion in the second loop of `Axl_UpdateClumpFrames`, and
  C04991 with a count of 0.
- **Debt:** private assertion helpers in t157 to t160 and t162 to t164 should move to `assert_trap.h`; C04686 and about ten
  other older natives read arguments from guest registers.
- **Blocked:** C05795 `VSync2` (the runtime stores INTC_STAT as a plain value: it needs write-one-to-clear and the vblank
  bits), C05859 (its own `ei`; the helper exists, so it can be retried).

## Previous offline integration

Wave w45 adds 61 functions from five slices: t156 (the ten kernel leaves that block, switch or end threads, tested in the
real scheduler against a model of the stub), t157 (11: `sprintf`, `vsnprintf`, `acosf`, task group keys, ASN block free,
`AxlAnimDestroy`, clump and atomic calls, `sifSendCmd`), t158 (13: emitter update C03519, map inserts, script lists,
`_sendDataToIPU`, `AxlFrameDetach`, SIF DMA send and wait), t159 (13: `snprintf`, GS IMR, Scream RPC, clump render and
restructure, effect model frames, channel keys, script search) and t160 (14: `sin`, `cos`, `sceSifSyncIop`, `sceSifResetIop`,
texture page dump, raster reset, copy flip packet, animation clones, frame block unpack C04239). Gate scan, data address
audit, five-disc binding comparison and 30,769,384 unit checks with 0 failures on runtime ccb3529.

- **Two runtime defects found by t156, being fixed on branch native-rt (needed before the 75% batch):** (1) a retired
  fiber unwinds after the thread record or invocation that owns its R5900Context may already be freed (ExitDeleteThread,
  terminate then delete, cancelled invocations), and `~GuestFrame` writes to it; (2) lockstep replay (`effect_log.cpp`,
  `syscallBegin`) answers only semaphore and WakeupThread calls from the log and would run other state-changing kernel
  calls a second time. C00941 and C05199 (callers of ExitDeleteThread) are on hold: `coord/hold.tsv`.
- **Reopened (`coord/reopened.tsv`):** COP0 Status reads (C05812 to C05816, C05826), semaphore waits (C05029, C05036,
  C05082), a RAM wait (C04591) and callers of fast-path natives. What is still difficult is almost only IPU, DMAC, GS and
  VIF hardware polling: give it a slice with a hardware fixture.
- **Build lanes:** `build.sh` runs one long build (integration, fast-path and runtime trees) beside one short one.
- **Check in the 75% batch:** C05072's repeat arm (the port's SIF DMA completes at once), `_iSuspendThread` inside an
  interrupt, C05352's parked wait, the index assertion in `AxlClumpRender`'s loop.
- **Debt:** four slices carry the same private assertion helper (`w_t157_axl.cpp`, `w_t158_assert.h`, `w_t159_assert.h`,
  `w_t160_assert.h`): move them to `include/ga2/assert_trap.h` once the fast-path conversion lands. C04686
  `Axl_ReleaseBlockRange` reads its arguments from guest registers (the dossier does not flag it).
- **Blocked:** C05125 `sceGsExecStoreImage` (polls VIF1, GS CSR).

## Previous offline integration

Wave w44 adds 98 functions from five slices: t151 (the printf family: `Libc_printf` C05648, `Libc_vfprintf`,
`Libc___sbprintf`, `Libc__vfprintf_r` C05686, a mutual-call group translated as one unit), t152 (67 libkernel leaves; their
call numbers were checked against the ELF words, 295 of 295 sites), t153 (task group tree insert C06114 and range erase
C06115, `__ieee754_acosf`), t154 (13: hash find, node vector and reference release C00370/C00376, MPEG work carving,
record vector and tree templates, `__kernel_cos`, `__ieee754_powf`, the particle emitter C03521) and t155 (11: `fopen`, Cg
and slot resets, slot handlers, `__divdi3`, `__moddi3`, vector fill inserts, C01672 with its divide trap). Gate scan,
five-disc binding comparison and 30,621,238 unit checks with 0 failures on runtime ccb3529.

- **Address bug fixed (9edb255):** C02379's handler table was wrong on mugen-2 (0x2ceee8 for 0x2cee98). A unit test cannot
  see this: it builds its table at the same constant. `coord/audit_data.py` now compares every kData_ address with the
  addresses the function's own machine code builds, on every disc; `coord/integrate.sh` runs it before each gate (8,485
  uses, no other mismatch).
- **Unit suite 652 s -> 181 s:** `tools/run_tests.sh` runs the five discs as parallel processes (`GA2T_DISC`), and the test
  arena is cleared by dropping its pages. Same check counts, disc by disc.
- **Left for w45:** the ten kernel calls that block or switch threads (_Exit, _StartThread, ExitThread, ExitDeleteThread,
  ChangeThreadPriority, RotateThreadReadyQueue, SleepThread, SuspendThread, _iSuspendThread, WaitEventFlag). The runtime
  hook handleNativeSchedulerSyscall takes any call number; its enum is only a list of names.
- **Check in the 75% batch:** C06454 reads the inserted value before duplicating the last record (the original after; only
  matters if the value lies in the vector's unused slot); C06115 is void while the original leaves varying v0; the shared
  vector templates divide where the original shifts and multiplies (differs on a malformed vector only). Kernel leaves
  cannot be fully replayed by lockstep.
- **printf quirks kept:** `ll` and `q` set a flag nothing tests, so `%lld` reads 32 bits; `%p` prints sign-extended.
- **Kernel numbers the port does not implement** (forwarded unchanged; the runtime logs and returns 0): 0x06, 0x07, 0x0d,
  0x0e, 0x4e, 0x6b, 0x6c, 0x7b.
- **Not attempted (budget):** C04239 (2,392-byte leaf, four code variants).

## Previous offline integration

Wave w43 adds 58 functions from five slices: t146 (10: shifted static delegates C06267/C06292..C06298, sway record step
C01852, slot objects and tree queues C01669, `Libc_fopen_r` C05625, `sceMpegDemuxPssRing` C05282), t147 (12: slot 0x48/0x50
broadcasts, entry strings, values and starts, listed object updates and calls, `CUnitOldCrest::vfn_10`, `CUnitFriend::vfn_11`
(eigou-1), unit timers, holder object release, `__tf13CGalaxyAngel2`), t148 (12: heap and pool init C00004, STSF file set
relocation, word-0x80 name finds, pointer rebases C04996, `CObj3dBase::vfn_2`, LOD model holders, slot handlers and slot
record release, slot flag states and marks in two families), t149 (12: static delegates, selected child virtuals, script
string skips, slot word copies, lowest set bit and shift, `CSpaceSoundSourceControlKeep` base construction,
`iReleaseTimerAlarm`) and t150 (12: hex digits, looked-up entry clears, slot 0x58 calls over sixteen objects, child to
owner links, `CSpaceSoundSourceControlShot2::vfn_5`, six static delegates). Gate scan, five-disc binding comparison and
29,979,306 unit checks with 0 failures on runtime ccb3529.

- **Full-run receipts:** t147, t148 and t149 completed the full suite under the BRIEF's `timeout 2400`. t146 and t150
  reported t149's total (29,888,787): the translators share a scratchpad and all wrote `full.log` there. Their full runs are
  therefore not evidence for their trees; this gate and the filtered runs on the merged tree are. The BRIEF now requires
  logs under `work/<T>/`. Cross-check: a slice's full total is the previous gate's total plus its filtered count.
- **Dossier fix (run/dossier.py):** a function whose generated chunk starts a few words earlier (C04996 inside
  entry_00242758) got an empty listing; listing() now falls back to the closest chunk starting before the address and
  filters to [addr, addr + size). 65 remaining clusters still have no zettai listing (other causes; check before claiming).
- **Register-only callees again:** `Libc_fopen_r` sets a0..a3 for C05698, C05622 and C05646.
- **UNVERIFIED:** `Libc_fopen_r`'s successful-open path (the open stub always returns -1); C02857's terminator stop.
- **Blocked:** C05292 (spins on the DMA channel 8 control register, reachable `break`), C04573 (VIF1 DMA handler: COP0
  sync/ei and hardware registers).

### Frontier and the road to 75% (2026-12-21)

The ready pool was about to run dry: under the old rules only 170 more functions were reachable (57.7%). What blocked the
rest, and what was done (coordinator tooling: `coord/frontier.py` simulates it, `worklist.py` applies it):

- **Mutual calls:** seven groups of functions that call each other were never offered. The one under `printf` (C05684,
  C05685, C05686; printf is C05648, 168 callers) holds up the most. Groups are now claimed and translated as one unit.
- **Misfiled:** 17 functions listed as difficult only said "not attempted"; they are offered again, as are three divide
  traps (`coord/reopened.tsv`, handleBreak pattern). Reachable: 62.0%.
- **Fast-path natives (68):** a native that may decline blocks every caller. They must become complete natives. Most
  decline on an assertion that prints through C05648, so `printf` comes first. Reachable with them done: 71.4%.
- **Kernel leaves (84, 77 ready):** libkernel stubs with a syscall of their own are now translated in slices assigned as
  "kernel leaves" (`worklist.py claim <T> <n> --kernel`, BRIEF "Kernel calls"). With them and the hardware functions
  everything is reachable. Lockstep cannot fully replay kernel state, so they rely on their unit tests.
- **Next:** w44 = printf group, kernel leaves, the big unlockers C06114/C05488/C06115, two regular slices; w45 = the
  fast-path conversions. Gameplay lockstep runs only at 75% (5,535 natives) and 100%.

## Previous offline integration

Wave w42 adds 54 functions from five slices (stopped for two days by the weekly usage limit and resumed): t141 (7: table
entry queues, tree queue then state 5, `AdvMode::CAdvHistoryMgr::vfn_1`, offset rerolls, `AdvMode::CThumbnailMaker::vfn_2`,
emitter bursts and pairs C02977/C02978), t142 (11: the model-collision node family C02972..C02983 including the per-disc
spawns C02980/C02983, spinning model col C03043, printfloat C05840, ring drain C00292), t143 (12: child dispatchers by
index, keyed slot release, angle between vectors (copy), root node stamps C00776, faded node recycling, thumbnail index
images C04168, AXL hash take and view rows from angles, `_sdrCB`, `__tf29CSpaceSoundSourceControlKeep1`), t144 (12: child
slot tests, node lists and timed fades, FixString and vector init, LOD model holder destruction, `COmakeTopPage::vfn_7`,
global object dispatch, `CModelManager::vfn_1`, `__si_type_info::vfn_2`, `ReleaseTimerAlarm`, `_request_end`) and t145
(12: shifted static delegates, `__user_type_info` vfn_3, `__si_type_info` vfn_4, dispatch keys, six-slot clears, timed
state steps C02076 (three families), `CGalaxyAngel2_vfn_1`, handle node list queues, flag word application). Gate scan,
five-disc binding comparison and 29,878,260 unit checks with 0 failures on runtime ccb3529.

- **Full suite vs translator timeout:** with five slices testing at once the full ga2d_tests (~30M checks) no longer
  finishes in 1200 s even on a quiet machine; translators reported their filtered GA2T_ONLY counts (all five discs,
  0 failures) and the gate ran the full suite alone (10.5 min alone; the BRIEF now allows `timeout 2400` for full runs). A filtered run of every slice on the merged tree preceded the gate.
- **Check in the 75% batch:** C00776's early exit leaves s1 holding the global's lui half (the native copies the
  listing); C01758's s0 differs in dead stack; C04168, C00417, C01104, C06947 tests replay the callee natives.
- **UNVERIFIED:** the `break 7` paths of C02981, C00292 and C04469 (zero divisor or bucket count).
- **Blocked:** C06000 (cbTimerHandler: EE timer registers and COP0 `ei`).
- **Register-only callees again:** C05625 (not attempted) needs C05698 and C05622, which read ctx registers.
- **Not attempted (budget):** C01669, C05625, C05292, C05282, C04573 (VIF1 DMA handler).

## Previous offline integration

Wave w41 adds 19 functions and clears the three large functions that had been skipped for budget in three waves, each
given a translator of its own: C00979 `Common_QuantizeColours_C00979` (t136, the qcol median-cut quantiser, tested
against a separate box model on ~90 random scenes), C01978 `Game_UpdateOrbitAroundTarget_C01978` (t137, VU0 orbit update
in three code families) and C05281 `_PES_packet` (t138, ~176 synthetic PES packet specs). Also t139 (11: node list and
tree queue wrappers, `Libc_fseek` C05629, type_info match C05608, MPEG `_getAllRefs` C05291) and t140 (5: tree queue
forwarders, keyed item claim from script byte C02839). Master 52643c6 adds `GA2T_ONLY=<substring>` to ga2d_tests (run
only matching registered suites; the gate never sets it). Gate scan, five-disc binding comparison and 29,710,577 unit checks
with 0 failures on runtime ccb3529.

- **Dedicated single-function slices work:** scratchpad singleslice.sh claims named clusters directly (worklist.py has no
  such command); give each very large function its own translator with 8 attempts.
- **Machine load:** an outside slicer job kept the load near 30; translator test runs took 20-50 min and several were
  cut off at 1200 s before the eigou discs (t138, t139 relied on this gate for eigou-1/eigou-2). GA2T_ONLY is in the BRIEF
  for the next wave.
- **Gate fix (fc2a3c3):** the first gate run aborted in `runW139TypeMatch` on eigou-1: its type_info methods lie above
  0x2c0000, outside the test program's dense function table, so the stubs could not be bound and the test ran on into a
  fatal call-out. It now skips that disc only for that reason (as C05610's test does). t139's own runs had never reached
  eigou-1 under the load. A filtered run (GA2T_ONLY) of every new slice suite on all five discs then passed in seconds.
- **Register-only callees again:** C00979 calls C00022/C00024/C00976/C00977 through `T37Entry` (they read ctx pc/sp/ra);
  `Libc_fseek` sets a0/a1 for `Libc_FreeChunk` and C05634.
- **Blocked:** C05826 `DelayThread` (WaitSema kernel wait, COP0 Status).
- UNVERIFIED: C05629's regular-file and fstat-failure branches; C05291's third error site; C00979 with negative
  maxColours (unbounded loop, as in the original).
- **Not attempted (budget):** C02980, C02983 (per-disc particle spawns), C00292, C02977, C02978, C06000 (cbTimerHandler),
  C04573 (VIF1 DMA handler), C05840 (printfloat).

## Previous offline integration

Wave w40 adds 50 functions from five slices: t131 (8: keyed record and item claims C01819/C01724, ring room and clear,
node list and tree queues C00100/C00102/C00090, `CGameFrame::vfn_1`, `SetTimerAlarm`), t132 (10: member and static
delegates C06289/C06580/C06640/C06653, `CSceneControl_vfn_10`, `__sprint`, `fwrite`, listed ring nodes, event mode CG
rekey C03792, probe records C02273 (two code families)), t133 (12: `CSceneControl::vfn_2`/`vfn_12`, scene word
reordering, table entry release, clump words and entries C04994/C04992, record frees, `AdvMode::CIntefaceMgr::vfn_1`,
shifted static delegates C06240/C06286/C06287/C06297), t134 (9: flag 0x40 state words and init scene children with
per-disc state offsets, matrix to angles C00751/C00752, angle between vectors C00764, menu selection C00374, RTTI
`ClassTypeInfo` vfn_2/vfn_3) and t135 (11: world matrix updates and chains C00777/C00753, flag word application,
`CSceneControl::vfn_13`, request blocks, anchored and fading nodes C02971/C02974, `AdvMode::CResourceDB::vfn_1`, owned
object release, `__si_type_info::vfn_3`, `__class_type_info::vfn_4`). Gate scan, five-disc binding comparison and 29,199,479
unit checks with 0 failures on runtime ccb3529.

- **First routine only:** C00563 (a pool registration routine at +0x38), C00764 (leaf routines after its `jr ra`).
- **UNVERIFIED:** C03222's sentinel paths (self = -0x12C, -0x14; not representable in the test arena), C04992's
  count 0 (unbounded loop in both), fwrite's `break 7` (size 0 never divides).
- **Weak oracles:** C00374, C05583, C05584 tests are the translator's own reading of the listing; C02684 and C03222
  heap tests replay the callee natives.
- **Test timeouts under load:** with five suites sharing the CPU, some translator runs hit the 1200 s cap and passed on
  rerun; the gate runs alone.
- **Not attempted (budget):** C00979, C01978, C05281, C05291, C05608, C05629, C05840 (printfloat: return value and
  counter matched, the output buffer comparison did not), C06000 (cbTimerHandler) and C04573 (VIF1 DMA handler; both
  interrupt handlers, likely hardware).

## Previous offline integration

Wave w39 adds 55 functions from five slices: t126 (10: AXL ring room and ring nodes C04530/C04524, node list and
recursive node tree queues C06101/C06102, entry calls with locals C05575, CG slot rekeying C03465/C03466, RA handle
release C03703, keyed record claims C01811, `__sfvwrite` C05699), t127 (10: entry release, tree entry removal, hit
records, `AdvMode::CAdvCtrl::vfn_3`, keyed record and element claims C01818/C06828, `CEnemyUnitModel::vfn_3`, owned
object rings, table queries C05610, `__srefill` C05651), t128 (12: table word broadcasts to sixteen sub-objects,
sub-object deletion, `CReferManager` vfn_1 for CAxo/CAmt/CIdxReadObj, table object pairs, selected object state sync
C01222, slot effect commands, `__eh_free`, `SetTimerHandler`), t129 (12: entry callbacks, counted allocation C04405,
AXL slot 0x38 calls, `Sce_SecUsecToBusClockTicks`, entry thunks, fade state 8 (eigou-2), CG list positions, id-matched
releases, named values, list node classes, range floats) and t130 (11: member and static delegate trampolines,
`CCallbackDrawObj::vfn_2`, flag handler runs, exception info entry, `StartTimerCounter`, `AdvMode::CAdvEffectMgr::vfn_2`).
Gate scan, five-disc binding comparison and 26,814,039 unit checks with 0 failures on runtime ccb3529.

- **Register-only callees, worked around again:** `__sfvwrite` (C05694), `__srefill` (`Libc_FreeChunk`, C05634) and
  `__eh_free` (`Libc_Free`) set guest a0/a1 (and sp/ra) before calling natives that ignore their C++ arguments. Giving
  `Libc_FreeChunk`, `Libc_Free`, C05634 and C05694 typed C++ paths (the d1 pattern) would remove four workarounds.
- **First routine only:** C05610 and C03466 have unreachable routines after their final `jr ra`.
- **Weak coverage:** C05610 on eigou-1 runs only the null path (its callee addresses lie outside the test function
  table); the C0614x tests cannot see which file string reaches C00024; C03954 and some t128 heap tests compare
  against the callee natives. UNVERIFIED: the unreachable count branch of C06144/C06146/C06318.
- **Blocked:** C05588 (ends in a `jalr` and falls through into non-native C05589).
- **Not attempted (budget):** C00979 (palette quantiser), C01978 (VU0 macro, five variants), C05281 (`_PES_packet`),
  C05291 (`_getAllRefs`).

## Previous offline integration

Wave w38 adds 52 functions from five slices (paused overnight on request and resumed): t121 (9: `_sceMpegError1`, queue
handle nodes C00098/C00089, first-three entry release, `CLODModel::vfn_1`, CG slot rekeying through `Libc_qsort` C03426,
name vectors from Idx C03213, table entry claims C01810, AXL ring room C04523), t122 (10: flag handler wrappers, tree
entry removal, shape hit records, event mode slot effect command C03815, tree release through the +0x150 vtable,
`C05294` MPEG callback tables, C05612 query callbacks), t123 (8: flag clears, object reset chains, `_sceMpegErrorBdec`,
`_skipMB0`, event mode slot effect commands C03814/C03818, keyed slot releases, the scene object visual steps C06915
(zettai, mugen-2) and C02211 (other discs)), t124 (11: record table resets, node tree update C00778, save slot sync,
entry table release, random offsets and orbits (mugen-1, eigou-1, eigou-2), history CG time steps C03643/C03644,
object rotation C02128, AXL node release, `Libgcc_find_exception_handler`) and t125 (12: child slot tests, step entries
C00372/C00373, record callbacks, handle list release, active child records, event mode bit forwarding, blend snapshots
and steps, entry vectors, holder placement, `Libc_fclose`). Gate scan, five-disc binding comparison and 26,612,975 unit
checks with 0 failures on runtime ccb3529.

- **Check in the 75% batch:** C05289 forwards the a2..t3 a native `sceSnprintf` leaves behind (the original forwards
  the recompiled call's leftovers); C05294 passes 0 where the original leaves stale registers for `_sceMpegError`;
  C03426 hands qsort a comparator address inside C03480 (the original's own target); C05287 writes IPU/DMA registers
  that the unit tests cannot read back; C06915/C02211 and several t124/t125 tests compare against the callee natives
  instead of independent values.
- **Debt found:** C03643 passes `flag != 0` to C03655, whose native takes a `u32` although the original passes the whole
  register (check C03655's signature); only C00778's first 0x118 bytes are native (a small routine bumping +0x6940/+0x6944
  follows its `jr ra`); the tree-erase callee loops forever when C03348 misses in a one-node tree (test cases dropped,
  investigate the callee); `Libc_fclose` sets a0/a1 for the register-only `Libc_FreeChunk`.
- **Hangs:** a failing test that leaves `g_env.ctx` installed makes later suites spin with no output (t124 hung 11 min);
  translators now run tests under `timeout`.
- **Not attempted (budget):** C00979 (median-cut quantiser), C01978 (VU0 macro matrix), C05699 (`__sfvwrite`), C05281
  (`_PES_packet`, 7.6 KB), C05651 (`__srefill`, register-only callees).
- **Blocked:** C05266 (reachable `break 7`), C05239 (`_clearOnce`, IPU_CTRL read-modify-write), C03910 (bss arrays outside
  db/data-zettai.tsv objects).

## Previous offline integration

Wave w37 adds 57 functions from five slices: t116 (12: `Libc_qsort` C05649 (its `break 7` guards cannot execute: with
element size 0 no division is made), `Libc_fflush`, `_sceMpegError`, slot and event slot effects, set/clear flag handler
runs, table entry release C01814, node queues, `CLODModel_vfn_3`), t117 (12: opcode streams, Cg slot resets and starts,
fade notifications, scene object resets, float-pair angles, transformed-point headings, AXL range node release,
point-in-shape tests, random spread directions), t118 (11: child slot tests, record queries, keyed object finds, event
mode slot release and bit forwarding, `iSetTimerAlarm`, free-or-hook, AXL chunk submits), t119 (10: slot list updates,
keyed list and slot objects, keyed slot update pass, C01803 idx record vector load on the typed C06404, `use_iob_cnt`,
`new_iob`) and t120 (12: callbacks with word arguments, ready slot counts, record finds, key dispatch, object creation,
Scream sound service creation, static constructors once, element and record vector teardown, resource name vector fill
insert and load). On master before it: 3398345 widens C01824 to forward a1..t3 and the +0x148 stack word (its callback's
ninth argument) - the hidden stack argument flagged in w36; C01814 now passes the registers its listing loads. Gate scan,
five-disc binding comparison and 25,661,393 unit checks with 0 failures on runtime ccb3529.

- **difficult.tsv is for blocked functions only**: t119 had listed two not-attempted functions there (C02211, C06915),
  which would never have been offered again; removed, and the BRIEF says so.
- **Not attempted (budget):** C02211 (417 instructions, three variants, ~25 vtable calls, VU0), C06915 (445
  instructions, VU0, ~15 vtable calls), C01978 (1,100 bytes, VU0 macro).
- **Pass-through registers:** C03490 passes only a0 to its two callbacks though the original leaves the object in a1;
  C04406's tail into Libc_Free uses the eh_context_free hand-over; C05576's first callee fills a record in its caller's
  frame (t3 = frame base).
- UNVERIFIED: C03216's 64-bit backward loop with a non-canonical a0; C00317/C00813 block-clear checks are weak (the
  allocator keeps its free-list node in the block).

## Previous offline integration

Wave w36 is the first wave with indirect calls at scale: 56 functions from five slices, 50 of them calling through
vtable slots or stored callbacks with `ga2::call`. t111 (10: atan2f wrapper, `AdvMode::CAdvHistoryMgr` constructor, eh
info, slot object release, word removal, key dispatch over 16 objects, Cg slot change end, nested state, record table
resets, probe hits with two VU0 variants), t112 (11: callbacks at +0x144 and with word arguments, quad copies from
virtuals, finished slot release, slot object methods, flag refresh, slot object replacement, keyed slot release,
`_sceMpegDispatchMpegCallback`, `Libc_fwalk`, tree payload destruction), t113 (12: `__get_eh_context`, virtual calls on
pointer records, opcode streams, slot list updates, two tree clears, `iStartTimerCounter`, `iSetTimerHandler`, record
vector fill insert, red-black erase C06162), t114 (12: child dispatch over slot vtables, pending list drain, selected
child rotation, child quad copies, scene child init, slot child forwards, static constructors, `Libc_SigtrampR`,
`get_iob`, `FreeTimerCounter`) and t115 (11: sub-object word clears, releases and quad copies, child slot broadcasts and
tests, child ends, AXL current object and node trees, gp record runs, delayed record expiry, timed ramps). Gate scan,
five-disc binding comparison and 24,296,887 unit checks with 0 failures on runtime ccb3529.

- **ga2::call and the stack:** the call-out lowers sp a further 0x10 below the native's frame, so a callee sees its
  caller's frame 0x10 higher than in the original. Harmless unless a callee reads its caller's frame; C01824 passes a
  word in the callee's stack slot 0 (a hidden stack argument): check it first in the 75% batch.
- **C06162** (red-black erase) is tested for red-black validity, not node-for-node equality with the original: check
  its tree shape in the 75% batch.
- **Brief and AGENTS.md** said "no jalr / no ga2::call" in their Never lists; fixed (master 5d892dc).
- **Open:** C05649 qsort (631 instructions, not attempted), C05515 (falls through into C05516 with its frame open),
  C05586 (a five-word prefix of C05587), C04470 (divide by a word that can be 0, `break 7`).
- UNVERIFIED: C00085's head-differs scan and null node check (unreachable); C05656's allocator failure path; unclaimed
  argument registers at several jalr sites (C03493 a1, C00361 a2, C01531 a3/t0, C06080 a2) are not compared offline.

## Previous offline integration

Wave w35 (after the 50% batch) adds 40 functions: t106 (10: string slot compares, link chain flags, `_sceFsIobSemaMK`,
`InsertAlarm`, `iFreeTimerCounter`, list node init, state and return stores, key forwards, Cg display flags, RA node and
interface flags), t107 (10: record finds and fills, flag trees, buffer record owners, `Libc_SetlocaleR`,
`Libc_ieee754_atan2f`, `__tf17CSpaceSoundSource`, `iStopTimerCounter`, `cmd_sem_init`, `_sceFsWaitS`), t108 (11:
event mode handle pairs and timed states, list finds, RMB info window bits, nesting flag sweeps, range-10 clears, a C05083
forward, `Libc_kernel_sin`), t109 (8: slot key masks, fcache entries, tree walks, type nibbles, FixString30 blocks, ease
steps) and t110 (C01463 `CObjBase::vfn_2`, the jalr pilot: the first native whose effect is a call through a function
pointer, via `ga2::call`). Also merged: d1 (Libc_Malloc, Libc_Memalign, C06404 and C00137 take their typed arguments on
C++ calls through include/ga2/native_entry.h; guest entry unchanged) and r4 (jump-table rechecks of C05841, C04936,
C04956, C04980, C04704: all correct; new formatter and selector tests). Gate scan, five-disc binding comparison and
24,000,061 unit checks with 0 failures on runtime ccb3529.

- **jalr allowed:** the gate scan no longer forbids `ga2::call<` and worklist.py offers jalr-only clusters (269 ready
  after this wave instead of 89). BRIEF "Indirect calls" gives the pattern; template tests/w_t110_tests.cpp.
- **Unblocked by d1:** C00004 (Libc_Memalign), C05557/C05559 (Libc_Malloc), C01803 (C06404) come off the difficult lists.
- **Open (hardware or fixture):** C05341 sceIpuInit, C05133 sceDmaReset, C05967 InitSystemCallTableAddress, C05036
  (WaitSema/SignalSema), plus the earlier lists.
- UNVERIFIED: C05891's parked-wait branch; C06220's parked-JAL passes.

## Earlier milestone: 50% gameplay batch (complete)

Measured revision 0230e5f (3,706 of 7,380 natives) on runtime ccb3529, run with coord/milestone.sh on a fresh lane:
sampled L1 lockstep of the five gate scenarios (zA:20 m1A:20 m2A:100 e2A:400 e1A:800), one game at a time, hidden
display and null audio. A corrupt control (bit flip in Axl_SetRecordCorners4_2cf4a0) gave 2,539 mismatches, so the
harness catches a wrong native. 4,913 (cluster, disc) pairs passed; after fixing C04839 (bd78c3d) a zA rerun passed
700 including C04839 248/248. Only pass receipts were imported: db/verified.tsv now has 6,931 pass rows and the
all-disc verified meter went from 953 to 1,284 functions (17.4%). The sealed private manifest's SHA-256 is recorded in
db/gameplay_batches.tsv. Next batch: 75% (5,535 natives).

- **C04839 fixed:** iSignalSema saw stale a1..t0 (the listing leaves the counter, id copy, snapshot and flag
  addresses there); 242 of 248 samples on zA alone.
- **C02909 on mugen-2:** the recompiled reference drops the delay-slot store `sw a1,0x184(v1)` at 0x1c0000, a chunk
  boundary of the generated code; the native performs it as the hardware does. Reference defect, native kept.
- **Not verifiable by lockstep (kept native, no receipt):** C05356 (tail jump into the native iSignalSema, which calls
  the scheduler directly) and C05090 (calls ps2_syscalls::SignalSema directly; kernel semaphore state is not restored
  between the original and the native run, so the native's second signal overflows with -420). Both do what the
  listing does in normal play.
- **Coverage:** most of the 92 fail rows are "checked 0" (entered, no comparable sample). Most natives added since w15
  never run in these five scenarios; 11,256 (cluster, disc) pairs were outstanding before the batch and most remain
  unobserved (tools/progress.py --gaps).
- **Held for after the batch (not merged yet):** w35 (t106..t109, 39 natives), the jalr pilot t110 (C01463 through
  ga2::call; needs the gate scan to allow ga2::call), d1 (Libc_Malloc, Libc_Memalign, C06404, C00137 take typed
  arguments on C++ calls; unblocks C00004, C05557, C05559, C01803), r4 (jump-table rechecks: all five correct, new tests).
- **Claims:** at the user's request, 135 stale claims of the other coordinator's inactive lanes were released
  (2026-12-18).

## Previous offline integration

Wave w34 adds 33 functions and takes master past the 50% gameplay milestone (3,706 of 7,380 natives): t103 (11: RA
handle values, node busy and near-float tests, indexed bits and visibility, node pairs, handle tree walks and list
moves, event mode Cg start and slot check commands, handle node following, event mode summaries with per-disc
variants), t104 (11: list bit sets, interface flags, interface Cg stop/start, interface object start and query, handle
object finds, state codes, event mode slot marks and float pairs, handle member release, Cg positions from slot keys,
with shared lazy singletons for the handle table, CIntefaceMgr (0x48/0x4c) and CEventMode (0xf8/0x100/0x138)) and t105
(11: handle owner-list removal, handle word and owner tests, handle list moves and queues, handle value collection,
angel select and RMB info window virtuals, link object marks, interface name lengths). On master before it: da125ed
corrects the C02353/C04966/C05964/C05977 argument widths found by the w33 recheck. Gate scan, five-disc binding
comparison and 23,911,928 unit checks with 0 failures on runtime ccb3529.

- **Next: the 50% gameplay batch** (`coord/milestone.sh 50 l1 <fresh lane at master>`, then corrupt controls) is due
  now. Rechecks queued for it: C00826's argument width (w24), C00158, t49's RTTI parked-JAL handling, the C06090 full
  body (w27), and the five natives whose jump-table case code was missing from old dossiers (C05841, C04704, C04936,
  C04956, C04980).
- **C03973** contains a `break` after a division by the constant 0x3fff; it can never execute.
- **C03988** is followed by a two-word routine at 0x1fa9b0 (`jr ra; addiu v0,0x450`) that the recompiler emits as
  its own entry and that has no cluster (add to the unclustered list).

## Previous offline integration

Wave w33 adds 30 functions and rechecks 33. Translators: t100 (10: RA handle tables C00077, staffroll text sections
C04190, omake page virtuals, static destroy, AXL slot header clear, stream seeks, DTS mode, pool init, VU0 camera
matrices), t101 (10: omake gallery and sound test virtuals, five `CUnitOC*::vfn_6` forwards, range storage wrappers)
and t102 (10: range storage wrappers, `AdvMode::CRamblingCamera::vfn_3`, list walks, `COmakeBgmPlayer::vfn_6`, zettai
and mugen-2 forwards, global word clears, tail jumps, eigou-2 multiply). Gate scan, five-disc binding comparison and
23,701,534 unit checks with 0 failures on runtime ccb3529.

- **Recheck of the 33 natives with truncated dossiers (r1..r3):** 1 FIXED, 4 SIGNATURE, the rest correct (with new
  tests for the formerly hidden paths where the old tests did not reach them) or false positives (the first routine
  returns; the rest of the cluster is separate routines).
  - FIXED C04768 (common/w_call_h3.cpp): its four float stores sat inside `if (ctx->pc == entry)` and read f12..f15
    from the context, so any other entry stored nothing. It now stores from its arguments on every path.
  - SIGNATURE (behaviour right, row width wrong; fix on master in its own commit): C02353 should be
    `u64(gptr<void> self, gptr<void> output, i64 index)`; C04966 `u32(gptr<u32> destination, u32 value, u64
    classification)`; C05964 `value` is `i64`; C05977 `length` is `u64`.
  - C03266 ignores its `output` parameter and reads a1 from the context (another register-only native).
- **dossier.py** now also reads jump-table case chunks (generated `caseD_<n>_0x<start>` and named-routine files end in
  their start address). Seven natives had case bodies outside their old listing; r2 verified C04952 and C04975 from the
  ELFs; C05841, C04704, C04936, C04956 and C04980 still need the same check.
- **Unclustered entry points:** the rechecks found separate routines inside cluster extents with no cluster row
  (behind the first `jr` of C01159, C01968, C02880, C02895, C02903, C02909, C02911, C04474 +0x10, C04514 +0xa0,
  C04966 +0x28, C05850 +0x20, C06125 +0x10/+0x20/+0x38, C06396 +0x10, C06518 +0x10, and C05313's six entries).
  They run recompiled and can never be claimed until clusters.tsv gets rows for them.
- **Dossiers with no listing:** C02912 and C07376 (code inside a neighbouring chunk); t102 read generated52.
- UNVERIFIED: C00077's two release calls and reallocation skips (unreachable, the words are zeroed first); C04190
  copies a record whose first word is uninitialised stack (GuestFrame of the original size keeps the address).

## Previous offline integration

Wave w32 adds 55 functions from five unlock-ranked Sonnet slices: t95 (12: node consumption, `CSlgParticleObj::vfn_3`,
`CIdxReadObj::vfn_1`, text append, `Libc_mprec_log10`, task group vector resize, roll text fill insert, three guarded
type_info RTTI initializers including C06596, `sceVprintf`), t96 (10: path entry fields, buffer releases, Idx enum
floats, vector wrap, identity forwards, `CSpaceSoundSourceControlKeep2::vfn_7`, int map lookups, stream seeks, SPU
addresses, sound memory hooks), t97 (12: tree child visits, tagged pool node release, BGM table singleton, Y-up camera
matrices, two space sound source virtuals, `CConfigWin1::vfn_2`, name copies, Cg node rekeys, five-float slots, typed
member vectors, AXL short strings), t98 (9: pool node release and clear, omake page selectors, projected items, node
vector globals, device controller reset, DTS status and RPC thread, `sceVsnprintf`) and t99 (12 tiny: link chain flag
values, entry bit sets, chain count discards, matrix sources, swapped mode words, device flags, text entry resets, DTS
thread errors, cdChgSys illegal call, `_DelayThreadHandler` (SYNC/EI), eh_context free). Gate scan, five-disc binding
comparison and 23,402,724 unit checks with 0 failures on runtime ccb3529.

- **Dossier truncation bug (fixed 2026-12-18):** the recompiler splits a function at internal branch targets that are
  also entry points into a chain of entry_<start>_0x<end> files, and dossier.py read only the first, so code behind
  such a target was missing (t96 C00877, t97 C00871/C00876: wrong if read as given; t98 C04572 hid EI/SYNC). dossier.py
  now reads every chunk whose start lies inside the function's size. A scan of master found 583 truncated dossiers,
  355 of them for natives; 322 are clusters whose later chunks are separate routines (the first chunk returns and never
  branches there), and 33 natives had a first chunk that branches into or falls through to the missing code. Recheck
  each against the full listing: C00220 C00985 C01159 C01968 C02353 C02522 C02880 C02895 C02903 C02909 C02911 C03266 C04474 C04483 C04514 C04624 C04768 C04932 C04952 C04966 C04975 C05349 C05850 C05963 C05964 C05972 C05977 C05986 C06045 C06125 C06356 C06396 C06518 
- **Cluster table errors:** C04090 is a mid-body fragment (it reads v0/a2/a3 before writing them), not a function.
- **Register-only debt blocks more:** C05557/C05559 (Libc_Malloc on every path) and C00004 (Libc_Memalign).
- **Tests do run:** t99 broke C00108 on purpose and saw its test fail (the log prints no suite names).
- **Open:** C04572 (EI/SYNC), C05557, C05559, C04090, plus the w29..w31 lists.
- UNVERIFIED: C06357 leaves t9/f0 unset; C02345 walks below an empty vector (as the original; tests avoid it).

## Previous offline integration

Wave w31 adds 54 functions from five unlock-ranked Sonnet slices: t90 (11: slot keys and pairs, file cache pairs, list
value sums, AXL pending stream entries, `CReferManager_CSLGModelColData_vfn_1`, record vector ranges, node amounts, and
the vector fill inserts C06618, C06643 and C06112), t91 (12: slot objects and headers, free node chains, projected item
filters, two-vector singletons, slot values by key, int map payloads, slot pages, active entries, `_search_svdata`,
MPEG error print, `_sceSnprintf_pf` with typed variadic arguments), t92 (11: MPEG IPU picture helpers `_rix_011`,
`_rix_111`, `_ri0_111`, `_ri0_011`, masked record finds, `sceSifAddRebootNotifyHandler`, `_sceFs_Rcv_Intr`, script
scene resets, node loop skips, SPU channel volumes, stream file ids), t93 (9: sound queue strings, long data and
multichannel pitch, staffroll constant retries, `sceCdPOffCallback`, mce align and password, bus clock ticks) and t94
(11: inverse views, Cg start by flag, weighted post effects, stream seeks, reference pairs, MIH file ids, sound data and
group volumes, byte event queue with iSignalSema). Gate scan, five-disc binding comparison and 23,260,161 unit checks with
0 failures on runtime ccb3529.

- **Missing clusters:** C05313's region holds six more entry points with no cluster row (zettai 0x256a10, 0x256ab0,
  0x256b60, 0x256c40, 0x256d28, 0x256e00); C05313, C06030 and C04396's cluster sizes span more than one function, and
  C00661/C00712 (w22) are the same kind of gap. They can never be claimed until clusters.tsv gets rows for them.
- **Dossier gaps:** C05312..C05315 had no listing (the code lives inside a neighbouring entry's generated file); t92
  rebuilt them from generated52. C05349's listing stopped after 10 of 44 instructions; t93 disassembled the ELFs.
- **C00004 blocked by debt:** it calls `Libc_Memalign`, a register-only native, so a C++ call would pass nothing.
  Converting the newlib allocator natives to typed arguments is the first register-only debt worth paying.
- **Return values to revisit:** t89's C06626/C06627/C06628 are `void` but leave the destination cursor in v0, which
  C06618 uses (t90 recomputes it); consider `u64` returns.
- **C04373** retries its copy while an interrupt handler sets a byte during the call: faithful, not a memory spin.
- **Open:** C05369 `mceDecEccAll` (damaged blocks not repaired in the test; cause not found in five attempts),
  C05276 `_ch3dmaCSC`, C05277 `_ch4dma`, C05794 `VSync`, C06596 (not attempted), plus the w29/w30 list.
- UNVERIFIED: C04454 reads a stream-info byte the callee leaves unwritten for out-of-range streams (stale stack in the
  original); C04006's C04538 call and C03225's visit order are not observable.

## Previous offline integration

Wave w30 adds 56 functions from five unlock-ranked Sonnet slices: t85 (11, including C05846 `sceSnprintf`, now native
on the t80 test function table with typed variadic arguments and tested against guest entry; EE DTS sound init with six
buffered prints, `PowerOffCB`, `Sce_mceDecEcc`, typed member visits with three disc layouts, owned object map clears,
stream info, record vector assign), t86 (10: slot object resets, linked node finds, word range walks, tree vector
singletons, gauge steps, keyed slot words, string read deletes, AXL clump entries and format page counts,
`Sound_GetMIHInfo_C04253` tested with the real formatter), t87 (11: random link directions, sorted node holders, scene
object resets, timed transitions, table entry fetches, `_dualPrimeVector`, `_copyAddRefImage`, bucket table release,
three vector fill and aux inserts), t88 (12: record copies and fills, aligned block layout, scaled table pairs, two free
stream finds, `Libgcc_add_fdes`, cdvd interrupt callback and exit, `_copyRefImage`, slot phase vectors) and t89 (12:
32-byte and 0x2a-byte record copies and fills, entry flag clears and lookups, free node pops, Hermite basis, slot page
reapply, keyed entry values, three-way six-plane classification). Gate scan, five-disc binding comparison and 23,117,253
unit checks with 0 failures on runtime ccb3529 (t87's vector tests compare whole heap images, hence the jump in checks).

- **Dossier corrections:** C06029 is nine instructions (the 164-byte size and DIntr/EIntr callees belong to the next
  function); C06821's Ghidra argument mapping is wrong (it calls C06900(object, a1, f12, object +0x184, f13)).
- **names.tsv types:** `gptr<float>` makes thunkgen declare `struct float;`; use `gptr<f32>` (BRIEF).
- **C05310** reads its clamp mask from code memory at its own entry + 0xa8, as the original does.
- **Open:** C06112 (1,196 bytes, not attempted, back in the pool), C01672 (divides by count - 1 and executes
  `break 7` when that is 0 on mugen-1/eigou-2; natives cannot raise a guest breakpoint), C05336 (DMA registers),
  C05122 `sceGsSyncPath` (spins on DMA/VIF1/GIF status), plus the w29 list.
- UNVERIFIED: C05201's SignalSema before the semaphore deletes; C04538/C04110 visit effect-free callees, so the tests
  prove termination and no writes, not which members were visited.

## Previous offline integration

Wave w29 adds 50 functions from five Sonnet slices, the first picked by unlock value (worklist.py now ranks ready
clusters by how many callers they make ready, then by waiting callers; `wave_setup.sh <t>:any` claims across owners):
t80 (C05848 `Libc_PrintBufferedDiagnostic_C05848`, which 190 functions call, and C05849 converted: both take typed
`u64` variadic arguments and share include/ga2/w_t80_diag_print.h; a C++ call writes the spill area from its parameters,
guest entry is unchanged), t81 (10: text entry resets, row slot layouts, entry matrix transforms, phase vectors, int map
nodes, record copies, tree node releases, chain object counts, `sceSifAddCmdHandler`, user type_info RTTI), t82 (11:
BGM table deletion, active slot counts, tree clears and visits, child list walks, `Sce_mceEncEcc`, record fills, list
node releases, int map nodes), t83 (12: strchr forward, list word removal, identity matrices, swing steps, random
rotation rows, sorted node attach, task group record assigns, AXL record corners, `sceSifRemoveRpc`, SIF table entries,
`sceGsSetDefStoreImage`) and t84 (8: eigou-1 record copies, AXL MS slot release and state words,
`sceSifRemoveRpcQueue`, ring and tree node releases). Gate scan, five-disc binding comparison and 8,802,232 unit checks
with 0 failures on runtime ccb3529.

- **Test function table:** ga2d_tests links no generated program, so `abi::calloutGuestFrame` had nothing to call.
  tests/w_t80_table.cpp defines a sparse, empty `g_ps2RecompiledFunctionTable` (0x100000..0x2c0000, once, from the
  first disc's compile); tests register the callees they need and clear them. Natives that run guest code through the
  table can now be unit-tested. Do not add a second table.
- **Reachability (2026-12-18):** under the current rules 346 more functions are reachable in about 8 rounds (enough for
  50%). Releasing the other coordinator's stale claims would add 134, fixing fastpath callees 89, allowing jalr 436.
  The jalr exclusion is stricter than ai-process.md rule 7; only one native (`_sceMpegDispatchMpegCbNodata`) uses
  `ga2::call` and its callback path is untested offline, so a jalr pilot comes first.
- **Float rule (corrected):** add/sub/mul/div are plain host float ops in the reference; sqrt (`FPU_SQRT_S`, fabsf
  first), rsqrt (saturates on 0), float-to-int (`FPU_CVT_W_S` clamps) and division by zero (`ga2::fdivS`) are not.
  Existing natives use `vu0::sqrt` (fabsf) or the RSQRT rule; none calls bare host sqrt (checked). BRIEF updated.
- **Register-only natives:** all 97 existing C++ call sites pass values read back from the guest registers (checked),
  so there is no live bug; BRIEF now forbids new ones and requires typed variadic arguments.
- **build.sh** writes "free since" to work/locks/build.holder on exit. The Codex session's
  coord/prune-build-objects.py also takes the build lock while it removes objects from builds idle for 24 h.
- **Open (hardware or fixture):** C05846 `sceSnprintf` (redo on the t80 table; t84.difficult.tsv), C05335
  `setD3_CHCR`, C05143 `sceDmaPause`, C05269 `_cpr8`, C05339 `sceIpuSync`, C05301 `_sceMpegWaitIpuIdle`, C05808
  `_sceSDC` (COP0 cache), C04608, C00944, C05082.
- UNVERIFIED: C04541 loops forever for an even depth above 0 (as the original); C06663's first dispatch branch_pc;
  C05879 reads address 0x38 when sd is 0 (tested).

## Previous offline integration

Wave w28 adds 59 functions from five Sonnet slices: t75 (12 game: slot words and selection links, Cg table starts,
slot state init, projected item filters, key index selection, random floats in records, clamped slot ratios,
`AdvMode_CRmbPhase_vfn_2`, file cache pairs, rotated axes), t76 (12 game: three random in-range record siblings,
percentage words, four-reference replacement, counter notifications, indexed range counts, matching slot pairs,
`CSLGCameraViewManager::vfn_3`, saved Cg, scene object reset, material selection), t77 (12 game: entry word clears,
max extents, self release, omake members, `CUnitData_vfn_1`, Cg bits by time, usable list entries, LOD model
construction, scene state reset, large object axes, random percent seeks), t78 (12: five C07237 prime table siblings,
two timer readers, guarded RTTI chains C06207/C06214, link chain flags, header markers, `Libc_atexit`) and t79 (11 AXL:
ring record unlink and retag, row vectors, frame count signal (SYNC/EI via ga2::cop0), state buffer sizes, input
flags, multitex and skin PLG blocks and packets, free slot runs). Gate scan, five-disc binding comparison and 8,715,409
unit checks with 0 failures on runtime ccb3529.

- **Float expectations:** host single-precision is the reference's own arithmetic (`FPU_MUL_S` etc. are plain float
  ops; division goes through `fdivS`; `-ffp-contract=off`), so float natives and tests may use host floats; only
  doubles must go through `Libgcc_*`.
- **Register-only callees seen this wave:** `Libc_Malloc` (C05616 sets a0 first), C00137, C04259, C06092; natives
  built on `T37Entry` that reach them need a context when called from C++.
- **Open:** C04608 (reads and writes GS_CSR; t79.difficult.tsv), C00944, C05082.
- UNVERIFIED: C05616's `Libc_Malloc` growth branch; C07234/C07236/C07238's unreachable remainder after the limit-8
  `blezl`; C03243's sign-extended size words (tests use small sizes).

## Previous offline integration

Wave w27 adds 59 functions from five Sonnet slices, the first wave on the fast incremental builds: t70 (12 game:
stream seeks by slot words and Cg flags, Cg table starts, slot word copies and clears, effect records, fade line
points, `AdvMode::CTvEffect` init, effect timer blends, record vector teardown, C04109 condition chain parsing), t71
(12 game: vector loop skips, projected item collection, Cg list floats, slot gap timers, `CConfigWin1::vfn_8`,
reference replacement, float records, Cg time steps, row copies, mode results), t72 (12 game: entry queries, slot
float pairs, Cg list hides, stream seeks by holder words, selector reference replacement, pool node release, two-entry
records, `__tfQ27AdvMode8CVarMenu` RTTI), t73 (12: record comparison, list removal, `Libgcc_old_find_exception_handler`,
slot shift and restart, five prime table constructors (C04466 siblings), link row sweeps, palette quantise C00981 and
Floyd-Steinberg dither C00980) and t74 (11 common: stride sums, vec4 distance, chain link clears, random unit doubles,
file cache release, CIdxRead blocks, string reads, `CAmt_vfn_1`, voice buffers, linked deleting destructors, entry
angle pairs). Gate scan, five-disc binding comparison and 8,638,929 unit checks with 0 failures on runtime ccb3529.

- **Per-disc code differences:** C04146 is two functions under one cluster (zettai/mugen-2 scan all 8 entries and
  ignore the index; the other discs read the indexed entry); C01063 calls its two getters in opposite order on
  mugen-1/eigou-1/eigou-2; C04104's eigou-1 records are 0xec bytes with four tree fields.
- **C04109** reproduces the original's stores to 0..8 and a double free when an allocation fails (UNVERIFIED, not
  tested).
- **C00118** covers two routines: the entry sets a1=0, a2=0x100 and jumps into a loop routine; only the entry is
  native (loop inlined for that range).
- **C06082** calls C00137 through `T37Entry` because C00137 is one of the register-only natives.
- **Open:** C00944 (spins on a memory word before WakeupThread; t74.difficult.tsv), C05082.

## Previous offline integration

Wave w26 adds 25 functions from three Sonnet slices: t67 (C06629 `Game_TTItemFillInsert_C06629`, the
`vector::_M_fill_insert` for the "RA:TTItem" records with three CFixString30 members, three disc layouts and frames
0x150/0x160), t68 (12 game: pool node and tree releases, entry record packing, mode-bit reference replacement,
element range tests, keyed entry counts, five stream seeks by slot, progress and Cg flags, selected object state) and
t69 (12 common: Scream sound service constructor, masked lengths, `CDisplaylistObj_vfn_1`, `CAsmSeqManager_vfn_1`,
dot-slash path copies, `Asn_StrDup_C04488`, wrapped VU0 lerp, file cache init, path entry names, named node state,
heap block shrink, changed-name pick). Gate scan, five-disc binding comparison and 8,369,539 unit checks with 0
failures on runtime ccb3529.

- **Build speed (2026-12-17):** build.sh now runs -j4..12 (measured about 0.5 GB per clang job; it was budgeting
  2.5 GB and ran -j2), waits up to 6 h for the lock and writes the holder to `work/locks/build.holder`. Master
  9569b0b splits the generated header in translator trees (branch `decomp-t<N>`, cmake `GA2D_SLICE_BASE=auto`):
  `ga2gen.h` keeps the merge base's rows byte for byte and `ga2gen_slice.h` (force-included into files new since the
  base) holds the slice's rows, so pre-existing files hit ccache. Measured: a master-state tree builds in 40 s (99.9 %
  hits), a 12-function slice in 118 s (26 compiles); before, every slice tree recompiled all ~4,100 decomp files.
  Integration trees (`decomp-w<N>`) and default builds keep the single full header (about 18 min at -j12) and warm the
  cache for the next wave. New natives must go in new files (BRIEF).
- **Register-only natives:** 34 natives (the o3 family in common/w_call_o3.cpp, lib/w_terminal_init.cpp,
  lib/w_bigint_alloc.cpp, malloc callers, ...) leave their C++ parameters unnamed and read a0.. from `g_env.ctx`:
  right from guest code, wrong from a C++ call. t67 wraps C06534 `Common_FixString30_Copy` by setting r4/r5 first.
  dossier.py now flags such callees. Debt: convert them to the strtod NativeEntry design.
- **C06629 data:** the "RA:TTItem" label and the repalloc file string had no data-zettai address on some discs; t67
  read them out of each disc's executable.
- **Open:** C05082 (semaphore ring-buffer split, hardware fixture).
- UNVERIFIED: C00027's long-fill path (writes through the uncached alias the test arena does not map); C00733 passes
  only the low word of a 64-bit heap argument to C00022 (its gptr signature).
- **Claims:** 109 unfinished claims on non-native clusters belong to the other coordinator's milestone-*/timer-*/luna-*
  lanes (2026-12-08..15); left alone, user informed.

## Previous offline integration

Wave w25 adds 34 functions from three Sonnet slices: t64 (12 game: slot percent words, table
float outputs, Cg table fills, thumbnail block sizes, list entry arming, pending node commits,
post-effect counts, int map get-or-insert, model object construction, `__tf15CEnemyUnitModel`
(selftimed RTTI initializer), and the two probe hit-test families C01652/C06806 sharing
`w_t64_probe_common.h`), t65 (12 game: stream seeks by current slot and progress, slot flag ORs,
selection links on slots, `CHGObjAnime_vfn_1`, range storage release, color-byte blends, matching
entry and mask picks, record quads, quotient words, two-ramp steps) and t66 (10: heap block
carving, image pixel get/set, record fills, `Libgcc_fde_merge`, task group tree assign, copy and
fill, `Libc_ieee754_rem_pio2` C05487 on the program's soft doubles). Gate scan, five-disc binding
comparison and 8,232,924 unit checks with 0 failures on runtime ccb3529.

- **Open:** C05082 (WaitSema/SignalSema ring-buffer split, same hardware-fixture family as
  C05080/C05087/C05029; db/wave/t66.difficult.tsv) and C06629 (`vector::_M_fill_insert` for the
  0xdc/0xe8/0xec records with three disc layouts; not attempted, give it a translator of its own and
  point it at the t60 record-copy file).
- **selftimed** is only for natives with explicit cycle checkpoints in their body; the t66 tree
  natives (C06113/C06119/C06120) stay without it even though C00130 has it.
- **Holder offsets:** C02792/C02799 read the holder at +0x5fc/+0x5c4 on eigou-1 and +0x554/+0x524
  on mugen-1/eigou-2; C02821 reads +0x5f4 (not t62's +0x5fc). Tests use decoys.
- **Whole-register arguments:** C03906 index, C06820 target, C04169 format, C04172 limit, C01801
  selection/ring, C00010 size, C00982/C00983 x/y, and the t66 tree cursors.
- UNVERIFIED: C06119/C06120 four-billion-iteration loops on non-canonical ranges (skipped in tests);
  C01652/C06806 leave t9 and f0/f1 unmodelled.

## Previous offline integration

Wave w24 adds 25 functions from three Sonnet slices: t61 (C05495 `Libc_kernel_rem_pio2`, the
large-argument reducer behind sin/cos, mugen-1/eigou-1/eigou-2), t62 (12 game: stream seeks gated
by holder, slot and Cg flags, Cg table fills, two percent reducers, other-slot links, the C01699
transition-resolve tail call, entry record pair test, slot-kind blends, `COmakeBgmPlayer::vfn_7`,
`AdvMode::CTvEffect::vfn_4`) and t63 (12 common: entry word pairs, six-plane VU0 classification,
named 16-byte heap allocs, path entry tests, cache entry reads, sorted name lookups, three-buffer
release, `CSceneControl::vfn_1`, named slots, heap node release). Gate scan, five-disc binding
comparison and 7,945,159 unit checks with 0 failures on runtime ccb3529.

- **Soft doubles truncate:** the program's libgcc double add/sub/mul cut the fraction instead of
  rounding. C05495 does all arithmetic through the `Libgcc_*` routines and its test reference
  (an fdlibm transcription) uses them too; a host-double reference was one ulp off in 5,909 cases.
  No existing native does host double arithmetic (checked). Rule added to the BRIEF.
- **C05495 closed** (the w23 open note).
- **C05495 untested:** prec 4/5 (`init_jk[4]` aliases `PIo2[0]` on all discs), jk < 0, nx = 0 and
  the all-zero `iq` path that reads below the frame (padded, `// UNVERIFIED:`).
- **Running failure totals:** older suites (runCallE3Tests, runShortB3Tests, ...) print the
  cumulative failure count, so one failing new suite makes them look failed. Read the first
  failing check in the full log. Noted in the BRIEF.
- **C01699** follows C01700's tail-call context handling into C01770; no `selftimed`, like C01770.
- **C03537** loops forever on a zero limit, as the original does; tests avoid it.
- **Entry routine only:** C00058, C00160, C00732 and C06713 (gap ranges longer than the listing).
- **C06713** forwards the whole a1 register to C00826, whose existing signature is `i32 a1`;
  recheck C00826's width at 50%.
- C00221's bound compares with bit 31 set and C06073's empty element walk are UNVERIFIED.

## Previous offline integration

Wave w23 adds 35 functions from three Sonnet slices: t58 (12 game: slot ramps, four percent
reducers sharing one helper with C02814/C07306, word-by-mode, large object axis angles, cubic
Bezier points on VU0, string slot packing, four-reference replacement, Cg list and time resets),
t59 (12 game: slot cap and word reducers, slot links, entry pool release, LOD element reset, Cg
list hides, float steps with limits, entry vector teardown, transition resolve without crossing)
and t60 (11: yaw basis, `Libc_strchr`, `Libgcc_ExtractCieInfo_C05566`, `Libgcc_fixunssfdi_C06060`,
vector header copies, task group tree copy, records with three CFixString30 members). Gate scan,
five-disc binding comparison and 7,856,799 unit checks with 0 failures on runtime ccb3529.

- **C05495** (`__kernel_rem_pio2`, 2,892 bytes) was not attempted (budget); give it a translator of
  its own.
- **C01770** tail-calls the self-timed C01767 with the same context handling as C01700 but stays
  without `selftimed`: it has no cycles row, so its thunk charges the default for its own work and
  C01767 charges its own checkpoints.
- **Record layouts:** C06630/C06631/C06632 use three per-disc layouts (zettai/mugen-2 five blocks,
  stride 0xdc; mugen-1/eigou-2 six blocks, stride 0xe8; eigou-1 adds a word at +0xb8, stride
  0xec); the audit's CHECK rows are these offsets.
- **Return values:** C03558 and C06754 return 0 (the listing ends on `slti` leaving 0 in v0);
  C01928 returns 1; C04082 returns `C00060(self)` when flag bit 0 is set.
- **Dossier listing caveat:** a printed "(Delay Slot)" label can sit on the instruction after a nop
  delay slot (seen in C06060); read control flow from the branch, not the label.
- C02808's eigou-1 test skips one case whose fake slot word the eigou-1 link setter dereferences;
  the other cases run there.
- UNVERIFIED: null-allocation paths of C06340/C06644/C06645 (C00022 cannot return null in the
  tests), C06060's negative-remainder branch (unreachable for float input).

## Previous offline integration

Wave w22 adds 25 functions from three Sonnet slices: t55 (C01346 `Game_UpdateEntryObjects_C01346`,
three code families: A zettai/mugen-2 five table entries plus `Game_FindThresholdIndex5`; B
mugen-1/eigou-2 six entries, bit 0xB layout choice, 24 cleared slots; C eigou-1 fixed layout plus a
48-record scan), t56 (12 game: slot word reductions and relinks, reach and span tests, slot-mode
blends, active entry collection, distance-scaled offsets, int map values, C04108 token parsing,
script record counts, text to bytes) and t57 (12 common: owner unlinks, global object release,
zero lookup slots, directory parts, float lists, type 0/3 node pushes, named int ranges, draw
objects, sealed buffers, record lookups by name, `Asn_ReallocBlock_C04486`). Gate scan, five-disc
binding comparison and 7,538,684 unit checks with 0 failures on runtime ccb3529.

- **C01346 note corrected:** all five discs call `Game_TestBit100`; only family A calls
  `Game_FindThresholdIndex5` (B and C compute `k = c + (c < 3)` inline). The tests see memory
  effects only, not the order of calls on different objects.
- **C01346 closed** (the w21 open note).
- **C04108 done** (dropped from t44.difficult.tsv); its test follows the strtol fixture rule.
- **Whole-register arguments:** C00033 `self`, C00265 `text`, C04486 `block` are `u64` and C03283
  `maxLen` is `i64` because the listings compare the whole register; tests set upper bits.
- **Entry routine only:** C00661 and C00712 are gap ranges (188 and 184 bytes) whose listings end
  at 0x5c and 0x3c; the code after that has no cluster of its own and stays recompiled.
- **Header clash:** `data_addr_wave_t9.h` and `data_addr_wave_t49.h` both define
  `kData_Word_2bcabc`, so they cannot share a translation unit.
- UNVERIFIED: C06756's unsigned-conversion branch (the callee returns a halfword); C03080 leaves
  vf4/vf5/Q/t9 and the second cfc2 result unmodelled.

## Previous offline integration

Wave w21 adds 34 functions from three Sonnet slices and fixes the integer parsers: t52 (11 game:
own text lines, slot pages, primary-range and pair-bit tests, selectors, span checks, slot links,
percent-based stream seeks, inverse view matrix, script records C04188), t53 (12 game: nearest
records, mean of found words, slot relinks, weighted picks, rotated references, Idx non-negative
ints, node-vector teardown, particle effects, special params, list span sums) and t54 (11: five
hinted map inserts sharing one template, 8-byte vector insert, member teardown, expf wrapper,
`Libgcc_InitRegSizeTable`, `Libc_floor`, `Libc_scalbn`). Gate scan, five-disc binding comparison
and 7,443,761 unit checks with 0 failures on runtime ccb3529.

- **strtoul/strtol fixed:** `Libc_strtoul`/`_r` read guest a0..a3 like strtod did, and
  `Libc_strtol`/`_r` served C++ calls with the host strtol_r (glibc differs from newlib on
  "0x"/"0xg" and does not write the dead frame). All four now use the strtod design: guest entry
  unchanged; C++ calls save the register file, hi/lo, pc, branch_pc and delay flag, load the typed
  arguments, run the guest body on the caller's sp/ra and restore (tests/w_strtoul_typed_tests.cpp,
  whole-arena comparison against guest entry). C04108 can now be translated.
- **Test fixture rule:** a native that reaches strtol/strtoul/strtod now runs guest bodies that
  charge scheduler time and call the libgcc divisions. Its unit test needs a served context with a
  valid sp, a `t36test::RuntimeScope`, and `strtodenv::seedDivisionTables()` (tests/w_strtod_env.h);
  restore `g_env.ctx` afterwards, because natives spin whenever a context is installed and
  `spin()` is fatal without a runtime. C04187 (t45) and C04188 (t52) tests were updated in w21.
- **C02577 fixed** (master 7ddbd33): it now returns the f0 float (`f32(gptr<void> self)`); v0
  still holds the pointer on the guest path. C02563 uses the result directly.
- C05029 skipped (WaitSema plus direct IPU DMA register stores, same family as C05080/C05087:
  needs the hardware fixture). C01346 is still open (three code families, about 600 lines; give
  it a translator of its own).
- UNVERIFIED: C02817/C02820/C07309 divide-by-zero `break` continuations, C01015's null-buffer
  skip, C01681's object == 0 branch, C01136's unsigned-conversion branch.

## Previous offline integration

Wave w20 adds 37 functions from four Sonnet slices: t48 (12 game: Cg pair switches and timers, Idx
settings loaders C02081/C02098, reference lists with four per-disc layouts, fan vertices, text line
counts), t49 (12 common: word ranges, base names, named entries, type-4 nodes, cache reads, VU0
look-at basis, three CSpaceSoundSourceControl type initializers), t50 (11 AXL: multitexture blocks,
vertex unpack and selected packets, view rows, RGBA stores, host paths, block descriptors, PLG
vertex packets) and t51 (2 large game functions with per-disc variants: C01030 group references,
C01128 selection references). Gate scan, five-disc binding comparison and 6,955,329 unit checks
with 0 failures on runtime ccb3529.

- C04682 is not a function: it is jump-table case B inside C04681 (Axl_TexSizeCount); translate it
  with C04681 (db/wave/t50.difficult.tsv).
- First routine only (multi-routine clusters): C04791 (+0x90, +0x158), C04948 (+0x570).
- UNVERIFIED paths: the parked-JAL dispatcher passes of the t49 RTTI initializers (modelled on the
  CTaskBase initializer; recheck in the 50% batch), C00421's node+8 == 0 skip, C01128's
  divide-by-zero `break 7` continuation, C04924's zero-size chunk.
- Dossiers (run/dossier.py) now list each address once in address order. Addresses missing from
  a listing are nop words: the recompiler emits nothing for them (e.g. an empty delay slot).
- Pending on decomp-strtoul (next wave): `Libc_strtoul`/`_r` typed native calls (unblocks C04108),
  and `Libc_strtol`/`_r`, whose C++ path used the host strtol_r (glibc differs from newlib on
  "0x"/"0xg" and skips the dead frame).
- Build throughput: four or five translators queue on the one build lock (about 40 min per fresh
  tree at -j2..3 under memory pressure; waits over an hour time out). Run three per wave.

## Previous offline integration

Wave w19 adds 45 functions from four Sonnet slices: t44 (9 game: Idx parameter loaders C02012 and
C03039, orbit and look-at matrices, fade and blend steps, slot references, tree-vector teardown),
t45 (12 game: grouped lookups, random floats, record copies, slot angles, ray hits, stream triples,
Cg list steps, integer tokens), t46 (12: seven FixString/pair map insert-unique instantiations,
fill-insert, pool and member releases, `Libc_ieee754_expf`) and t47 (12 common: model manager,
table and vector teardown, range nodes, sub-heaps, nearest-entry select, vector length, view
parameters, ASN VM init). Gate scan, five-disc binding comparison and 6,768,869 unit checks with
0 failures on runtime ccb3529.

- **C01789 signature fixed** (master 8171d60, before the merge): the listing never reads a0 and
  takes m, p and d in a1-a3; the signature gained the unused word (`f32(f32 limit, u32 unused,
  gptr<void> m, gptr<f32> p, gptr<f32> d)`). A guest call through the old thunk passed the wrong
  pointers; unit tests had called it directly. Translators now check that the integer parameters
  map to the registers the listing reads. The gate scan rejects changed names rows inside a slice,
  so such corrections land on master as their own commit.
- **C02577 (w_short_b4.cpp), fixed in master 7ddbd33:** its guest path leaves the record pointer in v0 and the float in
  f0, but the readable path returns the float bits as the u32 result. C02563 (t44) relies on the
  readable meaning; a native caller wanting v0 would get the float. Give it an `f32` result.
- C04108 skipped: `Libc_strtoul`/`Libc_strtoul_r` read guest a0..a3 like strtod did (fix in progress
  on decomp-strtoul). C04500 (t47) stores code addresses inside non-native C04511 as per-disc
  literals (no kAddr_ for a non-native). C05490 has one unreachable fall-through marked UNVERIFIED.
- Multi-routine clusters with only the entry routine native: C06353, C00552.
- C01128 and C01030 are with a single-function translator (t51); C01346 is still open.

## Previous offline integration

Wave w18 adds 34 functions from three Sonnet slices and fixes `Libc_strtod`: t41 (15 game:
reference and colour updates, weapon vector pushes, large-object resets, Idx and list helpers),
t42 (11 game: Cg fade state, axis scales, random float rows, LCG range, swing targets, small
leaves) and t43 (8 common: pool pages, mem-file seek, lowest-key select, plane intersection,
record and array teardown, ARZ open). Gate scan, five-disc binding comparison and 6,745,940 unit
checks with 0 failures on runtime ccb3529.

- **strtod fixed:** `Libc_strtod`/`Libc_strtod_r` (src/lib/w_decimal_scan.cpp) keep the guest-entry
  path; called from C++ they save the register file, hi/lo, pc, branch_pc and delay-slot flag, load
  a0..a2 from the typed arguments, run the same body on the caller's sp/ra and restore. The readable
  paths of C00267, C00266 and C00243 now parse real numbers (tests/w_strtod_typed_tests.cpp compares
  25 texts native vs guest entry, whole arena). C02012 can now be retried. Denormal input
  ("4.94e-324") is untested: its correction loop passes a scheduler slice, which a native frame
  without fibers cannot serve.
- Multi-routine clusters C00202 and C00302: only the entry routine is native (the gap range holds
  further small routines that cannot be registered).
- Unclaimed again (not attempted, not hard): t41's C01346, C01128, C01030, C01807, C02973, C02723,
  C04108, C02563, C02752, C04153; t42's 14 and t43's 17 undecoded clusters return to the worklist.
  Translators ran out of context at 8-15 functions; claim 12 per slice from now on.
- `run/coord/audit_fn.py` now prints a summary line (natives seen, with per-disc numbers, CHECK);
  `run/dossier.py` labels the Callers section explicitly (t43 misread "(recompiled)" callers as callees).

## Previous offline integration

Wave w17 adds 56 functions from three Sonnet slices: t38 (24 game: camera constructors and
updates, mode selectors, enemy and text scans), t39 (7: CReferManager constructors, prime-sized
hash tables, void type_info, two accessors) and t40 (25 common: default-heap and pool pages,
Shift-JIS paths, VU0 geometry and look-at, rect scaling, tree visit, BGM table teardown, ARZ
streams, Idx tables). Gate scan, five-disc binding comparison and 6,742,228 unit checks with
0 failures on runtime ccb3529.

- **Open bug (fixed in w18):** `Libc_strtod` reads its arguments from guest registers
  a0..a2, and only the guest-entry paths of CIdxRead_GetFloatFromKey_C00267 (w15) and
  CIdxRead_GetFloatsFromIdx_C00243 (w17) set them. Their readable paths therefore parse nothing
  when called from native code. No native caller exists yet; C02012 was skipped for this reason.
  Fix before adding callers: a typed strtod entry, or guest-entry calls from those readable paths.
- Skipped: C02012 (above); t39's 13 large clusters (C04239, C05491, C06115, C06053, C06054, C06601,
  C05488, C06484, C06546, C06617, C06114, C06454, C06225) plus C05494, C06339, C07270, and the IPU
  DMA pair C05080/C05087 (needs a hardware fixture). The large ones need one translator per function.
- Dossier fixes (run/dossier.py): per-disc numbers now keep the sign of hex immediates. Listings
  still show only the first routine of a gap range (t39, t40 rebuilt them from generated52).

## Previous offline integration

Wave w16 adds the 23 functions of slice t36: the repalloc STL containers (red-black tree insert with
rebalance for six map types, vector insert_aux / insert(n) / fill-insert for nine record types with
per-disc record sizes, FixString trees, CReferManager constructors, heap init, slot pool). Each has a
readable C++ path (`include/ga2/w_t36_readable.h`) and a guest-entry path that keeps the stock frame and
registers, except C06376 (readable only: FixString64_Copy does not reproduce the stock registers).
Gate scan, five-disc binding comparison and 6,730,774 unit checks with 0 failures on runtime ccb3529.
Skipped C05085/C05086 (IPU_CTRL spin loops). The fill-insert growth rule compares the whole 64-bit count.

## Previous offline integration

Wave w15 adds 70 functions from three Sonnet translator slices: t34 (25 game: scene state,
records, camera, heap list objects, map data grid), t35 (22 game: state selection, camera and
angle maths, ray and clamp, particles, list and token text) and t37 (23 common: Idx readers,
pools, sorted records, LZSS stream decode, device paths, text rows). Source passed the
gate scan, binding comparison on all five discs and 6,689,505 unit checks with 0 failures on
runtime ccb3529. No stock comparisons or saved-call replays were run for this wave; gameplay
follows the milestone schedule. Per-disc numbers were audited with run/coord/audit_fn.py.

- Runtime base: new work trees must use runtime ccb3529 (the codex/ milestone branches).
  `mkwork.sh` still bases trees on the old `native` branch; move the tree with
  `git checkout -B native-<lane> ccb3529` before building.
- C00158 (t37) calls the typed C00215/C00166 natives; the o2 lane had skipped it because those
  callees do not publish scratch registers mid-call. It meets the L1 comparison rules
  (CONVENTIONS section 7); recheck it in the 50% gameplay batch.
- C04164 (t35) copies stale bytes of its own dead stack into a heap header. It reads them from
  guest memory, so lockstep matches; in a native-heavy run they can differ (known divergence).
- Skipped: C02632, C02666 (MMI on partial stack lanes), C03521 (large particle emitter),
  C00066 (MAX.S), C00749 (vf/ACC state); see db/wave/t35 and t37 difficult files.

## Previous offline integration

Milestone-papa adds 20 functions across 100 disc entries. Source
9f4b102 and runtime ccb3529 passed 6,350,020 checks twice. All 1,600
comparisons passed twice across normal runs and runs with a wake event
scheduled at cycle 12. Five deliberate corruptions were detected.
No saved calls matched. C05844 and C05846 are deferred. Their memory
emitter returns skip dispatcher passes in the native formatter. The private
deferred directory retains callback bindings and checkpoint traces.
C00158 and C00883 need callee effects. O5 and O6 remain under review.

Preserve the evidence in work/milestone-papa, including audit.py,
offline.sha256, stock-inputs.sha256, fixtures.sha256 and gaps.tsv.
Continue the O5, O6 and Q series and deferred routines. Batch gameplay remains
due at 3,690 functions. Push the public export after each integration.

## Previous offline integration

Milestone-november adds 36 functions across 148 disc entries. Source
e0c5810 and runtime ccb3529 passed 6,346,856 checks twice. All 2,368
comparisons passed twice across normal runs and runs with a wake event
scheduled at cycle 12. Five deliberate corruptions were detected.
No saved calls matched. Recovered C00750, C00762, C00906, C01725,
C03633 and C04435. No historical proof totals were imported. Deferred
C00183, C02179, C02888, C02932, C05080, C05087 and atan2f dependencies.

Preserve the evidence in work/milestone-november, including audit.py,
offline.sha256, stock-inputs.sha256, fixtures.sha256 and gaps.tsv.
Continue the O series and deferred routines. Batch gameplay remains
due at 3,690 functions. Push the public export after each integration.

## Previous offline integration

Milestone-kilo adds 34 functions across 154 disc entries. Source
c7a0004 and runtime ccb3529 passed 6,338,881 checks twice. All 2,464
comparisons passed twice across normal runs and runs with a wake event
scheduled at cycle 12. Five deliberate corruptions were detected.
No saved calls matched. C04932 includes wake-event coverage. Prior AXL
receipts were not imported again. For C03266 the private harness
exposes the missing 0x1efff8 entry from its generated fragment after
checking the ELF instruction. C03436, C04661 and C04179 remain open.

Preserve the evidence in work/milestone-kilo, including audit.py,
offline.sha256, stock-inputs.sha256, fixtures.sha256 and gaps.tsv.
Continue the L and M series and deferred routines. Batch gameplay remains
due at 3,690 functions. Push the public export after each integration.

## Previous offline integration

Milestone-juliet adds 36 functions across 156 disc entries. Source
cbf0ecf and runtime ccb3529 passed 6,334,308 checks twice. All 2,496
comparisons passed twice across normal runs and runs with a wake event
scheduled at cycle 12. Five deliberate corruptions were detected.
No saved calls matched. C01138 now preserves the lower-bound comparison flag.
C05828 and C05845 await specialized comparisons.

Preserve the evidence in work/milestone-juliet, including audit.py,
offline.sha256, stock-inputs.sha256, fixtures.sha256 and gaps.tsv.
Continue the J series and deferred routines. Batch gameplay remains
due at 3,690 functions. Push the public export after each integration.

## Previous offline integration

Milestone-india adds 30 functions across 132 disc entries. Source
f84f763 and runtime ccb3529 passed 6,332,189 checks twice. All 2,112
comparisons passed twice across normal runs and runs with a wake event
scheduled at cycle 12. Five deliberate corruptions were detected.
No saved calls matched. C02222 and C02224 remain pending.

Preserve the evidence in work/milestone-india, including audit.py,
offline.sha256, stock-inputs.sha256, fixtures.sha256 and gaps.tsv.
Continue the I series and deferred routines. Batch gameplay remains
due at 3,690 functions. Push the public export after each integration.

## Previous offline integration

Milestone-hotel adds 12 functions across 60 disc entries. Source
a2a209b and runtime ccb3529 passed 6,330,261 checks twice. Each
of the 800 caller comparisons and 235 formatting comparisons
passed twice. Ten deliberate corruptions were detected. No saved
calls matched. The indexed loader and graphics drafts remain pending.

Keep the private evidence in work/milestone-hotel, including
audit.py, offline.sha256, stock-inputs.sha256, fixtures.sha256 and
gaps.tsv. Continue H series and deferred callers. Gameplay is due
at 3,690 functions. Push the checked export after each integration.

## Previous offline integration

The 37 additions in milestone-golf cover 183 disc entries. Source
1a36de5 and runtime ccb3529 passed 6,328,386 checks twice and 2,928
original comparisons twice. Each input ran normally and with an event
scheduled for cycle 12. Five corrupt controls failed as expected.
No saved calls matched. The earlier failed pilots in task/ and the
pending graphics drafts carry no credit.

Preserve work/milestone-golf/{audit.py,offline.sha256,stock-inputs.sha256,
fixtures.sha256,gaps.tsv} and the corresponding evidence. Continue
the F1, F5, F6, G2 and G6 graphics and timer work and H2 decimal
formatting recovery. Gameplay remains due at 3,690 functions.
Push the checked public export after each verified integration.

## Previous offline integration

The 24 functions in milestone-foxtrot cover 120 disc entries. Source
7d36e0f and runtime ccb3529 passed 6,322,864 checks twice, 930 new
arithmetic and parsing comparisons twice and 165 new object cleanup
comparisons twice. The 145 older arithmetic cases and 2,605 older cleanup
cases add no credit. Ten corrupt controls failed as expected. No saved
calls matched.

Preserve work/milestone-foxtrot/{audit.py,offline.sha256,stock-inputs.sha256,
fixtures.sha256,gaps.tsv} and the corresponding evidence. Continue the
six milestone-f caller groups. Gameplay remains due at 3,690 functions.
Push the checked public export after each verified integration.

## Previous offline integration

The six Luna groups and heap cleanup routines in milestone-echo cover 78
functions and 335 disc entries. Source 043dac5 and runtime ccb3529 passed
6,321,629 checks twice, 2,720 caller comparisons twice and 495 new heap
comparisons twice. The 2,110 repeated older heap cases add no new credit.
All ten corrupt controls failed as expected. No saved calls matched.

Preserve work/milestone-echo/{audit.py,offline.sha256,stock-inputs.sha256,
fixtures.sha256,gaps.tsv}, work/milestone-eheap/{clusters.txt,generate.py}
and the corresponding evidence. Continue the arithmetic and parser recovery
in milestone-fmath. Gameplay remains due at 3,690 functions. Push the
checked public export after each verified integration.

## Previous offline integration

The 43 additions in milestone-delta cover 180 disc entries. Source bd28c49
and runtime ccb3529 passed 6,315,030 checks twice, 1,440 routine comparisons
twice and 160 scheduler comparisons twice. All ten corrupt controls failed
as expected. No saved calls matched. Five older implementations now have
direct comparisons. C01740 and C01159 also passed interrupted returns.

Preserve work/milestone-delta/{audit.py,offline.sha256,stock-inputs.sha256,
fixtures.sha256,gaps.tsv} and the corresponding evidence. Continue the
milestone-e1 through milestone-e6 caller drafts and milestone-eheap in
milestone-echo. These drafts have no implementation credit.
Gameplay remains due at 3,690 functions.

## Previous offline integration

The six Luna work groups and guarded task types in milestone-next use
source 3dd02e4 with runtime ccb3529. The 124 additions cover 565 disc
entries. C06104 now accounts for its own timing and uses the corrected
Mugen 2 address. It had no prior L1 credit. Both runs passed 6,308,203
checks. The five-disc comparisons covered 3,843 task and hierarchy
cases and 2,216 short routine cases, repeated with identical results.
All ten corrupted runs failed as expected. No saved calls matched.

Preserve work/milestone-next/{audit.py,offline.sha256,stock-inputs.sha256,
fixtures.sha256,gaps.tsv} and the corresponding evidence. Continue the
milestone-d1 through milestone-d6 assignments separately. Their drafts
have no implementation credit. Gameplay remains due at 3,690 functions.

## Previous offline integration

The six Luna work groups in milestone-recovery use source 267c366 with runtime
ccb3529. All 48 additions cover 233 disc entries. Both full runs passed 6,298,197
checks. All 40 directed programs passed twice. Setup passed 192 comparisons twice
and detected a corrupted branch on every disc. The 353 distinct saved calls
from 1,162 files cover the arithmetic helpers only. No saved calls matched
the 48 additions or C06787. Gameplay remains scheduled at 50%, 75% and 100%.

The 2,187 RTTI and flag comparisons include 1,892 prior cases. Only 295 new
cases and ten long-key comparisons were added to the directed ledger. Reserve
C05508, C06055 and C06056 for fresh L1 checks. Their 15 historical records
are in work/milestone-recovery/superseded.tsv and revision 8598444. C06787
now accounts for its own timing and had no prior L1 passes.

Keep work/milestone-recovery/{audit.py,offline.sha256,stock-inputs.sha256,
fixtures.sha256,gaps.tsv} and the matching evidence. The later loader, SDK
and GameFrame drafts in codex/milestone-recover-* remain uncredited.
Use the integrated constructor epilogue resume path and updated C05671.

## Previous offline integration

The six Luna groups plus C02945 and C03479 and the recovered memory batch
in milestone-short use source 6c85220 and runtime ccb3529. The 166 additions
cover 733 disc entries. All 6,255,440 unit checks passed twice. The 100
short functions matched 3,224 original calls twice across 403 disc entries.
The 66 restored functions and their dependencies passed 2,110 repeated checks
with full return lanes. Both comparators caught one deliberate corruption on
each disc. Only the distinct short-function cases add to the proof ledger.

The offline fixture checker replayed 893 distinct snapshots from 2,798 files.
The eleven updated dependencies use explicit timing, including the two former
heap fast paths. The nine with earlier L1 passes need fresh milestone coverage.
The old 45 rows are saved in work/milestone-short/superseded.tsv and in 36b0068.
The queue C00425 retains its original registration. No live gameplay was run.

See work/milestone-short/audit.py, offline.sha256, stock-inputs.sha256,
fixtures.sha256, fixtures.log, heap/, oracle/ and gaps.tsv. Keep these records.
Work on prior candidates continues separately in work/milestone-recover-*.

## Previous offline integration

The six Luna slices in milestone-leaf89 at 392206f use runtime ccb3529.
All 89 functions cover 368 disc entries. Every prior registration is unchanged.
Two runs passed 6,253,280 checks with identical logs. The separate reference tests
compare eight inputs per entry against the original code, including memory, register
lanes, floating point registers, HI/LO, return and branch state, and cycle charges.
All 2,944 comparisons passed twice. Each disc detected the single corrupted branch
address. The directed ledger counts the new comparisons once. No gameplay was run.

See work/milestone-leaf89/audit.py, offline.sha256, stock-inputs.sha256, oracle.py,
oracle.cpp and gaps.tsv. C02353, C02912, C04759, C04768, C04988 and C07376 remain
unmerged. Check split entry PCs against the actual generated dispatcher before reuse.
Keep the uncached RAM alias in C04360 and the full-width C01067 comparison.

## Previous offline integration

The milestone-scenes checkout at beb904c uses runtime ccb3529. Its 83 additions cover
362 function and disc pairs. All 6,250,852 offline checks passed twice with identical logs.
This includes 1,460 directed leaves, 310 early, 630 copy and 5,156 static comparisons.
All 110 geometry comparisons and all three C03414 stock suites passed. No live gameplay
was run and no duplicates were added to the directed proof ledger.

Fourteen existing functions changed timing, register or call behavior. Their 61 earlier
L1 passes are archived in work/milestone-scenes/superseded-scenes.tsv. Include these in
the 50% batch with earlier gaps. See audit.py --built, offline.sha256 and gaps.tsv in that
directory. Retain the current event, camera, C04566 and T31 wrapper implementations.

## Previous offline integration

The milestone-lib checkout at 4b25dcf uses runtime ccb3529. Its 88 additions cover
440 function and disc pairs. Both scheduler modes passed 6,229,176 checks after
five fixtures installed their callback after scheduler reset. Both passes of 100
stock targets matched the prior formatter results. The camera and RPC suites also
passed. No gameplay was run and the directed ledger is unchanged.

C05643 now charges its own timing. It and C05605, C05959 and C05960 now preserve
more processor state. Their 20 previous L1 passes are in work/milestone-lib/superseded-lib.tsv.
Include them at 50% along with C05158 and the 21 revised event initializers.
See work/milestone-lib/offline.sha256, inputs.sha256, stock.mzmLU7/stock.sha256,
audit.py --built and gaps.tsv. Preserve the C04566 MMIO fix in subsequent imports.

## Previous offline integration

The milestone-rtti checkout at 22601e5 uses runtime ccb3529. Its 129 additions cover
632 function and disc pairs. All existing generated registrations are unchanged.
The 6,211,015 offline checks include 1,445 stock leaf bindings. All 30 additional
executables passed 4,849 comparisons including the default event and handler regression
suites. The directed ledger already covers these inputs. No new gameplay was run.

The 21 existing event initialization handlers now retain additional branch and register
state. Their 105 prior L1 passes are preserved in work/milestone-rtti/superseded-init.tsv.
Include these in the 50% milestone along with C05158. See work/milestone-rtti/offline.sha256,
audit.py --built and gaps.tsv. Keep the corrected C05573 implementation from 097ae4b.
Candidate code from older branches must preserve all earlier implementation fixes.

## Previous offline integration

The milestone-leaves checkout at 513ba83 uses runtime ccb3529. It adds 343 functions across
1,252 applicable disc entries. The five-disc offline suite passed 6,210,610 checks, including
1,435 original bindings. These comparisons overlap earlier proof batches. Leave the proof
ledger unchanged. See work/milestone-leaves/offline.sha256 and audit.py --built.

The first build at 33e456e failed all 140 direct C05158 tests. The correction from 097ae4b
records the last conditional branch PC. The identical suite now passes. Its five earlier
gameplay rows are archived in superseded-C05158.tsv pending the 50% batch. No new live checks.
After testing, reclaim idle compiler objects under the build lock and recheck sealed receipts.
Keep generated bindings, test binaries, logs, fixtures and active worktrees.

## Current verification and Luna assignments

The historical-umod.Awmwop audit recovered 920 distinct
C06056 comparisons. For each disc it matched 24 explicit
inputs and 160 seeded inputs against 192bd82 and c49a8cd.
Only the additional 38 pairs per disc were in wave9-align.
See verified.sha256 and audit.log for the full partition.

The historical-terminal.LV6n53 audit recovered 475 stock
comparisons missing from the ledger. Re-run verify.py against
checked.log and check verified.sha256. Per disc the original
24 ring and stub cases, 17 native reads, six initializers and
eight FILE reads were excluded from wave9-files and wave9-terminal.
The other suites add eight send, nine packet, seven FILE write,
nine receive, five emitter and two wrapper cases per disc.
The four callback integrations already counted in terminal-callback
are excluded. Replays, forced checkpoints and lockstep subchecks
receive no extra credit. All original inputs in the sendpoll
suite are now accounted for. See also callback-string.MRwvVq for
the two subsequent batches. Its verify.py reproduces checked.log.

Wave 9 w9-formatter 097ae4b on ccb3529 passed 6,250,092
checks twice, all 100 stock targets twice, all five links,
773 runtime tests and host sound. See unit-proof.s06BkC,
stock.rLwHru and linked.fuOteK. On all five discs, 50 new
string cases passed stock, native and exact lockstep checks.
Retail pads "ok" to "0ok" for %.3s before field alignment.
The independent expectation was corrected from the captured
bytes in failed-b8a9076/probe.log. All terminal test targets
need the formatter arithmetic sources. The table verifier
rejected 190 altered tables and checked 63 retail bodies per
disc. Fresh gameplay is still needed.

The earlier w9-deci-callback c1bc9ef on a574216 passed
the same unit, stock and linked tests. See unit-proof.a7OuxX,
stock.okf5cA and linked.jErBnd. Two receive events, eight
cursors and eight lengths give 128 combinations. Two were
already in the 11 original cases. The 126 new comparisons
per disc passed exact lockstep. The w9-sendpoll candidate
0304ee3 passed 95 targets twice and all linked tests. See
stock.eopnBw and linked.WRg6u1. Count no repeated cases.

The focused-l1.IcOV9K sweep finished all 15 selections. The review matched 189 new
L1 results with isolated replay, verified the selectors, generated bindings and sources against
c73241c and closed 29 functions. Nine planned pairs lacked complete paired evidence.
The map sweep ended without additional coverage. Eigou 2 e2C timed out before its endpoint.
C01501 and its five rows were merged in c73241c. Do not import these receipts twice.

The milestone-events integration uses runtime ccb35299206a242ad2fb475e0cd4babd17b39104.
Use this runtime for new worktrees and level 3 EE fibers for the eventual gameplay batches.
The source at 2ab4025 passed 6,187,805 unit checks, 773 runtime tests, the host sound suite
and 2,037 stock comparisons across all five discs. The directed ledger already includes those
comparisons. The 241 new implementations consist of 62 direct handlers, 159 default wrappers,
five stores and 15 other leaves. The 25 store and 75 leaf pairs were rechecked against prior
gameplay and replay evidence. The corrected C04210 replaces the version from 8538ce4.
Its old five gameplay results were excluded. All 221 event implementations await live checks.
See the private milestones.hpuKKd dossier and work/milestone-events for offline receipts.
The remaining candidate notes below describe historical work. Follow the milestone schedule.

The previous candidate was w9-clears 0ae88e1 on 673f52b.
Both runs passed 6,248,227 checks, all five
links, 769 runtime tests and host sound passed. See
unit-proof.OhEvZM, linked.YHDBh1 and mutations.sha256.
Gameplay validation remains pending.

C01603 and C01604 share a timed implementation. Their 60-byte
bodies match within each disc, including both C05643 targets.
All ten listings matched the executable bytes and 75 invalid
bindings were rejected. New tests cover all 16 alignments with
ordinary inputs and 16 more per entry with changed lengths,
data and destinations after dispatch. The 320 comparisons
include 55,240 checkpoints. The older Wave 7 trials at
0x900000 were excluded. Require fresh gameplay for this composition.

The previous candidate was w9-fill 88449c0 on 673f52b.
Both runs passed 6,247,907 checks, all five
links, 769 runtime tests and host sound passed. See
unit-proof.Qj91c7, linked.Oh8Tn1 and mutations.sha256.
Gameplay validation remains pending.

C05643 uses one stock body for direct and nested comparisons.
All five original 192-byte bodies match. The binding audit
rejected 40 changed, missing or duplicated entries. On each
disc the direct fixture crosses 16 lengths with 16 destination
residues at 0x18200 and changes live cursor, fill data and
counts in 12 further inputs. These differ from the nine Wave 7
inputs at 0x900000 and from the nested initializer tests.
The first run at 5fff239 failed exactly the 60 resume controls.
See failed.sha256. Only src/lib/libc.cpp changed in 88449c0.
The same tests now add 1,340 comparisons and 31,140 checkpoint
visits, counting neither reruns nor the earlier initializer
cases. See corrected.sha256. Require fresh gameplay and replay
for this helper and its affected callers.

The previous candidate was w9-effect 05c9951 on 673f52b.
Both runs passed 6,246,567 checks, all five
links, 769 runtime tests and host sound passed. See
unit-proof.CXK2db, linked.9b50dY and mutations.sha256.
Gameplay validation remains pending.

C01560 adds 48 distinct comparisons across Mugen 1 and
both Eigou discs. The four word alignments take different
paths through the four original C05643 calls. The fixture
changes the fill value, record cursors, data, loop counts and
group bases on resume. It compares 181,514 new checkpoints.
The audit matched 1,200 retail bytes and rejected 30 invalid
bindings. The first run at b147da7 matched final memory but
failed intermediate state in all 48 cases. See failed.sha256.
The byte-loop NOP delay slot must retain the last active
branch PC. The fix in 05c9951 changes only src/lib/libc.cpp.
See corrected.sha256. Do not reuse old gameplay receipts for
this helper or its callers.

The previous candidate was w9-word-blocks eff8202 on 673f52b.
Both runs passed 6,246,519 checks, all five
links, 769 runtime tests and host sound passed. See
unit-proof.wJDp3W, linked.Tb9JpW and mutations.sha256.
Gameplay validation remains pending.

Integrated C01573, C02280 and C02905/6 from 6d01dc6.
C01743, C01747 and C01751 share a descending store loop that
reads live cursor, value and remaining count after each pause.
The original 35 entries matched 1,892 retail bytes. The audit
rejected 175 altered bindings. Sixteen new inputs per routine
and disc add 560 comparisons and 2,985 checkpoint visits.
These use the static fixture at 0x18000 instead of replaying
the earlier three-case Wave 7 fixture at 0x900000.
Do not transfer gameplay credit from earlier builds.

The previous candidate was w9-stores abf0351 on 673f52b.
Both runs passed 6,246,009 checks, all five
links, 769 runtime tests and host sound passed. See
unit-proof.mYd2PM, linked.3vIq5w and mutations.sha256.
Gameplay validation remains pending.

Integrated C01501, C01697, C06491, C02717 and C03657
from 6d01dc6 with their original return state. C01825 now
reloads its cursor, count, object and store value after a
pause. All six use the Wave 7 cycle rows. Ten inputs per
routine per disc add 300 comparisons and 695 checkpoint
visits. These use ten destination offsets at 0x18000 with
different registers and memory from the older three-case
0x900000 fixture. Count no archived reruns. The audit checked
860 retail bytes and rejected 150 invalid bindings.

The previous candidate was w9-visibility b5d281c on 673f52b.
Both runs passed 6,245,724 checks, all five
links, 769 runtime tests and host sound passed. See
unit-proof.E74CT3, linked.X0J3NM and mutations.sha256.
Gameplay validation remains pending.

C01890 adds 16 comparisons on Mugen 1 and each Eigou disc.
Count 48 inputs once, excluding the 90 checkpoint visits.
The test follows C00554 through both visibility paths,
including null parts and changed part tables on resume.
Checked 984 retail bytes and rejected 15 invalid bindings.

The previous candidate was w9-ranges 557a3e5 on 673f52b.
Both runs passed 6,245,676 checks, all five
links, 769 runtime tests and host sound passed. See
unit-proof.TkySGU, linked.nz8xZU and mutations.sha256.
Gameplay validation remains pending.

C03809 adds 24 comparisons per Eigou disc. Other modes draw
once without consulting limits. Mode 2 clamps and orders the
bounds and consumes one draw unless the bounds coincide.
The branch past the final JAL skips a second draw. Count 48
inputs once. The 9,324 additional checkpoint visits include
both RNG refill loops and resumed cursor changes. Checked
768 retail bytes and rejected ten corrupted registrations.

The previous candidate was w9-records 0139518 on 673f52b.
Both runs passed 6,245,630 checks, all five
links, 769 runtime tests and host sound passed. See
unit-proof.zoYPQ1, linked.QeEc2j and mutations.sha256.
Gameplay validation remains pending.

C06784 on Zettai and Mugen 2 and C01561 on the other three
discs add 80 comparisons over w9-float-resume. Count neither
the 64,096 additional loop checkpoints nor 40 typed rechecks
again. The first halfword precedes the overlapping key store.
Eigou 1 starts the long OR block at +0xb0, not +0xb8.
verify_retail.py checked 1,812 bytes and all loop bounds.
Only the intended registrations changed, 25 mutations rejected.
C01590 is already in the early suite. Do not recount it.

The preceding candidate was w9-float-resume fc92904 on
673f52b. Both runs passed 6,245,510 checks,
all five links, 769 runtime tests and host sound passed.
See unit-proof.dxFI1u, linked.1UXjh5 and mutations.sha256.
No new gameplay credit.

C02794 and C02795 add 160 distinct comparisons over w9-split
(16 per entry per disc) and 328 checkpoint visits. Count only
the comparisons. verify_scale.py checks 2,260 retail bytes
including callees. Negative C02794 selectors use the current
index. The Mugen 2 result global is 0x2b8140. Both paths use
0x3a83126e, one step below 0.001f. The earlier typed path
failed ten checks. Both functions now share the dispatch
source so thunkgen sees spin. Only their registrations changed
and 50 malformed bindings were rejected.

Replayed C07284 at 24424a2 for both Mugen discs and Eigou 2.
Each log matched w7-title-stock-v2.sha256 including 48/48
cycles. Count three direct comparisons once, separate from
the startup suite and gameplay. See recheck-title.GTeyeu.

C05642 reproduced twelve memmove inputs on all five discs
at 8d658fe, cbd5456, 7a29c06 and 9fa9437. Count 60 once.
The nine Wave 11 stream memmove triples per disc at e39b03c
are distinct. C05641 is the separate memcpy batch. See
recheck-memmove.lTkbfy for the 20 sealed reruns and case sets.

C01449 at 27a77ef and C01450 at 2059ce6 each reproduced
seven cases on both Mugen and both Eigou discs. Their entry
addresses differ by 40 bytes. The single 28-case keyed row
now names C01450. Credit the other 28 for its caller C01449.
All eight logs match their sealed originals. See the private
recheck-keyed.UjOfQw runtime and replay manifests.

Rechecked C06787 on Zettai and Mugen 2. The original
1dc3e45 initializer and 327b3fc setup binaries reproduced
the same three cases per disc at offsets 0, 8 and 12. Both
sets of binary and log hashes verified. See the dossier
recheck-save-init.GFKEHA for runtime and replay seals.
Credit six direct comparisons once. The previous C01545
wrapper and C01560 initializer counts are unchanged.

The previous Wave 9 candidate was w9-split 2340641 on
673f52b. Both runs passed 6,245,340 checks. All five
binaries linked, 769 runtime tests and host sound passed.
See unit-proof.2J3Qwn, linked.ctPEjo and mutations.sha256.

Credit ten Mugen 2 C02909 inputs. verify_retail.py checks
the 28-byte input against the hashed executable and both
original fragments. GA2D_MUGEN2_RETURN_SLICE selects the
private input for the opt-in proof. The emitter recovered
the store at 0x1c0000 from executable memory. Split and
contiguous emission matched exactly. The fixture rejected
30 altered slices and five altered bindings. Exclude 2,202
prior comparisons. No generated52 listings changed. This
is a directed proof. Gameplay and replay remain outstanding.

Wave 9 work/w9-seek 6037deb on 7338761 is the prior linked candidate. All five binaries linked. Both runs passed
6,245,330 checks and all 767 runtime tests and host sound passed.
See unit-proof.Vy0RTO, linked.U56Vnr and mutations.sha256.

Count 208 new inputs across 13 physical entries of C02901,
C02918 and C04665. The 498 additional checkpoints include
changes to the seek target, byte and word indices, AXL entry,
object, start and state. The byte comparison uses a signed LB
and unsigned LBU. All 65 altered registrations were rejected.
verify_retail.py checks 1,996 bytes. Exclude the previous 1,994
inputs. Gameplay and replay remain open.

The separate runtime candidate work/w9-delay 673f52b passed
769 tests including two split delay-slot tests. Its receipt
is receipt.cGabRA. Original generated listings are unchanged.
The new w9-split test uses this emitter for Mugen 2 C02909.

Wave 9 work/w9-dispatch 968b935 on 7338761 is the previous linked candidate. All five binaries linked. Both runs passed
6,245,122 checks, plus 767 runtime tests and host sound.
See unit-proof.GBKgyn, linked.CQWRzm and mutations.sha256.
The first build f8d63ce included two headers declaring the same
data symbol. The corrected test uses the AXL state block.
See failed.sha256 and corrected.sha256.

Count 160 new C04651 and C05630 inputs across all five discs.
The 240 dispatch checkpoints include changes to the live
record, slot value, state address and state argument. All 50
altered registrations were rejected. verify_retail.py checks
1,420 bytes in the callers and their three callees. Exclude
the previous 1,834 inputs. Gameplay and replay remain open.

Wave 9 work/w9-slots d2b73d4 on 7338761 is the parent of w9-dispatch. Both runs passed 6,244,962 checks. All
five binaries linked, 767 runtime tests and host sound passed.
See unit-proof.qYq6MC, linked.fOp93C and mutations.sha256.
All 155 registration mutations were rejected.

Count 334 new comparisons from 31 disc entries across C02899,
C02909, C02911, C03565, C03736, C04062 and C06793. Exclude
the previous 1,500 cases. C06793 now updates low slots directly.
C03565 checks three loop edges and each nonzero handle call.
C03736 reloads the color argument changed during dispatch.
verify_retail.py checks 2,896 retail bytes including callees.
Mugen 2 C02909 was excluded from w9-slots and verified
separately in w9-split.
Wave 9 still needs gameplay and replay before merge.

Wave 9 work/w9-scenes b146282 on 7338761 is the parent of w9-slots. All five binaries linked. The two runs
passed 6,244,620 checks each, 767 runtime tests and host sound
passed, and all 545 changed registrations were rejected.
See unit-proof.9OHwnK, linked.atbhHW and mutations.sha256.
The initial fixture at 32e6f43 set bits in the guest address
while seeding the high half of a pointer. See failed.sha256
and diagnostic.log. The corrected fixture shifts by 32.

Count 1,090 new comparisons for 22 scene and object functions,
ten per disc entry, excluding all 410 prior cases. C02914
stores into the manager directly, without reading a nested
pointer. C02834 preserves the caller frame and charges eight
cycles at C00498 dispatch. Five of ten cases per disc change
the live input while parked. Retail instructions, data targets
and the JAL destination are checked by verify_retail.py.
Gameplay and replay remain outstanding before Wave 9 merge.
Public push still requires explicit authorization.

Wave 9 work/w9-statics 5154d0e on 7338761 passed two runs of
6,243,525 checks. This is the parent of w9-scenes.
See unit-proof.q7Z6pi, mutations.sha256 and verify_layout.py.
The retail layout multiplier is at +0x64 on Eigou 1 and +0x60
elsewhere. C05012 shifts the first low product once by four.
C05042 and C05012 now agree on the disc-specific offset.
All 410 comparisons passed across C04458, C05012, C05032,
C05033, C05034, C05040, C05042, C05091 and Zettai C06725.
The 205 changed registrations were rejected.

The parent work/w9-copies ad360b1 on 7338761 passed both
6,243,110-check runs (unit-proof.vAmmkZ). Seven copy loops
passed 630 cases including 4,535 intermediate checkpoints.
Credit 90 new C06232 inputs and 180 extra cases across the
other six functions. The prior 360 cases are regressions.
The verifier rejected all 175 changed registrations. T22 ranges
already have gameplay receipts and their sources are unchanged.
Both Wave 9 candidates need gameplay and replay before merge.
Keep the event-copies job queued and avoid duplicate copy bodies.
Public sync is pending explicit authorization.

4750a2b on 7338761 passed two runs of 6,187,745 checks.
The event-copies checkout adds 360 distinct comparisons across
C06078, C06199, C06533, C06566, C06569 and C06605.
Each of the 30 disc entries has 12 inputs. Compare processor
state, timing and affected memory at 2,700 checkpoints per run
and full RAM and processor state at return. Retail instruction
bytes match on all discs. All 150 registration mutations failed
as intended. The 5,652 event and 310 startup regressions,
767 runtime tests and host sound passed. See the sealed logs
under work/event-copies/build-receipt.wUe4bW and mutations.sha256.

The event-copies gameplay job supersedes the idle event-early
waiter behind Wave 7 zD. All ten selections include the same
1,665 prior entries plus 30 copies for 403 functions total.
Verify the captures, isolated replays and corrupt controls
before merging. Use the selftimed copy bodies in place of the
overlapping Wave 9 definitions, retaining C06232 separately.

c8e8ec4 on 7338761 passed both 6,187,385-check runs,
all 5,652 event regressions, 767 runtime tests and host sound.
The 310 direct comparisons check complete RAM, processor state
and timing. Count 160 new inputs. C04452, C04526, C04566, C04571
and C05829 each add six per disc. C01590 adds ten on Eigou 1.
Exclude the 150 cases for the five previously tested functions.
All 255 altered registrations were rejected.

The first build bc7fc63 failed six C04571 cases on Zettai.
The original mode word is at 0x2ceeec, not 0x2ceedc. Both SWs
and the SWC1 in each hash-verified retail executable confirm
the mode word is four bytes before its float. Regenerate the
t32 header from the corrected data row. Wave 9 candidate
8a934e1 carries all six fixes with a sentinel for the old
address. It passed 6,242,480 linked checks twice including
1,460 leaf entries and 310 startup comparisons on each run.
Both sets of results and bindings rehashed.

The waiting event-early gameplay job supersedes event-combined
behind the same Wave 7 zD run. It preserves all 1,614 prior
entries and adds 51 for 397 functions across 1,665 disc entries.
Check all ten selections, snapshot replays and mutation controls
before merging. Keep one copy of overlapping Wave 9 bodies.

245c76a on 7338761 carries the 86 scalar, memory and timed
functions from 867e4fc onto 3ebd4b1. Both runs passed 6,242,169
linked checks and all 1,460 directed entries. The production tables,
reference bindings and both result sets rehashed. The direct suite
now checks branch state for the scalar and global routines, the word
selector and VU cosine routine, and includes C05573 and C06062.

Count one comparison per additional disc entry, as in the original
Wave 9 batch. The original ed6ea5e and a3ed5ec tables both match
the same 1,081 entries. The new 379 comprise 374 entries for the
86 additions and five for C05158. Do not count individual seeds,
checkpoints, the second run or any of those 379 entries again.
C05573 and C06062 are already staged in later waves. Preserve only
one definition of each. These are directed results pending gameplay.
The active startup candidate also includes C04432, C04527, C05120,
C06156 and C06158. Exclude their repeats from future totals.

c3cf8af on runtime 7338761 passed 5,652 comparisons in 25
binaries, 6,187,075 linked checks, 767 host tests and the sound
suite. All seals rehashed. Count only 250 direct calls to ten
t27 handlers on five discs with five argument pairs. Their
direct entries now preserve the final BNE. A second generator
matched all 50 entries, all 25 altered registrations failed,
and all five logs reproduced. The other 5,402 checks also passed
on 65f7114 and were previously recorded.

The combined gameplay job replaces the waiting 820ee4a job
behind the same Wave 7 zD run. It covers 193 wrappers and 193
handlers across 1,614 profiled entries. All 1,289 earlier
entries are unchanged in the selection. The additions comprise
210 initializer entries, 65 special wrappers and 50 t27 direct
entries. Require complete separate wrapper and handler gameplay
receipts, snapshot replay and corrupt controls on all five discs
before promoting the candidate. Preserve the current map baseline.

3ebd4b1 passed 6,220,728 linked checks. All 18 geometry and gap
logs match 52f4369. Its twelve unit failures came from asserting
intermediate branches after C03414 returned. Each of the three
stock listings sets branch_pc at the shared JR at offset 0xd0.
Intermediate call checks are unchanged. Exclude these regressions
and the 6,220,485 linked checks on a0ee197 from directed totals.

84414f1 on 820ee4a preserves 21 initializer wrappers and
the register effects of 21 t19 and t20 handlers. Separate
stock evaluation confirmed 315 dispatch bindings and the
105 expected return and store pairs. The five logs reproduced
exactly on 7338761. Count 210 wrapper calls and 525 direct
handler calls. The 21 wrappers are already on the Wave 9
branch with older bodies. Use the corrected bodies once.

863bdb4 on 7338761 passed all 130 alarm release cases.
The original 8fe20b9 omitted the separate return charge
after a parked call. All five logs and bindings reproduced.
Count 65 uninterrupted and 55 interrupted C06027/C06028
calls. Exclude the two invalid leaf inputs on each disc
from the second pass because neither reaches a checkpoint.

The c8eb142 timed post-effect subset passed 6,187,015 linked
checks. The af0fb21 post-map word subset is additive on
7591f0a with all prior registrations unchanged. The independent
checker confirmed all ten mutation controls and four paired
passes. It waits for the original word-pair-check before
writing after-map.tsv. Preserve the source baseline through
the pending map coverage job.

Mugen 2 reached 16,500 on 6d01dc6. The sealed m2A route
verified 12 of 13 applicable targets, all 12 previously seen.
68251a3 passed all 140 C05549 conversions on 7338761.
The fixture rejects redispatch while the native frame is parked.
It observes 8 cycles before parking, 16 at resumed unpack and
32 on return. Uninterrupted returns take 16. All five bindings
and logs reproduced. Count 70 forced parks and 35 uninterrupted
cases after excluding the seven inputs per disc shared with
21ec61d. The old 56bb08d fixture lacked the target at resume.
Do not count its missing-target logs or the 6deaa8e timing failures.

820ee4a reproduced all 4,537 comparisons across 15 binaries,
passed 6,187,075 linked checks, 767 host tests and the sound suite.
All build receipts rehashed. Its 321-function selection is now
included in the combined gameplay job.
The 1,289 profiled entries comprise 636 wrapper entries and
653 direct handlers. Verify both selections on all five discs
and replay with corrupt controls before promoting changed code.
The 62 newer handlers are already staged on Waves 9 through 14.

bfb3951 on 7338761 passed 2,500 direct comparisons for the
100 t23 through t26 handlers. All 500 stock entries are distinct
from the previous 153 direct entries and 636 wrapper addresses.
The five logs reproduced byte for byte and 25 altered registrations
were rejected. The corrected branch state is still isolated.
These 100 handlers already count toward the gameplay percentage.

8c5e4b4 passed all 765 direct handler comparisons on 7338761.
The 62 functions have 153 applicable entries. Each was checked
on exact input, two mismatches and two high-bit aliases. All five
logs reproduced and 25 altered registrations were rejected.
These enter the handler directly. Exclude the 1,272 previously
counted wrapper calls. Direct entries now retain the last BNE.

461d5de passed 90 listing comparisons on 7338761. All five logs
and regenerated bindings reproduced. Count 18 cases per disc
including empty and duplicate lists, consecutive misses, unknown
types, inverted bounds, wrapper calls, whole RAM and guest state.

7aa5d29 on 7338761 passed 6,186,387 linked checks. C00139,
C02292, C03363, C00595, C02295, C00115 and C03385 have matching
bindings and all 140 comparisons reproduced the bebefbe logs.
Exclude these reruns. C02273 still needs the Mugen 1 address
from a2e7dc6 before integrating it.

52f4369 brings all three geometry routines onto f003635.
The five geometry bindings match 04d5948. The older standalone
branches failed to compile their Wave 9 test fixtures. Use the
combined run for the 137 geometry and time span regressions.

The timed post-effect checker confirmed the C01560 source,
registrations and three replay receipts on 63758b5. Require
fresh gameplay on the matching build and the five C05643
dependency replays. Older untimed gameplay cannot close it.

04d5948 on 7338761 passed 110 geometry comparisons. All 15 logs
reproduced exactly with matching bindings. C02338 contributes
50 filter comparisons, including duplicate and visible entries.
C01767 contributes 30 grid and triangle comparisons. Exclude
the 30 C02337 repeats already recorded at e534a4d. The C02338
and C02337 results also match the earlier 443a713 logs.

2195910 on 7338761 fixes the C05671 resume timing differences.
All five regenerated bindings and all five rerun logs matched.
Count ten uninterrupted and eight interrupted cases per disc.
Exclude the two scheduled zero-at-entry cases per disc as they
never reach a checkpoint. The 90 checks cover GPRs, control
state and timing at the loop checkpoints and return.

1682322 passed nine C03414 cases per applicable disc, including
second span, between spans and exhausted list. The stock and
native states agree at the forced gap-loop resumes and return.
Count 27 comparisons. All eight passing logs reproduced on
7338761. The linked unit suites are separate from these proofs.

af0fb21 and 63758b5 passed 6,186,172 and 6,187,045 linked checks.
Both sets of five generated tables match preflight. Both builds
passed C01501 replay on five discs and matching zC, m1F and e2A
gameplay audits. The final m2A and e1A confirmations are recorded above.

a1e7e55 passed three counter allocations and seven usage queries
per disc. ad44a6f passed the aligned and unaligned C01583 record
copies with eight checkpoints each, plus two early returns per
disc. All ten logs reproduced on 7338761. Count 50 and 20 cases.

e19c6b9 composes that copy on 267e272 with the tested fiber metadata
and zero entry charge. The old entry charge was 16 on Mugen 2 and
both Eigou discs. The linked suite passed 6,190,459 checks and
the stock and unit receipts rehashed. The 20 cases already count.

Timer getters C06015 and C06017 at 45ccefc passed six cases each
on all five discs. C05121 at 6bfe98b compares machine state and GIF
callbacks directly, one case per disc. All ten logs reproduced
exactly on 7338761. Add 60 and five comparisons respectively.

a0ee197 stages the C06007, C06015 and C06017 JR corrections with
their unit tests on Wave 9. All fifteen JR and delay-slot pairs
match the hash-checked retail executables. The patch applies to
Waves 10 through 13. The linked Wave 9 test follows w7-posteffect-unit.
The geometry tests at 9b48a83 passed 6,186,710 checks.

The private audit_directed_g3.py reproduced 119 logs for 24
entries, adding 1,243 stock comparisons. C07225 is absent on
Eigou 1. C05718 uses the corrected 21ec61d implementation once.
The failed 4737285 frontier attempts are superseded by 2be1236.
Exclude the earlier heap entries, libc and diagnostic comparisons.

The corrected Zettai gameplay capture follows the twelve replays
and targets the original 21,600 vsyncs with the prebattle card.
Verify both receipts before promoting any changed code.

The eight Wave 7 heap and lookup batches add 2,010 comparisons.
The private audit_heap_f3.py checks 380 original executable and log
pairs and reproduces the logs exactly. Count each entry once per
disc across the selected builds. Skip C05673 because the libc suite
also exercises strlen. No gameplay credit comes from this audit.

Geometry b5d1d74 passed 6,186,620 linked checks. The Zettai zD
replay job has twelve hash-checked inputs for 6d01dc6. It follows
the coverage checker. Those archived inputs still need fresh
gameplay evidence wherever the function changed.

Map view C02565 and blend C02885 passed on every disc. The Zettai
zD receipt uses 3a93470. The m1F, m2A, e1A and e2A receipts use
65b3853. Both functions, all three common helpers and their generated
registrations match the linked subset 90107f6. All ten snapshot hashes
and replays verified, including three held-out samples. That leaves
19 Wave 7 candidates. Reconcile future subsets with these two rows.

The pending w7-covered routes use 9d5ce1d. The post-merge coverage
checker compares that capture tree with its original master and
checks the exact two-function addition before reporting old gaps.
The corrected full-leaf build has 46 additional verified snapshot
inputs awaiting replay, including the five timed memset pairs.

The queued linked suite follows the Luna v0 repair bebefbe, whose
ten sources and tests passed syntax checks for each disc.

All ten interrupt and shutdown logs reproduced at runtime 7338761.
1661cd3 adds 18 mask wrapper cases and four direct syscall cases
per disc. 6f12d43 adds eight EndTimer cases per disc. Exclude the
45 timer controls per disc already in Wave 10 and the repeated mask
wrapper calls in the shutdown fixture.

Ten event and device logs reproduced byte for byte at runtime
85f1de0. Default event candidate 2a28332 covers 636 unique entries
across 159 wrappers twice each, with no overlap with Wave 12.
Device candidate 5042933 adds 37 comparisons on each disc. These
cover four clears, six multistream cases, four DMA resets, five DMA
environments, nine IPU and nine MPEG calls. Excluded blocked waits,
startup semaphores and syscall table checks already in Waves 10–11.

Luna shared callers a752b7f passed 6,186,227 unit checks. The
361b033 directed suite failed all four variants of both C00139 and
C03363 on every disc. Typed returns clear the upper half of v0.
Keep the nonzero register seeds. No credit for that suite. Separate
record-copy and string proof repairs ad44a6f and a25e9d0 are queued.

All 18 archived disc logs for four directed suites reproduced
exactly. C01782/C00401 (3c83b2d) adds six LOD cases per disc and
C04409 (a0fa59f) adds five event queue cases per disc. C01725
(0533914) adds seven on Mugen 1 and both Eigou discs, with three
C03633 cases on Eigou 1. Thread proof 26b571d adds 25 per disc
(five startup, six status, four queries, six StartThread and four
InitThread). Excluded the repeated blocked heap-lock case per disc.
The original 1,782 derived RTTI cases remain part of Wave 11.

Pending gameplay checks now compare sealed e2C, zL, m1J and m2J
receipts against a frozen inventory and current gaps. Only positive
checked samples qualify. The reports do not edit the gameplay ledger.
The old Mugen 1 capture pair reproduced all 227 original checked
counts and yielded zero additional credit against current master.

Before accepting Wave 9, carry the C06007 successful return PC fix
fc508d7 into the composition and regenerate affected builds and
receipts. All five original JR instructions are at +0x48. The patch
applies cleanly to Waves 9 through 13. The independent proof a1e7e55
checks the two dispatch charges and is queued after C05121 (6bfe98b)
and the corrected timer getters (45ccefc). No credit for these yet.

Replayed C04932 (29016be) with the same binary in stock and native
modes on each disc. All 80 packet records matched each other and the
sealed originals, including register, frame, output and cycle fields.
Count the 16 cases per disc once across fastpass modes.

On runtime 7338761, 25 timer logs matched their passing originals.
Per disc, C06001 (403ef7c) covers eight mode and overflow cases,
C06002 (f9268a3) eight mode and interrupt cases, C06004/C06008
(850c46a) seven allocation and query cases, C06013 (ec5e167) seven
handle cases and C06016 (5243063) five. These 175 comparisons have
different entry points from the 230 Wave 10 checks. No nested calls
or repeated logs count as extra cases. Gameplay coverage is unchanged.

Replayed C02022 (396a439, runtime 762dc74). All 200 comparisons
reproduced the sealed logs. Credit 145 new comparisons. Each disc
adds three point cases, two getters, two extensions, two truncations,
11 additions and nine multiplies. Excluded the negative zero casts
and the truncation midpoint from c2d88f3. Against e39b03c, excluded
addition cases equal exponents, single shift, copy signed zero,
right zero, right infinity and opposite infinities, plus multiply
cases three backedges and infinity times zero. Compare ordered
input bits so signed zeros and NaN payloads remain distinct.

The follow-up geometry checkout 9b48a83 preserves C02338 range
rejection registers and adds tests for all three geometry functions.
Its separate linked build follows b5d1d74. Neither is credited yet.

Rechecked both original manifests for the projection and semaphore
composition (97cfe1e, runtime 762dc74). All 15 rerun logs matched.
Counted four C02356 projection cases and 15 C05084/C05090 semaphore
cases per disc, including cycle equality. The 45 link-order cases
remain uncredited because their logs show timing and volatile register
differences. The 35 C00975 family cases were already recorded.

Replayed six previously uncounted directed suites on runtime
7338761. All 24 disc logs reproduced exactly. C00070 (a40b1a8)
covers seven cases per disc, C03092 (df63308) four on three discs,
and C03180 (34fcc84) four on Eigou 1. C03313 (e4665be) covers
four cases per disc, C04259 (6f129ff) two and C04684 (cbf570c)
five. These 106 comparisons are separate from Wave 9's generated
return leaves and C04666's 40 checks. C05121 checked native and
stock against the same expectations separately and is excluded.
No gameplay rows changed.

The merged gameplay ledger includes 227 new Mugen 1 gameplay
passes and four audited Eigou 1 and Mugen 2 passes. The ledger has
952 of 7,380 verified functions and 119,220 verified bytes. All 53
available full-leaf archived pairs passed isolated replay. The two
long gameplay retries use the full-leaf build, followed by the
Zettai live-only native movie probe and Luna's e2C story route
for 42 Eigou 2 gaps. Check the service results and seals before
crediting any of these. The earlier zH crashed at the mouse-menu
RAM scan at startup. zI isolates concurrent snapshot protection.

Use `python3 -IB tools/progress.py --gaps /tmp/ga2-gaps.tsv` to rank
unverified gameplay pairs. Of 702 outstanding L1 pairs, 105 close a
function with one more pass. Eigou 2 has 42, Mugen 1 has 39, Mugen 2
has 14 and Zettai has 10. The first 42 match the queued e2C inventory.
The separate verify_full_leaf_routes.py checks all 14 repaired targets
using the same route inputs. Use verify mode on completed m2A and e1A.
Fresh m1F and e2A captures are queued after zL.

After a proof-only ledger change, run `python3 -IB tools/progress.py --handoff HANDOFF.md`
to refresh the table without adding a wave. The verified figure requires
a gameplay pass on every disc containing the function.

## Standing instructions (keep this section when rewriting the file)
- **Current priority (user, 2026-12-09):** the full decompilation goal is active. Finish Wave 7 verification
  and publish its updated progress bar. Keep the queued formatter gameplay jobs deferred until the Wave 7
  captures finish. Preserve their builds and receipts.
- **Decomp first (user, 2026-12-04):** finish the decompilation; the PC port will be rewritten from it, so port-side
  features wait.
- **Shared engine (user, 2026-12-08):** Zettai, Mugen and Eigou use the same engine. Work by cross-disc cluster
  and keep one implementation for proven shared behavior. Use disc-specific addresses, layouts and branches where
  the stock programs differ. The static inventory has 5,752 nonempty clusters represented in all three releases,
  including 5,668 on all five discs. Static matches guide deduplication. The five-disc gate verifies behavior.
- **Roles:** one coordinator session (Opus) plans waves, claims slices, audits, gates, merges and makes small reported
  fixes itself. Translators are Sonnet subagents, one slice each. No Astra or other ocx-routed agents.
- **Correctness is decided by the gate, not by review:** five-disc lockstep (L1), isolated replay (L0), corrupt
  controls. No fallbacks, declines or calls back into recompiled code in a native; every decline that exists is
  logged with a reason and counted as debt in `docs/STATUS.md`.
- **No performance work in decomp batches;** game-run time goes to verification.
- **Machine limits:** builds only through `build.sh` (clang + ccache + mold, systemd scope MemoryMax=16G, -j 2..6, one
  build at a time via the build lock); game runs only through `gamerun.sh` (game lock, 6 GB scope), silent and private
  (hidden display, null-sink audio, WAYLAND_DISPLAY unset, scratch memory cards). Never GCC, never an uncapped build,
  never the user's own settings or saves.
- **Build cleanup:** the user timer `ga2-decomp-build-cleanup.timer` runs
  `python3 -I run/coord/prune-build-objects.py --apply` every four hours. It takes the build lock
  without waiting and prunes compiler objects from idle CMake/Ninja trees after 24 hours.
  Run the same helper with `--apply --all-idle` at a pause after stopping the build and gameplay
  jobs. Keep linked binaries for receipt hash checks and replay, and retain source, capture
  manifests, logs and test evidence.
- **Processes:** kill exact PIDs only (no `pkill -f`); no `bash -c` with spliced variables; no sleep loops (wait on a
  PID or a background-task notification).
- **Pipeline scripts** (`gate.sh`, `mkwork.sh`, `build.sh`, `gamerun.sh`, `n5t6run.sh`, ...) are never edited while a
  gate or translator job runs; edits are atomic (temp file + rename) and are followed by `gate.sh seal`.
- **Public repo** (Galaxy-Angel-II-Decompilation): synced by `public/export.sh --push` after each merged wave; it may
  say plainly that the reference is recompiled code; it never names or links private repositories or local paths.
  Commits use the user's Git noreply address. Omit AI author and co-author credit from commits and public snapshots.
- **Push regularly (user, 2026-12-08):** sync the public repo after a merged wave or a completed proof batch with
  a committed handoff update. Export the committed main checkout so source changes follow the gameplay gate.
  After a directed proof passes, append a row to `db/proof_batches.tsv` with the number of newly covered stock
  comparisons. Count each comparison once and leave reruns and regressions out of the tally. The snapshot exporter
  regenerates the README summary, SVG and JSON from this ledger and the merged database. GitHub Actions checks
  all three against fresh output. The README chart filename includes a content hash so GitHub's raw asset cache
  fetches the new SVG after each progress change. The fixed progress/progress.svg path remains available.
  The ledger includes the libc suite as one historical batch. The sealed stream-refill run passed 930
  comparisons per disc on all five discs, including the earlier 869 per disc. Use that total once for
  this series. Its lockstep and isolated replays exercise the same cases and add no comparisons to the ledger.

## Progress
<!-- progress:begin -->
| Measure | Value |
|---|---|
| Native functions | 7380 of 7380 (100.00%) |
| Native code bytes | 100.00% |
| Verified on every applicable disc (L1) | 5032 functions, 68.30% of bytes |
| Last merged wave | w156 (save initialization, event registers and leader targeting), 2026-12-28 |
<!-- progress:end -->

## Active verification (2026-12-10)

- Priority is verification and merge of existing translations. Wave
  7's 29-function subset is accepted at `986fb0c` and published at
  `0def4b9`. All 130 applicable pairs passed L1 gameplay and L0
  replay. The linked unit suite passed 6,186,127 checks, and the
  regenerated public reports match the published snapshot.
- The isolated subset run passed 138 pairs across the five discs.
  Eight passing pairs were outside the merge: C01501 needs its
  return-state correction verified on the accepted build, while
  C01560 needs the same memset dependency as the tested build.
  The 29 accepted source bodies and all 130 generated registrations
  match the capture pin. The sealed evidence is in
  `w7-covered-receipts-v1`, with the linked unit receipt in the
  subset worktree. The publish checker now writes audit messages
  to stderr so the acceptance receipt contains only TSV rows.
- The primary replay completed all 185 sampled pairs across the
  five discs. Mugen 1 m1G added C01450 coverage. Mugen 2 m2D
  reached 7,800 and sealed its snapshots, but did not reach C03657.
  The full-wave audit therefore still had 203/230 L1 pairs.
  Zettai zF repeated the prebattle movie slowdown near frame
  14,850 at roughly 0.2 vsync/s. Scripted Return means Start,
  distinct from the host binding. The observed guest input stopped
  before the scheduled Start presses reached the game. The exact
  game PID was stopped to free the lock and its audio cleanup passed.
  The partial log, trace, observed pad and record are sealed in
  `w7-recovery-composed-zF-partial.sha256`. It adds no L1 coverage.
  The runtime disables the FFmpeg movie player in headless mode.
  Exploratory route zH uses the existing native movie player in
  a private Xvfb window with the same archived pad, scratch card
  and binaries. It passed preflight and waits under
  `ga2-decomp-w7-zettai-native-movie` for the current capture queue.
  Results remain separate until the route reaches gameplay and its
  exact receipts can be audited.
  The old full-wave finalizer's master baseline is
  superseded by the subset merge. Candidate `0c881dd` stages the
  21 unmerged clusters and 100 applicable pairs on the merged master.
  Its source, headers, test bodies and charge table match the
  composed capture pin. All 5,772 generated registry records match
  across the five discs, with the names kept append-only in master
  order. The candidate retains the recorded behavior gaps until
  their fixes and evidence are integrated.
- The sealed residual audit found 73/100 L1 and 59/100 L0 pairs.
  The other 14 sampled pairs have 20 hash-verified inputs available
  from Mugen 1 and 2. `ga2-decomp-w7-remaining-replay` waits for zF,
  refreshes the coverage against its sealed receipt if complete,
  then runs the residual samples with the existing corrupt controls.
  All 14 residual replays passed after zF stopped, giving 73/100
  both live and isolated passes on the earlier pin. The reconciled
  table `w7-remaining-coverage-after-replay.tsv` verified. The fresh
  build also passed isolated replay on all 27 previously sampled
  repairs, with separate sealed receipts. Unobserved gameplay pairs
  remain open.
- Eigou 1 e1C extends the verified blank-card boot with Circle
  inputs through 15,000 vsyncs to look for C01604's script route.
  The Eigou 1 title update lacks Mugen 1's direct scene-12 request.
  Its disc-change caller therefore needs separate route evidence.
  e1C passed input and prior-route preflight and waits under
  `ga2-decomp-w7-e1c`. The corrected Zettai map capture has started.
  `ga2-decomp-w7-repaired-captures` waits for these pending runs,
  then checks the other five archived routes on the corrected build.
- The seven-function linked stock run at `b5fc642` failed only the
  30 C02905 and C02906 cases. The logs identify only v0 and show
  matching stores, branch PCs and timing. Follow-up `00f901d`
  writes the original zero low lane without discarding the upper
  lane. All 105 linked comparisons now pass on the five discs.
  The receipt seal verifies the logs and binaries. The ledger counts
  the 60 object-word, flag and float cases once and excludes the 45
  previously counted setter regressions. Candidate `a4e71ae`
  integrates those seven repaired functions into the 21-function
  residual tree. Its source, headers, tests, CMake and charge table
  match the stock-proven pin, with master names ordering preserved.
  The corrected build linked all five gameplay binaries at runtime
  `7602a17` and passed 6,186,781 linked unit checks. Receipt
  `build-receipt.GF1lTG` verifies the binaries and tests. All five
  binaries resolve the same local runtime, whose hash is recorded in
  `runtime-link.sha256`. The corrected replay still waits behind the
  active Zettai capture and the prior-pin residual replay. The existing Zettai capture and residual replay
  continue to use the earlier pin and keep their original evidence.
  `ga2-decomp-w7-repaired-replay` waits for the corrected build and
  that residual replay, then checks hash-verified gameplay snapshots
  for the seven repairs against the new executable hashes.
  Corrected replay receipts will be separate under
  `w7-repaired-receipts-v1`; they do not replace the live captures
  or certify any still-unobserved pair. The private
  `w7-repaired-route-preflight.tsv` identifies six archived routes
  covering every sampled repair. The preflight staged 28
  hash-verified snapshots for 27 of the 35 applicable pairs.
  All six routes passed pad and scratch-card preflight.
  `ga2-decomp-w7-repaired-zc` waits for the corrected replay's
  seal, then reruns the Zettai map on the exact repaired build
  and records fresh L1 and replay inputs for C01501.
- `ga2-decomp-w7-remaining-reconcile` waits for the residual replay
  and checks the new disc seals, binary hashes and corrupt control
  counts against the current sealed gameplay audit. On success it
  writes a new hashed 100-pair coverage table without modifying
  the earlier measurement.
- Reverified all seals for the save reset, defaults and sizing stock
  suites. The ledger adds 145 distinct comparisons: 15 each for
  C01562, C01603 and C01579, 85 for C03984 and 15 for C03994.
  C01604 and repeated checks in the composed defaults suite were
  already covered and are excluded from the new total. Gameplay
  acceptance remains open for these candidates.
- C01560 has passing gameplay and snapshot receipts on all
  three physical discs. The composed memset change is guarded
  by the memset entry PC. C01560 calls it directly, and the
  fallback stores are unchanged. The three original snapshots
  verified in preflight. The corrected-build C01560 replay
  finished on Eigou 1, Eigou 2 and Mugen 1 with one passing
  visible snapshot on each. The aggregate and all three disc
  manifests under `w7-posteffect-receipts-v1` verified. This
  covers the repaired seven-function build. The timed C01560
  on the full leaf candidate has a separate replay queued.
  The sealed stock proof at `327b3fc` also verifies the timed
  initializer on its three discs and its save-state wrapper on
  all five. Rechecked all eight proof seals. The ledger adds nine
  C01560 and fifteen C01545 comparisons. Candidate `d1a962a`
  carries forward the exact timed C01560 body and charge rows
  over the repaired Wave 7 tree. Its memset implementation is
  byte-identical to the one used by that stock proof. The
  current linked build and queued replay still use `a4e71ae`.
- The terminated Zettai zD archive contains one C01573 snapshot.
  Its header matches the original entry and the capture's
  executable hash verifies. The snapshot is hash-recorded as an
  input for potential replay. Since the archive has no completed
  gameplay receipt, it adds no L1 coverage.
- The linked C01747/C01751 suite at `eb60ed7` passed all 135
  comparisons across five discs. The expanded C01573 suite at
  `65f8a40` passed all 150. The first builds failed because the
  transferred C01560 definition lacked its three-disc compile guard.
  The retries restored the guard without changing the timed body.
  All ten proof logs and executables verified. The ledger adds 30
  initializer-loop cases and 15 flag-array cases, excluding regressions.
  The live gameplay runs remain on their existing pins.
- Follow-up `89315fc` addresses the timing and register failures
  recorded for C01743 and C01825. All ten original instruction
  sequences confirm the descending cursors, loop branches and
  final stores. The candidate adds the original scheduler checkpoints
  and preserves the guest register lanes. The linked proof passed
  all 180 checks with verified logs and binaries. Follow-up `6d01dc6`
  corrects C02280's a0, f0, f1 and return-branch state. The five
  original bodies match instruction for instruction. The expanded
  proof passed all 195 comparisons for the original 13-function
  failing suite. Its five logs and executables verified. The ledger
  adds 30 backward-loop and 15 converted-store cases, excluding the
  reruns. The full leaf candidate linked all five gameplay
  executables at `6d01dc6` with runtime `7602a17` and passed all
  6,186,726 unit checks. The binaries and test log verified
  against `build-receipt.luMb1h/linked.sha256`.
  `ga2-decomp-w7-full-leaf-replay` waits for that build and verifies
  the sealed executables before replaying the archived gameplay
  inputs. Sealed L1 and L0 inputs are available for 53 of 68
  applicable pairs across the 13 leaves and timed C01560. The
  runner hash manifest is `w7-full-leaf-replay-runner.sha256` and
  replay receipts will land in `w7-full-leaf-receipts-v1`.
  The sealed input audit identifies 12 missing Zettai pairs and
  three other gaps: Eigou 2 C01573, Mugen 1 C02905, and Mugen 2
  C03657. Zettai still drives most of the missing coverage.
- The repaired Zettai zC capture completed at 6,500 vsyncs and
  C01501 passed gameplay lockstep on the corrected build. The
  capture and snapshot seals verified, along with corrected-build
  C01501 replay passes on all five discs. Fresh gameplay checks on
  the other four discs are covered by the queued capture routes.
- Revalidated four original Wave 7 gameplay routes against their
  binaries and matched target source files and generated registry
  rows to master. This closed 37 final-disc L1 gaps in accepted
  functions, adding 7,044 verified code bytes. Canonical `35d5f87`
  was published as `a45faa9`. The other 37 archive leads use the
  composed build with a different memset implementation and still
  need a dependency audit or a fresh capture before promotion.
  A second audit of the four original routes accepted 323 further
  matching implementation and registry pairs. Ten functions gained
  their final missing disc, adding 860 verified bytes. Canonical
  `b7a8103` was published as `8b11638` (10.01% functions and 4.53%
  code bytes verified). The private selection and seal are
  `merged-archive-additional-60b2f56.tsv` and its SHA-256 manifest.
  `ga2-decomp-merged-mugen1-archive` queues the Mugen 1 executable
  from `w7-covered` at `9d5ce1d` and runtime `7602a17`, then runs
  the original 9,000-frame tutorial route with lockstep enabled.
  The lane's source and generator match master. On success its
  sealed receipt will be under `gate-w7-covered/m1F.sha256`.
  The Mugen 1 executable linked successfully and its input
  manifest verifies the executable and tutorial pad. The capture
  is waiting on the shared game lock during the Eigou 1 story run.
  After a receipt seals, `audit_merged_mugen1_capture.py` compares
  the tested checkout and registry inputs to master and emits only
  previously unrecorded positive lockstep comparisons.
  `ga2-decomp-merged-mugen1-movie-skip` checks that seal before
  running the same binary through route m1E. Of the 229 remaining
  archive pairs on merged functions, the two Mugen 1 routes contain
  226, including all 37 archive candidates still one disc short.
  The others are Eigou 1 C04457 and C04492 on e1B, and Mugen 2
  C01448 on m2C. Check incoming gameplay receipts for those three
  before scheduling dedicated reruns.
- Wave 8 candidate `267e272` retains the 49 staged translations on
  the repaired Wave 7 baseline. Runtime `605abe5` passed all
  6,189,139 native checks, 762 runtime tests and the host sound suite.
  The linked hashes verified. The private revised gameplay and replay
  runners passed preflight for all 211 applicable pairs and the six
  archived routes. Gameplay still waits for the accepted Wave 7
  baseline.
- The composed Wave 7 pin passed preflight for all 230 pairs. Ten
  completed gameplay receipts establish 202 passing pairs. The remaining
  gaps are 16 on Zettai, five on Mugen 1, three on Mugen 2, and two on
  each Eigou disc. The interrupted m2B run has no completed receipt.
  The original Mugen 2 and Eigou 2 primary replay attempts have no
  RESULT line. A fresh primary replay preflight verified 185 staged
  inputs across the five discs. The
  `ga2-decomp-w7-resume-primary-replay` service reuses the verified
  Zettai and Mugen 1 receipts and queues Mugen 2 and both Eigou discs
  under the shared game lock. Interrupted replay logs were archived.
  These primary receipts cover a subset of the acceptance sweep.
- The pinned Zettai dialogue capture zG reached 5,200 vsyncs and
  sealed 1,247 snapshots. The recorded pad confirms Down taps,
  but C03657 remained unobserved. The seal verified, and a fresh
  coverage audit still reports 202/230. Repeating that dialogue
  sequence has no demonstrated benefit.
- The remaining m2D, m1G and zF captures are queued through the shared
  game lock under `ga2-decomp-w7-resume-*`. The
  `ga2-decomp-w7-resume-finalize` service waits for them, then checks
  the sealed gameplay receipts and isolated replay with corrupt controls
  before merging and exporting. Any remaining coverage gaps stop it
  before merge. Read its journal for the per-disc gaps.
- Prepared follow-up branch `decomp-w7-setter-return-state` at
  `8e13a95` from the composed Wave 7 pin. Archive replay showed that
  C01501, C01697 and C06491 matched stores but lost the return branch
  PC on every disc and added 16 surplus cycles on Zettai and Mugen 1.
  All 15 original ELF bodies are straight-line stores and JR RA,
  with the delay-slot store preserved. The candidate records JR's
  branch PC and uses the zero charge for bodies without calls or
  backedges. Generated glue and syntax passed on all five discs.
  The opt-in proof at `efb2dc6` binds the generated original and
  production thunk for each of the three setters. It compares memory,
  full guest state and scheduler cycles in three cases per setter on
  each disc (45 total). The separate worktree uses runtime `7602a17`.
  All 45 linked comparisons passed. The manifest verified the five
  logs and executables, and this batch is counted once in the proof
  ledger. The running captures still use the original pin.
- Follow-up `5e0fbb4` preserves C02905 and C02906's sign-extended
  object pointer and a0 values, final JR branch PC and zero body
  cycle charge. The ten original ELF bodies confirm the same
  instruction forms across the five discs. All five syntax checks and
  fixture bindings passed. `ga2-decomp-w7-object-word-stock` is
  building the expanded proof with 30 new comparisons and 45 setter
  regressions. The linked run matched memory, branch state and cycles,
  but all 30 new cases failed the v0 register comparison. The typed
  return clears the original upper lane. Its 45 setter regressions
  passed again and add no ledger checks.
- Follow-up `b5fc642` adds C03657's branch-dependent v1/return
  state and C02717's floating-point and integer scratch state. The
  instructions match on all five discs. C03657 leaves its sign-extended
  result directly in v0 so the thunk preserves the original high lane.
  All ten production and unit-source syntax checks and five binder
  runs passed. The `ga2-decomp-w7-flag-float-stock` service is building
  the seven-function suite. It covers 30 new linked comparisons and
  75 regressions. The existing gameplay runs use `65b3853`.
- Reverified the sealed directed proofs for the Wave 7 keyed update
  (28 comparisons on four discs) and for the two-block clear, selector
  flags and memset (85 on five discs). The shared hash-table proof
  also verified (35 on five discs). Each batch is recorded once in the
  public proof ledger. These comparisons are separate from gameplay
  sampling and isolated replay.
- C05556 passed all 25 directed stock comparisons on source `adf2241`
  and runtime `85f1de0`. Its unit suite passed 6,222,590 checks.
  The unit and stock hash manifests both verified. The directed
  comparisons are recorded once in the proof ledger. Gameplay
  acceptance remains part of the combined Wave 14 batch.

## State (2026-12-08)
- The decomp goal resumed on December 8. Wave 6 is the latest accepted
  wave at source merge `963164f` and receipt commit `2a0be75`. All five
  endpoints and binary hashes passed. The 50 handlers have 250 L1 rows
  with zero mismatches. Eigou 1 reached 26,000 vsyncs and checked 968
  clusters, including all 50 of the new handlers. Independent Wave 6
  L0 passed all 250 function/disc pairs, with 57 held-out and 193
  visible-only passes. Wave 7 capture is running and Waves 8–9
  wait in dependency order. Wave 7 Zettai reached 5,200 vsyncs with
  zero mismatches. Its primary scenario covers 23 of the 40
  candidates present on the disc. A supplementary sealed Zettai
  map run is queued after primary capture to measure the 17 gaps.
  Mugen 1 also reached 5,200 with zero mismatches, but its main
  scenario covers 30 of 50 candidates. A separate 8,000-vsync
  Mugen 1 Circle-input run is queued after the Zettai map run.
  The composed Mugen 2 recovery on `65b3853` and runtime
  `7602a17` reached 16,500 vsyncs with zero mismatches.
  The receipt passed the binary identity check and verifies
  39 of 43 Wave 7 pairs, including the previously failing
  title initializer C07284. C01450, C01604, C03657 and C03738
  still lack samples on Mugen 2. All 2,282 snapshot hashes
  verified, including 594 held out. The composed Mugen 2
  battle supplement is queued behind the remaining primary
  and Zettai runs. The primary trace enters battle at vsync
  12,972. The supplemental pad keeps the primary inputs and
  adds Down taps from 220.5 to 328.5 seconds to exercise
  C03657. The 20,400-vsync run records the inputs received
  by the game and audits all four missing candidates.
  Preflight verified the candidate pins, primary executable
  and receipt, and both input scripts. If the new route
  adds coverage, include its sealed receipt and snapshots
  in the strict coverage audit and isolated replay.
  The composed Mugen 1
  primary route reached 5,200 vsyncs with zero mismatches.
  Its receipt passed the binary identity check and covered
  30 of 50 Wave 7 candidates. All 1,298 snapshot hashes
  verified, including 297 held out. The first supplemental
  route slowed below 0.2 vsyncs per second in the opening
  movie around vsync 6,811. It was stopped and its partial
  artifacts retained. The replacement route preserves the
  Circle inputs and presses Start during the opening movie
  through the game's own pad input path. The original build
  and primary receipt passed replacement-route preflight.
  Proof branch `1cbcb37` leaves the Wave 7 source and production
  thunks intact and binds 13 of the unsampled Zettai routines on
  all five discs. All 65 entry bindings and five-disc fixture syntax
  checks passed. The 195 comparisons check guest context, memory
  and cycles. They are queued under `ga2-decomp-w7-leaf-stock`.
  C05822 candidate `ae612d5` uses an in-table halt, the production
  24-cycle thunk, and the corrected CreateSema LUI and delay slot.
  On all five discs its first case returns -1 and preserves the
  existing thread and semaphore IDs as expected. Diagnostic `94b08d0`
  reports 16 stock versus 40 native cycles on that path and 24 versus
  40 on injected CreateSema failure. Thread exhaustion matches at
  40 cycles. The success fixture still needs a valid CreateThread
  setup for preemption. Retry `4a00c45` makes the three early paths exact
  on all discs. The test supplies valid worker priority at the
  CreateThread boundary on both sides because the raw value is zero
  and the current runtime returns -403. Both sides preempted before
  StartThread returned, with matching guest state, handles and call
  trace. Fix `26b571d` restores the outer dispatcher pass after the
  nested StartThread return. All 20 comparisons passed at `762dc74`,
  including the injected-priority success path at 128 cycles.
- Wave 7's composed finalizer waits for the outstanding captures, including the Mugen 1
  replacement route. It audits all 230 candidate pairs and checks isolated replay and corrupt controls
  before merging. Preflight checked source and unit pins. A disposable merge confirmed that accepting
  all 50 functions would update the bar to 1,232 of 7,380 (16.69%). The canonical branch remains at
  1,182 until the real receipts pass. The live supervisor is `ga2-decomp-w7-composed-finalize-with-tutorial`.
- All five composed Wave 7 primary routes reached their endpoints with zero mismatches.
  Verified coverage totals 185 of 230 pairs: Zettai 23/40, Mugen 1 30/50, Mugen 2 39/43,
  Eigou 1 45/47, and Eigou 2 48/50. The new Zettai and Eigou receipts and snapshot hashes
  verified. Mugen 1's replacement run passed the opening movie and reached
  21,600 vsyncs with zero mismatches. It added C01573 and brought Mugen 1 to
  31/50. The receipt and all 1,647 snapshot hashes verified, including
  380 held out. The composed Zettai map route reached 6,500 vsyncs with
  zero mismatches and added C01501. Zettai now covers 24/40 pairs and
  Wave 7 covers 187/230. The receipt and all 1,229 map snapshots
  verified, including 299 held out. The composed Zettai prebattle run
  `zD` reached the same movie path as the archived run and slowed to
  about 0.2 vsyncs per second around frame 14,850. The archived capture
  spent roughly 4,900 guest frames in the two slow movie sections.
  The coordinator stopped the exact `zD` harness, verified its audio
  cleanup, and sealed the partial log, trace and run record. It adds
  no gameplay coverage. Replacement `zF` passed pin and input preflight
  and waits for the game lock. It keeps the archived prebattle route and
  Down taps, and adds Start presses in the predicted movie window.
  It must reach 25,200 vsyncs and produce a passing receipt and sealed
  fixture manifest before the finalizer can use it. The preflight for
  `ga2-decomp-w7-composed-finalize-with-zettai-replacement` passed.
  It registers `zF` for seal checks and isolated replay, waits for the
  known capture supervisors and the previous finalizer, and publishes
  only after the existing 230-pair gameplay and replay checks pass.
  C03657 is reached through the story message window on both Zettai
  and Mugen 2. The original ELF call sites connect
  `AdvMode::CMsgWin::vfn_2` to the action-14 Down checks in states 2
  and 3. The old Zettai taps landed after the transition to battle.
  New captures `zG` and `m2D` retain the original opening inputs and
  add Down during the earlier story window. Their exact-build
  preflights passed at 5,200 and 7,800 target vsyncs respectively.
  They are queued behind the existing captures and primary replay.
  The private `w7-dialogue-down.inputs.sha256` binds the input
  sequences, primary traces and original call-site evidence.
  The `ga2-decomp-w7-verify-with-dialogue-routes` supervisor waits for
  the existing finalizer and the `zG`, `m2D` and `m1G` capture
  supervisors. It registers only sealed routes, then applies the same
  230-pair gameplay and isolated replay gates. This job verifies without
  publishing. Its runner and inputs are pinned by the private
  `w7-dialogue-finalizer.sha256`.
  A separate Mugen 1 capture uses a
  guest-clocked version of the archived title-to-tutorial button sequence to
  seek battle coverage. That route passed pin and input preflight as `m1F`.
  The live route reached battle at vsync 3,578. Before the endpoint,
  14 previously unobserved candidate names appeared in its provisional
  snapshots, including C02906 and C06491. These are observations for
  route planning. The completed receipt and manifest still decide coverage.
  The captured C02906 entry points back to C00497's indirect call at
  0x11ae0c. Its recorded table base and slot identify opcode 0x6f, and the
  adjacent stock slot gives opcode 0x6e for C02905. The first stock battle
  opener in the archive with 0x6e is stage 020100, started by
  `b020_0006_0z.asb`. Chapter 1's `b010_0004_0z.asb` uses builtin 0x44,
  which can reach C04057 through C03804 and C03930. Chapter 4's
  `b040_0012_0z.asb` has builtin 0x24, which can reach C03738 through
  C07225. These are supplemental route targets, with no passing
  comparisons added. The private `w7-mugen1-route-evidence.tsv` and seal
  record the bytecode offsets and hashes.
  Mugen 1's stock title menu maps its last cursor slot to action 5 in
  both menu layouts. That action requests scene 12 at 0x13c1e0. The
  disc-change scene initializes state 0, whose update calls C01449
  at 0x15a5c0. C01449 calls C01450 at 0x15b3c0. The scratch-card
  route `m1G` uses Right and Circle at guest seconds 44 and 48. It
  passed preflight and is queued under
  `ga2-decomp-w7-composed-mugen1-disc-change` behind the existing
  capture and replay jobs. The route requires a passing C01450 receipt
  and sealed fixtures at 3,600 vsyncs. The title selection awaits runtime
  confirmation on the exact build. The older `re-m1c` capture confirms
  that Right highlights the separate disc-transfer option from New Game.
  Its key script and before/after screenshots are hash-pinned in
  `w7-m1g-title-navigation.sha256`.
  C01728 supplies the randomized interval for battle chatter. In Mugen 1,
  CUnit::vfn_2 calls C02139, whose chatter path checks that this is the
  map manager's focused unit, that the battle mode allows chatter, and
  that any enabled HP and EP thresholds pass. The two calls at 0x188980
  and 0x1889ac initialize or renew the interval stored at unit offset
  0x2b0. The config loader names the base and random span
  `CHATTING_INTERVAL_TIME` and `CHATTING_RANDOM_TIME`. Eigou 2's
  sealed `e2A` fixture entered the matching initial-interval branch
  with 0.5 HP and EP thresholds and 7.0 for both the base and span.
  The next Mugen 1 route can target a focused healthy unit in a
  story battle that permits chatter. The private
  `w7-c01728-chatter-route.tsv` records the stock offsets and fixture hash.
  The headless job `ga2-decomp-w7-mugen1-story-probe` is queued behind
  existing gameplay and replay supervisors. Its preflight authenticated
  the completed `m1E` capture. It keeps that route's title and movie inputs
  through guest second 126 and tries denser Circle taps through 30,000
  vsyncs with the stock functions enabled. It records first scene transitions
  and exact call counts for C01728, C02905, C03738 and C04057. This run
  selects routes for the full lockstep capture and adds no accepted pairs.
  The primary isolated replay is queued under `ga2-decomp-w7-composed-primary-l0`.
  Staging validated all 185 sealed primary snapshots across the five discs.
  Replay will exercise two seeded corrupt controls per snapshot.
  The blank-card Mugen 2 handoff route reached 5,200 vsyncs with zero mismatches.
  It added C01450 with 119 matching calls, bringing Mugen 2 to 40/43 and Wave 7
  to 188/230 gameplay pairs. The receipt and all 648 snapshot hashes verified,
  including 166 held out. Zettai's 23 primary samples passed isolated replay
  with two corrupt controls per sample, including five held out.
  Every passing primary pair has a hash-verified snapshot for replay.
  On Eigou 1, archived runtime traces connect the ASN VM's indirect
  calls to the dispatcher whose case 39 reaches C01604. Six original
  opening scripts contain builtin 0x27 (`game_init`), the case to exercise.
  A blank-card New Game run using the archived pad passed preflight and
  is queued as `e1B`. It checks both missing Eigou 1 pairs and seals
  any new gameplay snapshots on the composed build.
  The original Eigou 2 script bytes confirm builtin 0x35 in chapter 8's
  `b080_0001_0z.asb` as a route to C01573 and builtin 0x24 in chapter 9's
  `b090_0008_5z.asb` as a route to C03738. The corresponding entry scripts
  are `b080_0000_0x.asb` and `b090_0008_0z.asb`. The sealed `e2A`
  opening capture reached 21,500 vsyncs and observed neither pair.
  An audit of 1,068 project save-slot copies found only four distinct
  contents: three occupied chapter 1 slots and one empty slot.
  The local `w7-eigou2-route-evidence.tsv` and its seal record the slot
  hashes, bytecode offsets and capture marker. The disc's original
  `b_op_0004_0x.asb` also calls builtin 0x35 twice, so continuing past
  the opening battle offers an earlier route to test for C01573.
  The archive-wide scan parsed 451 Mugen 1 scripts and 45 Eigou 2 scripts.
  Outside `test.asb`, Eigou 2 has both flash (0x24) calls in
  `b090_0008_5z.asb`. Mugen 1 has a distinct copy reached by the same
  named direct jump, plus earlier flash calls beginning in chapter 4.
  The Eigou 2 prologue uses battle forms (3, 4) through (3, 8), and
  all five corresponding packs are on that disc. `b_op_0004_0x.asb`
  calls 0x35 twice and then calls game-end. The transition from battle
  into that epilogue still needs runtime confirmation. The private
  `w7-shared-flash-and-prologue-evidence.tsv` seals the relevant
  bytecode, direct script jumps and stage opener hashes.
  The `e2A` trace reaches scene 11 at vsync 19,180 and scene 3 at
  19,374, then stops in scene 3 at 21,500. The timing matches the
  archived first battle route. Its log
  confirms the harness already performed the cold-boot disc exchange
  with Mugen disc 1. Broccoli identifies the extra scenario as the
  Natsume route in Mugen, so the chapter 9 script belongs to that
  route on Eigou disc 2. C03738 still needs an original gameplay run
  into that sequence. The current Wave 7 staging audit verified all
  snapshots listed by the eight completed route manifests and staged
  197 distinct candidate snapshots across 188 pairs. See the private
  `w7-composed-replay-input-audit.txt` and its hash. The Mugen primary
  manifests and binary hashes were checked directly because those two
  primary runs did not write separate route seals.
  The stock Eigou 2 exploration job `ga2-decomp-w7-eigou2-postbattle-probe`
  waits on the existing Wave 7 capture and primary replay supervisors.
  Its private driver passed pin and receipt preflight and a simulated
  trace transition. It uses the graphical harness and a blank scratch
  card, advances the opening by guest vsync, and stops automatic input at
  the first tactical map. The job then accepts commands through
  `w7-eigou2-postbattle-probe.control/keys.txt` and records pad input.
  Use the task-owned display to finish the battle and test the earlier
  script path. A later deterministic lockstep capture must establish
  coverage before these cases can be counted.
- The generated formatter registration build linked Zettai and compiled the registry tables
  for all five discs. The binary and generated source hashes verified after cleanup reclaimed
  778,485,760 allocated bytes in compiler objects. The gameplay pilot remains deferred.
- Wave 5 at `849502b` adds 50 game handlers from t23 and
  t24. All five binary hashes and scenario endpoints passed. Each disc
  covered all 50 handlers, for 250 L1 passing rows with zero mismatches.
  Eigou 1 reached 26,000 vsyncs and checked 918 clusters, including all of
  Wave 5. The merge is `4fda214` and the receipt update is `c6c90be`.
  Independent L0 replay passed all 250 function/disc pairs, with 71
  held-out and 179 visible-only passes and zero failures.
- Wave 6 `1313774` and Wave 7 `3a93470` passed their unit suites.
  The previous partial Wave 6 Mugen 2 snapshots remain outside the
  accepted replay manifest. Wave 7's finalizer requires passing
  coverage for every candidate on each disc where it exists.
  The Wave 6–8 finalizers and replays wait on their matching supervisors.
  Wave 7 follows Wave 6 acceptance. Wave 8 candidate `6817cb1` composes the
  corrected Wave 7 source with the 49 staged Wave 8 functions. Each side's
  changed files matched its pinned source, and thunkgen validated all 1,281
  names. The combined five-disc suite passed 6,189,149 decomp checks,
  762 runtime tests and the host sound suite on runtime `605abe5`.
  The pinned receipt and executables verified after cleanup reclaimed
  429,645,824 allocated bytes. The corrected Wave 8 capture runner passed
  preflight for six routes, including the 21,600-vsync Zettai prebattle
  route, and refused to start before Wave 7 acceptance. The route inputs
  seal hashes the pad scripts and the stock scratch-card templates.
  The gate combines the two Zettai receipts and requires all 211 pairs
  across the five discs before isolated replay.
  The separate private replay runner passed preflight against all 211 pairs.
  It checks the hashes and exact file lists for the build and every route,
  verifies the fixture manifests, and uses the shared isolated replay
  checks with two corrupt controls per snapshot. Synthetic evidence
  passed staging with distinct Zettai pairs from both routes. The audit
  rejected an unobserved pair and an altered supplemental fixture. Wave 8
  gameplay and the resulting replay are still pending. The runner's hash is recorded in
  `replay-w8-recovery-composed.sha256` beside the existing capture seal.
  Wave 9 candidate `a3ed5ec` composes the pinned frontier with this corrected
  Wave 8 baseline. The existing frontier audit passed against the composed
  sources. It confirmed the 402 additions and eight timing or ABI changes,
  matched all 410 claims, and found no change to verification data or
  inherited call-outs. The composed Wave 9 suite passed all 6,224,967 decomp
  checks, including 1,081 generated-versus-native leaf comparisons across the
  five discs, plus 767 runtime tests and the host sound suite. The linked
  executables and log hashes verified after cleanup reclaimed 481,460,224
  bytes. Count the directed leaf comparisons as one batch across the earlier
  leaf candidate and the composed revision. Wave 9 gameplay remains behind
  Wave 8 acceptance.
  Wave 10 through Wave 13 are composed on the corrected stack at `8d1f548`,
  `d595aaf`, `d03e977`, and `53a807e`. Each composition preserves the
  corresponding historical source changes and the inherited corrections.
  Thunkgen passed at each step. The four batches add 15, 94, 13, and 5
  native functions respectively. The composed Wave 10 suite passed all
  6,226,422 decomp checks, 770 runtime tests and the host sound suite at
  `85f1de0`. Its timer proof checks 45 stock/native pairs per disc, and
  its blocked heap-lock proof adds one per disc. All 230 passed. Logs
  and binaries verified after reclaiming 515,760,128 allocated bytes.
  Composed Wave 11 passed 6,226,792 unit checks, 770 runtime tests and the
  host sound suite. Its five-disc stock proofs contribute 1,782 RTTI,
  10 CRT startup, 25 syscall table and 30 direct sbrk comparisons.
  Count those 1,847 once across the earlier candidates and the composition.
  The five blocked heap-lock reruns are already in the Wave 10 batch.
  The linked executables and receipt hashes passed again after cleanup
  reclaimed 558,034,944 allocated bytes. Composed Wave 12 passed all
  6,226,792 unit checks, 770 runtime tests and the host sound suite.
  The special-event wrappers passed 26 stock comparisons per disc.
  Count those 130 once across the earlier candidates and the composition.
  The RTTI reruns are in the Wave 11 batch. Wave 12 executable and
  receipt hashes verified after cleanup reclaimed 506,429,440 allocated
  bytes. Composed Wave 13 passed all 6,226,792 unit checks, 770 runtime
  tests and the host sound suite. It adds 110 camera RTTI comparisons
  and 55 RPC packet allocator comparisons. The other 1,782 RTTI cases
  are already in the Wave 11 batch. The five-disc receipts and linked
  executables verified after cleanup reclaimed 505,565,184 allocated
  bytes. The serial Wave 11–13 unit job exited successfully.
  Use the sealed corrected wave claims for gameplay and replay. The
  original Wave 11 list covers only six functions. Its composed revision
  introduces 94 and needs 457 function-and-disc pairs. The next wave
  introduces 13 and needs 65 pairs. Its historical list also contains
  88 functions already introduced by composed Wave 11. The new manifests
  assign those functions to Wave 11 and retain the reviewed Wave 9 ABI
  changes and the Wave 13 C06188 revision.
  The private `staged-wave-stock-route-projection.tsv` maps all 2,304
  physical pairs in Waves 8–13 to the retained stock profiles. These
  historical entry counts guide route selection. Wave 8's Zettai opening
  profile enters 4 of 40 candidates. Adding the prebattle profile brings
  that to 30 of 40, so carry the prebattle route into Wave 8 after Wave 7
  acceptance. The Mugen and Eigou 2 archive profiles use shorter boot
  routes. Their counts cannot predict coverage for the planned longer
  captures.
  The post-Wave 13 frontier audit compared stock route profiles on each
  applicable disc and excluded existing staged work. Of the resulting ten
  candidates with full profile coverage, all still need a staged callee.
  The three common to all discs are C04666, C01376, and C05556. The private
  dossiers distinguish dependencies on accepted source from the staged
  implementations. C04666 has at least 48 observed calls on every disc
  and depends on Wave 9's C04665. Its 52 original words agree across
  all five discs after resolving the manager address and three JAL
  relocations. The private dossier records the current-range, alternate-range,
  and exhaustion paths and the required register, frame, and cycle checks.
  Candidate `51f6c19` implements C04666 on a separate branch based on
  composed Wave 13. It preserves the two release call sites, signed
  starts, unsigned requested length, frame saves and the final field
  writes. Synthetic tests cover exact capacity, wrapping, a negative
  lower bound and exhaustion. Thunkgen passed with 1,811 names. The
  aggregate five-disc unit job passed 6,222,905 checks and its receipt
  hashes verified. The private
  `c04666-stock-registry.tsv` pins 50 stock entries and continuations
  across the five discs and checks each original call target. The
  first stock run stalled at Zettai's generated continuation 0x22c448.
  Its partial log was sealed. The corrected harness registers every
  generated entry within the audited bodies, including 0x22c448.
  It regenerated 23 entries on each of four discs and 30 on Eigou 2.
  The rerun passed all 40 generated-stock comparisons on the pinned
  runtime. The receipt hashes verified. Its eight cases per disc compare
  caller state, guest RAM and EE cycles and include three forced checkpoint
  placements. The gameplay gate is still pending.
  The private `c04666-gameplay-routes.tsv` pins the five previously
  profiled stock runs, including Mugen 2's original 16,000-vsync
  endpoint. Those routes recorded 48, 1,061, 22,737, 95,209 and 13,544
  C04666 calls in Zettai, Mugen 1, Mugen 2, Eigou 1 and Eigou 2.
  The runner `run_c04666_gameplay.py` passed preflight against the
  candidate, runtime, unit and stock receipts, pads and scratch-card
  sources. The live run requires accepted Wave 13 source. It checks
  gameplay coverage and replays the sealed snapshots with two corrupt
  controls per original on each disc.
  C01376 candidate `9e4c3d4` is on `decomp-c01376-conditional-word`,
  based on composed Wave 13. The five stock bodies match after masking
  the four word displacements and the getter JAL. Zettai and Mugen 2 use
  C01540. Mugen 1 and both Eigou discs use C01539. The private
  `c01376-cross-disc-stock.tsv` seals the exact offsets and targets.
  The translation retains the 16-byte guest frame and the signed 64-bit
  mode rules, including the getter checkpoint for mode 0. The source and
  eight synthetic cases compile for all five variants. The first unit
  run stopped at a checkpoint requested by the unit fixture. The fix
  removes the fixture's scheduler stop and checks the getter call's
  cycle charge directly. The corrected suite is queued as
  `ga2-decomp-c01376-conditional-word-unit-v2`. The separate stock
  harness passed all 50 comparisons, including one scheduled wake per
  disc, with matching guest context, full RAM and EE cycles. Its hashes
  verified and the native implementation is unchanged from the proof's
  `9e7ad3d` source. Gameplay evidence is still pending.
  C05556 candidate `adf2241` is on `decomp-c05556-frame-registration`,
  based on composed Wave 13. The SDK identifies it as
  `__register_frame_info`. All five stock bodies match after resolving
  the semaphore and list-head addresses and the two JAL targets.
  The translation initializes the node before waiting, links it while
  holding the semaphore, and signals after publishing the new list head.
  It retains the saved guest registers and both scheduler checkpoints.
  The private `c05556-cross-disc-stock.tsv` records the exact addresses
  and body hashes. The source and tests pass syntax checks on all five
  discs. The unit job `ga2-decomp-c05556-frame-registration-unit` is
  queued behind C01376 and prunes its compiler objects on exit. The tests
  cover empty and populated lists and the stock writes after an invalid
  semaphore result. The private `c05556-stock-proof` harness checked
  the stock JALs and both semaphore leaves against each disc's ELF.
  It resolves nine original entry and continuation PCs per disc, and
  the Zettai comparison driver passed syntax checking. The comparison
  checks the list before a blocked wait is released and after a signal
  wakes a higher-priority waiter. The job
  `ga2-decomp-c05556-generated-stock` is queued behind the unit build
  for five cases on each disc. Stock results and gameplay remain pending.
  The private combined branch `decomp-w14-shared-engine` at `13d2646`
  composes C01376, C04666 and C05556 on the exact Wave 13 baseline.
  It preserves each component's current implementation and tests byte
  for byte and generates all 1,813 thunks. The sealed
  `w14-shared-engine-routes.tsv` confirms all 15 function/disc pairs in
  the same five archived routes. Each profile has one startup call to
  C05556 and three or more calls to C01376. The combined batch can use
  a single gameplay capture per disc after the remaining stock proofs
  and Wave 13 acceptance. The private `run_w14_shared_engine.py`
  preflight checked all 15 entries against the pinned profiles and
  verified the candidate implementation blobs. The shared gameplay
  runner requires all three targets at L1 and an L0 snapshot for each.
  A simulated missing snapshot correctly stops replay.
  `ga2-decomp-w14-shared-engine-unit` waits for the C05556 stock job and
  validates all three stock receipts before starting the combined
  unit suites. The live gameplay command additionally requires
  accepted Wave 13 source and passing combined unit receipts.
  The older Wave 8 revision `0c0c6d9` integrates 49 functions
  from Luna slices t29 and t30. The link audit found the same two missing symbols across all five discs.
  The pinned revision restores C01583, fixes the C04062 declaration match, and sizes the C01583 fixture
  through the last valid record on each disc. All 762 runtime checks passed after linking. The
  decomp suite crashed in C06827's test because the guest SP was zero. The current revision seeds
  a valid stack. The next run linked and passed 762 runtime tests, then finished all 6,189,144
  decomp checks with 28 failures. C02795's 15 failures came from fixture values laid out as
  integers instead of floats and a missing stream pointer. The fixture is fixed in `ddd1afa`.
  Luna's t30 fixture correction `f79d94d` addresses the other 13 assertions using the stock field
  offsets, signed table index, exact float operations and merge results. Both fixture changes
  passed five-disc syntax checks. Wave 8 v5 then passed all 762 runtime tests, 6,189,144 decomp
  checks and the host sound suite. Capture, finalizer and replay keep the same pin and wait for
  Wave 7 acceptance.
  C01583 `5d980bb` models the
  two copy paths and eight taken checkpoints and binds the original generated routine on each disc.
  Its full-register and memory proof waits for the Wave 8 unit receipt. Wave 9 staging `e017456`
  combines 51 functions from Luna t31/t32/t33. Compile corrections `9eed561`, `38ac75b`
  and `e017456` match the guest pointer and result types to stock and fix fixture declarations.
  All 13 t31/t32/t33 source and fixture files compile in syntax-only mode on each disc.
  The five-disc binary linked at `e017456`. The run reported two WT32 mismatches before
  crashing in C04665's synthetic case. GDB found the guest object argument contained
  low word 0x44010000 instead of the fixture address 0x00010000. `24c3969` corrects the
  address, skipped-loop assertions, C04566's original 0xfffff3ff flag mask and C04571's
  high-word selector expectation. Wave 9 staging `d61aa68` adds C04665's resume
  corrections and a fixture that changes the object and full-width state word
  while the loop is parked. The incremental five-disc unit suite passed all
  6,195,466 checks. The focused Axl suite also passed 1,890 checks across five discs.
- C04665 models its loop checkpoint. C00681 and C04686 are staged in `e456371` with the five-disc
  generated charges audited. The C04684 candidate `1924d08` uses C04686 and covers both dispatch
  checkpoints and the taken backedge. The standalone stock proof `d3b8ebf` binds the actual
  C04684, C04686 and C04589 bodies and runs both versions through the same scheduler. Binding
  generation passed on all five discs and the build is queued. C03313 `962068d` fixes signed ADDIU
  and the two SP lanes. Its
  standalone stock proof `bcf3a4d` binds six generated entries per disc and is queued. Caller
  integration remains in its own Luna worktree. Both routines await unit
  execution. Luna's C00669 `847d1b2` fixes the lookup offset, guest stack lane and dispatch. It is in the timing integration.
  C05121 `cbfe43a` models the MMIO writes and register lanes. Optional proof `30b1567` builds the five
  registered stock bodies and runs the same VIF/GS fixture against each stock/native pair. The
  aggregate binary linked and hit the old Wave 9 fixture crash. The standalone
  run at `a69adb3` exposed a fixture reading VIF1_CYCLE through the MMIO write
  cache. FBRST clears the live VIF state. `ee7acf8` checks the live latch
  before, during, and after reset and is queued for generated comparison.
  Wave 9 timing integration `550d70e` combines C00681, C00669, C04686,
  C04684, C05121, C03313 and the updated C00668 leaf. C00668 preserves both GPR lanes, compares the
  complete 64-bit ID against the sign-extended table word, and publishes the stock branch state
  from seeded guest entry. C03414 is integrated with self-timed JALs and an uncharged inline tail.
  Its fixture asserts the nested C00669 and C03313 checkpoints and now uses the guest thunk.
  Its three-disc generated proof `74b46d6` is queued. C01782 models the LOD selector's signed
  pointer load in the 8-cycle JAL delay slot and preserves C00401's guest scalar/FPU state.
  The optional LOD proof `a87443a` binds five registered entries and passed syntax checks on
  each disc. Its stock/native comparison is queued.
  C06001 models timer read ordering and the overflow reread. Its five-disc standalone proof
  `403ef7c` passed 40 generated comparisons across all five discs, including
  the overflow reread ordering and full GPR values. C06016 models handle validation and the exact
  8-cycle call to the timer reader. Its source and scheduler fixture passed syntax checks on
  all five discs. The narrowed stock proof reached parity in full state and
  call edges at `757fbb2`. Its independent expected result treated the timer
  MODE W1C write as an overflow assertion. Fixture `125892b` expects the
  cleared flag and is queued for all five discs. Luna's C03473/C03474 checkpoint draft `1fa5631` is under resume-state audit.
  C00679's guest entry repair reproduces the signed 64-bit clamp before the low-word multiply.
  The timing build found two fixture references that needed their local declarations.
  The repaired timing sources and C03473/C03474 branch are part of the unified `7dcd082`
  unit candidate. The slot callers use the guest-aware C00679 and live Eigou-1 s3 after checkpoints.
  Both t15 files passed syntax checks on all discs. The full unit build linked. The
  separate stock comparison at `3a2e56f` passed binding and syntax checks on all discs and
  waits for the slot unit job.
  C05549 `500c21f` adds software double-to-integer conversion with the original 8-cycle call
  to C05605, signed saturation and guest frame. C05605 now publishes its stock work registers,
  and C05549 compares final lanes in its four class paths. The generated opcodes and syntax
  checks matched across five discs. The optional proof `fc41cc0` binds 12–13 actual entries
  per disc, passed syntax checks and is queued.
  Follow-up integration `269e738` includes the timer queries C06002/C06013/C06014/C06015/C06017,
  counter leaves C06003/C06007, C01138's float windows, C00613's type-nibble setter, C06188
  camera RTTI, C04259's four table copies, and the C00070 VU0 near ray-sphere intersection.
  All 30 integrated syntax checks for the three new source/fixture groups passed. The unit
  run at `7dcd082` logged three Zettai C01138 failures before a SIGSEGV. The core
  locates the crash in C04259, which continued past its ninth table row. Fix `69c76c8`
  exits on the first untaken edge and tests that the epilogue restores the entry SP.
  All ten C04259 syntax checks passed. Its separate proof `d11b929` links only
  the C04259 slice. Luna's `c56bcc0` binds the parked internal resume PC
  to a trap in the standalone proof, allowing the real fiber checkpoint to
  resume in place. Its five-disc comparison is queued.
  The next combined run moved beyond C04259 and faulted in the C01782 checkpoint
  fixture's KSEG0 read. The fixture used a plain 32 MiB allocation. `3516ea6` uses
  the runtime's mapped RAM aliases. That rerun reached Mugen 1 and faulted in
  C04665's test stack for the same reason. `a0065c5` applies the analogous
  runtime arena fix. Unified rerun `f3ea4b0` also includes the live VIF1
  latch assertion and Luna's C01138 fixture correction `076696b`. All five
  generated float windows round DIV.S before ADD.S/SUB.S, so the affected
  output was one ULP from the direct 2/3 expectation. The t15 fix at
  `7968087` forwards the entire signed index through DADDU to C00679
  before the callee-specific clamp. V8 finished 6,220,474 checks with
  51 failures, all on Eigou 1. The 40 C03180 upper-lane failures came from
  eight fixture assignments per case overwriting the sentinel before
  comparing it. `32beba2` seeds those low lanes without erasing the high
  lanes. V9 cleared all 40 C03180 assertions. Its t15 cursor change
  regressed cleared-object state and was reverted. The preserved v9 log is
  `ga2d_tests-56348c0.log`. Combined v10 `5b36bc2` restored the prior
  loop behavior and finished 6,220,479 checks with 15 Eigou 1 t15 failures,
  including four new walk assertions. The diagnostics show six loop
  observations versus five expected and variable nested getter counts.
  Luna found that the Eigou 1 C03313 JAL at +0x88 had been counted
  as a loop edge. The actual backedge is +0xb4. Combined v11 `e59df4d`
  finished 6,220,479 checks with two failures, both in the three-target
  checkpoint fixture. Each of the first two checkpoint pairs was compared
  to the final vector length. V12 `c86a72c` checks the total and each
  pair separately. The five-disc rerun passed all 6,220,480 decomp
  checks, followed by 767 runtime checks and the sound suite on the same
  pins. The sealed translator scan rejected this coordinator composition
  for its four build/generator files and seven edits to existing names
  rows. Six rows add timing flags. C00668 also widens the ID to i64.
  The targeted coordinator audit against the exact Wave 8 source
  reviewed eight timing/ABI row changes, 402 additions, and the four
  shared build files. It found no new call-outs or receipt edits. The
  sealed Wave 9 capture is queued behind Wave 8 acceptance. The optional
  generated leaf check was then enabled explicitly for v12.
  It passed 1,081 actual generated entry comparisons and 6,224,962
  total checks. C03313's standalone proof `e4665be` passed on all five
  discs after deduplicating shared generated bodies and observing the
  native JAL without parking the fixture. The C04684 proof `cbf570c`
  passed all 25 cases after preserving the stock table base in a1.
  Its production fix is integrated in `403194b`. Correcting the
  old a1 expectation in `07a5c96` restored all 6,224,962 checks.
  That pin also built all five gameplay binaries and passed 767
  runtime checks and the sound suite. Each binary is hash-pinned.
  Separate C01782/C00401 proof `3c83b2d` passed all five discs.
  C06015/C06017 reread the live handle after the nested
  JAL checkpoint. C06003/C06007 publish the original memory-operation PCs. C00070 preserves
  the original in-place normalization and load/store order when output aliases origin.
  The C06013 stock proof at `ec5e167` passed all five discs after
  matching the stock edge and final-dispatch accounting. The C06002
  proof `f9268a3` passed the coordinator's pinned five-disc repeat.
  C06004/C06008 proof `850c46a` passed seven cases on every disc.
  The C06015/C06017 proof `4ce4ebb` is queued with the same corrected
  observation and timer reset logic. Additional stock proof pins for C04259 `ade6376`, C00070 `4a5b278`
  and C06003/C06007 `3bbd766` passed binding and syntax checks across all five discs. All three
  now have queued runtime comparisons. C06002 proof `f9268a3`
  passed on all five discs after recording native edges without parking
  at unregistered syscall PCs and seeding MMIO after scheduler reset.
  The coordinator launched a repeat through the pinned wrapper. C06016 `5243063` seeds
  the timer after the scheduler MMIO reset. C04259 `6f129ff` accounts for
  loop checkpoint observation before dispatch of the resume. The sealed
  generated/native comparison passed on all five discs for both. Timer getter proof `a7468d4` likewise passed five-disc
  binding and syntax checks and is queued. C00613 +0x58 is a separately registered
  getter inside the enclosing analysis range and should be tracked independently of the setter.
  The timed-callees run completed 6,194,081 checks with 20 failures. Luna verified Axl_ReleaseBlockRange
  uses the pointer at entry+0x0c on all five discs and corrected the fixture in `446454b`.
  The rerun and the three dependent compositions use the corrected fixture.
  The Axl runtime namespace correction in `4850d72` also repins the independent stock proof jobs.
- Collision follow-up `025e3d6` adds C03092 on Mugen disc 1 and both Eigou discs.
  It covers a ray-sphere hit, a miss and the mode-5 matrix offset. The C02220 guest entry
  now follows the stock register and cycle state through C00405. All 20 syntax checks
  passed. An isolated runner linked against the built Wave 8 leaf runtime passed 36
  checks on each supported disc. The combined `7dcd082` candidate includes C03180
  for Eigou 1, corrected to load its
  matrix directly and preserve the preceding branch PC at the first call. C00933
  and the C01931 guest-state repair are integrated with zero-cycle registration.
  All 25 syntax checks for those five source and fixture files passed. The optional
  The generated C00070 comparison at `a40b1a8` passed on all five discs.
  The C03092 proof needed its test-support include. The C03180 proof's initial
  scheduler snapshots were missing and an assertion indexed the empty vector.
  The C03092 dense registry fix `df63308` passed the actual generated comparison
  on Mugen 1 and both Eigou discs. C03180 `23152ca` hit an unregistered scheduler
  target at 0x197f00. Its proof at `c6f2dd7` registers fail-fast validation PCs
  so the scheduler can resume a parked native frame and detect any escaped dispatch.
  That comparison reached return in both modes but still diverged at call counts
  and cycles. Fixture `34fcc84` keeps the observation wake on the native
  side only so it does not perturb generated dispatch. It passed the actual
  generated-stock Eigou 1 comparison. C03093 and C03181 still require untranslated callees.
  Next frontier `3bb8a19` includes Luna’s C01740/C01833, C00901/C05864,
  C00750, C06092, and C00762/C00906. The focused C01740/C01833 suite passed 70 checks on five discs
  with the generated JAL link at entry+0x10. The C00750 fixture corrections
  for VF0, live a2, and negative zero passed 4,365 checks on five discs.
  The new nullable member leaf C06092 `a5df6ad` passed 100 focused checks
  across all five discs.
  Luna's C06004/C06008 interrupt wrappers are also in `e329002`. The integration
  preserves the incoming branch PC when the generated JAL delay slot contains NOP,
  including the two conditional EIntr paths. The wrapper source and fixtures passed
  ten syntax checks. The wrapper stock comparison at `ccbbd98` is queued.
  C00750's `99244ec` matches the two normalization steps in the generated body
  and resumes its nested call continuations from the live stack and saved registers.
  Its focused tests passed on all five discs as described above.
- Timer candidate `02af128` adds C05998 alarm insertion and C06005/C06006 counter
  release on the existing C05999 leaf. The prior commit `d88caf4` passed ten syntax
  checks and 570 directed checks on each of the five discs using the pinned Wave 9
  runtime. The checkpoint fixture at `02af128` changes the live list cursor and
  passed 579 directed checks per disc. The original comparison at `52d5255`
  needed guest-entry event scheduling. The repaired proof `80d1947` is queued.
  `54b698a` adds C06027/C06028 alarm release with separate stock behavior when
  the nested counter free fails. The focused suite passed 2,990 checks across five discs.
  The separate stock comparison is repinned at `8afa3b5` with the guest-entry
  checkpoint scheduling correction. That comparison still diverged, including
  different checkpoint counts and guest state, and remains open.
- Newlib heap calls C05644/C05645 are staged at `17e3bba` with source and fixtures
  passing five-disc syntax checks. They reuse the existing GetThreadId, WaitSema,
  and SignalSema implementations. The focused run on scheduler runtime `85f1de0`
  passed all 1,045 checks. A stock comparison with a blocked waiter is in progress.
  The separate EndOfHeap syscall boundary C05766 at `ded8803` passed 385 checks.
  The allocator's remaining sbrk dependency C05801 uses COP0 and is tracked
  separately. Luna's stock-only C05989/C05991/C05992 timer/ERET proof built and
  ran on all five discs. Its only failures were the expected final branch PC for
  EIE-on cases. DI clears EIE before the backedge, and ERET leaves branch_pc at
  entry+0x0c. Fixture correction `e4f1feb` passed all five generated stock
  comparisons. The isolated native pilot `801bee6` adds C05989/C05991/C05992
  and compares full generated/native context, timer state, RAM, and cycles
  on five discs. Source syntax and actual proof bindings passed on all five.
  Its sealed generated/native proof passed on all five discs. C05990 at
  `3052a59` adds the matching COUNT alias. The full-symbol binder distinguishes
  the preceding JR fragment from the actual COUNT entry. All five source and
  proof configurations passed syntax. The sealed COUNT comparison fast-forwarded
  after the first native receipts and passed on all five discs. C05997
  SetNextComp `34d8857` passed its generated/native comparison on all five
  discs, covering seven timer-list cases each. These include inactive and
  empty lists, near and far compare values, and taken backedges. The
  C06011 iStopTimerCounter caller slice is assigned at `f0dbf9d`, with
  SetNextComp, the timer reader, and the unlink leaf staged.
  C05995 StartTimerSystemTime and C05996 StopTimerSystemTime at `7127397`
  passed sealed generated/native comparison on all five discs, covering
  eight start/stop, running/stopped and EIE combinations per disc.
  C05736/C05737/C05741/C05742 are in the Luna syscall worktree.
  C05813/C05814 wrappers at `275ff3a` preserve the full-width cause,
  both EIE paths, original GPR state and the three JAL boundaries.
  Five-disc normalized raw audit confirmed matching wrapper instruction
  shapes and stable call offsets for InitTimer and EndTimer. Luna's
  numeric leaves `d98b06f` are included in wrapper proof `a9ba9ad`,
  which passed all five discs. Inspection of the actual registered
  leaves found that NOP-delay JR preserves branch_pc. Candidate
  `1661cd3` makes that correction and tests the four actual bodies,
  in addition to the wrappers. The sealed proof passed all five discs at
  `1661cd3`. C05994 `3fdcbde` matched the early guards
  across five discs and diverged on the EIE-off shutdown return. All
  five generated bodies branch to the common zero-result move.
  `6f12d43` fixes that continuation and passed the sealed generated
  comparison on all five discs. C05993 InitTimer is
  assigned. The actual generated memset has a registered entry, and
  C06023 at `211f25b` now models 63 scheduler-visible taken backedges
  and passed syntax on all five discs. Its stock proof must bind the
  separately registered resume fragment. C06011 proof `ec874ea` is
  queued with `c498512`, which
  preserves branch_pc at its first NOP-delay JAL.
- C05961 startup semaphore creation is translated at `5e15ca4`.
  `688c6e1` binds the real crt0/CreateSema bodies and compares guest
  frames, both call edges, assigned IDs and scheduler counts. The
  sealed proof passed on all five discs at `688c6e1`. C05965
  FindAddress and C05968 SetSyscall are translated at `edc4598`, with
  all five source syntax checks passing. `5218b6d` binds their actual
  references and checks the emulated syscall map and RAM mirror.
  The C05965/C05968 standalone checks passed on all five discs in the
  C05967 suite. C05967 itself is translated at
  `73a0b68`. The registered generated corpus confirmed six static
  JAL sites and a charged backward edge. The pinned `4c5b9f4`
  proof covers initial equality, either search advancing once, and
  both searches advancing with a taken backedge. It compares full
  call/return context, cycles, frame bytes, installed handlers and
  the table base. Source and proof syntax passed on all five discs.
  The first sealed run matched the four initial-equality call edges,
  48 cycles and the resolved table on all five discs. GDB identified
  the first Zettai snapshot difference in the host alignment padding
  after the last guest field. The proof-only fix `b529778` and its
  five-disc rerun are in `unit-kernel-syscall-init-v2.log`.
  The five-disc address audit is in `kernel-next/C05967-addresses.tsv`.
  C05969 _InitSys also needs InitAlarm, InitThread, InitExecPS2,
  InitTLBFunctions, and C06029 before it closes. C05749 CreateThread
  and C05751's numeric StartThread entry are translated at `b15c0b9`.
  `0721a9d` compares their actual generated entries, null and invalid
  arguments, a successful create/start, and a higher-priority worker
  that preempts the caller at the separately registered JR. Source and
  proof syntax passed on every disc. `7aabbc5` updates the C05812
  Status.IE leaf to publish the generated JR position and result,
  leaving EIE independent. `fa2c69a` passed five-disc proof syntax
  and adds six COP0 cases to the exact thread proof. That sealed suite
  passed all five discs, including the preempting worker and the heap
  lock baseline. The C05827 StartThread caller remains open.
  The registered corpus inventory in `kernel-next/SDK-MULTI-ENTRY-SYSCALLS.tsv`
  identifies 26 clusters, 115 cluster/disc pairs, and 236 additional
  numeric syscall entry addresses, including C05755, C05759 and C05776.
  None is installed in master, Wave 9, or Wave 10. C05755 and C05759
  have both physical entries translated at `28a9105`. The isolated
  `e949b6c` differential binds and checks all four entry addresses
  individually. Its five-disc build resumed. The isolated production
  update `418b36b` emits a separate native thunk per physical entry.
  All ten per-disc secondary addresses matched stock registration.
  Runtime `c419f93` carries the guest address in L1 and L0 receipts,
  and `e7522a7` requires every address before granting an L1 pass.
  An isolated build of those pins and the focused proofs is queued.
  The standalone physical entry gate passed synthetic positive and
  negative capture tests. It rejects repeated anchor entries, wrong
  addresses and binary hash changes. Runtime child `7b63a2d` adds a
  two-address shared-cluster L1 regression and still needs execution.
- Luna staged C05496 `a648d21` with directed bit-pattern and call-timing checks.
  It is syntax-checked. Audit the stock temporary-register effects of
  C05543/C05544/C05545 before integration. Luna's C05496 stock proof
  `16924a1` binds nine generated bodies and reports caller-saved differences.
  It passed syntax on three discs. Its first executable run lacked a
  private dense table. Fixture `7609117` adds the table and native
  edge observer. That build rejected the external table size as a file-scope
  variable bound. `e2d21e5` uses a constexpr bound. Its three executions
  each passed 46 result and root-call assertions. Diagnostic comparisons
  exposed remaining stack, call-register, branch PC and inclusive cycle
  differences. The Mugen 1 iy-zero path costs 2,384 stock versus 112
  native cycles. Luna's `bf7ff8b` sealed three-disc run passed all 146
  scoped assertions on each disc, including complete small-return
  checkpoint, stack and cycle comparisons. Polynomial paths retain
  their guest-state and cycle gaps. C05508 dependency proof is queued.
  C05484/C05489 at `a329bfc` passed 105
  focused value checks across five discs. The atanf and atan2f
  scheduler checkpoints remain subject to a generated comparison.
  C00762/C00906 `c2892f0` passed 1,080 focused checks across five discs.
  The suite covers the C00915 JAL checkpoint and runtime RAM aliases. C05644/C05645's
  blocked-wait proof is at `4e0f701`, with all five generated closures and
  syntax checks passing. Its baseline runtime comparison uses `17e3bba`.
  All five generated C05645 tails call the named SignalSema wrapper inline.
  It sets PC from RA before signaling, preserves v1=-1, and charges no
  extra dispatch. Isolated fix `f4126d8` uses the same runtime primitive.
  The corrected directed run passed all 1,045 checks. The blocked-wait
  baseline confirmed v1=-1 versus 0x42, an owner resume-PC discrepancy,
  and 112 versus 120 cycles on all five discs. The repaired termination
  fixture and tail fix at `5e53bb9` removed the register and resume-PC
  differences. The proof still reports 136 stock versus 128 native cycles
  and rejected both final worker states. The completed `7c56f71` rerun
  detects both workers returning, agrees on the final lock and thread
  state, and isolates the eight-cycle deficit to before the waiter returns
  from its first acquisition. The stock dispatcher charges a virtual pass
  after parking inside that JAL. Candidate `ea394c9` mirrors the pass at
  the original fallthrough PC. The generated/native run then matched
  phase cycles and final cycle count (136) on all five discs. Its worker
  completion guard rejected legitimate dispatcher returns. `9cee0bf`
  checks the exact continuation PC, and the blocked-wait proof passed on
  all five discs at 136 cycles. The next kernel slice `bd485f0` imports
  that heap lock and its syscall dependencies together with seven
  generated-proven timer controls on top of Wave 9. On runtime
  `85f1de0` the exact 15-function composition passed 6,221,935 unit
  checks plus all five generated Timer 2 and blocked heap-lock proofs.
  Its cluster manifest matches the 15 additions and preserves every
  prior Wave 9 metadata row. All five gameplay binaries linked and
  match their saved SHA-256 manifest. The runtime suite passed 770
  tests, and the host sound suite passed. Reclaimed 2.1 GB of
  reproducible compiler objects after the build and rechecked every
  gameplay binary hash. Gameplay acceptance remains pending.
  C05801 sbrk is implemented at `b3e36a4`.
  The focused runner initially rejected three inherited zero-cycle metadata
  rows. `d6ce33d` adds the existing generator support. The rebuilt Zettai
  fixture ran 74 checks and failed three COP0 status assertions. The
  independent generated proof will compare the final EIE state.
  C06090 RTTI initialization `7f0d2e7` passed five-disc syntax on `d25d709`.
  The first Zettai run failed 60 of 436 checks because a 16-byte test
  helper overwrote adjacent 8-byte RTTI objects. Correction `1dce061`
  passed 436 focused checks on each disc. The independent prerequisite
  proof `09b31d0` ran all five discs and found cycle and C06104
  checkpoint discrepancies. `1acf9d6` passed five discs with a forced
  cold checkpoint and corrected the Mugen 2 RTTI address. The C06104
  unforced cold case measured 24 stock versus 40 native cycles at
  `1acf9d6`. The `8ee1d60` single-JAL correction is queued with
  separate forced and unforced cases, using the actual fiber scheduler.
  Its result is required before C06090 integration.
- The integrated 329-leaf candidate `ed6ea5e` passed 1,081 directed stock comparisons across five
  discs, 762 runtime tests, 6,195,805 decomp checks and sound tests. Gameplay capture and L0 replay
  are queued. The Wave 8 and leaf composition `6ccf16d` passed 6,198,163 decomp checks,
  1,081 directed stock comparisons, and the host sound tests.
  Scalar expansion `e957be1` adds 48 scalar and dependency leaves. Its five-disc suite passed
  6,210,246 checks including 1,267 directed stock comparisons. `b132c34` adds eight absolute
  global-memory leaves and 28 C05158 VU0 register test cases per disc. Its five-disc suite passed
  6,210,664 checks and 1,303 directed stock comparisons. `918d172` adds the C05703
  zero-charge tail to C05701, and `96dcdb7` adds 16 straight-line memory natives. The shared
  directed generator now uses thunkgen's C++ name mangling. All 5,266 binding rows resolve to
  declarations across the four candidates and five discs. `5c4079a` adds eight call-closed state,
  animation and list leaves, with 40 independently bound stock entries across five discs.
  `867e4fc` adds four exact-byte equivalent leaf entries and the C02355 timed word clear.
  Its directed suite binds 1,450 entries and compares C02355 with the stock runner at every taken
  checkpoint. The unit jobs are queued in order. The
  focused 5,200-vsync Wave 4 C05158 run passed 2,530 Zettai comparisons and added an L1 coverage row. A sealed manifest
  holds 14 visible and two held-out fixtures for isolated replay.
- Zettai C05811 passed 2,224 completed stock/native comparisons with exact cycle charging and zero
  mismatches. Five calls ended before comparison. The deliberate v0-bit control completed and
  reported 2,224 expected mismatches. The other four disc checks are queued.
  WaitSema/SignalSema scope `bb75004` passed
  769 runtime tests and 6,082,187 decomp checks, including live fiber and once-only effects. Its
  blocking caller C05036 `da93d03` passed 769 runtime tests and 6,082,467 decomp checks. Its real
  fiber regression covers the replacement semaphore ID after a blocked wait. The additional
  semaphore syscalls passed 770 runtime tests and 6,082,437 decomp checks at `8278bab`.
  C05200 `ad8660a` translates cmd_sem_init. Its unit run passed 6,083,617 checks and its Mugen
  disc 2 binary built. The pinned exact-charge gameplay proof is queued.
- SIF SetDma `ea4cbb1` passed 769 runtime tests and 6,082,267 decomp checks including payload and
  the single completion IRQ. Its Mugen disc 2 gameplay comparison is queued. Three call-closed
  natives at `bb78554` compiled. The suite found test expectation errors for a full 64-bit OR and
  LUI plus a signed displacement. Revised `e853140` includes both fixture corrections and two
  more Luna RTTI initializers. The rerun found an unqualified guest pointer type; `4957c6d`
  fixes it. The repinned five-disc suite passed all 6,199,298 checks.
  Luna's C04932 `d50593d` is staged. `55b2b3f` measures actual registered fragments, original ELF
  jump tables and 16 stock scheduler paths per disc. The independent ELF decoder caught four
  packet-prefix address errors that the candidate now fixes. All 80 stock cases passed with
  matching receipts in both fastpass modes. `9a8aa3e` queues the native under the same runner
  for full register, packet, frame and cycle comparison. The linked suite reported 20 fixture
  failures at packet words +36 and +40, four per disc. The sealed stock output confirms the
  fixture offsets were wrong and Luna fixed them in `4edd15d`. The directed comparison also
  found mismatches on 12 paths per disc. Luna's `c233804` models the two missing
  C04624 transfers and restores the mode-5 GPR results. The coordinator's `29016be`
  models the selector-3 LUI and the JR-delay write to v0 at their respective checkpoints.
  The sealed stock/native comparison completed at `29016be` with zero mismatches
  across all 80 directed paths and passed 6,194,743 decomp checks. The timed C05671
  strcmp candidate is still experimental. Standalone
  proof `17411ec` binds its registered original entry and resumes and is queued on all five discs.
  The high-fanout Luna RTTI slice and 31 more matching raw wrappers are integrated at `cd5ef71`.
  Its 36 additions passed all 6,233,498 checks in the five-disc unit suite.
  `051df34` adds the C06669 exception initializer and fresh/already-set fixtures on every disc.
  The exception initializer suite passed 6,234,448 checks on all five discs.
- The coverage audit found sealed snapshots for 55 unresolved function/disc pairs in accepted waves.
  Replay is queued after Wave 5 capture. The completed C05158 focused run reduces the outstanding
  Wave 4 function/disc pairs from 79 to 78.
- The indirect caller C06074 passed its synthetic register-lane checks in `work/c06074-lanes`.
  The clean Zettai probe uses the recompiled callback and reached 5,200
  vsyncs with its one expected cluster checked and zero mismatches. The semaphore
  stock baseline reached 5,200 vsyncs and its binary hash matches.
  The C06074 control has a separate branch, built successfully, and requires
  a mismatch naming C06075 and C06076 as the original and perturbed targets.
- The coordinator logs, exact candidate pins and supervisor scripts are under
  `run/work/resume-pilot-dossiers`. Keep fixture captures private and report L0 separately from L1.

## Workflow of a wave (what the coordinator runs)
Scripts: `R` = `<private root>/research/native-decomp/run`, coordinator helpers in `R/coord/`.
1. `R/coord/wave_setup.sh t19:game t20:game t21:common t22:unknown` - claims 25 "ran" clusters per slice
   (`worklist.py claim <slice> 25 --owner <o> --ran-only`), creates the five-disc worktrees (`mkwork.sh`) and the
   dossiers (`dossier.py`). Top up a short slice with a second claim of another owner.
2. One Sonnet translator per slice, prompt = "read `R/BRIEF-translator.md`, then the worktree's `AGENTS.md`", the
   slice's clusters/dossiers, and the coordinator notes (unique names and kData_ names, 64-bit argument widths,
   jump tables read on every disc, build only via `build.sh <slice> ga2d_tests`, shell hygiene, commit trailer).
3. Review each report; run `R/coord/audit_fn.py <slice decomp tree>` (per-function per-disc numbers: every CHECK row
   is read by hand - usually a per-disc base plus a fixed offset or a loop count) and `R/coord/jtab.py` for jump
   tables. Send real problems back to the translator.
4. Integration tree `wN` (`mkwork.sh wN native-wN native "<five discs>"`), merge all slice branches (names.tsv conflicts
   are unions), check duplicate names/clusters and `tools/thunkgen.py check`, write `work/wN/clusters.txt`.
5. Gate: `gate.sh scan wN` (check its exit code; do not pipe it into `tail`), `gate.sh unit wN`, `gate.sh l1 wN`,
   `gate.sh summary wN`. Any mismatch: fix on the slice branch, re-merge, rerun all five scenarios.
6. `R/coord/merge_slice.sh wN <natives>` - merges the integration branch into master, adds its L1 rows, regenerates
   STATUS/progress, refreshes the progress block above and appends to `docs/WAVES.md`. Confirm `git diff decomp-wN`
   over src/include/tests/names.tsv is empty. Then `worklist.py release` each slice, remove the worktrees and
   branches, `public/export.sh --push`.
Corrupt control after runtime changes: `gate.sh corrupt <work> <native NAME, not cluster id> <scenario>` must report
mismatches (e.g. `Game_AddressOf5C54` on m2A: 80).

## Lessons that cost a gate (check these first)
- Per-disc struct offsets and immediates with identical code shape (wave 1's only L1 failures). Dossiers list every
  differing number; `audit_fn.py` finds the ones a native lacks.
- Whole-register argument tests (`beqz`/`slti`/`beq` on a0..a3 without narrowing) need i64/u64 parameters.
- Caller-visible side effects: a native must leave t0, vf registers and Q as the original does (trig `qmfc2 t0`,
  `_sceVu0ecossin` lui t0).
- Name collisions between slices (`Common_SetWord4`): grep names.tsv and data headers before naming.
- `GA2_NATIVE`/corrupt controls take the native's name; a cluster id makes the runtime refuse to start.

## Open items
1. **Call-out pilot (next structural step):** most remaining code has a `jalr` in or below it. Allow `ga2::call` in
   one pilot slice: gate scan allow-list for `ga2::call`, a `cycles_inclusive` row per call-out native, a corrupt
   control with a wrong call-out target in a real L1, STATUS counting call-outs as debt, worklist rule option.
   Candidates: the MPEG family unblocked by C05302 (`run/i2/NOTES.md`), single-target jalr sites from
   `jalr-targets.tsv`.
2. Make `coord/audit_fn.py` part of `gate.sh scan` as an advisory section; run unit tests under the game lock.
3. Natives never sampled by L1 rely on L0: 60 clusters have no snapshot (`run/i1/nosnap.txt`); `merge_verified.py`
   still hardcodes L1 (L0 rows are kept in `run/i1/results/`); held-out snapshots must be sealed with
   `run/i1/l0manifest.sh` after a recapture.
4. Skipped clusters (`db/wave/*.difficult.tsv`): fast-path callees (C00028, C00148, C04783, C04786, C04689), stale
   stack reads (C04643), spin loops (C04591), COP0 (C05810, C05812).
5. Unverified-by-construction areas: hidden delay slots in dossier listings are assumed nops (L1 would show
   otherwise); DMA-register natives have no unit tests, only L1.

## Next steps

Waves 6–9 are scheduled in accepted-wave order from the existing source
and runtime pins. The replay resumes validate existing receipts before
skipping those discs. The Wave 9 replay waits for its completed capture
and private snapshot manifest. Recheck the retained logs before
restarting the syscall initializer, four thread entries and C06074
wrong-target proofs.
The private coverage audit tracks L1 and L0 separately by cluster and disc.
It confirms all 250 pairs at both levels for Waves 5 and 6. After the
Wave 9 replay, `ga2-decomp-w9-replay-audit` will write the coverage report
and check the 1,466 required pairs and exact binary hashes.

- C05801 `609c6aa` passed the sealed generated comparison on all five
  discs after `b22d03b` corrected the saved EIE mask.
- C06104 `53e15fc` passed the forced and ordinary cold paths and the
  warm path on all five discs at 40, 24 and 16 EE cycles respectively.
- C05508 `c0910d1` passed 359 scoped assertions in each of Mugen 1,
  Eigou 1 and Eigou 2. The C05496 polynomial dependency closure remains open.
- Wave 11 `bf8c5c2` composes six functions over Wave 10. It brings
  together the CRT startup semaphore and syscall table leaves with
  C05801 sbrk and its EndOfHeap and errno dependencies. All five
  discs passed the generated blocked-wait, startup semaphore,
  syscall table and sbrk comparisons at runtime `85f1de0`.
  The combined unit suite passed 6,222,305 checks.
  All five gameplay binaries match the SHA-256 manifest after build
  cleanup. The runtime suite passed 770 tests and the host sound suite
  passed. Gameplay acceptance remains open.
- The profiled SDK candidate `b6502a0` composes C04431/C04433/C04435
  and repairs the registered memclr dependency C05131. Its source,
  directed tests and expanded private generated proof passed syntax
  on all five discs. The directed memclr and multistream
  comparisons passed on all five discs. Code-only composition
  `0743e47` adds the stock-verified scalar predicates and their
  fixture to that base. It passed thunk generation and still
  needs a combined gameplay gate.
- The isolated DMA/IPU tree at `e288b8a` adds C05133 sceDmaReset
  (`5603ae5`) and C05341 sceIpuInit (`485b474`). Raw instruction
  counts and all differing operands were checked across five discs.
  The stock fixtures bind three DMA continuations and all eight IPU
  read checkpoints. They compare DMA register state, the environment
  and stack, IPU state and complete guest return contexts. C05134
  also has four distinct validation-return cases and a success case.
  All five source and generated proof syntax checks passed. Both Luna
  guest-entry dependencies are integrated. C05134 `c4cd9e7` preserves
  the five pre-validation reads and distinct return slots. C05340
  `631faac` is integrated with `aeb442d`, which preserves MMIO PCs
  and applies self-timing only to the moved helper.
- The default event wrapper family adds 159 profiled wrappers
  (`c8fafac`) and binds all 636 physical entries and return
  continuations to generated stock (`de216b2`). The selected callees
  share the audited one-word store shape and an i32 return. Each
  fixture compares the stock and native result, neighboring words,
  stack frame, full CPU context and cycles, with and without a forced
  preemption at the JAL. Both source and proof pass syntax on all five
  discs. The combined `76b13d3` device and event suite waits for the
  profiled SDK supervisor before allocating a single capped build.
  It stages 161 new functions over the profiled SDK base and updates
  one timing row. Runtime and gameplay acceptance remain open.

- The DMA reset C05133 and environment C05134 proofs passed on all five
  discs. The first combined device run exposed an extra eight cycles in
  the C05340 tail call to EIntr. At `2a28332` with runtime `85f1de0`,
  C05341 IPU init passes on all five discs, including forced checkpoints.
  All 1,272 comparisons for 159 default event wrappers also pass after
  correcting the fixture's synthetic guest stack pointer.
- C05247 MPEG initializer candidate `5042933` combines the corrected IPU
  fixture with epoch-aware nested calls. The generated stock comparison
  passed on all five discs at runtime `85f1de0`, with three COP0 states
  and two forced checkpoint locations per disc. The linked proof binaries
  and receipts remain available after compiler object cleanup. The 13
  special event wrappers at `1397888` passed all 130 comparisons on
  the same runtime. The fixture now sign-extends the stock store offsets.
  All 65 decoded addresses were checked against the generated stores.
  Linked binaries and both sets of receipts remain after object cleanup.
  Wave 11 candidate `ac15ac6` stages those 13 wrappers on the same
  native callees. All 130 stock comparisons passed at runtime
  `85f1de0`. The five linked proof binaries remain after cleanup.
  The five-disc C05827 StartThread comparison for `9016b45` reached
  the same successful nonpreempting case on every disc and confirmed
  equal 56 EE cycles. It failed on t0, which stock fills with the
  sign-extended last saved context word. The C05749, C05751, C05812,
  C05755 and C05759 subproofs in the same binaries passed. A separate
  C05827 correction is in progress for the guest frame, t0, dispatch
  timing and return paths.

- C01725 and C03633 have a staged source translation at `1c56b10`
  with the C03279 signed-word test they need. New stock comparisons at
  `468357f` cover three physical discs and compare complete guest
  registers, stack words and cycle counts, including forced checkpoint
  and conditional-return cases. Source syntax passed all five disc
  configurations and the fixtures passed syntax on all three affected
  discs. The initial binaries linked, but the first comparison exposed
  a noncanonical test stack pointer. Debugging confirmed that the raw
  stock stack adjustment sign-extends its pointer and the native
  call-in preserves the supplied EE ABI stack pointer. `0533914`
  seeds a valid pointer and retains upper packed-register checks.
  The retry passed the generated comparison on Mugen 1, Eigou 1 and
  Eigou 2, covering every physical entry of C01725 and C03633.
- The source-only thread caller branch `417e4f3` covers C05366, C00483
  and C00942. Code and thunk syntax passed all five discs. Inclusive
  timing and the C05366 negative-thread-ID path still need runtime
  verification. InitThread `0ff573c` preserves the stock positive-ID
  return of -1, adds the raw frame and delay slots and passes syntax
  on all five discs. Fixture `232b9eb` covers that return, injected
  CreateSema failure, real thread-ID exhaustion and successful preemption
  by the new kernel-top thread.
  C04409's five-case-per-disc generated proof at `4ac7990` covers empty,
  valid and invalid queue entries, with forced checkpoints for the
  nonempty cases. Fix `19925fd` sets the fixture's guest arena and
  `ef34c23` binds the three generated return continuations. The empty
  case passed and the native nonempty paths escaped at the first
  continuation. Candidate `a0fa59f` corrects the native DIntr/EIntr
  return PC check and keeps native ownership. All 25 comparisons
  passed at `7338761`; linked binaries are retained after cleanup.
  The C05084/C05090 proof at `0c85ed9` covers the inactive C05084
  path and six C05090 signed rounding cases. The checks match frame,
  memory and cycles. The first full comparison isolated a v1 clobber:
  the generated C05090 tail uses the SDK adapter that preserves v1.
  Retry `03e492f` models that adapter. All 35 comparisons passed at
  `85f1de0`, with the five binaries and logs archived. The expanded
  C05084 proof at `17cda6a` exercised active short, one-block, three-block
  and initial BREAK runs on each disc. All 20 matched object, tags, DMA,
  returned values and cycles, and all 20 exposed register clobber gaps.
  Candidate `9a4b3b9` models the DMA wrapper's nested JAL, frame and
  register writes, corrects the loop comparison register and extends
  the paired comparison to both frames. All 55 cases passed at
  `85f1de0`, including the active short, one-block, three-block and
  initial BREAK paths. Later BREAK sites and valid semaphore blocking
  are outside this comparison's scope.

  Fixture `827f62b` adds ready and blocking valid-semaphore cases
  for both callers. The wake worker must observe the main thread
  queued on the same semaphore before it signals. Both paths must
  agree on cycles, full registers, memory, DMA and final semaphore count.
  All five syntax checks passed and 75 comparisons are queued. The
  55-case binaries and receipts remain verified under `v7-receipts`.

  Valid-ID retry `827f62b` reached and observed the wait queue on
  every blocking case. Both callers were eight cycles short after
  a real wake on all discs. C05090's ready case matched timing
  and guest state but differed in DMA state after fixture reuse.
  Retry `29b9073` charges one virtual dispatcher pass when WaitSema
  changes the active fiber epoch, and initializes each comparison
  in a fresh runtime to test the device-state discrepancy. The
  production source and fixture passed five-disc syntax. Runtime
  comparisons are queued.
  Candidate `9dabc4a` over Wave 11 implements SDK RPC packet allocation
  C05865/C05866. The raw opcode and registration audits, thunkgen, and
  per-disc source and fixture syntax passed. The 55 stock comparisons
  include full-width indexing, signed division, BREAK and a forced
  nested checkpoint. All 55 comparisons passed at `85f1de0`.

- The original 80-byte guarded derived RTTI shape matched 64
  unclaimed functions across 307 physical entries. The
  `cd5ef71` RTTI base supplies 24 parent initializers plus C05573
  for 59 of those functions. Child `b9c4232` translates their 282
  entries with the original cold-path JALs, warm guard and guest
  frame. Source and generated registration passed syntax on all
  five discs. Exact `f4c5ace` binds all 282 stock entries and stages
  1,692 comparisons across warm/cold guards and three checkpoint
  locations. The initial run passed 1,410 of the 1,692 comparisons.
  In all 282 failures a checkpoint within the parent left the
  native path eight cycles short. `d59a4b3` restores the separate
  dispatcher return across that boundary. The pinned retry with runtime
  `7338761` passed all 1,692 comparisons. Wave 11 integration
  `729a30e` stages the 59 wrappers, 24 parents, and C05573 over
  `bf8c5c2`. All 282 stock bindings, the thunk check, and five-disc
  syntax passed. All 1,692 stock comparisons passed again at runtime
  `85f1de0` on the Wave 11 composition. The linked binaries and receipts
  remain after cleanup.
- The separate exception RTTI candidate `74b51db` adds the existing
  C06669 parent and C06656, C06659 and C06671. All 15 new physical
  bindings passed the generated audit and five-disc syntax checks.
  All 1,782 comparisons passed at runtime `7338761`. Integration
  `5b26c4a` carries those three wrappers and C06669 into the Wave 11
  RTTI tree. All 1,782 comparisons passed on that composition at
  runtime `85f1de0`. The proof binaries and logs remain after cleanup.
  Wave 12 candidate `3c1a396` combines this RTTI tree with the verified
  13 special-event wrappers. Its 101 added rows cover 492 physical
  entries. All five stock binders and thunkgen passed. Its aggregate
  unit suite and both stock oracles are queued at `85f1de0`.
  C06597 uses C06188. C06505 uses C06427, whose actual 80-byte body
  has JAL continuations at +0x24 and +0x3c. The separately registered
  +0x3c symbol is the second return, and the old 364-byte extent includes
  other registered entries. Candidate `3f8d956` adds C06188, C06427,
  C06505 and C06597 in an isolated tree. The five-disc test found an
  eight-cycle shortfall when C06188 parked inside a nested checkpoint,
  alongside incorrect fixture timing expectations. Retry `f7734f3`
  matches the dispatcher boundary, compares all three guest frames,
  and checks a standalone forced C06188 case. All 1,802 comparisons
  passed at `7338761`; the linked proof binaries remain after cleanup.
  Wave 13 candidate `b97bf7f` updates the existing C06188 and adds
  the three camera-derived wrappers plus the two RPC allocators on
  `3c1a396`. Both sets of stock bindings and thunkgen passed.
  Wave 12 `3c1a396` passed 1,782 RTTI and 130 event comparisons at
  `85f1de0`. The aggregate runner's forced fiber settings aborted the
  soft-float checkpoint fixture. The same executable passed 6,222,305
  checks at the normal settings. All eleven binaries and hashed receipts
  remain after pruning 385,978,368 bytes of compiler objects.
  Wave 13 `b97bf7f` passed 1,892 RTTI comparisons, 55 RPC comparisons
  and 6,222,305 aggregate checks at `85f1de0`. The pass released the
  slot, projection, hash and thread verification queue. Both the Wave
  13 and expanded semaphore binaries and receipts remain hash-verified
  after pruning 570,683,392 bytes of compiler objects.
- Frontier composition `ae64ad0` includes C00371, C00386, C00387 and C02026,
  plus projection C02356/C02225/C06926 and hash tables C00975–C00977.
  Thunk generation and syntax checks passed across all five discs at
  `85f1de0`. Its aggregate suite is queued after Wave 13. The new routines
  still need stock parity. The private C02022 dossier now checks all 93 words
  per disc against the extracted ELFs, maps eleven call boundaries and
  records the FPU, VU and guest-frame effects. Candidate `3f7febf`
  reloads the normalized quadword from the guest frame, converts the
  fourth draw into f12, and aligns the spill and VU instruction PCs.
  Thunkgen validated 1,830 names and the source passed syntax checks
  on all five discs. Binder `ffe59d5` verified C02022's eleven outer
  JALs and the reachable generated closure. Its emitted bindings
  compiled for all five discs, covering 338 entry and continuation PCs.
  Directed fixture `348d68a` uses the generated closure and the
  ordinary native objects. It covers both floor and getter scaling
  with direct and nested selection. The five fixture variants passed
  syntax checks. At `762dc74`, both Zettai cases matched the checked
  output and state but charged 104 native cycles versus 432 and 464
  stock cycles. Nested timing and forced checkpoints remain open.
  Fixture `96762a7` records the stock dispatch sites, targets and EE
  cycle counters when timing differs. It passed the Zettai compiler
  syntax check with the pinned runtime flags. The timing rerun
  isolated nested costs in the selector, range getter, conversions
  and arithmetic. Both traces share a cycle-320 multiply helper
  dispatch. Their next observed dispatches are at 408 and 440.
  Fixture `c1fd5a9` identifies outer calls by target and return
  address so NOP delay slots do not omit them from the trace.
  The Zettai rerun observed all eleven calls in both cases.
  Candidate `245f858` models C06921's guest frame and child JALs
  and adds isolated fast and record-backed getter comparisons.
  Zettai syntax and thunkgen passed. The capped retry is queued.
  Separate selector candidate `51a62a6` models C02026's guest
  frame and conditional predicate JAL. All five syntax checks
  passed. The called C06895/C02181 timing and runtime parity
  remain open. The branch is retained in Git.
  Follow-up `2c0ac88` models C06895's frame and 21 possible
  child JAL sites in the Zettai and Mugen 2 layouts. It also guards
  the range getter's addresses on the other three discs. Both
  source files passed syntax checks for all five discs. A supervisor
  is queued behind the getter proof to preserve its log, advance
  the existing checkout and run the Zettai comparisons.
  Candidate `7e4d2e2` models C02181's table-reader dispatch and
  saved guest frame on Mugen 1 and both Eigou discs. It passed
  the five-disc syntax check and is retained in Git for runtime
  comparison after the range proof.
  Candidate `c79fef4` models the three child JALs in float-to-double
  extension and adds isolated stock cases for normal values and
  signed zero. The sources passed syntax checks on all five discs,
  and the Zettai fixture passed syntax checks. The capped proof is
  queued behind the range-transition run.
  Candidate `da36a80` models the three child JALs and saved
  guest frames in C05551/C05603. Stock wrapper instructions
  match across all five discs after resolving the call addresses.
  The source and generated thunks passed five-disc syntax checks,
  and the Zettai fixture passed syntax checks. Its four isolated
  cases cover a negative fraction, signed zero, a rounding tie
  and one bit above the tie. The Zettai proof is queued after the
  extension run in the existing build tree.
  Candidate `87160c5` models the four C05543 calls and three
  C05542 scheduler backedges. Five-disc source syntax and the
  Zettai fixture syntax passed. The 17 directed stock comparisons
  are queued after truncation.
  Candidate `7cea76a` models C05545's 0xb0-byte frame, seven
  possible JAL sites, four partial products and two scheduler
  backedges. The sequence and partial-product checkpoint layout
  are shared across the five discs. Thunk generation, source
  syntax on all five discs and Zettai fixture syntax passed.
  Eleven isolated Zettai multiplication cases and the full
  C02022 fixture are queued after addition. Runtime parity is
  pending for the timing candidates.
  The complete C02022 fixture and stock closure now pass syntax
  checks on all five discs. The four remaining runtime suites
  are queued on the same pins and in the existing build tree.
  Their supervisor proceeds only after all six Zettai comparison
  summaries report zero failures. It records per-disc logs and
  binary hashes and restores the Zettai configure setting.
  Zettai `7cea76a` passed all three complete C02022 comparisons.
  The getter and extension checks passed. The truncation,
  addition and multiplication isolated tests agreed on return
  bits and EE cycles, with failures in expected test values.
  Fix `396a439` accounts for the two harness dispatches and
  expects truncation above the float midpoint. The Zettai
  rerun passed all 40 comparisons. The four-disc continuation
  passed the corrected receipt guard and all 160 comparisons.
  The `396a439` source and `762dc74` runtime receipts cover all
  200 comparisons across the five discs. The four-disc job
  restored the Zettai configuration. The receipt hashes passed
  again after retiring the build objects.
  The earlier four-disc runner incorrectly continued after a
  failed isolated Zettai summary because the shell used the
  status of the final summary check. Its active build still
  provides diagnostic comparisons at `7cea76a`. The corrected
  guard explicitly requires every summary. A regression check
  rejects a failed isolated summary even when the final one passes.
  Candidate `ec3ba6f` collects the two opt-in projection and link-order
  stock harnesses on the composed frontier. Both binders passed on all
  five discs. The ten targets are queued at `762dc74`. The projection
  proof requires complete context and cycle parity. The link-order
  proof checks declared returns, callee-saved registers, PC and
  live RAM, with volatile state and unprofiled cycles reported separately.

  The first aggregate run on `ae64ad0` had 40 failing fixture
  assertions. Revisions `ea304e5`, `b68a537` and `b3af13e`
  made the fixtures match the candidate's inline-key assumption.
  The aggregate passed 6,222,620 checks against that assumption.
  Generated-stock execution subsequently confirmed that the field
  holds a pointer and that stock returns 1 after the first match.
  The candidate and fixtures now follow those stock observations.
  All 15 initial projection cases reached halt. C02356 measured
  24 stock versus 32 native cycles, and C06926 measured 40 versus 32.
  C02225 matched 32 cycles with a remaining strict state mismatch.
  The production sources are unchanged while diagnostics are added.

  C00975–C00977 have an isolated generated-stock fixture at `e40c112`.
  All five binders resolve 12 entry and continuation PCs per disc,
  and syntax checks passed on all five. The 35-case proof covers empty
  tables, duplicates, collisions and triplet input. Corrected
  candidate `5ef7427` subsequently passed all 35 cases at `85f1de0`.
- Follow-on candidate `fbe5f17` composes `845835f` (event queue and WakeupThread)
  and `d916154` (InitThread, StartThread and their syscall closure) on
  `ae64ad0`. It keeps Wave 12's existing CRT and syscall-table proofs.
  Thunkgen validated 1,829 names and both newly combined stock binders
  passed on all five discs. Its aggregate suite and ten per-disc proof
  targets are queued at runtime `762dc74` after the `ae64ad0` unit receipt.

- Runtime `762dc74` admits StartThread (0x22) to the native-owned
  scheduler continuation path. A regression test distinguishes
  returning through the suspended native call from re-entering the
  generated JR fragment. Decomp `854ef69` makes C05751 use that path
  and keeps its fiber requirement out of the unrelated thread syscall
  entries. Syntax and registration checks passed on all five discs.
  The runtime regression passed and the suite recorded 771 passes
  with zero failures. `559fc86` combines the C05827 review source
  with those pins and preserves packed lanes, ordered guest
  effects and the dispatcher return. Its five-disc wrapper comparison
  passed, including in the initial C05822 composition `b7ae465`
  at runtime `762dc74`. The initial C05822 fixture hit an out-of-range
  synthetic PC, and static review found an incorrect CreateSema delay slot.
  The corrected isolated candidate `26b571d` passed 20 stock comparisons
  at `762dc74`. Its successful worker setup uses the same test-only priority
  normalization on both sides, and compares the preempting path at 128 cycles.

Wave 5's five replay logs, executable hashes, and 8,503-file snapshot
manifest revalidated against the accepted merge. It retains 250 passing
L1 and 250 passing L0 pairs, including 71 with held-out replay. The
accepted database records 4,249 L1 passes among 5,542 physical
cluster/disc pairs for the 1,182 implemented clusters. Of those, 663
clusters have L1 rows on every disc where they exist.

The current verification backlog ties 55 of the remaining pairs to the
original sealed snapshot archive: 23 Zettai and 32 Mugen 2. The revised
ranker follows the runtime's sanitized filenames, counts repeated IDs
once and avoids attributing ambiguous filenames. All 8,135 archived
snapshot hashes passed. Replay against the accepted Wave 6 binaries is
queued after the Wave 7 primary preview, with separate L0 receipts.

1. Finish Wave 7 capture, then validate the primary and supplemental receipts.
2. Track Wave 8 acceptance and the queued Wave 9 gameplay capture.
3. Complete the C06074 and scheduler gameplay controls before promoting those pilots.

The Wave 7 leaf proof returned on all 195 cases at `7602a17` and all
object, stack and global snapshots matched. GPR state matched in 45,
cycle totals in 114, and branch PCs differed in every case. The strict
fixture passed zero cases. Confirm which r2 differences affect the
declared return before changing a native or its acceptance evidence.
Hashed the five diagnostic logs and their linked binaries, then removed
138,698,752 bytes of compiler objects. The hashes verified after cleanup.

Proof revision `a13454b` reports typed returns, callee-saved registers and
the return PC separately from full guest state and exact timing. It keeps
the strict check and the production thunks. Bindings and Clang syntax
checks passed on five discs. All 195 rerun cases matched declared
returns, callee-saved registers, return PC and memory. The strict
suite still failed all 195 because of full-state differences, and
81 cases differed in cycle totals. The new receipt and binaries
are hash-verified; the first run remains under `initial-receipts`.
Pruned 515,215,360 bytes of compiler objects from the aggregate and
leaf proof lanes, then revalidated the executable and receipt hashes.

The private `check_w7_l1_union.py --require-all` audit combines primary
gameplay receipts with the Zettai map and Mugen 1 circle supplements.
It verifies each receipt's disc executable path, hash, endpoint and
lockstep results, checks the exact clean source and runtime checkouts,
counts each cluster/disc pair once, and requires all five primary runs.
Four clean primary receipts and both supplements cover 148 of
230 physical pairs. Zettai's supplemental map run reached 6,500
frames with zero mismatches and added C01501. The two Zettai captures
cover 24 of the 40 required pairs. Receipt and snapshot hashes
verified, including all 1,230 captured fixtures. Mugen 1's Circle
route reached 8,000 frames with zero mismatches. It added C01573,
bringing Mugen 1 to 31/50. Its receipt and 1,515 snapshot hashes
verified.
The entry audit reconciles 270 candidate and scenario rows with the
lockstep logs. In the clean captures each missing routine had zero
observed entries. The failed original Mugen 2 capture has the single
invoked failure, C07284. The lockstep sampler always checks the first
call. Zettai's missing C01743, C01747, C01751 and C02565 share
C01641 and the scene-factory branch of the caller graph. A stock
profile using the existing Zettai prebattle fixture and pad is queued
after the Mugen 2 recapture to identify which gaps a later route
actually reaches. It uses the pinned Wave 7 executable and records
pad input and per-entry counts without differential sampling.
Original ELF jump tables confirm that scene-factory case 2 reaches
`C01233 -> C01641` on both Zettai and Mugen 1. The twelve direct
call edges to the initializers are in
`w7-scene-factory-coverage-targets.tsv`. They provide exact entry and
callsite addresses for checking the alternate route.
Eigou 1 reached 26,000 frames with zero mismatches and covered 45 of
47 pairs. C01450 and C01604 remain unobserved. Its receipt, run log,
binary hash and trace verified. The original primary supervisor and
finalizer exited unsuccessfully because strict Wave 7 coverage is
still incomplete and the original Mugen 2 capture failed.
Eigou 1's archived stock profile also misses both callers. C01450 is
called at 0x15d3b8 through C01449. One route to C01449 uses case 0
in C01436, whose entry was absent from the profile. C01604 is called
at 0x213670 through C03811. C03748 ran 10,179 times, but its case 39
at 0x20c828 did not reach C03811. Both case indices were read from
the original ELF jump tables. See `w7-eigou1-coverage-gaps.tsv`.
The other stock dispatch tables give cross-disc targets for the
same recovery routes. Case 39 leads to C01604 on both Eigou 1 and
Mugen 2. Case 36 with nonzero C07225 a2 leads to C03738 on Mugen 2
and Eigou 2. Eigou 2 case 53 leads through C03776 to C01573.
The four case indices were checked against the original ELF words
and are recorded in `w7-mugen2-eigou2-dispatch-gaps.tsv`.
Eigou 2 reached 21,500 frames with no mismatches and covered 48 of
50 pairs. C01573 and C03738 remain unobserved. Its C07284 sample
passed with the original Eigou 2 store order and +0x14 result.
The Eigou 2 receipt and trace hashes verified.

The archived stock profile of the same 21,500-frame route also
misses both entries and their direct callers. In Eigou 2, C01573
is called at 0x14fb38 from CAngelSelector::vfn_2 and at 0x206450
from C03776. C03738 is called at 0x2079c8 when C07225 receives a
nonzero a2. The enclosing C07215 dispatcher ran 19,466 times in
the archive, without reaching C07225. These callsites distinguish a
different input route from a repeat of the current capture.

Mugen 2 reached frame 16,500 and exited 3 on one mismatch. C07284
returned 0x008f7dd4 instead of 0x008f7ddc. The raw receipt has 38
passing candidate pairs, one failure and four unobserved pairs.
The strict union excludes this run. The failing fixture, binary run
record, trace and receipt are hash-verified. Isolated fix `bbe9291`
preserves Mugen 2's swapped store order and +0x1c result while keeping
the other physical discs at +0x14. Read back all 57 instruction
words from the three original disc executables, matching the
stock listing and confirming the store order and return offsets.
Source and unit test syntax passed
on all three. The directed runtime comparison is being prepared and
the unmodified Wave 7 capture supervisor proceeded to Eigou 2.

The `w7-title-recapture` lane holds the exact corrected source and
queues only the Mugen 2 build. The supervisor verifies and replays
the single failing fixture before attempting the original 16,500-frame
route. Both new receipts are separate from the original capture. The
build waits for the slot/link unit supervisor, and gameplay waits for
the Mugen 1 recovery run. No merge was attempted.

The corrected Mugen 2 executable linked successfully and its hash is
recorded. The title patch applies cleanly to the pinned Wave 8 through
Wave 13 candidates and three frontier lanes.

The independent C07284 fixture `8b7658c` generated all three disc
bindings. The full build exposed a register helper missing from the
Wave 7 pin. Correction `24424a2` uses the pin's register representation
and puts the synthetic return PC inside its dense dispatch table.
All three directed comparisons passed with 48 cycles on each side.
The typed return, object memory, stack and saved registers matched.
The logs and executables are hash-verified in `w7-title-stock-v2.sha256`.
The corrected executable passed the archived gameplay mismatch
replay and reached 16,500 vsyncs with zero mismatches. It covered
39 of 43 Mugen 2 candidate pairs, including C07284. The four gaps
had zero observed entries in the capture. Independent L0 replay
passed those same 39 covered pairs, including eight held-out
snapshots. The source pins, game run and receipt hashes are recorded.
The coverage auditor's `--preview-title-recapture` mode combines
verified measurements for planning after the Mugen 2 recapture.
It checks the exact corrected source and runtime revisions, the
single C07284 replay receipt and the recapture executable, endpoint
and C07284 comparison. Strict acceptance still requires its own
single-revision coverage. The current preview reports 187/230.
The pinned Zettai stock prebattle profile reached 21600 vsyncs
and entered 14 of the 16 remaining Zettai gaps. The matching
lockstep route is running under `ga2-decomp-w7-zettai-prebattle-lockstep`.
For one of the two gaps left by the stock profile, C03657,
Zettai and Mugen 2 both reach C03591 from C03594 when C00361
returns nonzero for action 14. The original initialization
tables map it to the D-pad Down bit `0x40` on both discs.
A separate Zettai battle route adds Down taps and waits for
the current Zettai run's verified receipt. It skips when that
receipt already covers C03657. The other gap, C03738, uses
C07215 case 36 and nonzero C07225 a2 on Zettai, matching the
Mugen 2 and Eigou 2 condition. The Mugen 2 C01450 route uses
C01436 case 1 at the matching early call site. The original
ELF table for Eigou 1 uses case 0 at its corresponding site.
The new addresses and conditions are recorded in
`w7-zettai-mugen2-extra-routes.tsv`.

Candidate `1c4aa14` adds C03738's two conditional dispatches
and saved guest frame. The C03738 and C00618 instruction
sequences match across all five discs after resolving local
call targets. The Wave 7 generator predates the selftimed
flag, so the candidate uses the existing zero fixed-charge
mechanism and accounts for each executed JAL from the body.
The expanded stock binder and source and fixture syntax
passed on all five discs. The capped `ga2-decomp-w7-c03738-stock`
job reuses the existing leaf proof tree and has five cases per
disc: positive count, first flag, second flag, neither flag,
and null drawable. These are isolated comparisons. Gameplay
coverage for this routine still needs a route through case 36.
The first 25 comparisons matched the declared return, guest
frame and cycles. Full register comparison differed only in
the upper half of v0. The Wave 7 typed-return thunk clears
that lane. Fixture revision `b9c3012` checks the pinned thunk's
result explicitly and queues the same cases for a rerun.

The C01450 inspection found a translation error shared by Mugen 1,
Mugen 2, Eigou 1 and Eigou 2. The first taken branch-likely
stores the marker and jumps directly to the key stores. The
fallback-key match skips all three writes. The previous native
could suppress the key writes or write the marker on the fallback
match. Candidate `2059ce6` corrects both paths and updates the
directed fixture expectation. The four original ELF bodies are
word-identical. A local instruction evaluator matched the
modeled guest words, volatile results and branch state on 30,625
inputs. Five-disc binding and syntax checks passed, with C01450
bound on its four physical discs. All 28 independent stock
comparisons passed, and the logs and executables verified
against their hashes.

The original C05643 memset body is word-identical on all five
discs. C01603 and C01604 share the same original two-call
sequence on each disc. Candidate `8db0c4f` models C01604's
frame and dispatches, and C05643's 32-byte, 8-byte, and byte
fill paths and backedges. Five-disc bindings and syntax passed.
A combined isolated run at `b9c3012` is queued under
`ga2-decomp-w7-memory-gap-stock-v2`. It covers 15 two-block
clears, 45 memset cases and 25 C03738 cases. All 85 passed and
the logs and executable hashes verified after object cleanup.

The composed Wave 7 recovery source at `65b3853` combines the
C07284, C01450, C03738, C01604 and C05643 corrections and the
matching C01450 and C07284 unit expectations. Thunkgen passed.
The dedicated five-disc unit build at runtime `7602a17` passed
6,186,791 decomp checks and 761 runtime tests. Both receipt
hashes and both executable hashes verified. The composed
Mugen 2 executable linked and waits for the earlier Zettai
route. It first replays the archived C07284
failure, then captures the 16,500-vsync primary route against
the composed source. The Mugen 1 supervisor waits for that
receipt, repeats the 5,200-vsync primary route and then
extends the Circle-input route to 21,600 vsyncs. The strict
recovery auditor requires all
primary and candidate-pair receipts from that same lane and
exact source pin. It currently reports 0/230. The earlier
187/230 comes from the mixed-revision recovery preview.

Frontier candidate `27a77ef` translates C01449, the caller
that passes marker 1 to C01450. The body and call offset
match on all four physical discs. The disc-specific t0
immediates and call targets verified against the original
ELFs. Five-disc binder and source syntax passed. All 28
isolated stock comparisons passed, and log and executable
hashes verified.

Frontier candidate `f6eb226` translates the case 36 handler
C07225 and its color setup callee C03736. The original ELF
instruction bodies match after resolving the calls on their
four and five physical discs, respectively. The four-disc
case handler covers the whole-register query flag and the
signed duration conversion. The five-disc color setup covers
the doubled count and all four packed color bytes. The
stock binder and syntax passed across five discs. All 53
isolated runtime cases passed, with verified log and binary
hashes.
The Zettai prebattle lockstep is still advancing through the
movie decoder past 15,100 vsyncs. The next gameplay supervisors
remain chained behind it.

C03811's indirect construction chain is documented in the
private `C03811.md` dossier. The existing-slot and allocating
paths use the same slot layout and call sequence on all five
discs after resolving addresses. Its two remaining direct
dependencies are C00059 and C00986. Candidate `1dc3e45`
translates C06787, the Zettai and Mugen 2 initializer in the
C00986 dependency chain. It preserves the three fill calls,
the two 32-halfword arrays and the taken loop checkpoints.
Five-disc syntax and both physical stock bindings passed.
All six isolated runtime comparisons passed for Zettai and
Mugen 2, with verified log and binary hashes.

Candidate `21d5763` translates C03984 and C03994 with one body
per cluster, two disc-dependent size immediates and a guest
kind table selected by disc. All 100 isolated stock comparisons
passed on the pinned runtime with matching ABI, memory and
cycles. The proof includes every valid kind, out-of-range kinds
and alternate guest kind tables.

The save-state setup chain is now composed in candidate
`327b3fc`. C01603 and C01604 share the timed block clear,
and C01562 carries the reset checkpoints. C01579 initializes
the per-disc defaults and calls the reset and sizing routines.
C01545 composes C06787 on Zettai and Mugen 2 and the existing
C01560 on the other discs with C01579. The reset candidate
passed 45 stock comparisons, the defaults candidate passed
160, and the final wrapper candidate passed 45 with matching
ABI, memory and cycles. Hashes were verified. The integration
gate is pending. The private C00986 dossier records its 29
direct call sites. Its allocator path reaches the mapped
C00044 leaf through C00059, C00022 and C00013.

The allocator and file sound candidate `2be1236` passed all
125 isolated cases across five discs. It verifies C00044,
C06078 and C04431–C04433 with full register, memory and cycle
comparisons. C06078 includes unaligned and overlapping copy
ranges. The first run exposed a default C00044 cycle charge
and an Eigou 2 C04433 address error. Both are corrected.

Candidate `2649b9f` composes the scheduler pilot's C00005 fill
and C05810/C05811 cache-range code with the frontier. C00044
uses the pilot's existing implementation and a single exact
binding. The candidate uses explicit cycle rows on the pinned
Wave 7 runtime. All 100 isolated stock comparisons passed
across five discs, including both interrupt paths and the
unaligned and bulk fills. Integration still needs checkpoint
fiber coverage on the paired runtime.

C00013's two heap searches have regular native bindings in
candidate `4eaf064`. They share the body with the two stock
child-link loads selected by entry. The five-disc proof passed
305 comparisons for C00006, C00007, C00008, C00009, C00020
and C00021. Covered behavior includes division BREAK slots
with continued execution, raw wide a2 inputs, scratchpad
heaps, and the two split-tree update primitives. The ordinary
unit suite at that revision passed 6,186,791 checks.

The shared allocator and wrappers at `a9289c4` passed 510
directed stock comparisons across all five discs at runtime
`7602a17`. The receipts cover C00013, C00022, C00059, C00061,
C05671 and the heap dependencies. Both split directions,
parent-heap redirects, aligned and unaligned labels, optional
fills and statistics matched in the directed cases. All 60
receipt files passed checksum verification. The gameplay gate
is pending.

The shared C00011 coalescing candidate `1ef2db3` passed 45
directed comparisons across five discs, plus 90 for C00008
and C00005 on the same runtime. The fixtures cover both
neighbors, either neighbor, neither neighbor, and debug fills.
The rerun fixed a build dependency that kept timing edits to
`cycles_accepted.tsv` from regenerating the ABI wrappers.
The 15 receipt files passed checksum verification. The
gameplay gate is pending.

Candidate `6b84206` composes the C00014 release routine and
C00024 wrapper. All 255 directed comparisons passed across
the five discs, including 50 for C00014 and 30 for C00024.
The fixtures cover padded headers, sibling traversal, allocation
accounting, the timer return, and the secondary-heap tail.
The first run found a missing COP1 peak comparison on the
zero-usage branch. The corrected proof matches the guest
registers, memory and cycles. The gameplay gate is pending.

The C00048 repalloc initializer at `5048728` passed the
200-case follow-up across five discs. Its ten cases cover
allocation success and exhaustion. The retry uses the stock
32-bit spill and preserves the neighboring stack word. Existing
range cleanup after a call checkpoint remains unexercised.
Both sets of proof checksums passed. The private wrapper dossier
records that C00026 and C00024 match instruction for instruction
within each disc and that C00023 changes only t2 in C00022.

Candidate `ff20155` adds C00023, C00025, C00026, C00060 and
C04484. The two allocation tails share one body, and C00024
and C00026 share their release body. All 265 directed
comparisons passed at runtime `7602a17`, including 85 cases
for the five new entries. The counted allocation cases cover
success, exhaustion and 32-bit wraparound. All 45 receipt
files passed checksum verification. The gameplay gate is pending.
The private C05642 and C06134–C06138 dossiers record the
remaining memmove register and timing work for the shared
insertion family.

The C05642 memmove candidate `8d658fe` matches guest
registers and charges the stock copy-loop checkpoints. Its
60 comparisons cover backward and forward overlap, zero bytes,
alignment and mixed-width copies on all five discs. All 160
cases in the proof batch passed and its checksums matched.

Candidate `cbd5456` shares one insertion body for C06134
through C06138, with each entry selecting its allocation label.
The 100 insertion comparisons cover spare capacity, empty
descriptors, a middle insert that reallocates and frees the
old buffer, and append to a full buffer. The composed
300-case proof passed across five discs with matching
registers, memory and cycles. All 45 receipts passed checksum.
The gameplay gate is pending for these candidates.

Candidate `7a29c06` brings the shared four-byte insertion
body to 18 clusters. The stock proof resolves the registered
entry on each disc and verifies that only the allocation label
and source file operands differ within each disc. All 560
comparisons passed, including 360 across the 18 insertion
entries, and all 110 receipt checksums matched. The gameplay
gate is pending.

Candidate `af193dd` composes five conditional deletion wrappers,
the C00063 allocation-direction selector, and the C00235
reference cleanup with the shared heap. All 210 directed
comparisons passed on five discs, including 25 for reference
cleanup. C00235 covers live references, final release of the
record and its three buffers, and missing buffers.

Candidate `9fa9437` adds stock timing and register behavior
to C05641 memcpy and translates C00017 pool expansion. All
275 directed comparisons passed, including 65 memcpy cases
and 15 pool cases across five discs. The pool checks cover
all 103 entries, the splice to the previous head, and exhaustion.
The checksums for both batches passed. Gameplay acceptance
remains pending. The C06172/C06174/C06343 dossier records
the shared tree insertion callers for the verified copy routine.

Candidate `6302663` adds list node insertion C00422, counted
record initialization C03500, owned-pointer cleanup C00797
and indexed release C00219. All 195 directed comparisons
passed across five discs, including 60 for the new entries.
The exhausted allocation fixtures compare the original writes
to low guest RAM. The indexed fixtures check the per-disc
record table, reference count and wide out-of-range argument.

Candidate `0f249e6` adds C00662 embedded record teardown
and C03209 range teardown. The 160-case follow-up passed on
five discs, including 30 cases for the two new entries. It
covers the empty range, multiple elements, and release of the
owner after the buffer. The 85 receipt files from both batches
passed checksum verification. The gameplay gate is pending.
The C06411/C06412/C06414 dossier records the common range
copy body and the 36-byte Eigou 1 variant.

Candidate `d404811` adds C06411, C06412 and C06414.
All 240 directed comparisons passed on the five discs,
including 90 for the three copies. The fixtures exercise
unaligned elements, repeated copies, empty ranges, and
the original low-RAM writes during exhaustion. Eigou 1
preserves the multiply result and copies the extra word
in its 36-byte elements.

Candidate `f65a63a` composes C06415 and C06416 with the
verified inner copy. All 235 follow-up comparisons passed on
five discs, including 60 for nested copies. The fixtures check
both descriptor levels and every copied byte, with coverage
of empty ranges, null destinations and exhausted allocation.
All 65 receipt files from both batches passed checksum
verification. These candidates still need the gameplay gate.
Candidate `59bad54` composes C06407 and C06421 with the
C06422 copy, C01802 teardown and C00062 release entry.
The first run isolated 20 C06422 failures to its final branch
address. After the fix, all 160 directed comparisons passed
on five discs with zero cycle mismatches. This includes 100
cases for those five entries and 60 for previously tested
copies. All 70 receipts from the two runs passed checksum
verification. The assignments cover self-assignment,
capacity reuse, reallocation and allocator exhaustion. An
instruction review identified an earlier s2 update at the
shortening-path loop checkpoint on the four 32-byte discs.
Candidate `d537e9d` moves that update into stock order, and
its follow-up passed all 160 directed cases again. All 105
receipt checks passed before and after retiring the build objects.
The private C06410/C06423 dossier maps the next shared
assignment callers. The gameplay gate is still pending.

Candidate `4af038f` adds C06410 owned-range assignment and
C06423 repeated nested assignment. All 195 directed
comparisons passed on five discs with zero cycle mismatches.
The 50 cases for the new entries include self-assignment,
empty and shortened ranges, growth within capacity with
a nonempty child payload, reallocation, exhausted
allocation and repeated assignment to separate buffers.
The other 145 cases cover the shared copy, release and
assignment dependencies. All 40 proof receipts passed
checksum verification before and after build-object cleanup.
The gameplay gate is still pending. The private C06406/C06409
dossier maps their insertion paths and scheduler checkpoints.

Candidate `3772773` adds counted insertion C06406 across
all five discs. Its seven cases per disc cover zero count,
end insertion, an aliased source, both in-place shifting
paths, reallocation, exhaustion and a nonempty child payload.
The first run isolated a caller-visible t1 mismatch to Eigou 1
on the empty temporary-copy path. The follow-up passed all
210 comparisons with zero cycle mismatches, including 35
for C06406 and 175 dependency checks. All 80 proof receipts
verified before and after build-object cleanup. The gameplay
gate remains pending. The private insertion dossier maps
C06409's nested destruction and the remaining direct-call
dependencies of C01805 and C01808.

Candidate `4815c6c` adds C06409 counted insertion of nested
owned descriptors. All 265 directed stock comparisons passed
on five discs with zero cycle mismatches. The 40 C06409 cases
cover aliased input, in-place moves, allocator exhaustion, an
owned child with a payload, and old child destruction during
reallocation. The other 225 checks exercise insertion, copy,
assignment and teardown dependencies. All 45 proof receipts
verified before and after cleanup. The gameplay gate is still
pending. The private insertion dossier maps the remaining
C06418/C06404 and tree insertion dependencies.

Candidate `0359957` adds C06404 plain-record insertion and
C06418 range fill across all five discs. C06419 and C06422
share a body after their instruction words matched on every
disc. C06420 preserves stock register state and checkpoints
for nested callers. All 220 directed comparisons passed
without cycle mismatches, including 55 cases for the two
new entries and 60 for C06419, C06420 and C06422. The
remaining cases cover dependent insertion and release.
All 40 proof receipts verified before and after build-object
cleanup. The gameplay gate is still pending. The private
plain-record dossier maps C01803, whose missing direct
callee was C06404.

Candidate `d42c13b` verifies guest state and scheduler
checkpoints for C01803 dependencies C00262, C05673 and
C06405, including the C06541 duplicate map-lookup entry.
The first run isolated 15 timing differences to C00262's
successful backward edge. After charging that checkpoint,
all 285 directed comparisons passed on five discs with zero
cycle mismatches. This includes 140 cases for the lookup and
string-length routines and 145 dependency controls. All 70
proof receipts verified before and after build-object cleanup.
The private C01803 dossier records its configuration keys,
the remaining parser ABI work and the caller's two record
layouts. The gameplay gate is still pending.

Candidate `a22b725` preserves the guest call state for
C00238 named-key lookup and the C05508 64-bit multiply used
by numeric parsing. All 215 stock comparisons passed across
five discs without cycle mismatches. The 65 cases for those
two routines cover a deliberate hash collision, missing and
empty sections, and products that exercise both HI/LO register
pairs. All 30 binary/log proof receipts verified before and
after build-object cleanup. The private parser dossier records
the remaining quotient, remainder and guest strtol work.
The gameplay gate is still pending.

Candidate `f340504` replaces the C06055 unsigned quotient
fastpath with the stock guest register effects and the
divide-by-zero breakpoint. Candidate `e94c2cb` adds narrow
and wide divisor cases that require two corrections to a
trial digit, and a case requiring the final wide-product
correction. All 250 directed comparisons passed across
five discs with zero cycle mismatches, including 140
C06055 cases and 110 dependency controls. All 40 proof
receipts verified before and after build-object cleanup.
The private parser dossier maps the remaining C06056
remainder and guest strtol work. Gameplay verification
is still pending.

Candidate `8645268` replaces the C06056 remainder
fastpath with the original guest stack and breakpoint
effects and shares trial-digit correction with C06055.
All 365 directed comparisons passed on five discs.
Candidate `34dfab1` adds the guest C05679 numeric parser
and C05680 wrapper. Its 505 comparisons passed on five
discs with zero cycle mismatches, including 140 parser and
wrapper cases for signed bounds, overflow, errno, end
pointers and base prefixes. All 50 binary/log receipts
verified before and after cleanup. The private C01803
dossier maps its next C00241/C00263 callers. Gameplay
verification is still pending.

Candidate `e7fcad6` adds the shared unsigned C05681 parser and
C05682 reentrant tail wrapper. The stock bodies match across all
five discs after masking address relocations. The 180 unsigned
comparisons cover the exact maximum, one above it, continued
digit consumption after overflow, negative modulo results, radix
prefixes and null end pointers. The 505 signed parser and helper
regressions also pass at runtime `7602a17`, for 685 comparisons
total. The shared source retains the unsigned quotient-first
call order, stack sign flag and raw guest register effects.
Gameplay verification remains open.

The proof lane reclaimed 177 MiB of build objects. All 180
manifest receipts from this batch and five predecessor suites
verified against their original logs and executables before and
after cleanup. The private decimal-parser dossier maps the next
bigint dependencies, including the two call-free bit scans.

Candidate `e2b3637` adds the exact guest scratch register and
return state to the existing C05711/C05712 bit scans. Both
stock routines match byte for byte across the five discs.
All 1,125 comparisons passed at runtime `7602a17`, including
400 direct bit-scan comparisons and 725 bigint comparison,
parser and arithmetic regressions. The direct cases exercise
every bit position, zero, mixed words and the guard words
around the trailing-zero routine's in-place update. The typed
callers retain their established interface. Gameplay validation
of the changed guest entries remains open.

The lane reclaimed 178 MiB of build objects. All 235 receipts
verified against their logs and linked executables before and
after cleanup. The private bigint allocation dossier maps
C05728's payload clearing and the C05707 freelist paths.

Candidate `377e5c4` composes C00241 and C00263 with the
guest parser and named lookup. Across the five discs, all
295 stock comparisons passed without cycle mismatches.
The 90 direct reader comparisons cover missing and empty
keys, list limits and malformed values, signed bounds, and
overflow. All 30 binary/log receipts verified before and
after removing 171 MiB of build objects. The private
C01803 dossier maps the loader's calls and record layouts,
including the 36-byte Eigou 1 variant. The candidate awaits
gameplay verification.

Candidate `1d1e3a9` translates C01803, the indexed record
loader. Its shared body handles both the 32-byte layout and
Eigou 1's 36-byte layout. All 235 stock comparisons passed
on five discs with zero cycle mismatches. The 35 direct
loader cases exercise range shrink, in-place growth and
reallocation, negative, found and missing tree keys, and
empty, absent and multiple strings. All 30 binary/log
receipts verified before and after removing 173 MiB of
build objects. The private C01805 dossier maps the numbered
section caller and its remaining guest stdio dependencies.
The candidate awaits gameplay verification.

Candidate `3197e77` supplies guest section open/close,
reentrant stdio initialization, locale table access,
binary64 classification and exponent output. Earlier
comparisons exposed a table cursor lost on a section
hash mismatch and a missing NaN scratch register write.
The corrected build passed all 320 stock comparisons
on five discs with zero cycle mismatches, including 240
direct cases for the nine routines. All 140 receipts
from the three runs verified before and after removing
264 MiB of build objects. The private C01805 dossier
records the remaining formatting and stdio dependencies.
The candidate awaits gameplay verification.

Candidate `21ec61d` composes C05549 and C06061 with the
guest C05605 unpacker, aligns C05549 and C06062 with the
later Wave 11 bindings, and makes C05718's bigint compare
guest-exact. All 465 stock comparisons passed on five
discs with zero cycle mismatches, including 325 direct
cases. The five ELFs confirm the NOP delay slots that
leave the unequal-length register and return metadata
unchanged. All 115 receipts from the three runs verified
before and after removing 270 MiB of build objects.
The private C05652 dossier maps the next allocator
wrapper over Wave 11's sbrk closure. The candidate
awaits gameplay verification.

Wave 11 candidate `6462b3d` composes C05652, the
reentrant sbrk wrapper, with C05801 and the guest
kernel at runtime `85f1de0`. All 90 generated-stock
comparisons passed on five discs, including 60
wrapper cases. The cases verify both EIE states,
exact heap end, overflow, shared and separate
errno state, equal guest paths and cycle counts.
Five binary/log receipts verified before and after
removing 157 MiB of build objects. The existing
C05801 proof binaries retained their hashes, and
the proof lane was restored to `609c6aa`. The private
C05628 dossier maps top-chunk trimming through the
new wrapper and allocator lock. The candidate awaits
gameplay verification.

Wave 11 candidate `dea0b44` composes C05628 top-chunk
trimming with the reentrant sbrk and heap-lock closures.
All 30 generated-stock comparisons passed on five
discs. They matched guest state, allocator metadata,
errno, semaphore state and cycle counts on skip,
disjoint break, release and both failure paths. A
guest TLB mapping gives the wraparound repair fixture
a real RAM page. All 15 relevant proof receipts
verified after removing 187 MiB of compiler objects.
The existing sbrk proof binaries retained their hashes
and their source lane was restored to `609c6aa`.
The private C05627 dossier maps the free/coalescing
caller. The trim candidate awaits gameplay verification.

Wave 11 candidate `7141258` composes C05627 free
and coalescing with the heap lock and top-chunk trim
closures. All 90 generated-stock comparisons passed
across five discs with equal register state, guest
memory and cycle counts. The fixtures cover null free,
top merges and trim, both directions of coalescing,
sentinel links, and empty and sorted bin insertion.
The five source ELFs differ only at relocated words
in this routine. All 15 receipts from the free, trim
and reentrant sbrk proofs verified before and after
removing 159 MiB of compiler objects. The previous
sbrk proof binaries retained their hashes and their
source lane was restored to `609c6aa`. The private
C05639 dossier maps the heap-growth caller. This
candidate awaits gameplay verification.

Wave 11 heap-growth candidate `9eb6c6f` passed all 40
C05639 generated-stock comparisons at runtime `85f1de0`.
The tests compare register state, guest memory and cycle counts
across five discs. They cover contiguous and noncontiguous
growth, initial and correction failures, first allocation and
old-top fencing. The first run found that a tiny old top
returns before updating the high-water marks. The corrected
implementation matches that early return on all five discs.
The five original executables differ only at relocated words
in C05639 and its C05640 caller. The private C05640 dossier
maps the allocator paths, call sites and loop checkpoints.

All 25 receipts from the allocator proof lane and five baseline
sbrk executables verified before and after removing 328 compiler
objects, freeing 190 MiB. The reusable source checkout returned
to `609c6aa`. Gameplay verification remains open.

Wave 11 allocator candidate `afea846` implements C05640
over the same heap lock, growth and free closures. Its 80
generated-stock comparisons passed at runtime `85f1de0`.
The five-disc proof compares raw registers, guest stack,
heap memory, allocator words and cycle counts. It covers
exact bin hits, ordered residual insertion, bitmap skips
and stale bits, top splitting, growth, exhaustion and a
full lock release. The first fixture batch incorrectly
expected shared errno to clear without a call to sbrk.
The corrected expectations preserve the seed on those paths.

All 35 allocator proof receipts and the five baseline sbrk
executables verified after removing 338 compiler objects
and freeing 193 MiB. The proof checkout returned to
`609c6aa`. The private dossiers map the C05637 default-reent
allocator wrapper, C05621 record table and C05653 buffer
initialization. C05640 still awaits gameplay verification.

Wave 11 caller candidate `f7bd3dc` adds C05637
default-reent allocation and C05653 lazy buffer initialization.
Forty generated-stock comparisons passed on five discs at
runtime `85f1de0`. They cover recursive locking, semaphore
acquire and release, growth and exhaustion, and all three
buffer outcomes. The failure fixture checks that C05801
writes the error into the default reentrant record when
D01233 points there, while the shared errno word stays zero.
The buffer test checks the 32 zeroed words and guard words.
Gameplay verification remains open.

The 45 allocator proof receipts and five baseline sbrk
executables verified before and after freeing 194 MiB of
compiler objects. The proof checkout returned to `609c6aa`.
The next private dossiers describe the C05638 free wrapper
and C05654 signal-handler slot exchange. ELF comparison
confirmed they differ only by relocations across five discs.

Wave 11 candidate `1b3784c` adds C05638 default-reent
free and C05654 signal-handler slot exchange. The five-disc
directed suite passed all 90 generated-stock comparisons
at runtime `85f1de0`, including 50 for the two new functions.
It covers null free, retained and released locks, free-bin
insertion and top coalescing. It also covers existing table
updates at indices 0 and 31, invalid numbers, lazy allocation
and exhaustion. The signal fixture checks neighboring words
and the previous handler return. Gameplay verification remains
open.

All 50 allocator proof receipts and five baseline sbrk binaries
verified after removing 283 compiler objects and freeing 162 MiB.
The proof checkout returned to `609c6aa`. The private C05643
dossier records the guest register and checkpoint effects needed
to compose memset with the C05621 record-table caller. Its 192
stock bytes match across all five discs.

Wave 11 candidate `523885a` adds C05621 record-table
allocation and a guest-register implementation of the C05643
memset it calls. It preserves the existing typed memset entry
used elsewhere. The five-disc suite passed all 145 generated-stock
comparisons at runtime `85f1de0`. The standalone fills cover 12
lengths with aligned and unaligned destinations, guard bytes and
both halves of the guest registers. The table cases cover empty
tables, populated tables, 32-bit count wraparound and exhaustion.
They match the stock return, guest memory and cycle counts.
Gameplay verification remains open.

The 55 allocator proof receipts and five baseline sbrk executables
verified after freeing 162 MiB of compiler objects. The proof lane
returned to `609c6aa`. The private C05622 dossier maps how its
caller reserves a record and uses C05624 for initial stdio setup.
The five C05622 ELF bodies differ only at the two JAL targets.

Wave 11 candidate `c62fd33` adds C05622 stream-record
reservation with guest-register paths for C05624 stdio setup and
C05620 record initialization. The existing typed entries retain
their current callers. All 180 directed comparisons passed at
runtime `85f1de0` across five discs. The 35 stream-specific cases
cover first-use stdio setup, inline and linked reuse, allocation
after the linked table is full, an empty header and heap exhaustion.
The other 145 comparisons repeat the record-table and memset proof.
Gameplay verification remains open.

All 60 proof receipts and the five baseline sbrk executables
verified after freeing 163 MiB of compiler objects. The reusable
proof checkout returned to `609c6aa`. Private disassembly notes
map the next C05634 stream-buffer path and its C05630 status helper.
The C05802 and C05803 stock leaves match byte for byte across
all five discs.

Wave 11 candidate `5780ccd` adds C05634 stream-buffer setup
and its guest-register descriptor status path through C05630.
The five-disc suite passed all 205 generated-stock comparisons
at runtime `85f1de0`. The 25 new cases cover the embedded buffer,
a negative descriptor, the normal character-device status path,
the tty flag, and allocation refusal with and without a descriptor
query. That query clears the same shared errno word used by sbrk.
The other 180 comparisons repeat the stream-reservation, table
allocator and memset proof. The typed SDK entries retain their
current callers. Gameplay verification remains open.

All 70 proof receipts and five baseline sbrk binaries verified
after freeing 199 MiB of compiler objects. The proof checkout
returned to `609c6aa`. The private C06056 dossier maps the
unsigned-remainder path needed by aligned allocation, including
its normalization table addresses and values on all five discs.

Wave 11 candidate `192bd82` reproduces C06056 unsigned
remainder for nonzero divisors at guest-register boundaries.
All 920 generated-stock comparisons passed across five discs
at runtime `85f1de0`, including 32-bit and 64-bit divisors.
They match the arithmetic result, guest stack, raw GPRs, HI/LO
and cycle counts. The registered fast path still handles its
existing callers and divide-trap policy.

Composition `8100b79` adds C05636 reentrant aligned allocation
and its C05635 default-reent wrapper. All 40 directed comparisons
passed across five discs. The tests cover the malloc tail, an
already aligned payload, leading and trailing splits, the extra
advance past a short leading fragment, larger alignment and
failure with lock release. The five original bodies differ only
in address and transfer relocations. Gameplay verification
remains open.

All 80 proof receipts and the five baseline sbrk binaries
verified after freeing 164 MiB of compiler objects. The proof
checkout returned to `609c6aa`. The next private dossiers map
C05694 stream write setup and C05698 mode parsing.

Wave 11 candidate `b7ebb36` adds C05694 stream write setup and
C05698 stream mode parsing. All 295 directed comparisons with
generated stock passed across five discs at runtime `85f1de0`.
The 90 new comparisons cover the read-only failure, pushback
release, all three buffering modes, descriptor fallback, and the
mode flags and invalid-mode error branch. The final run captures
the full nested stack on failure and checks a third-position
plus after an unrecognized modifier. The other 205 comparisons
repeat earlier stdio and allocation cases. Gameplay verification
remains open.

All 90 proof receipts and five baseline sbrk binaries verified
before and after freeing 200 MiB of compiler objects. The proof
checkout returned to `609c6aa`. The next private dossier maps the
reentrant file open, seek and close stubs and their callbacks.

Wave 11 candidate `991b8b8` covers seven shared stdio routines.
It adds the reentrant open, seek and close wrappers, two leaf
stubs, and the stream seek and close callbacks. The 50 directed
comparisons with generated stock passed across all five discs
at runtime `85f1de0`. They cover three errno pointer relationships,
signed descriptors, cache invalidation and close tail transfer.
The first run isolated a wrong return PC in the seek callback.
The final run matches the JR address, full register state, stack,
memory and cycles. All seven original bodies match across the discs
after masking only address relocations. Stock seek always fails,
so the success branch has no reachable stock fixture. Gameplay
verification remains open.

The lane reclaimed 184 MiB of build objects. All 100 proof
receipts and five baseline sbrk executables verified before and
after cleanup. The proof checkout returned to `609c6aa`.
The next private dossier maps the two remaining stream callbacks,
their deeper I/O dependencies and the call-free C05831 ring pop.

Wave 11 candidate `b510e07` adds C05830 and C05831, the shared
byte ring's write and read cursor routines. Each stock body
matches byte for byte through its return delay slot on all five
discs. On runtime `85f1de0`, all 120 directed stock comparisons
passed. The 70 new comparisons cover cursor advance and exact
wrap, signed count transitions, 32-bit address wrap, and the
other cursor and payload staying intact. The other 50 repeat
the stdio file-wrapper and callback cases. Gameplay verification
remains open.

The lane reclaimed 158 MiB of build objects. All 105 proof
receipts and five baseline sbrk executables verified before and
after cleanup. The proof checkout returned to `609c6aa`.
The private transport dossier maps C05835's initialization,
all five sets of packet and control addresses, the runtime's
Deci2 call boundary, and the two pending read-loop checkpoints.

Wave 11 candidate `95b0189` brings C05829 ring initialization
into exact guest register and return state and exercises native
C05831 from the stock C05834 read loop. The 50 directed
comparisons passed on five discs at runtime `85f1de0`: ten for
initialization and forty for reading. Those checks cover signed
lengths, CR/LF termination, cursor wrap, and an initially empty
ring that receives a byte after the real +0x48 scheduler resume.
Stock and hybrid runs agree on output, ring state, registers,
stack bytes and cycles. The rerun includes the split stock
blocks beyond that resume. C05834 itself still uses stock code
and the gameplay gate remains open.

The lane reclaimed 187 MiB of build objects. All 110 proof
receipts and five baseline sbrk executables verified before and
after cleanup. The proof checkout returned to `609c6aa`.
The private read-resume dossier records the forced wait fixture
and the separately registered continuation addresses.

Wave 11 candidate `ea4617f` adds C05728 reentrant calloc and
C05707 bigint allocation. Both original bodies match across
the five discs after masking the relocated call targets.
All 215 directed comparisons passed at runtime `85f1de0`.
The 70 new comparisons cover the real allocator's short
spans and larger memset path, freelist reuse, new table and
node allocation, and failure at each allocation site. They
compare guest registers, HI/LO, stack, heap, errno and cycle
counts. The other 145 comparisons repeat the earlier table
allocation and memset checks. Gameplay verification remains
open.

The proof lane reclaimed 163 MiB of build objects. All 115
receipts and the five baseline sbrk executables verified
before and after cleanup. The proof checkout returned to
`609c6aa`. The next private dossier maps the _i2b, _multadd
and _s2b call sites and remaining dependencies.

Wave 11 candidate `71786c3` adds C05714 one-word bigint
construction and C05709 multiply-add. The stock bodies share
their instructions across the five discs after masking direct
call relocations. The growth path uses exact C05641 memcpy
and C05708 freelist effects. The 250 directed comparisons
passed at runtime `85f1de0`, including 35 new cases for
construction, limb carry, growth through fresh allocation
and growth through a reused node. The other 215 repeat the
prior allocation and memset checks. Gameplay verification
remains open.

The lane reclaimed 165 MiB of build objects. All 120 proof
receipts and five baseline sbrk executables verified before
and after cleanup. The proof checkout returned to `609c6aa`.
The private Bigint builder dossier maps the next _s2b calls.

Wave 11 candidate `f6d5387` adds C05710 decimal-digit Bigint
construction and C05722 binary64-to-Bigint conversion. The
original routines match across all five discs after masking
the verified relocated call targets. All 320 comparisons
passed at runtime `85f1de0`. The 70 new comparisons cover the
decimal-point transition, the capacity-search and digit-loop
checkpoints, cached-node reuse, and normalized and subnormal
binary64 values. They check both output exponent and bit width
as well as limbs, memory, guest registers and cycles. The other
250 comparisons repeat the allocator and Bigint builder proofs.
Gameplay verification remains open.

The proof lane's compiler objects and temporary worktree
were removed. All 125 proof receipts and the five baseline
sbrk executables verified after cleanup. The proof checkout
returned to `609c6aa`. The private Bigint product and shift
dossier maps the C05715 and C05717 paths.

The directed stock proof for C05715 (_multiply) and C05717 (_lshift)
passed at candidate `8ed1902` on runtime `85f1de0`. It ran 385
comparisons across five discs, including 65 new cases. Both retail
bodies match across all five discs after normalizing the three
checked call targets. The comparisons cover both multiply units,
carry and trim loops, zero fill, capacity growth, and the shift
operand's return to the free list. The first run matched retail
guest state but needed a fixture correction for a no-carry shift.
The candidate awaits gameplay verification. C05716 (_pow5mult) is
the next Bigint dependency. Cleanup reclaimed 168 MiB of build
objects. All 130 proof receipts and the five baseline binaries
verified after cleanup.

The directed stock proof for C05716 (_pow5mult) passed at candidate
`bdbb5e1` on runtime `85f1de0`. It ran 430 comparisons across the five
discs, including 45 new cases. The retail instruction bodies match
after normalizing five resolved call targets and the factor-table
address. The cases cover all three small factors, zero exponent,
allocation and reuse of cached powers, and release of replaced
accumulators. The candidate awaits gameplay verification. The next
Bigint dependency is C05719 (__mdiff), which needs the exact guest
effects of the established C05718 comparison. Both original bodies
have been checked across all five discs. Cleanup reclaimed 168 MiB
of build objects and preserved 135 proof receipts and the five
baseline binaries.

C05719 (__mdiff) passed its directed stock proof at candidate
`e52adda` on runtime `85f1de0`. The 475 comparisons across five discs
include 45 new cases. They cover equality, unsigned ordering, operand
swaps, halfword and multiple-limb borrow, leading-zero trimming, and
cached allocation. The candidate preserves the existing typed C05718
entry and reproduces the nested guest comparison effects for C05719.
It awaits gameplay verification. The retail _strtod_r and _dtoa_r call
maps now agree across the five discs at 73 and 101 direct call sites
respectively. The next exact nested dependency is C05720 (_ulp).
Cleanup reclaimed 169 MiB of build objects. All 140 proof receipts and
the five baseline binaries verified after cleanup.

C05720 (_ulp) and C05721 (_b2d) passed their nested guest effects
proof at candidate `3c1ac93` on runtime `85f1de0`. The 645 comparisons
across five discs include 170 new cases. They cover both input signs,
normal and subnormal spacing, and Bigint normalization across one to
three limbs. The first run exposed a scratch-mask mismatch on six
_ulp cases per disc; the corrected run matches the returned bits,
registers, memory, and cycles in every case. The typed entries remain
available to their existing callers. The candidate awaits gameplay
verification. The next exact dependency for _ratio is the binary64
division path. Its three retail call sites, pack/unpack bodies and
canonical NaN record addresses have been checked across all five
discs. Cleanup reclaimed 170 MiB of build objects and preserved 145
proof receipts and five baseline binaries.

C05546 (__divdf3), C05604 (pack_d) and C05723 (_ratio) passed their
nested guest effects proof at candidate `8407f3c` on runtime `85f1de0`.
The 795 comparisons across five discs include 150 new cases. They
cover both signed zeros, overflow and underflow, finite quotient
checkpoints, NaN payloads, and either Bigint exponent-scaling path.
The typed entries remain available to their existing callers. The
candidate awaits gameplay verification. The remaining softfloat call
map for the decimal parser is checked across the five discs, with
C05548 and C05547 next after their exact guest dependencies. Cleanup
reclaimed 171 MiB of build objects and preserved 150 proof receipts
and five baseline binaries.

Wave 7 Zettai prebattle lockstep reached 21,600 vsyncs and verified
all 14 profiled gaps. Combined with the earlier Zettai routes, 38 of
40 candidate pairs pass; C03657 and C03738 remain. The prebattle
snapshot manifest verified all 2,264 original dumps, including 570
held out. Isolated replay is still pending for this capture. The
queued Zettai battle route started on the Wave 7 pin. The mixed-source
coverage preview now reports 201 of 230 passing pairs. The strict
original-pin audit still reports incomplete at 162 of 230. Fixed the
preview auditor's exit status on a report with valid receipts and
remaining coverage gaps.

C05547 (__cmpdf2), C05606 (fpcmp_parts) and C05548 (__floatsidf)
passed exact nested guest checks at candidate `d7ecff4` on runtime
`85f1de0`. All 935 comparisons across five discs passed, including
140 new cases. They exercise IEEE class ordering, signed zeros,
exponents and fractions, signed-word conversion, the direct minimum
integer return, and full-register input edge cases. Division and
comparison share the same guest unpack frame. The existing typed
entries are available to their callers. Gameplay verification is
pending. The next shared decimal dependency is C05542 with C05543
and C05544. Their retail bodies and call targets match across five
discs after normalizing the NaN record address and the calls.
Cleanup reclaimed 172 MiB and preserved 155 proof receipts plus five
baseline binaries.

The Zettai prebattle replay supervisor is queued after the active
Wave 7 gameplay chain. Its preflight selected all 14 new passing
pairs from the sealed zD capture against the zA and zC baselines
and checked the snapshot manifest. The replay and its corrupt
controls still need to run. The supplemental Zettai battle route
zE reached 25,200 vsyncs and sealed 2,485 snapshots, including 622
held out. All snapshot hashes verified. This route produced no
lockstep sample for its targeted pair C03657.

The composed Wave 7 revision `65b3853` now has Zettai
supplemental captures queued behind its primary runs. The
supervisor checks the primary receipt before running the
map, prebattle and battle routes as needed. It checks the
source, runtime, executable and input hashes, verifies
each endpoint and seals the replay snapshots. It stops when
all 40 Zettai pairs have passed on the composed revision.
Preflight passed, and a missing primary receipt stopped the
supervisor before it created any capture artifacts.

The corrected Wave 7 isolated replay now waits for the
composed captures to finish. It requires full checked L1
coverage on a disc before replaying that disc. It stages
only manifested candidate snapshots, checks their hashes,
and runs two corrupt controls per replayed snapshot. The
receipt must account for both controls and match the
visible and held-out counts for every candidate. Preflight
confirmed all 230 pairs and staging verified 37 archived
Zettai snapshots. Negative tests rejected an altered
snapshot, a wrong-disc manifest and missing composed
captures. The corrected binaries still await live replay.

C05542 (_fpadd_parts), C05543 (__adddf3) and C05544 (__subdf3)
passed their nested guest proof at candidate `b173768` on runtime
`85f1de0`. All 1,075 comparisons across five discs passed, including
140 new ones for NaN payloads, signed zeros, infinity, cancellation,
carry, underflow, and alignment across the 63- and 64-bit boundary.
The exact unpack helper serves division, comparison, addition and
subtraction. The typed entries remain available. The candidate
awaits gameplay verification. The next decimal dependency is
C05545 (__muldf3), whose seven call sites and NaN address have been
verified against all five retail bodies. Its C05508 integer
multiply callee is byte-identical across the five discs. Cleanup
reclaimed 173 MiB and preserved 160 proof receipts and the five
baseline binaries.

C05508 (__muldi3) and C05545 (__muldf3) passed their nested guest
proof at candidate `9e2c495` on runtime `85f1de0`. All 1,220
comparisons across five discs passed, including 145 new cases.
They cover both multiply units, 64-bit product truncation, carries,
binary64 classes and both normalization directions, including
results that distinguish retail truncation from host rounding.
The typed entries remain available, and the shared unpack helper
now also serves the multiplication frame. The candidate awaits
gameplay verification. All four original integer conversion bodies
C06057, C06058, C06059 and C06061 have been checked across the five
discs and their dispatch maps agree. Cleanup reclaimed 174 MiB and
preserved 165 proof receipts and five baseline binaries.

C06057 (__floatdidf), C06058 (__fixunsdfdi), C06059 (__fixdfdi)
and C06061 (dptoul) passed their nested guest effects proof at
candidate `2c91ef5` on runtime `85f1de0`. All 1,390 comparisons
across five discs passed, including 170 new cases. They cover the
signed conversion's tail jump, 32- and 64-bit boundaries, fraction
truncation, saturation, NaNs, and signed zeros. The typed entries
remain available. The candidate awaits gameplay verification.
For C05677 (_strtod_r), all five copies now have checked retail
table addresses, five leading-byte switch destinations, and 17
resume sites. Its table reads and call offsets can guide one shared
parser translation. Cleanup reclaimed 175 MiB and preserved all
170 proof receipts and five baseline binaries.

C05677 (_strtod_r) has a shared decimal scanner at private candidate
`b3794eb` on runtime `85f1de0`. Its directed proof passed 1,525
comparisons across five discs, including 135 new scanner cases.
For significant digits the proof compares the live frame and
registers at the +0x400 arithmetic handoff. Zero and empty inputs
exercise the original return boundary. Coverage includes signs,
leading and trailing zeroes, exponent rollback and clamping, and
the two digit accumulators. The initial proof adapter restored the
outer stack too early and a fixture expected one extra significant
digit. The corrected proof matched retail. The scanner has no
registered native entry yet. Arithmetic scaling, Bigint correction,
the wrapper, and gameplay verification remain. Cleanup reclaimed
179 MiB and preserved 175 proof receipts and five baseline binaries.

C05677 (_strtod_r) now has a shared initial decimal approximation
and scaling path at private candidate `3c4d6e3` on runtime
`85f1de0`. The directed proof passed 1,650 comparisons across the
five discs, including 125 new scaling cases. It compares the live
registers and frame at +0x7a0, including the approximation passed
to Bigint correction. The overflow and underflow fixtures compare
the final return, endpoint, and guest errno; they cover the last
tiny-factor retry and the smallest subnormal. The scanner cases
still stop at +0x400. The Bigint correction, wrapper, and gameplay
gate remain open. Cleanup reclaimed 180 MiB and preserved 180
proof receipts and five baseline binaries.

C05677 (_strtod_r) now has a shared first Bigint correction
comparison at private candidate `dc7a492` on runtime `85f1de0`.
All five discs passed 1,775 directed stock comparisons, including
125 new invocations of the correction suite. At +0xe54 the proof
compares the live guest registers, stack, heap, reentrant state and
cycles after constructing and scaling the Bigints, computing the
signed difference, and comparing its magnitude with the rounding
unit. Terminal overflow and underflow cases also compare the
return. The first attempt added cycles at forward branches. The
second matched guest state and timing but imposed an unsupported
zero-difference expectation on one fixture. The final run passed.
The tie and ratio decisions, repeat and final cleanup, wrapper, and
gameplay gate remain open. Cleanup reclaimed 180 MiB and preserved
185 passing proof receipts, both failed-run log sets and five
baseline binaries.

C05677 (_strtod_r) and C05678 (strtod) have complete candidate
implementations at `48f875f` on runtime `85f1de0`. Both entries
passed through the native ABI in 1,930 directed stock comparisons
across five discs. The suite adds 125 full reentrant parses and
30 default-reentrancy calls. It covers halfway rounding, neighboring
decimal values, very large and very small exponents, endpoint
writes, and null endpoints. The first full run exposed a missing
powers-of-five table in the composed fixture. Seeding the retail table
corrected both the full-return and earlier correction-boundary cases.
Gameplay verification remains open. Cleanup reclaimed 192 MiB and
preserved 190 passing proof receipts and five baseline binaries.

C05696 (quorem), the quotient-digit and in-place remainder
helper used by _dtoa_r, has a shared candidate at `6644509` on
runtime `85f1de0`. All 535 directed stock comparisons passed
across the five discs, including 60 new quotient cases. The
suite checks the initial estimate, a one-digit correction,
halfword borrow, zero-limb trimming, the untouched divisor,
guest registers, stack and cycles. The rerun corrected the fixture's
used-word count for an exact single-word division from one to zero.
With this candidate, all direct _dtoa_r callees have implementations.
The _dtoa_r entry is mapped through its finite normalization
boundary, including prior-result release, sign and special-value
returns. Gameplay verification is open. Cleanup reclaimed 170 MiB
and preserved 195 passing proof receipts and five baseline binaries.

C05697 (_dtoa_r) has a shared entry and allocation candidate at
`f12e017` on runtime `85f1de0`. All 2,145 directed comparisons
passed on the five discs, including 155 new _dtoa_r cases.
The suite covers prior-result release, sign and special-value
returns, the decimal exponent estimate at +0x3c0, and all modes
0 through 9 plus out-of-range modes through result allocation at
+0x4d8. The two subnormal fixtures take the retail zero return.
The corrected fixtures preserve the cold allocation layout and
deferred exponent correction. Fast scaling, digit generation,
and gameplay verification remain open. Cleanup reclaimed 186 MiB
and preserved 200 passing proof receipts and five baseline binaries.

C05697 (_dtoa_r) now has a complete fast-path candidate at
`3565937` on runtime `85f1de0`. All 2,250 directed comparisons
passed across the five discs, including 105 new fast-path cases.
They cover positive and negative decimal scaling, fixed and
shortest digit generation, rounding through nines, the zero-digit
limit, and release of the temporary significand. Ambiguous and
fast-path-ineligible values match the live state at +0x92c before
the integer shortcut or general Bigint path. Those paths and
gameplay verification remain open. Cleanup reclaimed 186 MiB and
preserved 205 passing proof receipts and five baseline binaries.

C05697 (_dtoa_r) has a complete registered candidate at
`0b85896` on runtime `85f1de0`. All 2,480 directed stock
comparisons passed across the five discs, including 230 new
cases for integer formatting, Bigint normalization, and complete
typed returns. The tested paths cover shortest and fixed
generation, exact halfway rounding, carry, asymmetric margins,
the smallest normal and largest finite values, and final cleanup.
The first complete run matched retail state but expected the same
digits from modes 7 and 9 at a fixed-position boundary. The rerun
checks their distinct outputs. Gameplay verification remains open.
Cleanup reclaimed 189 MiB and preserved 210 passing proof receipts
and five baseline binaries.

C05687, C05688, C05726 and C05727 have shared registered
printf candidates at `4c213e9` on runtime `85f1de0`. The five
discs passed 2,710 directed comparisons, including 230 new
cases for float digit spans, exponent spelling, and infinity
and NaN classification. The conversion composes _dtoa_r through
the guest ABI. The suite checks virtual zero spans, alternate
form, repeated padding, signed zero, and binary64 payloads in
either fraction word. The remaining vfprintf dependencies
include the locale pair, vector drain, and unbuffered temporary
stream route. Gameplay verification remains open. Cleanup
reclaimed 191 MiB and preserved 215 passing proof receipts
and five baseline binaries.

C05701 and C05703 have shared locale candidates at `1c393d8`
on runtime `85f1de0`. All 2,810 directed comparisons passed
across the five discs, including 100 new cases for locale lookup,
ASCII byte conversion, stream write setup, and the first formatted
literal. C05686 matches stock through its write setup error return,
the unbuffered dispatch at +0xa4, and the first literal or conversion
boundary at +0x174. The formatter remains a partial candidate.
All 89 directive table entries match across the discs after
relocation. Directive parsing, the vector drain and its writer
callbacks, the buffered temporary-stream route, and gameplay
verification remain open. Cleanup reclaimed 197 MiB and preserved
220 passing proof receipts and five baseline binaries.

C05686 now has a shared directive parser candidate at `09c251e`
on runtime `85f1de0`. All 2,970 directed comparisons passed,
including 160 new cases across the five discs. The proof checks
flags and sign precedence, numeric and argument-supplied width and
precision, signed bounds and overflow, length modifiers, and
dispatch to conversion, unknown-directive and end-of-format paths.
It checks guest state at those boundaries. The vector writer and
flush bodies also match across the five discs after normalizing
relocations. Conversion body integration, buffered and unbuffered
output, and gameplay verification remain open. Cleanup reclaimed
197 MiB of build objects and preserved the proof logs and current
executables.

C05686's shared character and integral formatter candidate at
`2a015fe` on runtime `85f1de0` passed 3,110 directed comparisons,
including 140 new cases across five discs. It covers character and
literal percent conversion, count stores of three widths, octal and
hexadecimal digit generation, pointer formatting, and single-digit
decimal conversion through size calculation. The larger decimal
path matches state at its division loop entry. The first run found a
missing 32-cycle checkpoint at that boundary; the rerun verifies
the corrected cycle count. Multi-digit decimal generation, string
and floating-point conversion integration, vector output and
gameplay verification remain open. Cleanup reclaimed 198 MiB and
preserved the proof logs and current executables.

The C05686 candidate at `226f6c6` now runs multi-digit decimal
conversion to the measured-length boundary on runtime `85f1de0`.
All 3,280 directed comparisons passed across five discs, including
100 new formatter inputs and 70 standalone C06055 quotient inputs.
The tests cover both quotient paths for nonzero word divisors,
full 64-bit integer limits, decimal digit bytes, and guest register,
memory, and cycle effects. The wider-divisor C06055 path was outside
this proof. The retail string and floating-point integration blocks
match across all five discs after relocation. String and floating-
point conversion integration, vector output and gameplay
verification remain open. Cleanup reclaimed 199 MiB and preserved
the proof logs and current executables.

The C05686 candidate at `927b987` now handles string conversion
through measured length on runtime `85f1de0`. All 3,500 directed
comparisons passed across five discs, including 100 new formatter
inputs and 120 standalone C05673/C05706 inputs. Tests verify null
substitution, precision bounds, emitted byte spans and the guest
register and cycle effects of byte, doubleword and quadword scans.
Floating-point conversion integration, vector output and gameplay
verification remain open. Cleanup reclaimed 200 MiB of build
objects and preserved the proof logs and current executables.

C05686 now composes the floating-point helpers through measured
length at candidate `d4e8d46` on runtime `85f1de0`. All 3,655
directed comparisons passed across five discs, including 155 new
cases. They verify exponent selection and bytes, sign handling,
alternate form, and the original formatting of finite values,
zero, infinities, and NaNs. The first run matched guest state but
expected the smallest subnormal to retain its magnitude. The
original formats it as zero. The corrected suite verifies both
ends of the subnormal range and the smallest normal value. Vector
assembly, stream output and gameplay verification remain open.
Cleanup reclaimed 200 MiB and preserved the proof logs and current
executables.

C05686 at candidate `e668f72` on runtime `85f1de0` assembles
literal, character, string and integral output vectors through the
first drain. All 3,820 directed comparisons passed across five discs,
including 165 new cases for padding, signs, hexadecimal prefixes,
eight-entry capacity, the output count, and float setup before
payload assembly. An initial proof run found that most drain sites
set a1 in the JAL delay slot. The rerun checks the corrected pre-call
register state. Float payload vectors, execution of the writer and
resumption after a drain still need integration and gameplay
verification. Cleanup reclaimed 201 MiB and preserved the proof
logs and current executables.

C05686 at candidate `7bcd63f` on runtime `85f1de0` also
assembles fixed and scientific floating-point output vectors
through the first drain. All 3,990 directed comparisons passed
across five discs, including 170 new cases for digit, decimal
marker, zero-padding and exponent spans, infinities and NaNs,
and eight-entry drain boundaries. Checks include the retail
difference between the locale decimal marker and the literal dot
in different output paths. The writer callbacks, continuation
after a drain, the temporary unbuffered stream and gameplay
verification remain open. Cleanup reclaimed 201 MiB and
preserved the proof logs and current executables.

The stream writer candidate at `958f5ca` on runtime `85f1de0`
passed 4,160 directed comparisons across five discs. The 170 new
cases cover C05642 guest copy effects, C05683 drain bookkeeping
and C05699 stream modes. These exercise writable setup, aligned
and overlapping copies, bounded strings, unbuffered callback
sizes and newline flushes. The first run matched retail state at
the newline flush but expected its FILE argument before the JAL
delay slot. The rerun verifies state before that slot. Actual
callbacks and flush execution, formatter continuation and gameplay
verification remain open. Cleanup reclaimed 203 MiB and preserved
the proof logs and current executables.

Candidate `8dceaf2` on runtime `85f1de0` passed 4,250 directed
comparisons across the five discs. The 90 new comparisons
exercise C05699 and C05683 through short writes, failed writes
and newline flushes, plus C05619 and the C05631 stream walk.
Injected guest callbacks execute at the original call sites and
return to the original links. A failed flush takes the stock
32-cycle back-edge checkpoint. The five logs and executables
verified after cleanup reclaimed 204 MiB. Formatter continuation
and playback of callback scratch-register effects still need
implementation and gameplay verification.

C05686 candidate `6ca943a` on runtime `85f1de0` resumes
literal scanning after conversion drains and restores the
original frame after final output and drain errors. All 4,285
directed comparisons passed across five discs. The 35 new cases
cover empty output, a final literal, successive conversions,
short newline writes, and failures in conversion or final drains.
All 33 stock drain sites share their post-call instruction words
across the five discs. Drains in the middle of padding and payload
assembly, the temporary unbuffered stream and gameplay integration
remain open. Cleanup reclaimed 204 MiB and preserved the verified
logs and executables.

C05686 candidate `e0cba82` on runtime `85f1de0` also resumes
through full eight-entry output vectors inside padding and payload
assembly. Its 30 in-vector drain continuations follow the shared
stock register spills, return branches and vector resets. All
4,315 directed comparisons passed across five discs, with 30 new
comparisons for leading, trailing, zero and precision padding,
fixed-point fractions and a write error mid-padding. The temporary
unbuffered stream and gameplay integration remain open. The logs
and executables verified after cleanup reclaimed 204 MiB.

C05684 and C05685 at `c16aa43` on runtime `85f1de0` now run
the temporary 1,024-byte stream, recursive formatting and final
flush. The same two bodies apply to all five discs after resolving
the local call targets and reentrancy pointer. All 4,345 directed
comparisons passed. The 30 new cases cover empty output, short
writes, a full temporary buffer, default reentrancy and failures
both during formatting and during final flush. Cleanup reclaimed
204 MiB and the five proof logs and executables verified afterward.
Runtime replay of guest callback effects and gameplay acceptance
remain open.

Runtime candidate `01d9864` records changed GPR lanes and FPRs,
the observed return branch and elapsed callee cycles for raw
indirect calls. An isolated L0 fixture restored those effects
without another callback execution and caught a corrupt link.
All 771 runtime tests passed with the CPU GS backend. The proof
logs, runtime library and test executable verified after cleanup
reclaimed 230 MiB. Connect the formatter to this replay path
and qualify its actual callbacks through the gameplay gate.

Formatter candidate `3f6b76f` at runtime `c359eae` passed
4,345 directed stock comparisons, 45 exact-charge lockstep
samples and 45 isolated fixture replays across all five discs.
Synthetic callbacks execute once in the stock run. The native
run replays their register and memory effects. The first
isolated run lost writes through the live tracker's arena. The
rerun applies the writes to the executing fixture's arena.
All 771 runtime tests passed on the corrected library. The
logs, fixtures and executables verified after reclaiming
208 MiB. Both stock FILE initializers point to C05665 for
writes on every disc. Actual game callbacks still need
gameplay verification.

Formatter proof `fbc81a7` at runtime `c359eae` ran the stock
C05665 callback and its write and seek wrappers on all five
discs. The fixture replaces terminal initialization and
output with in-memory test endpoints. The 25 new cases
cover short writes, append, errno propagation, invalid file
descriptors and terminal initialization. In total 4,370
directed stock comparisons, 70 exact-charge lockstep checks
and 70 isolated fixture replays passed. Cleanup reclaimed
208 MiB and the proof artifacts verified afterward.
The Zettai prebattle profile reaches C05685 24,066 times
through its callers, mostly with memory-backed output.
C05685 tail-calls the formatter in generated code. Use that
entry to qualify the memory-backed route in gameplay.

Candidate `7fc4db2` at runtime `c359eae` exposes the C05685
entry through the generated thunk with explicit guest timing
and fiber checkpoints. The seven new cases per disc exercise
bounded and zero-capacity output, truncation across conversions,
decimal and fractional output, and default reentrancy. The
first fixture used the wrapper address to seed the formatter
directive table. Using the C05686 base corrected it. All 4,405
directed stock comparisons, 105 exact-charge lockstep samples
and 105 isolated fixture replays passed across five discs.
The receipts verified after cleanup reclaimed 208 MiB.
The pinned Zettai executable and runtime library linked and
verified after pruning 637 MiB of compiler objects. A Zettai
pilot is queued behind the existing Wave 7 gameplay chain.
It selects C05685 and will collect a 5,200-frame exact-charge
lockstep run, isolated replay and a corrupt-result control.
Baseline profiles already record C05685 entries on all five
discs, supporting a wider gate after the Zettai pilot.

C05689 candidate `41c9722` builds the stock bounded FILE and
returns the full formatted length while writing at most the buffer
limit, including the terminator. Its nine new cases per disc cover
exact fit, truncation, size zero with null and valid pointers,
size one, empty output, an embedded zero byte and fractional
output. At runtime `c359eae`, all 4,450 directed stock
comparisons, 150 exact-charge lockstep checks and 150 isolated
replays passed across five discs. The proof artifacts verified
after cleanup reclaimed 209 MiB. The existing C05685 Zettai
pilot remains queued behind the Wave 7 gameplay chain.

C05661 and C05663 at candidate `fdb4e43` preserve the guest
integer and floating-point argument spills for bounded and
unbounded variadic formatting. The new cases exercise the
transition from register arguments to stack arguments,
fractional and signed output, embedded NULs, and a null
zero-size buffer. At runtime `c359eae`, 4,490 directed stock
comparisons, 190 exact-charge lockstep checks and 190
isolated replays passed across all five discs. The logs,
fixtures and executables verified after cleanup reclaimed
209 MiB. The original C05685 Zettai pilot remains queued.

C05647 and C05648 at candidate `1da5483` preserve stdout
selection, the guest argument spills and the formatter return
on all five discs. Six new cases per disc exercise stack
arguments, stdout reentrancy selection, short terminal writes,
terminal errno and fixed-point output. All 4,520 direct
comparisons, 220 exact-charge lockstep checks and 220 isolated
replays passed with runtime `c359eae`. The receipt
`w11-printf-stdout-stock-1da5483.DKSTRl` and the pinned
C05685 gameplay binary verified after pruning 210 MiB of
compiler objects. Gameplay qualification for both stdout
wrappers remains pending.

C05662, C05690, C05691 and C05692 at candidate `eca4f12`
complete the directed proofs for the adjacent formatter wrappers.
The five original executables confirm the guest argument layouts,
reentrancy selection and terminator paths. Eight new cases per
disc cover stack arguments, truncation, empty output, a null
zero-capacity destination and signed and floating-point values.
All 4,560 stock comparisons, 260 exact-charge lockstep checks and
260 isolated replays passed with runtime `c359eae`. The proof
receipt `w11-printf-list-stock-eca4f12.tekTJs` verified after
pruning 211 MiB of compiler objects. Gameplay qualification
remains pending. C00392 calls C05691 on all five discs through
the filesystem statistics display.

C05619 and C05650 at candidate `ceb8373` expose the shared
stream flush and the writable line-buffered flush entries. Five
new cases per disc cover skipped flushes, empty buffering, short
writes and writer errors. All 4,585 stock comparisons, 295
exact-charge checks and 295 isolated replays passed at runtime
`c359eae`. All hashes in `w11-printf-flush-stock-ceb8373.a4lb1F`
verified after removing 211 MiB of build objects. The separate
C05685 gameplay build at source `eca4f12` linked on all five discs.
Its binary and symbol receipts verified after pruning 1.79 GiB.
The exact-charge gameplay matrix is queued behind the existing
captures, and both flush entries still await gameplay qualification.

C05651 at candidate `e39b03c` restores saved input, switches
update streams from writing to reading, and refills through the
guest read callback. Thirteen new cases per disc cover EOF and
read errors, heap and inline pushback, embedded buffer setup
and raw callback writes into guest memory. All 4,650 stock
comparisons, 360 exact-charge lockstep checks and 360 isolated
replays passed with runtime `c359eae`. All hashes in
`w11-printf-refill-stock-e39b03c.ZkCGzi` verified after pruning
212 MiB of compiler objects. Gameplay qualification and the
retail C05664 read transport remain pending.

C05834 at candidate `2b1fa68` translates the terminal
read loop and preserves its scheduler wait and dispatcher passes.
After an empty-ring resume, the stock split fragments account
for the 24-cycle difference seen in the initial proof. All
85 comparisons across the five discs passed in stock, hybrid
and native arms, covering delayed input, CR/LF, ring wrap and
the ring-pop and outer-loop checkpoints. The hash-verified
receipt is `w11-io-read-native-stock-2b1fa68.e7AJP1`. Cleanup
reclaimed 159 MiB of compiler objects. The retail read wrappers
and gameplay qualification remain open.

C06032 and C05835 at candidate `595e36b` implement
the Deci2 open request and terminal packet and ring setup.
The runtime change at `7c6389e` reuses the stock open result
during lockstep comparison so it preserves the live session.
Across five discs, 30 stock comparisons, five exact-charge
checks and five isolated replays passed. All 771 runtime tests
also passed. The hash-verified receipt is
`w11-terminal-init-stock-595e36b.YEfD2F`. Cleanup reclaimed
262 MiB of build objects. The retail input wrappers C05797,
C05725 and C05664 and gameplay qualification remain pending.

Candidate `8d64bd4` connects the native C05664 FILE reader,
C05725 reentrant wrapper and C05797 descriptor reader to the
existing terminal initializer and byte ring. All five retail
copies of the three wrappers match after resolving relocated
addresses. The five-disc test matched all 40 reads against
stock with exact-cycle lockstep, including ring wraparound,
signed limits and descriptors, offset overflow, and cold open
success and failure. Ten isolated warm and cold replays passed
and all ten corrupted return expectations were rejected. The
30 terminal initialization regression comparisons and five
initialization replays also passed at runtime `7c6389e`. The
private receipt `w11-terminal-file-read-stock-8d64bd4.ZdBaXM`
covers the five executables, logs, fixtures and runtime hash.
Gameplay verification remains open. The corresponding FILE
writer still depends on C05833's Deci2 send path.

Candidate `5445238` translates C06034 and C06035, the
Deci2 send request and poll used by C05833. Runtime `7e702fa`
retains the native continuation across the send callbacks.
The five retail copies of both wrappers match after resolving
the relocated Deci2 call. All 40 directed stock comparisons
matched the guest frames, registers and cycle counts. They
include real Deci2 session handling with a synthetic guest
callback, covering successful WRITE and WRITE_DONE delivery
and return after a rejected packet. All 771 runtime tests
passed. The proof is in `w11-terminal-send-stock-5445238.3YijiK`.
C05833 packet packing and interrupt handling, isolated
send replay, and gameplay verification remain open.

Candidate `53afd4e` translates C05833, including CR/LF
packing, interrupt state, and the Deci2 request and poll.
All five retail copies match after resolving relocated
addresses. All 45 packet comparisons and 40 send-wrapper
regression comparisons matched stock frames, registers and
cycle counts at runtime `7e702fa`. The packet cases cover
busy state, a failed send, zero and high-bit data, and both
ways a CR/LF expansion can meet the payload limit. The
tests use the real Deci2 session with a synthetic guest
callback. The hash-verified receipt is
`w11-terminal-write-stock-53afd4e.FieZ9g`. The retail
write wrappers, original callback coverage, isolated send
replay and gameplay verification remain open.

Candidate `5f9c5f3` connects the retail FILE write
callback C05665, reentrant wrapper C05693 and descriptor
writer C05796 to the native terminal sender. The five
retail copies of each wrapper match after resolving
relocated addresses. All 35 FILE-write comparisons matched
stock memory, registers and cycle counts across five discs.
They cover stdout, stderr, append seek, rejected descriptors
and cold open success and failure. The 85 packet and Deci2
regressions and 70 read and initializer regressions passed,
including 15 isolated read and initialization replays.
Receipt `w11-terminal-file-write-stock-5f9c5f3.0PNx3M`
uses runtime `7e702fa`. The write tests use real Deci2
sessions with a synthetic callback. The original callback,
isolated send replay and gameplay verification remain open.

Candidate `3231b4a` adds native C06039 ExSend and
runs the FILE writer through the original C05832 WRITE
and WRITE_DONE callback. The tests compare the outgoing
pointer, residual count and busy word after real packet
delivery. All 20 callback comparisons and 120 directed
regressions across five discs passed. Runtime `c2bf3e0`
serves the recorded ExSend result during the shadow run
so the host packet is appended once. All 20 exact-cycle
ExSend samples, five isolated ExSend replays, five corrupt
controls and 771 runtime tests passed. Receipt
`w11-terminal-exsend-replay-stock-3231b4a.lrCg5l` covers
the binaries, fixtures and runtime. C05832 translation,
isolated replay of the entire send and gameplay verification
remain open.

Candidate `4cb54b7` adds native C06038 ExReceive
and verifies the retail C05832 receive callback with
the native request and ring writer. The five discs agree
on the ExReceive instructions after resolving the Deci2
call. All 45 stock comparisons and 20 exact-cycle
ExReceive samples passed. The cases include a staged packet
wrapping the ring, a header-only packet, oversize and
invalid-buffer requests, and low-sixteen-bit receive lengths.
Runtime `ad4b230` serves the recorded result in isolated
ExReceive fixtures, which have no live host socket. All five
isolated replays and five corrupt controls passed, along
with the ExSend suite and 771 runtime tests. Receipts are
`w11-terminal-receive-stock-4cb54b7.2ujZEN` and
`w11-terminal-exsend-replay-stock-4cb54b7.XpAWcg`.
C05832 remains stock. Its diagnostic calls are observed
at C05849 entry in the receive proof. Native callback
translation, whole-send replay and gameplay remain open.

Candidate `141cd15` translates the diagnostic serial
output chain C05836, C05838 and C05843. All three bodies
agree across the five retail discs after resolving the
call and tail-jump targets. All 25 directed comparisons,
25 exact-cycle checks and 25 isolated replays passed.
The fixtures also exercised 20 busy-then-ready sequences
and rejected 20 corrupted transmitted bytes. Ten
integrations through the original C05849 and C05841
verified 65 exact-cycle emitter calls and their ordered
serial effects, including literal text, line feeds, string
and character arguments, and null termination. Receipt
`w11-terminal-diagnostic-stock-141cd15.qfuSOQ` uses
runtime `ad4b230`. Native diagnostic formatting, native
C05832, whole-send replay and gameplay verification
remain open.

Candidate `2247fc3` translates diagnostic wrapper
C05849. The five retail bodies agree after relocating the
emitter and three calls. It preserves the seven argument
spills, the guest formatter's real return address and the
interrupt state. Runtime `01a60a5` preserves that continuation
across scheduler checkpoints and suppresses repeated cycle
charges when the stock formatter runs in lockstep replay.
Ten wrapper comparisons passed exact-cycle lockstep and
five forced-checkpoint comparisons matched live stock.
The 25 emitter regressions and 771 runtime tests passed.
Receipt `w11-terminal-diagnostic-stock-2247fc3.P1zeVh`
covers the binaries, fixtures and runtime hash. C05841
still supplies the formatter. Isolated diagnostic wrapper
replay remains open.

Candidate `f2fa6ab` translates the shared terminal callback
C05832 on all five discs. A negative ExSend result logs a
diagnostic and clears the busy flag, following the same
cleanup path as WRITE_DONE. The callback passed 55 stock
comparisons and 55 exact-cycle lockstep checks. One complete
receive packet per disc passed isolated replay, and all five
modified-register controls were rejected. The FILE-write
suite passed 140 stock comparisons, including 20 with the
native callback handling actual Deci2 events. Receipts
`w11-terminal-native-callback-stock-f2fa6ab.ueH17N` and
`w11-terminal-native-send-stock-f2fa6ab.ZxCk5x` pin runtime
`01a60a5`. Whole-send isolated replay across outer scheduler
checkpoints and gameplay verification remain open.

Candidate `c003a42` translates C05839, the fractional-digit
rounding helper used by the diagnostic float printer. Its
36 instruction words match on all five retail discs. All
50 stock comparisons, 50 exact-cycle lockstep checks and
50 isolated replays passed. Each replay rejected a changed
return value. The tests cover rounding, saturation, signed
low-word results and masked variable shifts. The emitter
and wrapper regressions also passed at runtime `01a60a5`.
Receipt `w11-diagnostic-fraction-stock-c003a42.cZnIar`
covers the five linked binaries, logs and fixtures. The
89 formatter dispatch entries and the call sites of C05840
and C05841 were mapped across the five discs. The two
formatter bodies still await translation and gameplay.

Candidate `28c2ba7` translates buffered diagnostic output
through C05842, C05837 and C06042. The three retail bodies
match across all five discs after resolving data and call
addresses. At capacity the writer sends the old text before
handling the new byte. If that byte is a full-register LF,
it sends the new line too. All 35 stock comparisons,
exact-cycle checks and isolated replays passed, including
20 checked Deci2 command-16 effects. All 35 altered returns
were rejected. Receipt `w11-buffered-diagnostic-stock-28c2ba7.Hnoma4`
includes the fractional rounding, emitter and wrapper
regressions on runtime `01a60a5`. The buffered emitter
still needs integration with the full formatter and gameplay.

Candidate `9cd2dc4` translates the diagnostic memory
emitter that C05845 and C05846 pass to C05841. Its 22
instructions match across all five discs. The native
preserves the eight-cycle dispatches for both original
continuation entries. All 40 stock comparisons, exact-cycle
checks and isolated replays passed, covering exhausted
capacity, the last writable byte, explicit termination
and signed-byte handling. Each replay rejected an altered
return value. Receipt `w11-diagnostic-memory-stock-9cd2dc4.awTiGk`
also covers the buffered, fractional and serial regressions
at runtime `01a60a5`. This emitter is within the existing
C05841 inventory range and awaits full formatter integration.

Candidate `d904201` verifies the native memory and buffered
emitters through the four retail wrappers C05845–C05848.
Their formatter and emitter pointers agree across the five
discs. All 35 end-to-end stock comparisons and 190 nested
exact-cycle emitter checks passed. Cases cover literal text,
variadic and list arguments, truncation, zero capacity,
empty output, buffered line flush and interrupt restoration.
The native memory entry preserves the original fragment
returns under the retail formatter so its caller is
redispatched at the same guest PC. The composed entry used
by the isolated proof shares the same instruction effects.
Receipt `w11-diagnostic-output-wrappers-stock-d904201.7ZMjbW`
includes the earlier emitter replays and altered-return
controls. C05841 and its four wrappers remain stock in
these integration comparisons. Gameplay is pending.

Candidate `e535ad8` translates the C05841 percent-directive
parser. Its 81 instruction words match across the five
retail discs after relocating the table, and all 89 table
entries resolve to the same conversion offsets. The native
stage preserves the guest frame, registers, HI and LO, and
back-edge timing through conversion dispatch. All 115
stock comparisons passed. The cases cover each conversion
target, all flags, wrapped width, numeric precision,
precision-star arguments and incomplete directives.
Receipt `w11-diagnostic-directive-stock-e535ad8.MnKacn`
includes the earlier formatter and emitter regressions at
runtime `01a60a5`. The comparisons stop at conversion
entry. Conversion and output still need the full native
formatter integration.

Candidate `43bbaa0` composes the diagnostic directive
parser with native octal, hexadecimal and pointer digit
generation. The five retail ELFs agree on 154 normalized
instructions and both digit alphabets. All 80 comparisons
matched guest registers, stack, scratch digits and cycles
at the common padding entry. The cases cover signed-word
boundaries in the inputs, 16-, 32- and 64-bit arguments,
alternate prefixes, precision-zero suppression and the
pointer conversion's 32-bit load. The 115 parser cases
and earlier diagnostic regressions also passed. Receipt
`w11-diagnostic-radix-stock-43bbaa0.NkKe9X` pins runtime
`01a60a5`. Decimal, floating-point and padding/output
still need integration into the complete native formatter.

Candidate `6979e26` translates the C05841 string, character
and literal preparation paths. All five retail discs agree
on the 75 instruction words. The 85 comparisons matched
the prepared byte spans, full registers, stack and cycles.
The cases cover string precision, high bytes, embedded
NUL from `%c`, a literal percent, unknown directives and
the continuation entries for null strings and trailing
percent. Receipt `w11-diagnostic-text-stock-6979e26.vxT6iz`
includes the earlier parser, radix and output regressions
at runtime `01a60a5`. Null-string emission and final
termination still need the native emission stage.

Candidate `171d770` translates the shared C05841 padding
setup through the first emitter call. All 90 comparisons
passed across the five discs. The proof composes the
parser and native conversions and checks the callback PC,
argument byte, remaining width and precision, full guest
context, stack and cycles. It exercises all 14 first-call
sites and both empty-field continuations. The rerun
matched the stock decrement before the first leading-zero
call. Receipt `w11-diagnostic-padding-stock-171d770.xSAM9L`
includes the earlier diagnostic regressions at runtime
`01a60a5`. Emission after these first-call boundaries
remains to be translated.

Candidate `8a5bc2d` translates the field emission after
padding setup. It implements the 14 JALR delay slots and
the post-call prefix, padding and payload continuations.
All 90 full-field comparisons passed across five discs.
The proof checks each emitted byte and call frame with a
synthetic guest callback that alternates return values
2 and -1 and overwrites volatile quad registers. The
return accumulation, complete context, stack, emission
sequence and elapsed cycles match stock. Receipt
`w11-diagnostic-emission-stock-8a5bc2d.QOxGc4` includes
the earlier diagnostic regressions on runtime `01a60a5`.
The field-only runs finish at the next formatter iteration.

Candidate `49595e3` composes the shared diagnostic formatter
from guest entry through the next directive and final return.
All 55 full-call comparisons passed across five discs on runtime
`01a60a5`. The cases cover empty input, literals, mixed directives,
escaped percent, padding, precision, a null string, and incomplete
directives. The callback sequence includes the trailing zero.
Guest registers, stack, cycle counts, and accumulation match stock.
The earlier directed checks and isolated fixtures also pass in
receipt `w11-diagnostic-complete-stock-49595e3.O1wQKf`. Decimal and
floating-point conversions and gameplay verification remain open.

Candidate `09e76a3` adds unsigned decimal conversion using the
existing guest-state quotient and remainder implementations.
All 60 new comparisons passed across five discs on runtime
`01a60a5`. They cover 16-, 32-, and 64-bit arguments, zero
with precision zero, width and precision padding, and decimal
mixed with other directives. Output callbacks, guest context,
stack and cycle counts match stock. The current receipt is
`w11-diagnostic-unsigned-stock-09e76a3.upAOZa`. Signed decimal and
floating-point conversions and gameplay verification remain open.

Candidate `e2e2656` implements the signed decimal formatter stages
through sign and width handling, quotient and remainder call boundaries,
digit output, and the next directive. All 75 new complete-call
comparisons passed across the five discs on runtime `01a60a5`.
Both proof arms use the original signed division routines and compare
the entire guest context at their entries. The minimum 64-bit signed
value reproduces the original's wrapped magnitude and output.
Receipt `w11-diagnostic-signed-stock-e2e2656.mGuLdz` also contains the
earlier formatter regressions. The signed division routines themselves,
floating-point conversion, and gameplay verification remain open.

Candidate `c2d88f3` implements the guest state for C05541
and C05551, then composes both conversions in C05841's float
path. All 130 new comparisons passed across five discs on
runtime `01a60a5`. These include 90 direct conversion calls,
20 complete zero-output calls, and 20 nonzero calls ending
at the C05840 boundary. The proof checks bit results, stack,
guest context and cycles. The earlier formatter and replay
checks also pass in `w11-diagnostic-float-stock-c2d88f3.zGVopX`.
C05840's code and constant area match across the five discs
after relocation. Its nonzero output, native signed division,
and gameplay verification remain open.

Candidate `5a2efb4` composes the nonzero floating-point
formatter with the existing guest-state arithmetic and the
C05844 nested argument wrapper. All 40 new full-call
comparisons passed on five discs, including the negative
sign callback, both exponent-scaling loops, literal text
after the float, and a zero output budget. Output and
nested terminators, guest context, stack, and cycles match.
Both proof arms still use the original signed division
routines for the recursive decimal directives. Receipt
`w11-diagnostic-float-output-stock-5a2efb4.7Nac5I` includes the
earlier formatter regressions on runtime `01a60a5`.
Native signed division and gameplay verification remain open.

Candidate `d5aa747` translates the C06053/C06054 divisor-ten
paths that C05841 uses. All 150 new direct comparisons passed
on five discs, including both normalization branches, negative
remainders, and the signed 64-bit minimum. The proof compares
the result, all guest registers, stack and cycles. The complete
integer and recursive float cases also pass with the candidate
division callees in `w11-diagnostic-signed-arithmetic-stock-d5aa747.qKTxTG`
on runtime `01a60a5`. The specialized paths are exercised by
the directed harness. Production formatter registration,
live scheduler verification, and the general signed division
entries remain open.

Candidate `f20d081` registers C05841 through the generated
self-timed thunk and composes the formatter's native stages
with the runtime guest-frame emitter calls and raw lockstep
replay. All 30 new registered-entry comparisons passed on
five discs at runtime `01a60a5`, including five exact-charge
lockstep inputs and an emitter-dispatch checkpoint per disc.
The earlier proof at `952e780` forced a wake during the
literal loop back edge and reproduced the bytes, registers
and stack with different timing. Keep that checkpoint open
for the live scheduler gate. The passed receipt is
`w11-diagnostic-registered-stock-f20d081.iBe6nB`. A pinned Zettai
gameplay executable build is running with cleanup on exit.
Gameplay acceptance and the general signed division entries
remain open.

The cycle-20 back-edge case has now been traced on all five
discs. Both paths reach the same continuation at cycle 56.
Retail then enters separate generated fragments and runs
the repeated literal sequence in 48 cycles per byte. The
native frame keeps the aggregate's 72-cycle literal sequence.
The five receipts reproduce the same 520/720 totals.
The retail registration map shares the literal continuations
across discs and varies at 39 other instruction PCs. The
private dossier records those owners and the dispatcher traces
for a per-disc continuation implementation. This diagnosis
adds no passing comparisons.

Candidate `c7c8940` passed all 15 literal-fragment
comparisons after a forced cycle-20 wake, using the ordinary
EE dispatcher for each fragment transition. The Zettai build
finished on the pinned registered formatter, and its binary
and runtime hashes verified after compiler object cleanup.
The literal proof receipt is
`w11-diagnostic-literal-fragment-stock-c7c8940.whaKYY`.

Candidate `f890810` passed all 115 directive-fragment
comparisons. The cases cover the indirect table jump, flag
branches, width and precision loops, and a forced width-loop
wake through the conversion entry. The five-disc receipt
`w11-diagnostic-directive-fragment-stock-f890810.H9zRZd`
verified along with its fixture and runtime manifests.

Candidate `c2c3526` passes the incomplete directive
case `A%24` on all five discs. The three mixed null-string
cases match emitted bytes, guest registers and the formatter
stack frame, but cycles and scheduler parks still diverge.
The receipt is `w11-diagnostic-mixed-fragment-stock-c2c3526.oA18Fr`.
The three proof supervisors restored the pinned checkout
and pruned their compiler objects.

The five-disc trace shows the divergence at the first null
branch. The fragment entered at `+0x5a4` owns `+0x5b4` on
all five discs. Candidate `87cdac7` prepares and dispatches
the first callback inside that fragment instead of yielding
between them. All 20 mixed stock comparisons now pass,
including exact cycles and scheduler park counts. The receipt
`w11-diagnostic-mixed-fragment-stock-87cdac7.f3SXHj`
verified with the binary, fixture and runtime manifests.
The dispatcher entry PCs and timestamps match for all 20
stock and native traces in `w11-formatter-mixed-match.8fma9u8p`.
Production integration and gameplay verification remain open.

Candidate `f907d8a` follows the retail non-null string
fragments through the padding entry at `+0x800`. All 45
directed comparisons across the five discs passed. They
cover bounded and unbounded scans, empty and high-bit
strings, and an externally forced wake on the unbounded
scan back edge. The archive
`w11-diagnostic-mixed-fragment-stock-f907d8a.vVaVjU`
includes the exact-cycle results and fixture manifests.
The dispatcher traces in `w11-formatter-string-match.q32uyi4f`
match entry PCs and timestamps for all 45 cases, including
both visits to the unbounded scan loop after the forced wake.

Candidate `6ddff46` translates the padding calculation and
the dispatcher branches that select a left-aligned or
right-aligned emission path. All 60 comparisons across the
five discs passed, covering precision zeros, signed field
width, the text zero flag and empty payloads. The archived
receipt `w11-diagnostic-mixed-fragment-stock-6ddff46.6R9XPv`
includes the binary and fixture manifests and the earlier
formatter regressions. Each comparison stops at the selected
emission entry before any callback. The stock and native
dispatcher traces match entry PCs and timestamps in all 60
cases in `w11-formatter-padding-match.gebilusk`.

Candidate `2e61ebf` continues through the left-aligned
prefix, precision-zero, payload and trailing-space
emitters. Its proof starts from the formatter entry,
forces a wake at the first literal's back edge and
returns through the surrounding literals. All 30
comparisons passed across the five discs with matching
emitter calls, context, frame, cycle count and scheduler
parks. The string cases use the native scan fragments.
The hexadecimal cases still use stock radix conversion
to supply the field. The sealed receipt is
`w11-diagnostic-mixed-fragment-stock-2e61ebf.8M6FpP`.
The dispatch PCs and timestamps match for all 30 cases in
`w11-formatter-left-match.gld7lduv`.
Production registration and gameplay verification remain open.

Candidate `0e62ebc` verifies the right-aligned output
fragments through the surrounding literals after a wake.
All 80 comparisons across the five discs match the stock
emitter calls, register state, stack and exact cycles.
The first fixture expected zeros for `%05.2s`. Both
implementations correctly emitted spaces for the bounded
string. The passing rerun checks that case and verifies
that `%05s` does emit zeros without explicit precision.
The string scans use native fragments while the character
and hexadecimal conversions provide stock field input.
The sealed receipt is
`w11-diagnostic-mixed-fragment-stock-0e62ebc.MTg10H`.
All 22 right-aligned owners are visited on each disc.
Stock and native dispatcher entry PCs and timestamps match
in the 80 pairs in `w11-formatter-right-match.ec97q0m9`.

Candidate `bcbb492` translates the split octal, hexadecimal,
pointer, character and default directive paths. All 70 new
comparisons across five discs passed after a forced literal
wake. The cases cover narrow and wide arguments, prefix rules
for zero, empty precision, high-bit and NUL characters, and
a trailing percent. The earlier left- and right-aligned proofs
now pass with native character and radix conversion feeding
native padding and the emitters. The archived proof is
`w11-diagnostic-mixed-fragment-stock-bcbb492.9Fy7YX`.
Paired traces match through the final return in every case
in `w11-formatter-radix-character-match.7curvnak`.

Candidate `48f1b45` verifies signed and unsigned decimal
continuations with the native divisor-ten effects at the
original call sites. All 80 complete formatter comparisons
across the five discs match the stock bytes, register state,
stack and exact cycles after a forced literal wake. The
signed-minimum fixture now checks the original punctuation
output caused by negative remainders. The replay also covers
both integer widths, precision and padding, and the switch
between signed and unsigned conversions in one call.
The sealed receipt is
`w11-diagnostic-mixed-fragment-stock-48f1b45.cCHPAP`.
All dispatcher PCs and timestamps match in the 80 stock and
native pairs in `w11-formatter-decimal-match.srfmxbxl`.

Candidate `48c130e` composes the split float dispatch with
the native narrowing and widening calls, the literal zero
path, and the nested C05840 and C05844 output calls. All 55
complete comparisons across five discs passed after a first
literal wake. Each proof compares emitted bytes, nested
signed arithmetic inputs, final registers, stack and cycles.
The paired dispatcher entry PCs and timestamps match in
`w11-formatter-float-match.7payhsxg`, with binary and fixture
manifests in `w11-diagnostic-mixed-fragment-stock-48c130e.ipmGMU`.
The production entry still needs fragment registration and
verification when wakes occur inside nested calls. The
registered gameplay gate remains open.

Candidate `3c59f78` moves the split owner mappings and
dispatcher adapters into the formatter's native source.
All five proof suites passed again using the shared binder.
Candidate `95c8239` then verifies the actual native thunk
with those fragments bound. On a forced literal back-edge
wake it hands the live guest frame to the EE dispatcher,
which continues at the split entry. All 30 comparisons
across five discs passed, including mixed signed and unsigned
fields and nested float output. The sealed receipt is
`w11-diagnostic-mixed-fragment-stock-95c8239.kyM9R8`.
The dispatcher entry PCs and timestamps match for all 30
pairs in `w11-formatter-registered-match.f44psbh5`.
The proof selects the bindings and arithmetic helpers
explicitly. Automatic gameplay selection and lockstep replay
of wakes remain open.

Runtime candidate `905b854` lets one selected entry install
its continuation owners as a group and restores their stock
bindings when the test entry is removed. Decomp candidate
`4caf6f8` uses that registry path for the registered
formatter proof instead of preinstalling its owner map.
It tests deselection and rejects missing or overlapping
entries before changing the function table. All 615 of the
per-disc binding addresses match their original owners.
The registry checks and all 30 registered wake regressions
passed on all five discs in
`w11-diagnostic-fragment-registry-4caf6f8.6dX2HD`.
Runtime candidate `4aa2ede` and decomp candidate `75a908c`
select the native arithmetic and nested float handlers at
the formatter's original call sites. The registered proof
leaves all eight shared helper bindings on their original
functions. The registry checks and 30 registered wake
comparisons passed on all five discs, with identical
dispatcher PCs and timestamps. The sealed receipts are
`w11-diagnostic-fragment-registry-75a908c.0HcDrQ` and
`w11-formatter-scoped-call-match.u4nzpj8_`. These are
regressions of existing ledger cases.
Candidate `2c0e367` on runtime `4aa2ede` registers the formatter
and nested float return links. The directed fixture includes
the stock aliases from the generated game registration tables.
All 25 new comparisons passed across five discs, including
wakes around signed and unsigned remainder calls and
floating-point narrowing and widening. Dispatcher PCs and
cycles matched at every observed entry. Build, fixture and
trace hashes verified after object cleanup. Receipts are
`w11-diagnostic-fragment-registry-2c0e367.Vd6UXR` and
`w11-formatter-helper-wake-match.95js2k2w`.
Candidate `1b13425` opts C05841 into generated continuation
registration through its thunkgen metadata. The generator
emits one provider on each of the five discs and enables the
fiber requirement for that entry. The generator suite passed
all 16 cases with the pinned runtime headers, including
syntax checks of the generated glue on all five discs. The
five-disc directed registry and wake regressions passed again
at runtime `4aa2ede`; the archived fixture and binary hashes
verified in `w11-diagnostic-fragment-registry-1b13425.VmYw1a`.
The Zettai game link and five generated table objects are
building under `ga2-decomp-diagnostic-generated-game`. Its
exit cleanup retires the lane's compiler objects. The
C05841 gameplay pilot waits for that build and the queued
Wave 7 captures before taking the game lock. Gameplay effects
and replay remain open.

C00620's indirect allocation and remaining Axl and Scream
callees are mapped in its private dossier.

The primary preview replay verified 23 Zettai pairs, including
five held-out snapshots. A changed auditor signature stopped its
Mugen 1 step. The restarted supervisor reused the verified Zettai
receipt and passed all 30 Mugen 1 snapshots, including eight held out.

The C05084/C05090 proof at `29b9073` passed all 75 directed comparisons
at runtime `85f1de0`, with 15 cases on each disc. The proof includes
valid ready and blocking semaphore paths, device state, and a DMA
delay-slot exception. The five logs and linked executables are covered
by `sema-caller-stock-valid-v2-receipts.sha256`.

The C00371/C00386/C00387 proof at `b3af13e` linked and ran on all five
discs. Its matching-key cases exposed a bad inline-key assumption.
All five stock strcmp call delay slots use `lw a0, 4(s1)` (word
`0x8e240004`). Candidate `8e5e85e` loads the guest key pointer and
updates both fixtures to use separate key storage. The rerun matched
guest RAM and exposed one remaining typed result difference on all
20 matching-key cases. All five stock copies return 1 after the first
match. Candidate `7eac78a` makes that return and tests that a second
matching entry stays intact. The previous logs are archived and the
capped rerun is queued. Link-order cycle comparisons remain diagnostic.
The 45 link-order comparisons subsequently passed on `6322959`.
Projection case timing matched and three discs passed. Zettai and
Mugen 2 exposed ranged wrapper argument registers sourced from spill
slots rather than the live saved registers. Candidate `9ac6e77`
corrects that data flow and preserves the range predicate on a miss.
The retry passed all 20 projection cases across five discs, along
with all 45 link-order comparisons. The ten logs and executables
are covered by `frontier-projection-ranged-registers.sha256`.
Projection source `d7e7529` models the guest frames, final branch PCs
and eight-cycle charges at the stock JAL boundaries. It adds wrapper
gate-miss cases and checks helper call counts. All 25 syntax commands
passed across the five discs. Composition `6322959` combines that
change with the current link-order candidate and the verified hash
correction. All five hash binders and thunkgen passed. The projection
and link-order stock rerun at runtime `762dc74` waits for the preceding
link-order supervisor and saves its logs before advancing the checkout.

Hash-table candidate `5ef7427` treats C00976's input as contiguous
four-byte keys. All five discs pass the current element address
directly to C00975. The leaf now preserves the last delay-slot branch
PC and uses its explicit back-edge charge. Thunk generation validated
1,707 names, and all 35 directed comparisons passed at runtime
`85f1de0`. The five logs and executables are hash-verified in
`hash-table-stock-key-array.sha256`.

The long thread-events build was interrupted through its Ninja PID
so the short proof builds could use the lock. The same pinned build
resumed under `ga2-decomp-frontier-thread-events-unit-resumed` using
its existing outputs.
That retry reached the combined fixture and found an extra anonymous
namespace close. Candidate `f85eaeb` corrects the fixture and the
capped retry reached linking. Candidate `3c3ceda` removes a duplicate
InitThread object from the directed target, which already compiles
the instrumented body through its shim. That retry passed all
C04409 and heap-lock/thread fixture targets on the five discs and
6,222,800 aggregate checks. The eleven logs and executables are hash
verified in `frontier-thread-events-shim.sha256`.

Composition `97cfe1e` combines the verified projection and hash
changes, the thread proof repairs and both semaphore callers from
`29b9073`. All five semaphore binders and 1,831 thunk rows passed.
The ten capped proof targets passed at `762dc74`, with 35 hash and
75 semaphore comparisons. Their logs and executable hashes verified.
The aggregate suite has started. Gameplay verification remains open.

The supplemental L0 runner waits for both recovery captures, then
replays newly covered pairs from hash-verified snapshot manifests.
It emits separate receipts for zC and m1C against the pinned Wave 7
executables. The synthetic orchestration check verified that it skips
a scene with no gains, preserves existing receipts and refuses changed
snapshots. The live runner is queued after the Mugen 1 circle capture.

The private `w7-missing-stock-profile.tsv` maps the 37 unobserved
Zettai and Mugen 1 pairs to exact entry PCs and recorded stock
caller counts. None was entered in the archived stock profiles of
the same 5,200-frame routes. The leaf proof exercises 25 of those
pairs. C04057 is the only missing routine with a recorded direct
caller on either disc. C03708 can call its source-null path only when
the two helper results are 1 and 0 and the manager word at +0x54 is
zero. The archived profiles confirm caller execution, without
showing those branch inputs.

The completed Zettai and Mugen 1 capture directories contain 53
Wave 7 candidate snapshots. Their headers match the disc and entry
PC for every covered pair. Thirteen pairs have a held-out snapshot.
No snapshot was found for the 37 missing pairs in those directories.
The private `w7-completed-primary-snapshots.sha256` manifest verified
all 53 files. The inventory is input evidence for replay.

A separate replay is queued for those sealed inputs after the primary
capture exits. It stages only the 53 manifested snapshots, verifies
their hashes and original gameplay receipts, and writes new
`w7-l0-primary-preview-*.tsv` receipts. This pair of output files is
independent of the full Wave 7 acceptance sweep. Synthetic staging
checks passed, and the scratch tree is removed on exit.

The private `check_ga2_l0.py` validates replay receipts against the
run's binary hash, exit record, full emitted rows and replay totals.
It passed all five retired Wave 6 replays (250 snapshots, 57 held out)
and rejected a receipt with the visible and held-out counts altered.
Wave 7 preview and supplemental receipts can use the same check
when their jobs complete.


The four-hour automatic build cleanup retries after 15 minutes when
the project build or cleanup lock is held. The service was observed
in its retry state during Wave 13's build. Retired Wave 6 compiler
objects freed 2,076,336,128 allocated bytes. The five gameplay
executables passed hash checks after cleanup.

## Continuation prompt
"Continue the Galaxy Angel II decompilation as coordinator. Read `HANDOFF.md` (standing instructions, state, workflow,
open items), `AGENTS.md` and `docs/CONVENTIONS.md`. Finish any wave in flight (gate, merge with
`coord/merge_slice.sh`, clean up, export), then plan the next wave: claim slices, launch Sonnet translators with the
brief, audit their work, gate the integration tree and merge. Rewrite HANDOFF.md before you stop."

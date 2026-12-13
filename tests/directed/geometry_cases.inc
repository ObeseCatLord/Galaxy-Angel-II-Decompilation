constexpr unsigned kGridCases = 6, kCollectCases = 6, kFilterCases = 10;

void seedGrid(uint8_t *ram, R5900Context &ctx, unsigned variant)
{
    constexpr uint32_t kSelf = 0x00900000u;
    constexpr uint32_t kCols = 0x00901000u;
    constexpr uint32_t kCells = 0x00902000u;
    constexpr uint32_t kHeads = 0x00910000u;
    constexpr uint32_t kNodes = 0x00920000u;
    constexpr uint32_t kPayloadA = 0x00940000u;
    constexpr uint32_t kPayloadB = 0x00940100u;
    constexpr uint32_t kPayloadMiss = 0x00940200u;
    constexpr uint32_t kPointA = 0x00950000u;
    constexpr uint32_t kPointB = 0x00950020u;
    constexpr uint32_t kOut = 0x00950040u;
    constexpr uint32_t kPairTable = 0x00960000u;
    constexpr uint32_t kRecords = 0x00961000u;

    // The fixture reserves and initializes only guest RAM [0x900000, 0xa00000).
    std::memset(ram + kSelf, 0, 0x00100000u);
    const auto put32 = [ram](uint32_t address, uint32_t value)
    {
        std::memcpy(ram + address, &value, sizeof(value));
    };
    const auto putFloat = [ram](uint32_t address, float value)
    {
        std::memcpy(ram + address, &value, sizeof(value));
    };
    const auto setTri = [&](uint32_t p, float x0, float y0, float x1, float y1,
                            float x2, float y2, uint32_t id)
    {
        putFloat(p, x0); putFloat(p + 8u, y0);
        putFloat(p + 0x10u, x1); putFloat(p + 0x18u, y1);
        putFloat(p + 0x20u, x2); putFloat(p + 0x28u, y2);
        put32(p + 0x3cu, id);
    };
    const auto cellHead = [](uint32_t x, uint32_t y)
    {
        return kHeads + (x * 32u + y) * 0x10u;
    };
    const auto setList = [&](uint32_t x, uint32_t y, uint32_t payload)
    {
        const uint32_t head = cellHead(x, y);
        const uint32_t cell = kCells + x * 0x200u + y * 8u;
        const uint32_t node = kNodes + (x * 32u + y) * 0x100u;
        put32(cell + 4u, head);
        if (!payload)
        {
            put32(head, head);
            return;
        }
        put32(head, node);
        put32(node, head);
        put32(node + 8u, payload);
    };
    const auto setListTwo = [&](uint32_t x, uint32_t y, uint32_t first, uint32_t second)
    {
        const uint32_t head = cellHead(x, y);
        const uint32_t cell = kCells + x * 0x200u + y * 8u;
        const uint32_t node0 = kNodes + (x * 32u + y) * 0x100u;
        const uint32_t node1 = node0 + 0x20u;
        put32(cell + 4u, head);
        put32(head, node0);
        put32(node0, node1); put32(node0 + 8u, first);
        put32(node1, head); put32(node1 + 8u, second);
    };

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kColumnsOffset = 0x14u;
#else
    constexpr uint32_t kColumnsOffset = 0x1cu;
#endif
#if GA2_FAMILY_IS(A)
    constexpr uint32_t kStrideOffset = 0x0cu;
    constexpr uint32_t kPairOffset = 0x20u;
    constexpr uint32_t kRecordsOffset = 0x10u;
#else
    constexpr uint32_t kStrideOffset = 0x14u;
    constexpr uint32_t kPairOffset = 0x28u;
    constexpr uint32_t kRecordsOffset = 0x18u;
#endif

    put32(kSelf + 4u, 16u); put32(kSelf + 8u, 24u);
    put32(kSelf + 0x0cu, 16u); put32(kSelf + 0x10u, 24u);
    put32(kSelf + kColumnsOffset, kCols);
    for (uint32_t x = 0; x < 32u; ++x)
    {
        put32(kCols + x * 4u, kCells + x * 0x200u);
        for (uint32_t y = 0; y < 32u; ++y)
            setList(x, y, 0u);
    }

    // Point A maps to cell (2,2); point B maps to (3,3) under C01767's
    // thousandth scaling and cellOf rounding. Their triangles contain them.
    putFloat(kPointA, 10000.0f); putFloat(kPointA + 4u, 11.0f);
    putFloat(kPointA + 8u, 10000.0f); putFloat(kPointA + 12u, 12.0f);
    putFloat(kPointB, 18000.0f); putFloat(kPointB + 4u, 21.0f);
    putFloat(kPointB + 8u, 18000.0f); putFloat(kPointB + 12u, 22.0f);
    putFloat(kOut, -1.0f); putFloat(kOut + 4u, -2.0f);
    putFloat(kOut + 8u, -3.0f); putFloat(kOut + 12u, -4.0f);
    setTri(kPayloadA, 0.0f, 0.0f, 100.0f, 0.0f, 0.0f, 100.0f, 7u);
    setTri(kPayloadB, 15.0f, 15.0f, 25.0f, 15.0f, 15.0f, 25.0f, 7u);
    setTri(kPayloadMiss, 200.0f, 200.0f, 300.0f, 200.0f, 200.0f, 300.0f, 4u);
    put32(kSelf + kStrideOffset, 16u);
    put32(kSelf + kPairOffset, kPairTable);
    put32(kSelf + kRecordsOffset, kRecords);
    std::memcpy(ram + kPairTable + 7u * 16u + 9u, "\x03", 1);
    putFloat(kRecords + 3u * 0x40u + 0x30u, 1.25f);
    putFloat(kRecords + 3u * 0x40u + 0x34u, -2.5f);
    putFloat(kRecords + 3u * 0x40u + 0x38u, 0.5f);

    switch (variant)
    {
    case 0: // A hit, B miss: zero result and copy B.
        setList(2u, 2u, kPayloadA);
        break;
    case 1: // Equal IDs: success and copy B.
        setList(2u, 2u, kPayloadA);
        setList(3u, 3u, kPayloadB);
        break;
    case 2: // Ordered pair 7*stride+9 selects record 3.
        setTri(kPayloadB, 15.0f, 15.0f, 25.0f, 15.0f, 15.0f, 25.0f, 9u);
        setList(2u, 2u, kPayloadA);
        setList(3u, 3u, kPayloadB);
        break;
    case 3: // A miss short-circuits before B search.
        setList(3u, 3u, kPayloadB);
        break;
    case 4: // First candidate misses; the later candidate is tested and resolves.
        setTri(kPayloadB, 15.0f, 15.0f, 25.0f, 15.0f, 15.0f, 25.0f, 9u);
        setListTwo(2u, 2u, kPayloadMiss, kPayloadA);
        setList(3u, 3u, kPayloadB);
        break;
    case 5: // ID 0xffffffff from a containing payload is the miss sentinel.
        setTri(kPayloadA, 0.0f, 0.0f, 100.0f, 0.0f, 0.0f, 100.0f, 0xffffffffu);
        setList(2u, 2u, kPayloadA);
        setList(3u, 3u, kPayloadB);
        break;
    default:
        return;
    }

    // Generated five-disc thunk signatures use four 32-bit argument lanes:
    // a0=self, a1=out, a2=pointA, a3=pointB. Caller setup owns SP and RA.
    setScalarReg(ctx.r[4], kSelf);
    setScalarReg(ctx.r[5], kOut);
    setScalarReg(ctx.r[6], kPointA);
    setScalarReg(ctx.r[7], kPointB);
}

void seedCollect(uint8_t *ram, R5900Context &ctx, unsigned variant)
{
    const unsigned choice = variant % 6u;
    constexpr uint32_t kScene = 0x00900000u;
    constexpr uint32_t kOwner = 0x00900100u;
    constexpr uint32_t kGame = 0x00900200u;
    constexpr uint32_t kScreen = 0x00901000u;
    constexpr uint32_t kVectors = 0x00901100u;
    constexpr uint32_t kClip = 0x00901200u;
    constexpr uint32_t kPoint = 0x00901300u;
    constexpr uint32_t kItems = 0x00901400u;
    constexpr uint32_t kItemA = 0x00902000u;
    constexpr uint32_t kItemB = 0x00902100u;
    constexpr uint32_t kModelA = 0x00903000u;
    constexpr uint32_t kModelB = 0x00903100u;
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kProjectionOffset = 0x4d0u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kProjectionOffset = 0x570u;
#else
    constexpr uint32_t kProjectionOffset = 0x4c0u;
#endif

    std::memset(ram + kScene, 0, 0x4000u);
    const auto put32 = [ram](uint32_t address, uint32_t value)
    {
        std::memcpy(ram + address, &value, sizeof(value));
    };
    const auto putFloat = [ram](uint32_t address, float value)
    {
        std::memcpy(ram + address, &value, sizeof(value));
    };
    const auto setReg = [&ctx](unsigned index, uint64_t value)
    {
        setScalarReg(ctx.r[index], value);
    };
    const auto identity = [&putFloat](uint32_t address)
    {
        for (unsigned i = 0; i < 4; ++i)
            putFloat(address + 0x14u * i, 1.0f);
    };

    // Scene owner -> game/camera chain, plus the global used by C01738.
    put32(kScene + 8u, kItems);
    put32(kScene + 0xcu, kItems + 8u);
    put32(kScene + 0x14u, kOwner);
    put32(kOwner + 8u, kGame);
    put32(kData_GamePtr_2cca6c, kGame);
    identity(kGame + 0x90u);
    putFloat(kGame + 0xc0u, 0.0f);
    putFloat(kGame + 0xc4u, 0.0f);
    putFloat(kGame + 0xc8u, 0.0f);
    putFloat(kGame + 0xccu, 1.0f);

    // Projection puts the two points near screen center with homogeneous W=1.
    const uint32_t projection = kGame + kProjectionOffset;
    identity(projection);
    putFloat(projection + 0x30u, 2048.0f);
    putFloat(projection + 0x34u, 2048.0f);

    // Identity model transforms; world points are one and two units along +X.
    identity(kModelA + 0x90u);
    identity(kModelB + 0x90u);
    put32(kItemA + 8u, kModelA);
    put32(kItemB + 8u, kModelB);
    put32(kItemA + 0x8cu, 1u);
    put32(kItemB + 0x8cu, choice == 3u ? 0u : 1u);
    putFloat(kItemA + 0xd0u, 1.0f);
    putFloat(kItemA + 0xd4u, 0.0f);
    putFloat(kItemA + 0xd8u, 0.0f);
    putFloat(kItemA + 0xdcu, 1.0f);
    putFloat(kItemB + 0xd0u, 2.0f);
    putFloat(kItemB + 0xd4u, 0.0f);
    putFloat(kItemB + 0xd8u, 0.0f);
    putFloat(kItemB + 0xdcu, 1.0f);
    put32(kItems, kItemA);
    put32(kItems + 4u, kItemB);

    putFloat(kPoint, 4.0f);
    putFloat(kPoint + 4u, 0.0f);
    putFloat(kPoint + 8u, 0.0f);
    putFloat(kPoint + 12u, 1.0f);
    putFloat(kClip, choice == 4u ? 400.0f : 319.0f);
    putFloat(kClip + 4u, 239.0f);
    putFloat(kClip + 8u, 323.0f);
    putFloat(kClip + 12u, 241.0f);
    if (choice == 5u)
        putFloat(projection + 0x3cu, 0.0f); // Zero homogeneous W: no output stores.

    // Output sentinels expose untouched slots on range, clip, and W rejection paths.
    for (unsigned i = 0; i < 4; ++i)
        put32(kScreen + 4u * i, 0x6bad0000u + i);
    for (unsigned i = 0; i < 8; ++i)
        put32(kVectors + 4u * i, 0x7ace0000u + i);

    setReg(4, kScene);                         // a0: scene
    setReg(5, kScreen);                        // a1: screen output
    setReg(6, kVectors);                       // a2: world-vector output
    setReg(7, choice == 2u ? 1u : 2u);         // a3: output cap
    setReg(8, kClip);                          // t0: clip rectangle
    setReg(9, kPoint);                         // t1: point
    ctx.f[12] = choice == 1u ? 2.0f : 4.0f;    // f12: radius
}

void seedFilter(uint8_t *ram, R5900Context &ctx, unsigned variant)
{
    constexpr uint32_t kRamBase = 0x00900000u;
    constexpr uint32_t kRamSize = 0x00100000u;
    constexpr uint32_t kGame = 0x00900000u;
    constexpr uint32_t kOwner = 0x00900100u;
    constexpr uint32_t kSelf = 0x00900200u;
    constexpr uint32_t kItems = 0x00900300u;
    constexpr uint32_t kBounds = 0x00900400u;
    constexpr uint32_t kPoint = 0x00900420u;
    constexpr uint32_t kCandidates = 0x00900c00u;
    constexpr uint32_t kItemA = 0x00900600u;
    constexpr uint32_t kItemB = 0x00900800u;
    constexpr uint32_t kModelA = 0x00900a00u;
    constexpr uint32_t kModelB = 0x00900b00u;


    std::memset(ram + kRamBase, 0, kRamSize);
    const uint32_t owner = kOwner;
    const uint32_t game = kGame;
    std::memcpy(ram + kSelf + 0x14u, &owner, sizeof(owner));
    std::memcpy(ram + kOwner + 8u, &game, sizeof(game));

    // C02338 reads camera position at game+0xc0 and its orientation vector at game+0x90.
    uint32_t word = 0x3f800000u; // +1.0f
    std::memcpy(ram + kGame + 0x90u, &word, sizeof(word));
    word = 0x40000000u; // camera X = +2.0f
    std::memcpy(ram + kGame + 0xc0u, &word, sizeof(word));
    const uint32_t zero = 0u;
    std::memcpy(ram + kGame + 0xc4u, &zero, sizeof(zero));
    std::memcpy(ram + kGame + 0xc8u, &zero, sizeof(zero));
    std::memcpy(ram + kPoint, &zero, sizeof(zero));
    std::memcpy(ram + kPoint + 4u, &zero, sizeof(zero));
    std::memcpy(ram + kPoint + 8u, &zero, sizeof(zero));

    // Identity object transforms, using the 0x14-byte diagonal stride in the tests.
    for (unsigned i = 0; i < 4; ++i)
    {
        word = 0x3f800000u;
        std::memcpy(ram + kModelA + 0x90u + 0x14u * i, &word, sizeof(word));
        std::memcpy(ram + kModelB + 0x90u + 0x14u * i, &word, sizeof(word));
    }
    const uint32_t modelA = kModelA;
    const uint32_t modelB = kModelB;
    const int32_t active = 1;
    std::memcpy(ram + kItemA + 8u, &modelA, sizeof(modelA));
    std::memcpy(ram + kItemB + 8u, &modelB, sizeof(modelB));
    std::memcpy(ram + kItemA + 0x8cu, &active, sizeof(active));
    std::memcpy(ram + kItemB + 0x8cu, &active, sizeof(active));
    const uint32_t itemAX = 0x40000000u; // A transforms to (2,0,0,1), retained at distance^2=4.
    const uint32_t itemBX = 0x40400000u; // B transforms to (3,0,0,1), behind the oriented axis.
    std::memcpy(ram + kItemA + 0xd0u, &itemAX, sizeof(itemAX));
    std::memcpy(ram + kItemB + 0xd0u, &itemBX, sizeof(itemBX));
    word = 0x3f800000u;
    std::memcpy(ram + kItemA + 0xdcu, &word, sizeof(word));
    std::memcpy(ram + kItemB + 0xdcu, &word, sizeof(word));

    // The original six cases reject before projection. New cases seed a live projection matrix below.
    const uint32_t minBound = 0xc47a0000u; // -1000.0f
    const uint32_t maxBound = 0x447a0000u; // +1000.0f
    std::memcpy(ram + kBounds, &minBound, sizeof(minBound));
    std::memcpy(ram + kBounds + 4u, &minBound, sizeof(minBound));
    std::memcpy(ram + kBounds + 8u, &maxBound, sizeof(maxBound));
    std::memcpy(ram + kBounds + 12u, &maxBound, sizeof(maxBound));

    uint32_t count = 2u;
    uint32_t radiusBits = 0x40400000u; // 3.0f
    uint32_t slot0 = kItemA;
    uint32_t slot1 = kItemB;
    uint32_t candidate0 = kItemA;
    uint32_t candidate1 = kItemB;
    uint32_t candidateBegin = kCandidates;
    uint32_t candidateEnd = kCandidates + 8u;

    // 0: range rejection clears both populated entries before any candidate traversal.
    // 1: non-positive count exits without touching the populated list.
    // 2: invalid existing entry is cleared; the sole invalid candidate is skipped.
    // 3: out-of-range existing entry is cleared; the sole invalid candidate is skipped.
    // 4: empty list plus invalid sole candidate leaves no candidate eligible for projection.
    // 5: retain A, reject B on the negative facing test, and skip A as already present.
    // 6: project the forward B candidate and insert it into the open slot.
    // 7: project B but reject it at the left clip bound, then skip duplicate A.
    // 8: project B with homogeneous W=0, then skip duplicate A.
    // 9: retain A and B with one free slot; both candidates are skipped as duplicates.
    if (variant >= kFilterCases)
        variant = 0u;
    if (variant == 0u)
    {
        radiusBits = 0x3f800000u; // 1.0f; camera/point distance^2 is 16.
        word = 0x40800000u;       // camera X = +4.0f
        std::memcpy(ram + kGame + 0xc0u, &word, sizeof(word));
    }
    else if (variant == 1u)
    {
        count = 0u;
        slot0 = kItemA;
        slot1 = kItemB;
        candidateBegin = kCandidates;
        candidateEnd = kCandidates;
        word = zero;
        std::memcpy(ram + kGame + 0xc0u, &word, sizeof(word));
    }
    else if (variant == 2u)
    {
        count = 1u;
        slot1 = zero;
        candidate0 = kItemB;
        candidateBegin = kCandidates + 4u;
        candidateEnd = kCandidates + 8u;
        word = zero;
        std::memcpy(ram + kItemA + 0x8cu, &word, sizeof(word));
        std::memcpy(ram + kItemB + 0x8cu, &word, sizeof(word));
    }
    else if (variant == 3u)
    {
        count = 1u;
        slot1 = zero;
        candidate0 = kItemB;
        candidateBegin = kCandidates + 4u;
        candidateEnd = kCandidates + 8u;
        word = 0x41a00000u; // existing A X = +20.0f, beyond the camera/point distance.
        std::memcpy(ram + kItemA + 0xd0u, &word, sizeof(word));
        word = zero;
        std::memcpy(ram + kItemB + 0x8cu, &word, sizeof(word));
    }
    else if (variant == 4u)
    {
        count = 1u;
        slot0 = zero;
        slot1 = zero;
        candidate0 = kItemB;
        candidateBegin = kCandidates + 4u;
        candidateEnd = kCandidates + 8u;
        word = zero;
        std::memcpy(ram + kItemB + 0x8cu, &word, sizeof(word));
    }
    else if (variant == 5u)
    {
        count = 2u;
        slot1 = zero;
    }
    else if (variant >= 6u && variant <= 8u)
    {
        count = 2u;
        slot0 = kItemA;
        slot1 = zero;
        word = 0x3f800000u; // B is one unit in front of the camera along the oriented axis.
        std::memcpy(ram + kItemB + 0xd0u, &word, sizeof(word));
        if (variant == 7u)
        {
            word = 0x43a10000u; // xmin=322; the projected x is 321.
            std::memcpy(ram + kBounds, &word, sizeof(word));
        }
    }
    else // variant 9
    {
        count = 3u;
        slot0 = kItemA;
        slot1 = kItemB;
        word = 0x3f800000u; // Keep B in range and forward; its candidate pointer is already retained.
        std::memcpy(ram + kItemB + 0xd0u, &word, sizeof(word));
    }

    if (variant >= 6u && variant <= 8u)
    {
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t kProjectionOffset = 0x4d0u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kProjectionOffset = 0x570u;
#else
        constexpr uint32_t kProjectionOffset = 0x4c0u;
#endif
        const uint32_t projection = kGame + kProjectionOffset;
        const uint32_t gamePointer = kGame;
        std::memcpy(ram + kData_GamePtr_2cca6c, &gamePointer, sizeof(gamePointer));
        for (unsigned i = 0; i < 4; ++i)
        {
            word = 0x3f800000u;
            std::memcpy(ram + projection + 0x14u * i, &word, sizeof(word));
        }
        word = 0x45000000u; // translate X/Y into the screen coordinate origin used by the game.
        std::memcpy(ram + projection + 0x30u, &word, sizeof(word));
        std::memcpy(ram + projection + 0x34u, &word, sizeof(word));
        if (variant == 8u)
        {
            word = zero; // W=0 must take the generated no-insertion path.
            std::memcpy(ram + projection + 0x3cu, &word, sizeof(word));
        }
    }

    std::memcpy(ram + kSelf + 8u, &candidateBegin, sizeof(candidateBegin));
    std::memcpy(ram + kSelf + 0xcu, &candidateEnd, sizeof(candidateEnd));
    std::memcpy(ram + kItems, &slot0, sizeof(slot0));
    std::memcpy(ram + kItems + 4u, &slot1, sizeof(slot1));
    std::memcpy(ram + kCandidates, &candidate0, sizeof(candidate0));
    std::memcpy(ram + kCandidates + 4u, &candidate1, sizeof(candidate1));

    setScalarReg(ctx.r[4], kSelf);       // a0: self
    setScalarReg(ctx.r[5], kItems);      // a1: item slots
    setScalarReg(ctx.r[6], count);       // a2: count
    setScalarReg(ctx.r[7], kBounds);     // a3: bounds
    setScalarReg(ctx.r[8], kPoint);      // t0: point (fifth integer/pointer arg)
    std::memcpy(&ctx.f[12], &radiusBits, sizeof(radiusBits));         // f12: first float arg
}

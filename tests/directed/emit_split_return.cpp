// Generate the Mugen 2 reference from an authenticated executable slice.
// Only the emitter reads the slot beyond the original six-instruction body.
#include "ps2recomp/code_generator.h"
#include "ps2recomp/r5900_decoder.h"
#include <array>
#include <fstream>
#include <iostream>

int main(int argc, char **argv)
{
    using namespace ps2recomp;
    if (argc != 3)
        return 2;
    std::array<uint8_t, 28> bytes{};
    std::ifstream input(argv[1], std::ios::binary);
    if (!input.read(reinterpret_cast<char *>(bytes.data()), bytes.size()) || input.peek() != EOF)
        return 3;

    Function func{};
    func.name = "static_ref_mugen_2_C02909";
    func.start = 0x1bffe8u;
    func.end = 0x1c0000u;
    func.isRecompiled = true;
    const std::vector<Section> sections{{".text", func.start, 28u, 0u, true, false, false, false, bytes.data()}};
    CodeGenerator generator({}, sections);
    generator.setRenamedFunctions({{func.start, func.name}});
    R5900Decoder decoder;
    const auto decode = [&](unsigned i) {
        const uint32_t word = uint32_t(bytes[i]) | (uint32_t(bytes[i + 1]) << 8) |
                              (uint32_t(bytes[i + 2]) << 16) | (uint32_t(bytes[i + 3]) << 24);
        return decoder.decodeInstruction(func.start + i, word);
    };
    for (unsigned i = 0; i < 24; i += 4)
        func.instructions.push_back(decode(i));
    const auto split = generator.generateFunction(func, func.instructions, true);
    func.instructions.push_back(decode(24));
    const auto contiguous = generator.generateFunction(func, func.instructions, true);
    if (split != contiguous || split.find("WRITE32(") == std::string::npos ||
        split.find("WRITE32(") != split.rfind("WRITE32("))
    {
        std::cerr << "C02909 split return differs from contiguous emission or lost the store\n";
        return 4;
    }
    std::ofstream output(argv[2], std::ios::binary);
    output << split;
    output.close();
    return output ? 0 : 5;
}

#pragma once

#include <cxxtest/TestSuite.h>
#include "../puzzle_id/Sha256.hpp"

class Sha256Test : public CxxTest::TestSuite {
public:
    void testStandardVectors()
    {
        const std::array<std::uint32_t, 8> singleBlock{
            0xba7816bf, 0x8f01cfea, 0x414140de, 0x5dae2223,
            0xb00361a3, 0x96177a9c, 0xb410ff61, 0xf20015ad,
        };
        TS_ASSERT(kenken::detail::sha256("abc") == singleBlock);

        // A 56-byte input requires an additional block for padding and length.
        const std::array<std::uint32_t, 8> twoBlocks{
            0x248d6a61, 0xd20638b8, 0xe5c02693, 0x0c3e6039,
            0xa33ce459, 0x64ff2167, 0xf6ecedd4, 0x19db06c1,
        };
        TS_ASSERT(kenken::detail::sha256(
                      "abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq") == twoBlocks);
    }
};

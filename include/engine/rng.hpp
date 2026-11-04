#pragma once

#include <cstdint>
#include <random>

namespace engine {

/**
 * Purpose: centralize all reproducible random choices used by board generation.
 * Invariants: the wrapped generator is advanced only by the public random
 * methods, and a copied seed reproduces the same sequence.
 * Public complexity: construction, seed, next_u32, and uniform are O(1) time
 * and O(1) space.
 * Syllabus unit: Unit 1 (deterministic algorithm support).
 */
class Random {
public:
    explicit Random(std::uint64_t seed = 0U) : seed_(seed), generator_(seed) {}

    void seed(std::uint64_t value) noexcept {
        seed_ = value;
        generator_.seed(value);
    }

    [[nodiscard]] std::uint64_t seed_value() const noexcept { return seed_; }
    [[nodiscard]] std::uint32_t next_u32() noexcept { return generator_(); }

    [[nodiscard]] int uniform_int(int low, int high) {
        std::uniform_int_distribution<int> distribution(low, high);
        return distribution(generator_);
    }

private:
    std::uint64_t seed_;
    std::mt19937_64 generator_;
};

}  // namespace engine

#include "engine/rng.hpp"

// Random is intentionally header-defined so engine clients can use it without
// exposing any GUI or service dependency. This translation unit anchors the
// core library's RNG component in the build.

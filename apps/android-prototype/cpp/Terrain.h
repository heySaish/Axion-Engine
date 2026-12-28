#pragma once

#include "axion/renderer/MeshData.h"

namespace axion::prototype {

// Single deterministic terrain height function. Mesh generation AND any
// height sampling (vehicle ground height in later slices) must call this
// exact function so the visible terrain and the logical terrain never
// disagree. Pure: same inputs -> same outputs, no state, no RNG.
float TerrainHeight(float x, float z);

// Grid mesh over [-size/2, size/2] on both axes with `segmentsPerSide`
// cells per side. Vertices are (segments+1)^2, indices 6*segments^2
// (two triangles per cell), normals from the height gradient, colors
// mapped from height. Returns an invalid (empty) MeshData for bad inputs
// (non-positive size/segments), which callers must check.
renderer::MeshData BuildTerrainMesh(float sizeMeters, int segmentsPerSide);

}  // namespace axion::prototype

// SPDX-License-Identifier: MPL-2.0
#include "m0_scene.hpp"

namespace owe::game {

M0Scene::M0Scene() {
    // Grounded architectural reference monolith + stepped coastal concrete plinth (testbed only).
    const Vec3 warmConcrete{0.78f, 0.75f, 0.71f};
    const Vec3 darkSlate{0.18f, 0.21f, 0.26f};
    const Vec3 coralAccent{0.92f, 0.40f, 0.33f};
    const Vec3 glassTint{0.20f, 0.44f, 0.62f};

    // Broad stepped base plinth for horizon/proportion reference.
    addBox({0.0f, 0.16f, 0.0f}, {2.6f, 0.16f, 2.2f}, darkSlate);
    addBox({0.0f, 0.42f, 0.0f}, {2.0f, 0.10f, 1.6f}, warmConcrete);

    // Primary lit reference block (asymmetric architectural massing).
    addBox({-0.25f, 2.02f, 0.0f}, {1.05f, 1.50f, 0.90f}, warmConcrete);

    // Vertical glazed recess panel + warm coastal accent cornice stripe.
    addBox({0.84f, 2.02f, 0.0f}, {0.10f, 1.28f, 0.70f}, glassTint);
    addBox({-0.20f, 3.60f, 0.0f}, {1.16f, 0.12f, 1.00f}, coralAccent);

    // Secondary meter-scale marker block on +X/+Z to verify perspective & chirality.
    addBox({2.1f, 0.50f, 1.15f}, {0.35f, 0.50f, 0.35f}, coralAccent);
}

void M0Scene::addBox(const Vec3& c, const Vec3& h, const Vec3& col) {
    const Vec3 p000{c.x - h.x, c.y - h.y, c.z - h.z};
    const Vec3 p001{c.x - h.x, c.y - h.y, c.z + h.z};
    const Vec3 p010{c.x - h.x, c.y + h.y, c.z - h.z};
    const Vec3 p011{c.x - h.x, c.y + h.y, c.z + h.z};
    const Vec3 p100{c.x + h.x, c.y - h.y, c.z - h.z};
    const Vec3 p101{c.x + h.x, c.y - h.y, c.z + h.z};
    const Vec3 p110{c.x + h.x, c.y + h.y, c.z - h.z};
    const Vec3 p111{c.x + h.x, c.y + h.y, c.z + h.z};

    auto pushFace = [this, &col](const Vec3& a, const Vec3& b, const Vec3& d, const Vec3& e, const Vec3& n) {
        mVertices.push_back({a, n, col});
        mVertices.push_back({b, n, col});
        mVertices.push_back({d, n, col});
        mVertices.push_back({a, n, col});
        mVertices.push_back({d, n, col});
        mVertices.push_back({e, n, col});
    };

    // Counter-clockwise winding viewed from outside each face.
    pushFace(p001, p101, p111, p011, {0.0f, 0.0f, 1.0f});   // +Z
    pushFace(p100, p000, p010, p110, {0.0f, 0.0f, -1.0f});  // -Z
    pushFace(p101, p100, p110, p111, {1.0f, 0.0f, 0.0f});   // +X
    pushFace(p000, p001, p011, p010, {-1.0f, 0.0f, 0.0f});  // -X
    pushFace(p011, p111, p110, p010, {0.0f, 1.0f, 0.0f});   // +Y
    pushFace(p000, p100, p101, p001, {0.0f, -1.0f, 0.0f});  // -Y
}

}  // namespace owe::game

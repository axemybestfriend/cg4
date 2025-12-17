#pragma once
#include <vector>
#include <cstdint>
#include <cmath>
#include <algorithm>

#include <glad/glad.h>
#include <glm/glm.hpp>
#include <glm/gtc/constants.hpp>
#include <glm/gtc/matrix_transform.hpp>

// =====================================================
// Vertex + Mesh
// =====================================================
struct StadiumVertex {
    glm::vec3 pos;
    glm::vec3 normal;
    float ao;           // location=2
};

struct SimpleMesh {
    GLuint VAO = 0, VBO = 0, EBO = 0;
    GLsizei indexCount = 0;

    void destroy() {
        if (EBO) glDeleteBuffers(1, &EBO);
        if (VBO) glDeleteBuffers(1, &VBO);
        if (VAO) glDeleteVertexArrays(1, &VAO);
        VAO = VBO = EBO = 0;
        indexCount = 0;
    }

    void upload(const std::vector<StadiumVertex>& verts,
        const std::vector<uint32_t>& inds) {
        destroy();
        indexCount = (GLsizei)inds.size();

        glGenVertexArrays(1, &VAO);
        glGenBuffers(1, &VBO);
        glGenBuffers(1, &EBO);

        glBindVertexArray(VAO);

        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glBufferData(GL_ARRAY_BUFFER,
            verts.size() * sizeof(StadiumVertex),
            verts.data(),
            GL_STATIC_DRAW);

        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER,
            inds.size() * sizeof(uint32_t),
            inds.data(),
            GL_STATIC_DRAW);

        // location 0: pos
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(StadiumVertex), (void*)0);
        glEnableVertexAttribArray(0);

        // location 1: normal
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(StadiumVertex),
            (void*)offsetof(StadiumVertex, normal));
        glEnableVertexAttribArray(1);

        // location 2: ao
        glVertexAttribPointer(2, 1, GL_FLOAT, GL_FALSE, sizeof(StadiumVertex),
            (void*)offsetof(StadiumVertex, ao));
        glEnableVertexAttribArray(2);

        glBindVertexArray(0);
    }

    void draw() const {
        glBindVertexArray(VAO);
        glDrawElements(GL_TRIANGLES, indexCount, GL_UNSIGNED_INT, 0);
        glBindVertexArray(0);
    }
};

// =====================================================
// StadiumGenerator: 4 straight stands + aisles + stairs + roof + LOD + AO
// =====================================================
class StadiumGenerator {
public:
    // ---------------- Field dimensions (meters) ----------------
    float fieldLength = 105.0f; // along Z
    float fieldWidth = 68.0f;  // along X

    // ---------------- Spacing from field ----------------
    float gapFromField = 8.0f;     // distance from touchline to inner edge of stand
    float standDepth = 28.0f;    // depth outward from inner edge

    // ---------------- Stand shape ----------------
    float stepH = 0.55f;
    float stepD = 1.60f;

    int tiersHi = 18;
    int tiersMed = 12;
    int tiersLo = 7;

    // ---------------- Aisles (openings) ----------------
    // along stand width (X for North/South, X for East/West after rotation)
    int aislesLongSide = 4;   // for East/West (long side)
    int aislesShortSide = 3;   // for North/South (short side)
    float aisleWidth = 3.2f;   // meters (opening width)
    bool buildAisleSideWalls = true; // close the cut edges with vertical walls (nice)

    // ---------------- Stairs (separate mesh) ----------------
    bool buildStairs = true;
    float stairWidth = 2.4f;   // meters (must be <= aisleWidth)
    float stairInset = 0.6f;   // shift inside aisle (visual)
    float stairBlockDepth = 0.85f; // each stair “brick” depth

    // ---------------- Roof (4 sides) ----------------
    bool buildRoof = true;
    float roofOverhang = 7.0f; // outward overhang
    float roofRise = 3.0f;     // vertical rise from inner to outer edge
    float roofThickness = 0.25f;

    // ---------------- LOD distances ----------------
    float lodMedDist = 140.0f;
    float lodLoDist = 220.0f;

    // ---------------- AO parameters ----------------
    // (simple vertex AO: darker on risers & under roof)
    float aoTread = 1.00f;
    float aoRiser0 = 0.62f;
    float aoRiser1 = 0.74f;
    float aoRoof = 0.95f;
    float aoStairs = 0.85f;

    // ---------------- Meshes ----------------
    SimpleMesh standsHi, standsMed, standsLo;
    SimpleMesh stairsMesh;   // only HI by default
    SimpleMesh roofMesh;     // shown on HI+MED

    // ---------------- API ----------------
    void buildAll() {
        buildStandsLOD();
        if (buildStairs) buildStairsMesh();
        if (buildRoof)   buildRoofMesh();
    }

    void destroyAll() {
        standsHi.destroy(); standsMed.destroy(); standsLo.destroy();
        stairsMesh.destroy();
        roofMesh.destroy();
    }

    // call each frame
    void draw(const glm::vec3& camPos) {
        float d = glm::length(camPos);

        if (d > lodLoDist) {
            standsLo.draw();
            return;
        }
        if (d > lodMedDist) {
            standsMed.draw();
            if (buildRoof) roofMesh.draw();
            return;
        }

        standsHi.draw();
        if (buildStairs) stairsMesh.draw();
        if (buildRoof) roofMesh.draw();
    }

private:
    // =====================================================
    // Utilities
    // =====================================================
    static glm::mat3 normalMatrix(const glm::mat4& M) {
        return glm::transpose(glm::inverse(glm::mat3(M)));
    }

    static void pushQuad(std::vector<StadiumVertex>& v,
        std::vector<uint32_t>& i,
        const glm::vec3& a,
        const glm::vec3& b,
        const glm::vec3& c,
        const glm::vec3& d,
        const glm::vec3& n,
        float ao) {
        uint32_t idx = (uint32_t)v.size();
        v.push_back({ a, n, ao });
        v.push_back({ b, n, ao });
        v.push_back({ c, n, ao });
        v.push_back({ d, n, ao });
        // CCW
        i.insert(i.end(), { idx, idx + 1, idx + 2,  idx, idx + 2, idx + 3 });
    }

    static void pushQuadXform(std::vector<StadiumVertex>& v,
        std::vector<uint32_t>& i,
        const glm::mat4& M,
        const glm::vec3& a,
        const glm::vec3& b,
        const glm::vec3& c,
        const glm::vec3& d,
        const glm::vec3& nLocal,
        float ao) {
        glm::mat3 N = normalMatrix(M);
        glm::vec3 na = glm::normalize(N * nLocal);

        auto xf = [&](const glm::vec3& p) {
            return glm::vec3(M * glm::vec4(p, 1.0f));
            };

        pushQuad(v, i, xf(a), xf(b), xf(c), xf(d), na, ao);
    }

    static void pushBoxXform(std::vector<StadiumVertex>& v,
        std::vector<uint32_t>& i,
        const glm::mat4& M,
        const glm::vec3& center,
        const glm::vec3& size,
        float ao) {
        glm::vec3 h = size * 0.5f;
        // local corners
        glm::vec3 p000 = center + glm::vec3(-h.x, -h.y, -h.z);
        glm::vec3 p001 = center + glm::vec3(-h.x, -h.y, h.z);
        glm::vec3 p010 = center + glm::vec3(-h.x, h.y, -h.z);
        glm::vec3 p011 = center + glm::vec3(-h.x, h.y, h.z);
        glm::vec3 p100 = center + glm::vec3(h.x, -h.y, -h.z);
        glm::vec3 p101 = center + glm::vec3(h.x, -h.y, h.z);
        glm::vec3 p110 = center + glm::vec3(h.x, h.y, -h.z);
        glm::vec3 p111 = center + glm::vec3(h.x, h.y, h.z);

        // +Y, -Y, +X, -X, +Z, -Z (CCW from outside)
        pushQuadXform(v, i, M, p010, p110, p111, p011, glm::vec3(0, 1, 0), ao);
        pushQuadXform(v, i, M, p000, p001, p101, p100, glm::vec3(0, -1, 0), ao);

        pushQuadXform(v, i, M, p100, p101, p111, p110, glm::vec3(1, 0, 0), ao);
        pushQuadXform(v, i, M, p000, p010, p011, p001, glm::vec3(-1, 0, 0), ao);

        pushQuadXform(v, i, M, p001, p011, p111, p101, glm::vec3(0, 0, 1), ao);
        pushQuadXform(v, i, M, p000, p100, p110, p010, glm::vec3(0, 0, -1), ao);
    }

    // Build aisle intervals along stand width [-W/2..W/2]
    static std::vector<std::pair<float, float>> buildAisleIntervals(float width, int aisleCount, float aisleW) {
        std::vector<std::pair<float, float>> out;
        if (aisleCount <= 0) return out;

        // Evenly distribute aisle centers across width (avoid extreme edges)
        float margin = std::max(2.0f, aisleW * 0.75f);
        float left = -width * 0.5f + margin;
        float right = width * 0.5f - margin;
        if (right <= left) return out;

        for (int k = 0; k < aisleCount; k++) {
            float t = (aisleCount == 1) ? 0.5f : (float)k / (float)(aisleCount - 1);
            float c = left + (right - left) * t;
            float a0 = c - aisleW * 0.5f;
            float a1 = c + aisleW * 0.5f;
            out.push_back({ a0, a1 });
        }
        return out;
    }

    // Convert width with aisles to solid segments
    static std::vector<std::pair<float, float>> buildSolidSegments(float width,
        const std::vector<std::pair<float, float>>& aisles) {
        std::vector<std::pair<float, float>> solids;
        float L = -width * 0.5f;
        float R = width * 0.5f;

        std::vector<std::pair<float, float>> a = aisles;
        std::sort(a.begin(), a.end(), [](auto& x, auto& y) { return x.first < y.first; });

        float cur = L;
        for (auto& cut : a) {
            float c0 = std::clamp(cut.first, L, R);
            float c1 = std::clamp(cut.second, L, R);
            if (c0 > cur + 0.01f)
                solids.push_back({ cur, c0 });
            cur = std::max(cur, c1);
        }
        if (R > cur + 0.01f)
            solids.push_back({ cur, R });

        return solids;
    }

    // =====================================================
    // Core builders
    // =====================================================
    void buildStandsLOD() {
        buildFourSideStands(standsHi, tiersHi, stepH, stepD);
        buildFourSideStands(standsMed, tiersMed, stepH, stepD);
        buildFourSideStands(standsLo, tiersLo, stepH, stepD);
    }

    void buildFourSideStands(SimpleMesh& mesh, int tiers, float h, float d) {
        std::vector<StadiumVertex> v;
        std::vector<uint32_t> i;

        // Dimensions for each side (a bit oversized vs field)
        float extra = 22.0f;
        float widthNS = fieldWidth + extra; // North/South
        float widthEW = fieldLength + extra; // East/West

        // Placement: inner edge sits at field boundary + gap
        // Local stand coordinates:
        //  x: width direction [-W/2..W/2]
        //  z: depth direction [0..standDepth] (0 is inner edge)
        //  y: up
        // Then we transform to each side.

        // North: inner edge at +Z
        {
            glm::mat4 M = glm::translate(glm::mat4(1.0f),
                glm::vec3(0, 0, fieldLength * 0.5f + gapFromField));
            buildOneStand(v, i, widthNS, standDepth, tiers, h, d,
                aislesShortSide, M, /*faceOut*/ glm::vec3(0, 0, 1));
        }

        // South: inner edge at -Z, rotate 180
        {
            glm::mat4 M = glm::translate(glm::mat4(1.0f),
                glm::vec3(0, 0, -(fieldLength * 0.5f + gapFromField)));
            M = glm::rotate(M, glm::pi<float>(), glm::vec3(0, 1, 0));
            buildOneStand(v, i, widthNS, standDepth, tiers, h, d,
                aislesShortSide, M, /*faceOut*/ glm::vec3(0, 0, 1));
        }

        // East: inner edge at +X, rotate +90
        {
            glm::mat4 M = glm::translate(glm::mat4(1.0f),
                glm::vec3(fieldWidth * 0.5f + gapFromField, 0, 0));
            M = glm::rotate(M, glm::half_pi<float>(), glm::vec3(0, 1, 0));
            buildOneStand(v, i, widthEW, standDepth, tiers, h, d,
                aislesLongSide, M, /*faceOut*/ glm::vec3(0, 0, 1));
        }

        // West: inner edge at -X, rotate -90
        {
            glm::mat4 M = glm::translate(glm::mat4(1.0f),
                glm::vec3(-(fieldWidth * 0.5f + gapFromField), 0, 0));
            M = glm::rotate(M, -glm::half_pi<float>(), glm::vec3(0, 1, 0));
            buildOneStand(v, i, widthEW, standDepth, tiers, h, d,
                aislesLongSide, M, /*faceOut*/ glm::vec3(0, 0, 1));
        }

        mesh.upload(v, i);
    }

    // Build one straight stand in local coords and transform to world with M
    // faceOut is local +Z direction.
    void buildOneStand(std::vector<StadiumVertex>& v,
        std::vector<uint32_t>& i,
        float width,
        float depth,
        int tiers,
        float stepH_,
        float stepD_,
        int aisleCount,
        const glm::mat4& M,
        const glm::vec3& faceOut)
    {
        auto aisles = buildAisleIntervals(width, aisleCount, aisleWidth);
        auto solids = buildSolidSegments(width, aisles);

        // Build tiers: each tier has tread at y1 and riser at z1
        for (int t = 0; t < tiers; t++) {
            float y0 = t * stepH_;
            float y1 = y0 + stepH_;

            float z0 = t * stepD_;
            float z1 = z0 + stepD_;

            // clamp to total depth
            if (z0 > depth) break;
            z1 = std::min(z1, depth);

            // ---- TREADS (horizontal)
            for (auto& seg : solids) {
                float xL = seg.first;
                float xR = seg.second;

                // tread quad
                pushQuadXform(v, i, M,
                    glm::vec3(xL, y1, z0),
                    glm::vec3(xR, y1, z0),
                    glm::vec3(xR, y1, z1),
                    glm::vec3(xL, y1, z1),
                    glm::vec3(0, 1, 0),
                    aoTread
                );
            }

            // ---- RISERS (vertical at z1, face outward +Z in local)
            // for each solid segment -> front wall
            for (auto& seg : solids) {
                float xL = seg.first;
                float xR = seg.second;

                // riser quad
                // normal local = +Z
                pushQuadXform(v, i, M,
                    glm::vec3(xL, y0, z1),
                    glm::vec3(xR, y0, z1),
                    glm::vec3(xR, y1, z1),
                    glm::vec3(xL, y1, z1),
                    glm::vec3(0, 0, 1),
                    // a bit darker
                    (t == 0 ? aoRiser0 : aoRiser1)
                );
            }

            // ---- Aisle side walls (optional): close the cuts so there is no “open mesh edge”
            if (buildAisleSideWalls) {
                for (auto& cut : aisles) {
                    float x0 = cut.first;
                    float x1 = cut.second;

                    // left cut wall at x0 (normal -X)
                    pushQuadXform(v, i, M,
                        glm::vec3(x0, y0, z0),
                        glm::vec3(x0, y0, z1),
                        glm::vec3(x0, y1, z1),
                        glm::vec3(x0, y1, z0),
                        glm::vec3(-1, 0, 0),
                        0.75f
                    );

                    // right cut wall at x1 (normal +X)
                    pushQuadXform(v, i, M,
                        glm::vec3(x1, y0, z1),
                        glm::vec3(x1, y0, z0),
                        glm::vec3(x1, y1, z0),
                        glm::vec3(x1, y1, z1),
                        glm::vec3(1, 0, 0),
                        0.75f
                    );
                }
            }
        }
    }

    // =====================================================
    // Stairs (separate mesh): place stair blocks inside each aisle, one per tier
    // =====================================================
    void buildStairsMesh() {
        std::vector<StadiumVertex> v;
        std::vector<uint32_t> i;

        float extra = 22.0f;
        float widthNS = fieldWidth + extra;
        float widthEW = fieldLength + extra;

        // North
        {
            glm::mat4 M = glm::translate(glm::mat4(1.0f),
                glm::vec3(0, 0, fieldLength * 0.5f + gapFromField));
            buildStairsForStand(v, i, widthNS, standDepth, tiersHi,
                aislesShortSide, M);
        }
        // South
        {
            glm::mat4 M = glm::translate(glm::mat4(1.0f),
                glm::vec3(0, 0, -(fieldLength * 0.5f + gapFromField)));
            M = glm::rotate(M, glm::pi<float>(), glm::vec3(0, 1, 0));
            buildStairsForStand(v, i, widthNS, standDepth, tiersHi,
                aislesShortSide, M);
        }
        // East
        {
            glm::mat4 M = glm::translate(glm::mat4(1.0f),
                glm::vec3(fieldWidth * 0.5f + gapFromField, 0, 0));
            M = glm::rotate(M, glm::half_pi<float>(), glm::vec3(0, 1, 0));
            buildStairsForStand(v, i, widthEW, standDepth, tiersHi,
                aislesLongSide, M);
        }
        // West
        {
            glm::mat4 M = glm::translate(glm::mat4(1.0f),
                glm::vec3(-(fieldWidth * 0.5f + gapFromField), 0, 0));
            M = glm::rotate(M, -glm::half_pi<float>(), glm::vec3(0, 1, 0));
            buildStairsForStand(v, i, widthEW, standDepth, tiersHi,
                aislesLongSide, M);
        }

        stairsMesh.upload(v, i);
    }

    void buildStairsForStand(std::vector<StadiumVertex>& v,
        std::vector<uint32_t>& i,
        float standWidth,
        float depth,
        int tiers,
        int aisleCount,
        const glm::mat4& M)
    {
        auto aisles = buildAisleIntervals(standWidth, aisleCount, aisleWidth);

        float w = std::min(stairWidth, aisleWidth * 0.9f);
        float blockD = stairBlockDepth;

        for (auto& cut : aisles) {
            float centerX = 0.5f * (cut.first + cut.second);
            float xL = centerX - w * 0.5f;
            float xR = centerX + w * 0.5f;

            for (int t = 0; t < tiers; t++) {
                float y0 = t * stepH;
                float y1 = y0 + stepH;

                float z0 = t * stepD + stairInset;
                float z1 = std::min(z0 + blockD, depth);

                if (z0 > depth) break;

                // A simple “stair brick” box sitting in the aisle.
                glm::vec3 cLocal((xL + xR) * 0.5f, (y0 + y1) * 0.5f, (z0 + z1) * 0.5f);
                glm::vec3 sLocal((xR - xL), (y1 - y0), (z1 - z0));

                pushBoxXform(v, i, M, cLocal, sLocal, aoStairs);
            }
        }
    }

    // =====================================================
    // Roof mesh (4 sides): sloped strip above the highest tier
    // =====================================================
    void buildRoofMesh() {
        std::vector<StadiumVertex> v;
        std::vector<uint32_t> i;

        float extra = 22.0f;
        float widthNS = fieldWidth + extra;
        float widthEW = fieldLength + extra;

        float topY = tiersHi * stepH + 1.0f;
        float innerY = topY + 0.6f;
        float outerY = innerY + roofRise;

        // Local roof coordinates for each side:
        // x: stand width [-W/2..W/2]
        // z: roof band around outer edge at z = standDepth (inner) to z = standDepth + roofOverhang (outer)

        auto addRoofSide = [&](float width, const glm::mat4& M) {
            float zIn = standDepth + 0.2f;
            float zOut = zIn + roofOverhang;

            // Top roof surface
            pushQuadXform(v, i, M,
                glm::vec3(-width * 0.5f, innerY, zIn),
                glm::vec3(width * 0.5f, innerY, zIn),
                glm::vec3(width * 0.5f, outerY, zOut),
                glm::vec3(-width * 0.5f, outerY, zOut),
                glm::vec3(0, 1, 0),
                aoRoof
            );

            // Simple thickness: underside
            float yIn2 = innerY - roofThickness;
            float yOut2 = outerY - roofThickness;
            pushQuadXform(v, i, M,
                glm::vec3(-width * 0.5f, yOut2, zOut),
                glm::vec3(width * 0.5f, yOut2, zOut),
                glm::vec3(width * 0.5f, yIn2, zIn),
                glm::vec3(-width * 0.5f, yIn2, zIn),
                glm::vec3(0, -1, 0),
                aoRoof * 0.9f
            );

            // Front fascia (outer edge)
            pushQuadXform(v, i, M,
                glm::vec3(-width * 0.5f, yOut2, zOut),
                glm::vec3(width * 0.5f, yOut2, zOut),
                glm::vec3(width * 0.5f, outerY, zOut),
                glm::vec3(-width * 0.5f, outerY, zOut),
                glm::vec3(0, 0, 1),
                aoRoof * 0.85f
            );
            };

        // North
        {
            glm::mat4 M = glm::translate(glm::mat4(1.0f),
                glm::vec3(0, 0, fieldLength * 0.5f + gapFromField));
            addRoofSide(widthNS, M);
        }
        // South
        {
            glm::mat4 M = glm::translate(glm::mat4(1.0f),
                glm::vec3(0, 0, -(fieldLength * 0.5f + gapFromField)));
            M = glm::rotate(M, glm::pi<float>(), glm::vec3(0, 1, 0));
            addRoofSide(widthNS, M);
        }
        // East
        {
            glm::mat4 M = glm::translate(glm::mat4(1.0f),
                glm::vec3(fieldWidth * 0.5f + gapFromField, 0, 0));
            M = glm::rotate(M, glm::half_pi<float>(), glm::vec3(0, 1, 0));
            addRoofSide(widthEW, M);
        }
        // West
        {
            glm::mat4 M = glm::translate(glm::mat4(1.0f),
                glm::vec3(-(fieldWidth * 0.5f + gapFromField), 0, 0));
            M = glm::rotate(M, -glm::half_pi<float>(), glm::vec3(0, 1, 0));
            addRoofSide(widthEW, M);
        }

        roofMesh.upload(v, i);
    }
};

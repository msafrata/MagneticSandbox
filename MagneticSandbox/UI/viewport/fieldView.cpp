#include "fieldView.h"
#include <cmath>
#include "raymath.h"
#include "viewport.h"
#include "../../magnet/field.h"
#include <vector>

//Inferno color palette: black -> purple -> orange -> yellow
static const Color INFERNO[] = {
    { 0,   0,   4, 255 },
    { 31,  12,  72, 255 },
    { 85,  15, 109, 255 },
    { 136,  34, 106, 255 },
    { 186,  54,  85, 255 },
    { 227,  89,  51, 255 },
    { 249, 142,   9, 255 },
    { 249, 201,  50, 255 },
    { 252, 255, 164, 255 },
};


static Color samplePalette(float t) { // t in [0, 1] -> color from the palette
    const int n = sizeof(INFERNO) / sizeof(INFERNO[0]);
    t = Clamp(t, 0.0f, 1.0f) * (n - 1);
    int i = (int)t;
    if (i >= n - 1) return INFERNO[n - 1];
    return ColorLerp(INFERNO[i], INFERNO[i + 1], t - i);
}

void FieldView::load(int res) {
    resolution = res;
    image = GenImageColor(resolution, resolution, BLANK);
    texture = LoadTextureFromImage(image);
    SetTextureFilter(texture, TEXTURE_FILTER_BILINEAR);

    plane = LoadModelFromMesh(GenMeshPlane(1.0f, 1.0f, 1, 1));
    plane.materials[0].maps[MATERIAL_MAP_DIFFUSE].texture = texture;
}

void FieldView::unload() {
    UnloadTexture(texture);
    UnloadImage(image);
    UnloadModel(plane);
}

void FieldView::update() {
    Color* pixels = (Color*)image.data;
    std::vector<float> logB(resolution * resolution);

   
    float logMin = 1e30f;
    for (int row = 0; row < resolution; row++) {
        for (int col = 0; col < resolution; col++) {
            Vector2 p = {
                center.x - areaSize / 2.0f + (col + 0.5f) / resolution * areaSize,
                center.y + areaSize / 2.0f - (row + 0.5f) / resolution * areaSize
            };

            Vector2 B = totalMagneticInduction(sceneObjects, p);
            float Bmag = fmaxf(Vector2Length(B), 1e-12f);

            float lb = log10f(Bmag);
            logB[row * resolution + col] = lb;
            logMin = fminf(logMin, lb);
        }
    }

    float logMax = logMin + 3.0f;
    for (int i = 0; i < resolution * resolution; i++) {
        float t = (logB[i] - logMin) / (logMax - logMin);
        pixels[i] = samplePalette(t);
    }

    UpdateTexture(texture, image.data);
}

void FieldView::draw() const {
    Vector3 pos = deskToWorld(center);
    pos.y = -0.0002f;
    DrawModelEx(plane, pos, { 0.0f, 1.0f, 0.0f }, 0.0f, { areaSize, 1.0f, areaSize }, WHITE);
}

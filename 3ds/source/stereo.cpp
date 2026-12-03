#include "stereo.h"
#include <algorithm>

namespace {
struct DepthState {
    bool active = false, volume = false;
    float amount = 0, zoom = 1, vh = 240, anchor = 0, lift = 0;
    int bands = 6, extraQuads = 0;
    C3D_Mtx base;
} depth;

void plane(float disparity) {
    C2D_ViewRestore(&depth.base);
    C2D_ViewTranslate(disparity * depth.amount / depth.zoom, 0);
}
void volumeImage(C2D_Image image, float x, float y, float anchor, float lift, float z,
                 const C2D_ImageTint* tint, float scale, int desiredBands) {
    C3D_Mtx previous;
    C2D_ViewSave(&previous);
    const Tex3DS_SubTexture original = *image.subtex;
    const float h = original.height * scale;
    const float foot = StereoDepth::raised(anchor, lift, depth.vh, depth.zoom);
    const float head = StereoDepth::raised(anchor, lift + anchor - y, depth.vh, depth.zoom);
    const float bottom = StereoDepth::raised(anchor, lift + anchor - y - h, depth.vh, depth.zoom);
    // A continuous shear gives height to the whole sprite, including the cheap
    // fallback. Bands add only its convex volume, without a draw call per row.
    plane(head);
    const float slope = h > 0 ? (bottom - head) / h : 0;
    C2D_ViewTranslate(-slope * y * depth.amount / depth.zoom, 0);
    C2D_ViewShear(slope * depth.amount / depth.zoom, 0);
    int bands = std::min(desiredBands, (int)original.height);
    if (depth.extraQuads + bands - 1 > StereoDepth::ExtraQuadsPerEye) bands = 1;
    depth.extraQuads += bands - 1;
    // Reserve room below the maximum disparity for the rounded central volume.
    // Keep the convex facets subtle in pixel art; height supplies the main relief.
    float roundness = std::min(0.5f, StereoDepth::Limit - std::max(head, std::max(bottom, foot)));
    roundness = std::max(0.0f, roundness);
    for (int i = 0; i < bands; ++i) {
        const int row0 = original.height * i / bands;
        const int row1 = original.height * (i + 1) / bands;
        Tex3DS_SubTexture strip = original;
        strip.height = row1 - row0;
        strip.top = original.top + (original.bottom - original.top) * row0 / original.height;
        strip.bottom = original.top + (original.bottom - original.top) * row1 / original.height;
        image.subtex = &strip;
        float convex = bands > 1 ? roundness * StereoDepth::bulge((row0 + row1) * 0.5f / original.height) : 0;
        C2D_DrawImageAt(image, x + convex * depth.amount / depth.zoom, y + row0 * scale, z, tint, scale, scale);
    }
    C2D_ViewRestore(&previous);
}
}

void stereoBegin(float eye, float zoom, float viewHeight) {
    depth.amount = StereoDepth::strength(eye);
    depth.active = depth.amount != 0;
    depth.zoom = zoom; depth.vh = viewHeight;
    depth.volume = false; depth.extraQuads = 0;
    if (!depth.active) return;
    C2D_ViewSave(&depth.base);
    // One coherent inclined ground plane keeps tile borders and shadows joined.
    plane(StereoDepth::Far);
    C2D_ViewShear(StereoDepth::GroundSpan * depth.amount / (viewHeight * zoom), 0);
}
void stereoEnd() { depth.active = false; depth.volume = false; C2D_ViewReset(); }

StereoLayer::StereoLayer(float y, float height, bool volume, int bands) : active(depth.active && height >= 0) {
    if (!active) return;
    C2D_ViewSave(&saved);
    oldVolume = depth.volume; oldAnchor = depth.anchor; oldLift = depth.lift; oldBands = depth.bands;
    depth.volume = volume; depth.anchor = y; depth.lift = height; depth.bands = bands;
    plane(StereoDepth::raised(y, height, depth.vh, depth.zoom));
}
StereoLayer::StereoLayer(Surface, float height) : StereoLayer(0, height) {
    if (!active) return;
    const float offset = StereoDepth::clamp(StereoDepth::Far + height * depth.zoom * StereoDepth::HeightGain,
                                           -StereoDepth::Limit, StereoDepth::Limit - StereoDepth::GroundSpan);
    plane(offset);
    C2D_ViewShear(StereoDepth::GroundSpan * depth.amount / (depth.vh * depth.zoom), 0);
}
StereoLayer::StereoLayer() : active(depth.active) {
    if (!active) return;
    C2D_ViewSave(&saved);
    oldVolume = depth.volume; oldAnchor = depth.anchor; oldLift = depth.lift; oldBands = depth.bands;
    depth.volume = false;
    C2D_ViewRestore(&depth.base);
}
StereoLayer::~StereoLayer() {
    if (!active) return;
    depth.volume = oldVolume; depth.anchor = oldAnchor; depth.lift = oldLift; depth.bands = oldBands;
    C2D_ViewRestore(&saved);
}
void stereoActorImage(C2D_Image image, float x, float y, float feetY, float z,
                      const C2D_ImageTint* tint, float scale) {
    if (!depth.active) { C2D_DrawImageAt(image, x, y, z, tint, scale, scale); return; }
    volumeImage(image, x, y, depth.volume ? depth.anchor : feetY, depth.volume ? depth.lift : 0,
                z, tint, scale, 6);
}
void stereoWorldImage(C2D_Image image, float x, float y, float z,
                      const C2D_ImageTint* tint, float scale) {
    if (!depth.active || !depth.volume) { C2D_DrawImageAt(image, x, y, z, tint, scale, scale); return; }
    volumeImage(image, x, y, depth.anchor, depth.lift, z, tint, scale, depth.bands);
}

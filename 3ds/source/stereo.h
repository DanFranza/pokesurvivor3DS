#pragma once
#include <citro2d.h>
#include "stereo_math.h"

void stereoBegin(float eye, float zoom, float viewHeight);
void stereoEnd();
// A raised layer for primitives, or a volume context for tile/icon sprites.
// A negative height keeps the inherited ground view unchanged.
// A screen layer keeps world-sized overlays on the glass without parallax.
class StereoLayer {
    C3D_Mtx saved;
    bool active;
    bool oldVolume;
    float oldAnchor, oldLift;
    int oldBands;
public:
    enum Surface { Ground };
    StereoLayer(Surface, float height); // inclined ground, raised by a constant height
    StereoLayer(float groundY, float height = 0, bool volume = false, int bands = 6);
    StereoLayer(); // screen plane
    ~StereoLayer();
    StereoLayer(const StereoLayer&) = delete;
    StereoLayer& operator=(const StereoLayer&) = delete;
};
void stereoActorImage(C2D_Image image, float x, float y, float feetY, float z,
                      const C2D_ImageTint* tint, float scale);
void stereoWorldImage(C2D_Image image, float x, float y, float z,
                      const C2D_ImageTint* tint, float scale);

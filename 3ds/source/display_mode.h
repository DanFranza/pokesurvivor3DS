#pragma once
struct DisplayMode{bool stereo,wide;int pixels;};
inline DisplayMode displayMode(bool enabled,float slider,int model){bool stereo=enabled&&slider>.01f;bool wide=!stereo&&model!=3;return{stereo,wide,wide?800:400};}

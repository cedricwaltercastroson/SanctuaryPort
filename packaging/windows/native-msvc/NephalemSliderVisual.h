// SPDX-License-Identifier: GPL-2.0-only
#pragma once
#include <algorithm>
#include <string>
#include <string_view>

namespace NephalemSlider {
struct Rect { int left, top, right, bottom; };
struct Geometry {
    Rect track{};
    int fillRight=0, x=0, y=0, rx=0, ry=0;
    bool valid=false;
};
// Coordinates are native trackbar client units, not assumed 96-DPI pixel sizes.
inline Geometry geometry(int width,int height,Rect channel,Rect thumb,int pos,int lo,int hi) {
    Geometry g{};
    if(width<8 || height<8 || hi<=lo || channel.right<=channel.left ||
       thumb.right<=thumb.left || thumb.bottom<=thumb.top) return g;
    g.rx=std::min({std::max(2,(thumb.right-thumb.left)/2),std::max(2,height*7/26),(width-3)/2});
    g.ry=std::min({std::max(2,(thumb.bottom-thumb.top)/2),std::max(2,height*9/26),(height-3)/2});
    g.x=std::clamp(thumb.left+(thumb.right-thumb.left)/2,g.rx+1,width-g.rx-2);
    g.y=std::clamp(thumb.top+(thumb.bottom-thumb.top)/2,g.ry+1,height-g.ry-2);
    const int half=std::min({std::max(2,height*3/26),g.y-1,height-g.y-2});
    const int left=std::clamp(channel.left,1,width-4);
    const int right=std::clamp(channel.right,left+3,width-1);
    g.track={left,g.y-half,right,g.y+half+1};
    g.fillRight=pos<=lo?left+1:pos>=hi?right-1:std::clamp(g.x,left+1,right-1);
    g.valid=true;
    return g;
}
inline std::wstring valueLabel(std::string_view key,int value) {
    return std::to_wstring(value)+(key=="frame_rate"?L" FPS":key=="wheel_turn_speed"?L" deg/s":L"%");
}
} // namespace NephalemSlider

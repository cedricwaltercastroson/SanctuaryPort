#include "../packaging/windows/native-msvc/NephalemGameSettings.h"
#include "../packaging/windows/native-msvc/NephalemSliderVisual.h"
#include <cassert>
#include <set>
#include <iostream>
int main() {
    using namespace NephalemGame;
    std::set<std::string> keys;
    for(const auto& o:options) {
        assert(keys.insert(o.key).second);
        assert(valid(o,o.fallback));
        assert(displayValue(o,{})==o.fallback);
        assert(o.page>=3 && o.page<=6);
        for(const auto& c:o.choices) assert(valid(o,c.first));
    }
    assert(keys.size()==49);
    for(const char* key:{"render_resolution","restart_unconfirmed","menu_tab","match_display","fps_limit","engine_fps","deferred_readback","stale_readback","vsync"}) assert(!keys.count(key));
    const std::string bom="\xEF\xBB\xBF" " show_fps = 1\r\n; overlay_fps=0\r\n";
    assert(parse(bom).at("show_fps")=="1" && !parse(bom).count("overlay_fps"));
    assert(merge(bom,{{"show_fps","0"}})=="\xEF\xBB\xBF" "show_fps=0\r\n; overlay_fps=0\r\n");
    const std::string text="# comment\r\nrender_resolution=native\r\nunknown=keep\r\nrestart_unconfirmed=1\r\n; custom comment=x\r\nshow_fps=0\r\nshow_fps=1";
    auto values=parse(text);
    assert(values.at("show_fps")=="1" && values.at("unknown")=="keep" && values.count("; custom comment")==0);
    assert(merge(text,{})==text);
    auto result=merge(text,{{"show_fps","0"},{"pc_camera_zoom","1"}});
    assert(result=="# comment\r\nrender_resolution=native\r\nunknown=keep\r\nrestart_unconfirmed=1\r\n; custom comment=x\r\nshow_fps=0\r\nshow_fps=0\r\npc_camera_zoom=1\r\n");
    for(const auto& o:options) {
        if(std::string_view(o.key).substr(0,4)=="mod_") {
            assert(o.page==6 && o.fallback==std::string("0") && o.choices==toggle);
            assert(displayValue(o,{{o.key,"1"}})=="1");
            assert(displayValue(o,{{o.key,"2"}})=="0");
        }
        if(std::string(o.key)=="xp_multiplier" || std::string(o.key)=="gold_multiplier" || std::string(o.key)=="damage_multiplier" || std::string(o.key)=="legendary_multiplier" || std::string(o.key)=="set_multiplier" || std::string(o.key)=="ancient_multiplier" || std::string(o.key)=="primal_multiplier") {
            assert(o.page==6 && displayValue(o,{})=="1");
            for(const char* x:{"1","2","3","5","10","25","50","100","250","500","1000"}) assert(valid(o,x));
            assert(o.choices.size()==11 && displayValue(o,{{o.key,"1000"}})=="1000" && !valid(o,"1001"));
            assert(!valid(o,"0") && !valid(o,"101") && !valid(o,"128") && displayValue(o,{{o.key,"101"}})=="1");
        }
        if(std::string(o.key)=="frame_rate") {
            assert(displayValue(o,{{"frame_rate","0"}})=="200");
            assert(displayValue(o,{{"fps_limit","30"}})=="30");
            assert(storageValue(o,"200")=="0" && !valid(o,"201"));
        }
        if(std::string(o.key)=="gtao") {
            assert(displayValue(o,{{"gtao","2"}})=="high");
            assert(std::wstring_view(o.label)==L"Ambient occlusion (GTAO)");
            assert(o.choices[0].first=="off" && o.choices[0].second==L"Game default (SSAO)");
        }
        if(std::string(o.key)=="temporal_aa") {
            assert(o.choices[1].first=="fsr3" && o.choices[1].second==L"AMD FSR 3.1 (automatic version)");
        }
        if(std::string(o.key).find("colour_")==0) {
            assert(displayValue(o,{})=="100");
            assert(displayValue(o,{{o.key,"999"}})=="100");
            assert(displayValue(o,{{o.key,"garbage"}})=="100");
            assert(valid(o,std::to_string(o.lo)) && valid(o,std::to_string(o.hi)));
            assert(o.hi==200 && valid(o,"200") && !valid(o,"201"));
            assert(displayValue(o,{{o.key,"200"}})=="200");
            assert(displayValue(o,{{o.key,"201"}})=="100");
            assert(o.lo==(std::string(o.key)=="colour_saturation"?0:50));
        }
        if(std::string(o.key)=="overlay_scale") assert(!valid(o,"49") && valid(o,"300") && !valid(o,"301"));
    }
    // Check the entire range of every slider at representative native sizes.
    int sliders=0;
    for(const auto& o:options) if(o.choices.empty()) {
        ++sliders;
        for(int height:{8,12,26,39,52}) for(int width:{8,100,275,413,550}) {
            int previous=0;
            for(int n=o.lo;n<=o.hi;++n) {
                const int x=2+(width-4)*(n-o.lo)/(o.hi-o.lo);
                auto g=NephalemSlider::geometry(width,height,{1,0,width-1,height},
                    {x-5,1,x+6,height-1},n,o.lo,o.hi);
                assert(g.valid && g.track.left>=0 && g.track.right<=width);
                assert(g.track.top>=0 && g.track.bottom<=height);
                assert(g.x-g.rx>=0 && g.x+g.rx<width && g.y-g.ry>=0 && g.y+g.ry<height);
                assert(g.fillRight>=g.track.left+1 && g.fillRight<=g.track.right-1);
                assert(g.fillRight>=previous); previous=g.fillRight;
                if(n==o.lo) assert(g.fillRight==g.track.left+1);
                if(n==o.hi) assert(g.fillRight==g.track.right-1);
                const auto label=NephalemSlider::valueLabel(o.key,n);
                const auto suffix=std::string_view(o.key)=="frame_rate"?L" FPS":
                    std::string_view(o.key)=="wheel_turn_speed"?L" deg/s":L"%";
                assert(label==std::to_wstring(n)+suffix);
            }
        }
    }
    assert(sliders==9);
    assert(!NephalemSlider::geometry(0,26,{0,0,0,0},{0,0,0,0},0,0,100).valid);
    assert(!NephalemSlider::geometry(275,26,{1,0,274,26},{10,0,20,26},0,0,0).valid);
    std::cout<<"PASS: native launcher game settings\n";
}

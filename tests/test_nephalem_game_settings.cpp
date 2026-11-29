#include "../packaging/windows/native-msvc/NephalemGameSettings.h"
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
        assert(o.page>=3 && o.page<=5);
        for(const auto& c:o.choices) assert(valid(o,c.first));
    }
    assert(keys.size()==34);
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
    std::cout<<"PASS: native launcher game settings\n";
}

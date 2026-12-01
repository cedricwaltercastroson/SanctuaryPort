// SPDX-License-Identifier: GPL-2.0-only
// User-facing Diablo III settings. Keep the on-disk keys shared with the runtime.
#pragma once
#include <algorithm>
#include <map>
#include <string>
#include <string_view>
#include <vector>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace NephalemGame {
struct Option {
    const char* key;
    const wchar_t* label;
    int page;
    const char* fallback;
    std::vector<std::pair<std::string, std::wstring>> choices;
    int lo=0, hi=0;
};
inline const std::vector<std::pair<std::string,std::wstring>> toggle={{"0",L"Off"},{"1",L"On"}};
inline const std::vector<Option> options={
    {"display_mode",L"Display mode",3,"windowed",{{"windowed",L"Windowed"},{"borderless",L"Borderless"},{"fullscreen",L"Exclusive fullscreen"}}},
    {"vertical_sync",L"VSync (may reduce frame rate)",3,"0",toggle},
    {"temporal_aa",L"Temporal upscaling / anti-aliasing",3,"off",{{"off",L"Off"},{"fsr3",L"AMD FSR 3.1 (automatic version)"}}},
    {"fxaa",L"FXAA (when FSR 3.1 is off)",3,"0",toggle},
    {"gtao",L"Ambient occlusion (GTAO)",3,"off",{{"off",L"Game default (SSAO)"},{"low",L"GTAO - Low"},{"high",L"GTAO - High"}}},
    {"fsr1",L"FSR 1 upscaling (when FSR 3.1 is off)",3,"0",toggle},
    {"rcas",L"RCAS sharpening",3,"1",toggle},
    {"rcas_strength",L"Sharpening strength (0-100%)",3,"75",{},0,100},
    {"anisotropy",L"Anisotropic filtering",3,"0",{{"0",L"Game default"},{"2",L"2x"},{"4",L"4x"},{"8",L"8x"},{"16",L"16x"}}},
    {"colour_brightness",L"Brightness (100% default)",3,"100",{},50,200},
    {"colour_gamma",L"Gamma (100% default)",3,"100",{},50,200},
    {"colour_saturation",L"Colour saturation (100% default)",3,"100",{},0,200},
    {"frame_rate",L"Game frame rate (30-200 FPS)",4,"60",{},30,200},
    {"frames_queued",L"Frames queued",4,"1",{{"1",L"1 (lowest latency)"},{"2",L"2"},{"0",L"Unlimited"}}},
    {"async_shaders",L"Background shader compilation",4,"1",toggle},
    {"dynamic_resolution",L"Dynamic resolution",4,"1",toggle},
    {"pc_camera_zoom",L"PC gameplay camera zoom",4,"1",toggle},
    {"vibration",L"Controller vibration (0-100%)",4,"100",{},0,100},
    {"mouse_lock",L"Keep mouse in game window",4,"1",toggle},
    {"wheel_turn_speed",L"Radial wheel speed (degrees/sec)",4,"120",{},30,360},
    {"msaa",L"Game MSAA",4,"",{{"",L"Game default"},{"2",L"2x"},{"4",L"4x"}}},
    {"pc_render_targets",L"PC render targets",4,"0",toggle},
    {"coop_full_effects",L"Full local co-op effects",4,"0",toggle},
    {"show_fps",L"Show performance overlay",5,"0",toggle},
    {"overlay_fps",L"Show FPS",5,"1",toggle},
    {"overlay_frametime",L"Show frame time",5,"1",toggle},
    {"overlay_upscaler",L"Show upscaler and resolution",5,"1",toggle},
    {"overlay_gpu",L"Show GPU",5,"0",toggle},
    {"overlay_cpu",L"Show CPU",5,"0",toggle},
    {"overlay_ram",L"Show RAM",5,"0",toggle},
    {"overlay_vram",L"Show VRAM",5,"0",toggle},
    {"overlay_scale",L"Font size (50-300%)",5,"100",{},50,300},
    {"overlay_corner",L"Screen corner",5,"1",{{"0",L"Top left"},{"1",L"Top right"},{"2",L"Bottom left"},{"3",L"Bottom right"}}},
    {"overlay_opacity",L"Background opacity (0-100%)",5,"50",{},0,100},
    {"overlay_layout",L"Layout",5,"0",{{"0",L"One line"},{"1",L"One item per line"}}},
    {"mod_movement_speed",L"Movement speed +25%",6,"0",toggle},
    {"mod_auto_pickup",L"Automatic item pickup",6,"0",toggle},
    {"mod_cube_materials",L"Kanai's Cube keeps materials",6,"0",toggle},
    {"mod_unlock_difficulties",L"Unlock all difficulties",6,"0",toggle},
    {"mod_god_mode",L"God Mode (experimental)",6,"0",toggle},
    {"mod_unlimited_resources",L"Unlimited Resources (experimental)",6,"0",toggle},
    {"mod_free_kadala",L"Free Kadala Gambling (experimental)",6,"0",toggle},
    {"xp_multiplier",L"Experience multiplier (experimental)",6,"1",{{"1",L"Off (1x)"},{"2",L"2x"},{"3",L"3x"},{"5",L"5x"},{"10",L"10x"},{"25",L"25x"},{"50",L"50x"},{"100",L"100x"},{"250",L"250x"},{"500",L"500x"},{"1000",L"1000x"}}},
    {"gold_multiplier",L"Gold multiplier (experimental)",6,"1",{{"1",L"Off (1x)"},{"2",L"2x"},{"3",L"3x"},{"5",L"5x"},{"10",L"10x"},{"25",L"25x"},{"50",L"50x"},{"100",L"100x"},{"250",L"250x"},{"500",L"500x"},{"1000",L"1000x"}}},
    {"damage_multiplier",L"Damage multiplier (experimental)",6,"1",{{"1",L"Off (1x)"},{"2",L"2x"},{"3",L"3x"},{"5",L"5x"},{"10",L"10x"},{"25",L"25x"},{"50",L"50x"},{"100",L"100x"},{"250",L"250x"},{"500",L"500x"},{"1000",L"1000x"}}},
    {"legendary_multiplier",L"Legendary drop chance (experimental)",6,"1",{{"1",L"Off (1x)"},{"2",L"2x"},{"3",L"3x"},{"5",L"5x"},{"10",L"10x"},{"25",L"25x"},{"50",L"50x"},{"100",L"100x"},{"250",L"250x"},{"500",L"500x"},{"1000",L"1000x"}}},
    {"set_multiplier",L"Set item weight (balanced pool A)",6,"1",{{"1",L"Off (1x)"},{"2",L"2x"},{"3",L"3x"},{"5",L"5x"},{"10",L"10x"},{"25",L"25x"},{"50",L"50x"},{"100",L"100x"},{"250",L"250x"},{"500",L"500x"},{"1000",L"1000x"}}},
    {"ancient_multiplier",L"Ancient multiplier (experimental)",6,"1",{{"1",L"Off (1x)"},{"2",L"2x"},{"3",L"3x"},{"5",L"5x"},{"10",L"10x"},{"25",L"25x"},{"50",L"50x"},{"100",L"100x"},{"250",L"250x"},{"500",L"500x"},{"1000",L"1000x"}}},
    {"primal_multiplier",L"Primal Ancient multiplier (experimental)",6,"1",{{"1",L"Off (1x)"},{"2",L"2x"},{"3",L"3x"},{"5",L"5x"},{"10",L"10x"},{"25",L"25x"},{"50",L"50x"},{"100",L"100x"},{"250",L"250x"},{"500",L"500x"},{"1000",L"1000x"}}},
};
using Values=std::map<std::string,std::string>;
inline std::string trim(std::string_view s) {
    const auto first=s.find_first_not_of(" \t\r\n");
    if(first==s.npos) return {};
    return std::string(s.substr(first,s.find_last_not_of(" \t\r\n")-first+1));
}
inline std::string keyOf(std::string_view line) {
    if(line.substr(0,3)=="\xEF\xBB\xBF") line.remove_prefix(3);
    const auto eq=line.find('=');
    if(eq==line.npos) return {};
    auto key=trim(line.substr(0,eq));
    if(key.empty() || key[0]=='#' || key[0]==';') return {};
    return key;
}
inline Values parse(std::string_view text) {
    Values out; std::istringstream in{std::string(text)};
    for(std::string line;std::getline(in,line);) {
        auto key=keyOf(line);
        if(!key.empty()) out[key]=trim(std::string_view(line).substr(line.find('=')+1));
    }
    return out;
}
inline bool number(std::string_view s,int& n) {
    if(s.empty() || s.size()>5) return false;
    n=0; for(char c:s) { if(c<'0'||c>'9') return false; n=n*10+c-'0'; }
    return true;
}
inline bool valid(const Option& o,const std::string& s) {
    if(!o.choices.empty()) return std::any_of(o.choices.begin(),o.choices.end(),[&](const auto& c){return c.first==s;});
    int n=0; return number(s,n) && n>=o.lo && n<=o.hi;
}
inline std::string displayValue(const Option& o,const Values& values) {
    auto it=values.find(o.key); std::string s=it==values.end()?o.fallback:it->second;
    if(std::string_view(o.key)=="frame_rate") {
        if(it==values.end() && values.count("fps_limit") && values.at("fps_limit")=="30") s="30";
        if(s=="0") s="200";
    }
    if(std::string_view(o.key)=="gtao") { if(s=="1") s="low"; else if(s=="2") s="high"; else if(s=="0") s="off"; }
    if(valid(o,s)) return s;
    return o.fallback;
}
inline std::string storageValue(const Option& o,const std::string& s) {
    if(!valid(o,s)) throw std::runtime_error(std::string("Invalid value for ")+o.key);
    if(std::string_view(o.key)=="frame_rate" && s=="200") return "0";
    return s;
}
// Only replace edited keys. Preserve comments, unrelated keys, duplicates (with consistent
// values), CRLF/LF line endings and trailing newline state whenever no change is requested.
inline std::string merge(std::string_view text,Values changes) {
    if(changes.empty()) return std::string(text);
    std::string out; Values written;
    const std::string newline=text.find("\r\n")!=text.npos?"\r\n":"\n";
    while(!text.empty()) {
        const auto pos=text.find('\n');
        auto line=text.substr(0,pos==text.npos?text.size():pos+1);
        auto key=keyOf(line); auto it=changes.find(key);
        if(it==changes.end()) out.append(line);
        else {
            if(line.substr(0,3)=="\xEF\xBB\xBF") out+="\xEF\xBB\xBF";
            out+=key+"="+it->second;
            if((line.size()>=2 && line.substr(line.size()-2)=="\r\n")) out+="\r\n"; else if((!line.empty() && line.back()=='\n')) out+='\n';
            written[key]=it->second;
        }
        text.remove_prefix(line.size());
    }
    for(const auto& [key,value]:changes) if(!written.count(key)) {
        if(!out.empty() && out.back()!='\n') out+=newline;
        out+=key+"="+value+newline;
    }
    return out;
}
} // namespace NephalemGame

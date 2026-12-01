// SPDX-License-Identifier: GPL-2.0-only
#pragma once
#include <array>
#include <string>
#include <sstream>
#include <set>
#include <stdexcept>
#include <algorithm>

namespace Nephalem {
struct Binding { const char* id; const char* label; const char* initial; };
inline constexpr Binding bindings[] = {
    {"move_up","Move up (left stick)","W"}, {"move_down","Move down (left stick)","S"},
    {"move_left","Move left (left stick)","A"}, {"move_right","Move right (left stick)","D"},
    {"look_up","Right stick up","Up"}, {"look_down","Right stick down","Down"},
    {"look_left","Right stick left","Left"}, {"look_right","Right stick right","Right"},
    {"cross","Cross / confirm","Space"}, {"square","Square","Mouse Right|E"},
    {"triangle","Triangle","1|Q"}, {"circle","Circle","2|Left Shift"},
    {"r1","R1","3"}, {"r2","R2","4"}, {"l1","L1","R"}, {"l2","L2","Left Ctrl"},
    {"l3","L3","Z"}, {"r3","R3","C"}, {"options","Options","Escape|Return"},
    {"touchpad_left","Touchpad left","Tab"}, {"touchpad_right","Touchpad right","Backspace"},
    {"up","D-pad up","I"}, {"down","D-pad down","K"},
    {"left","D-pad left","J"}, {"right","D-pad right","L"},
    {"wheel_cw","Wheel clockwise","Wheel Down"}, {"wheel_ccw","Wheel anticlockwise","Wheel Up"}
};
inline constexpr size_t count=sizeof(bindings)/sizeof(bindings[0]);
inline const std::array<std::string,5> mouseButtons={"Mouse Left","Mouse Right","Mouse Middle","Mouse Back","Mouse Forward"};
inline const std::set<std::string>& keys() {
    static const auto values=[] {
        std::set<std::string> v={"Space","Return","Escape","Backspace","Tab","Up","Down","Left","Right",
            "Left Shift","Right Shift","Left Ctrl","Right Ctrl","Left Alt","Right Alt","Insert","Delete","Home","End",
            "PageUp","PageDown","Comma","Equals","-",".","/","\\",";","'",
            "[","]","Wheel Up","Wheel Down"};
        for(char c='A';c<='Z';++c) v.insert(std::string(1,c));
        for(char c='0';c<='9';++c) v.insert(std::string(1,c));
        // F keys are reserved for existing overlay/diagnostic shortcuts.
        v.insert(mouseButtons.begin(),mouseButtons.end()); return v;
    }(); return values;
}
inline std::string trim(std::string s) {
    auto a=s.find_first_not_of(" \t\r\n"); if(a==std::string::npos) return {};
    return s.substr(a,s.find_last_not_of(" \t\r\n")-a+1);
}
struct Settings {
    // 1 = custom keyboard / optional controller, 3 = controller only.
    int mode=1, visibility=0;
    bool controller=true, restore=true, errors=true, logMode=false;
    std::array<std::string,count> map{};
};
inline Settings defaults(int mode=1) {
    Settings s; s.mode=mode==3?3:1;
    for(size_t i=0;i<count;++i) s.map[i]=bindings[i].initial;
    s.map[8]="Mouse Left|Space";
    return s;
}
enum class EndAction { Keep, Restore, Close };
inline EndAction endAction(const Settings& s, bool failed, bool changedVisibility) {
    if(failed || (s.restore && changedVisibility)) return EndAction::Restore;
    if(changedVisibility && s.visibility==0) return EndAction::Close;
    return EndAction::Keep;
}
inline std::string keymap(const Settings& s) {
    if((s.mode!=1 && s.mode!=3) || s.visibility<0 || s.visibility>2 || (s.mode==3 && !s.controller))
        throw std::runtime_error("Invalid input or launcher setting.");
    std::set<std::string> used;
    std::string result;
    for(size_t i=0;i<count;++i) {
        std::string value=(s.mode==3)?"None":trim(s.map[i]);
        if(value.empty()) value="None";
        std::string canonical;
        if(value!="None") {
            size_t pos=0; unsigned n=0;
            for(;;) {
                auto end=value.find('|',pos); auto k=trim(value.substr(pos,end==std::string::npos?end:end-pos));
                if(!keys().count(k) || ++n>3) throw std::runtime_error(std::string(bindings[i].label)+": invalid key (use up to 3 supported names).");
                if(!used.insert(k).second) throw std::runtime_error("Duplicate binding: "+k);
                if(!canonical.empty()) canonical+='|';
                canonical+=k;
                if(end==std::string::npos) break;
                pos=end+1;
            }
        } else canonical="None";
        if(!result.empty()) result+=',';
        result+=std::string(bindings[i].id)+'='+canonical;
    }
    return result;
}
inline std::string serialize(const Settings& s) {
    keymap(s);
    std::ostringstream out; out<<"[Controls]\nmode="<<s.mode<<"\ncontroller="<<s.controller<<'\n';
    for(size_t i=0;i<count;++i) out<<bindings[i].id<<'='<<trim(s.map[i])<<'\n';
    out<<"[General]\nvisibility="<<s.visibility<<"\nrestore="<<s.restore<<"\nerrors="<<s.errors<<"\nlog_mode="<<s.logMode<<'\n'; return out.str();
}
inline Settings parse(std::istream& in) {
    Settings s=defaults(); std::string line;
    std::array<bool,count> explicitRow{};
    auto number=[](const std::string& v){ size_t end=0; int n=std::stoi(v,&end); if(end!=v.size()) throw std::runtime_error("Invalid INI number"); return n; };
    auto boolean=[&](const std::string& v){int n=number(v); if(n!=0&&n!=1) throw std::runtime_error("Invalid INI flag"); return n!=0;};
    while(std::getline(in,line)) {
        auto p=line.find('='); if(p==std::string::npos) continue;
        auto k=trim(line.substr(0,p)),v=trim(line.substr(p+1));
        if(k=="mode") s.mode=number(v); else if(k=="controller") s.controller=boolean(v);
        else if(k=="visibility") s.visibility=number(v); else if(k=="restore") s.restore=boolean(v); else if(k=="errors") s.errors=boolean(v);
        else if(k=="log_mode") s.logMode=boolean(v);
        else if(k=="match_display") continue; // Legacy opt-out is retired.
        else for(size_t i=0;i<count;++i) if(k==bindings[i].id) { s.map[i]=v; explicitRow[i]=true; }
    }
    // Added in v0.8.60: claim default wheel inputs only if no saved row uses them.
    for(size_t i=count-2;i<count;++i) if(!explicitRow[i]) {
        const auto desired=s.map[i];
        for(size_t j=0;j<count;++j) if(j!=i) {
            std::istringstream row(s.map[j]); std::string key;
            while(std::getline(row,key,'|')) if(trim(key)==desired) s.map[i]="None";
        }
    }
    if(s.mode==0 || s.mode==2) {
        // Old mouse modes ignored left-stick rows. Keep active custom bindings;
        // only remove a conflicting dormant movement source during migration.
        std::set<std::string> used;
        for(size_t i=4;i<count;++i) {
            std::istringstream row(s.map[i]); std::string key;
            while(std::getline(row,key,'|')) if(trim(key)!="None") used.insert(trim(key));
        }
        for(size_t i=0;i<4;++i) {
            std::istringstream row(s.map[i]); std::string key, kept;
            while(std::getline(row,key,'|')) {
                key=trim(key);
                if(key.empty() || key=="None" || !keys().count(key) || !used.insert(key).second) continue;
                if(!kept.empty()) kept+='|';
                kept+=key;
            }
            s.map[i]=kept.empty()?"None":kept;
        }
        s.mode=1;
    }
    keymap(s); return s;
}
}

// Run with a temporary INI pathname. The native runtime must consume launcher settings
// and keep launcher-only keys and comments when it saves its own settings.
#include "../packaging/windows/native-msvc/NephalemGameSettings.h"
#include "sanctuary_settings.h"
#include "sanctuary_graphics.h"
#include "sanctuary_perf_stats.h"
#include <cassert>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <cstdio>
int main(int argc,char** argv) {
    assert(argc==2);
    const char* path=argv[1];
#ifdef _WIN32
    _putenv_s("SANCTUARY_CONFIG",path);
#else
    setenv("SANCTUARY_CONFIG",path,1);
#endif
    // UTF-8 BOM and spaced keys are accepted by both the launcher and runtime.
    const auto text=NephalemGame::merge("\xEF\xBB\xBF" " show_fps = 1\r\n# my settings\nunknown=keep\n; overlay_fps=0\n\n",{
        {"display_mode","borderless"},{"temporal_aa","fsr3"},{"gtao","high"},
        {"wheel_turn_speed","180"},{"vibration","40"},{"mouse_lock","0"},{"overlay_gpu","1"},
        {"overlay_scale","150"},{"rcas_strength","90"},{"frames_queued","2"},
        {"pc_camera_zoom","1"},{"frame_rate","144"},{"vertical_sync","0"},
        {"mod_movement_speed","1"},{"mod_auto_pickup","0"},{"mod_cube_materials","1"},{"mod_unlock_difficulties","0"}});
    assert(SanctuarySettings::Get().colour_brightness==100);
    assert(SanctuarySettings::Get().colour_gamma==100);
    assert(SanctuarySettings::Get().colour_saturation==100);
    {std::ofstream out(path); out<<text<<"colour_brightness=115\ncolour_gamma=120\ncolour_saturation=105\n"; assert(out);}
    SanctuarySettings::Load();
    auto& s=SanctuarySettings::Get();
    assert(s.colour_brightness==115 && s.colour_gamma==120 && s.colour_saturation==105);
    assert(s.display_mode==1 && s.upscaler==SanctuarySettings::UpscalerFsr3 && s.gtao==2);
    assert(s.wheel_turn_speed==180);
    assert(s.vibration==40 && !s.mouse_lock && s.show_fps && (s.overlay_items&8));
    assert(s.overlay_scale==150 && s.rcas_strength==90 && s.frames_queued==2);
    // Simulate a verified automatic size that the profile's built-in list omits.
    // The runtime must use it even if the INI says native.
#ifdef _WIN32
    _putenv_s("SANCTUARY_NATIVE_MSVC","1");
    _putenv_s("SANCTUARY_ALLOWED_RESOLUTIONS","native;3440x1440");
    _putenv_s("SANCTUARY_EXTRA_RESOLUTIONS","1440x1080");
    _putenv_s("SANCTUARY_NEPHALEM_RENDER_RESOLUTION","1440x1080");
#else
    setenv("SANCTUARY_NATIVE_MSVC","1",1);
    setenv("SANCTUARY_ALLOWED_RESOLUTIONS","native;3440x1440",1);
    setenv("SANCTUARY_EXTRA_RESOLUTIONS","1440x1080",1);
    setenv("SANCTUARY_NEPHALEM_RENDER_RESOLUTION","1440x1080",1);
#endif
    SanctuarySettings::Load();
    const auto names=SanctuaryGraphics::ResolutionNames();
    assert(names.at(s.render_resolution)=="1440x1080");
    assert(s.startup_render_resolution==s.render_resolution);
    // Runtime writes must not replace launcher-owned HUD settings, even if
    // some earlier code held stale values in its settings cache.
    s.wheel_turn_speed=30;
    s.overlay_scale=125;
    s.show_fps=false;
    s.overlay_items=0;
    s.colour_brightness=100; s.colour_gamma=100; s.colour_saturation=100;
    SanctuarySettings::Save(); SanctuarySettings::Save();
    std::ifstream in(path); std::string saved((std::istreambuf_iterator<char>(in)),{}); in.close();
    auto v=NephalemGame::parse(saved);
    assert(v.at("overlay_scale")=="150" && v.at("show_fps")=="1" && v.at("overlay_gpu")=="1" && v.at("pc_camera_zoom")=="1" && v.at("frame_rate")=="144" && v.at("vertical_sync")=="0" && v.at("unknown")=="keep");
    assert(v.at("colour_brightness")=="115" && v.at("colour_gamma")=="120" && v.at("colour_saturation")=="105");
    assert(v.at("wheel_turn_speed")=="180");
    assert(v.at("mod_movement_speed")=="1" && v.at("mod_auto_pickup")=="0" && v.at("mod_cube_materials")=="1" && v.at("mod_unlock_difficulties")=="0");
    assert(v.at("render_resolution")=="1440x1080");
    assert(saved.find("# my settings")!=saved.npos && saved.find("# my settings")==saved.rfind("# my settings"));
    // Successful present samples, not the requested cap or overlay draw rate.
    SanctuaryPerfStats::PresentRate rate;
    assert(rate.Fps()==0.0f);
    rate.Observe(1000.0,true);
    assert(rate.Fps()==0.0f);
    rate.Observe(1008.0,true);
    assert(rate.FrameMs()==8.0f && rate.Fps()==125.0f);
    rate.Observe(1016.0,true);
    assert(rate.Fps()==125.0f);
    rate.Observe(1020.0,false);
    assert(rate.Fps()==0.0f);
    rate.Observe(1030.0,true);
    assert(rate.Fps()==0.0f);
    rate.Observe(1040.0,true);
    assert(rate.Fps()==100.0f);
    rate.Observe(2200.0,true);
    assert(rate.Fps()==0.0f);
    assert(SanctuaryPerfStats::Format({},SanctuaryPerfStats::Fps|SanctuaryPerfStats::FrameTime,false)=="FPS n/a\nFrametime n/a");
    {std::ofstream out(path); out<<"colour_brightness=200\ncolour_gamma=200\ncolour_saturation=200\n";}
    SanctuarySettings::Load();
    assert(s.wheel_turn_speed==120);
    assert(s.colour_brightness==200 && s.colour_gamma==200 && s.colour_saturation==200);
    {std::ofstream out(path); out<<"colour_brightness=201\ncolour_gamma=201\ncolour_saturation=201\n";}
    SanctuarySettings::Load();
    assert(s.colour_brightness==100 && s.colour_gamma==100 && s.colour_saturation==100);
    {std::ofstream out(path); out<<"colour_brightness=garbage\ncolour_gamma=0\ncolour_saturation=201\n";}
    SanctuarySettings::Load();
    assert(s.colour_brightness==100 && s.colour_gamma==100 && s.colour_saturation==100);
    std::remove(path);
}

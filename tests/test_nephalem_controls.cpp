#include "../packaging/windows/native-msvc/NephalemControls.h"
#include <cassert>
#include <sstream>
using namespace Nephalem;
static bool rejected(const Settings& s) { try { keymap(s); return false; } catch(const std::runtime_error&) { return true; } }
int main() {
    for(int i : {1,3}) {
        auto s=defaults(i); auto map=keymap(s); assert(!map.empty());
        std::istringstream in(serialize(s)); auto parsed=parse(in);
        assert(keymap(parsed)==map && parsed.mode==i);
    }
    auto s=defaults(); assert(s.mode==1 && !s.logMode); assert(keymap(s).find("move_up=W")!=std::string::npos);
    assert(keymap(s).find("cross=Mouse Left|Space")!=std::string::npos);
    assert(keymap(defaults(3)).find("cross=None")!=std::string::npos);
    for(int mode : {0,2}) {
        std::istringstream old("[Controls]\nmode="+std::to_string(mode)+"\ndead=bad\nanchor_x=80\nmove_up=W|T\ncross=W\nsquare=E\n");
        auto migrated=parse(old);
        assert(migrated.mode==1 && migrated.map[0]=="T" && migrated.map[8]=="W" && migrated.map[9]=="E");
        assert(serialize(migrated).find("anchor_x=")==std::string::npos);
    }
    std::istringstream old("[Controls]\nmode=0\nmove_up=W\ncross=Space\n");
    assert(parse(old).map[0]=="W");
    assert(keymap(defaults()).find("wheel_cw=Wheel Down")!=std::string::npos);
    assert(keymap(defaults(3)).find("wheel_ccw=None")!=std::string::npos);
    std::istringstream oldWheel("[Controls]\nl1=R|Wheel Up\n");
    auto migratedWheel=parse(oldWheel);
    assert(keymap(migratedWheel).find("l1=R|Wheel Up")!=std::string::npos);
    assert(keymap(migratedWheel).find("wheel_ccw=None")!=std::string::npos);
    assert(keymap(migratedWheel).find("wheel_cw=Wheel Down")!=std::string::npos);
    std::istringstream customWheel("[Controls]\nwheel_cw=T\nwheel_ccw=None\n");
    assert(keymap(parse(customWheel)).find("wheel_cw=T,wheel_ccw=None")!=std::string::npos);
    s.map[8]="W"; assert(rejected(s));
    s=defaults(); s.map[8]="Space|P|V"; assert(!rejected(s));
    s.map[8]="Space|P|V|B"; assert(rejected(s));
    s=defaults(); s.map[8]="None"; assert(!rejected(s));
    s.map[8]="Not A Key"; assert(rejected(s));
    s=defaults(3); s.controller=false; assert(rejected(s));
    s=defaults(); s.visibility=1; s.restore=false; s.errors=false; s.logMode=true;
    std::istringstream in(serialize(s)); auto r=parse(in);
    assert(r.visibility==1&&!r.restore&&!r.errors&&r.logMode);
    std::istringstream legacy("[General]\nvisibility=1\nmatch_display=0\n");
    auto migrated=parse(legacy); assert(migrated.visibility==1 && !migrated.logMode);
    assert(serialize(migrated).find("match_display=")==std::string::npos);
    assert(endAction(defaults(),false,true)==EndAction::Restore);
    assert(endAction(r,false,true)==EndAction::Keep);
    r.visibility=0;
    assert(endAction(r,false,true)==EndAction::Close);
    assert(endAction(r,true,true)==EndAction::Restore);
    assert(endAction(r,true,false)==EndAction::Restore);
    assert(endAction(r,false,false)==EndAction::Keep);
}

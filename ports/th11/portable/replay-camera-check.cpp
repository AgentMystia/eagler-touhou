#include "../web/cpp/game/PracticeConfig.hpp"
#include "../web/cpp/game/Stage.hpp"
#include <cassert>

using namespace th11;

int main(){
    PracticeState options;
    assert(options.fix_stage6_replay);
    options.fix_stage6_replay=false;
    options.clear_run();
    assert(!options.fix_stage6_replay);

    AnmManager manager;
    AnmResource background,text;
    u32 color=0;
    Stage stage(manager,background,text,color,3);
    auto& script=stage.state.script_timer;
    auto& camera=stage.state.position_interpolation.timer;
    manager.rate=1;
    script.set(0,&manager.rate);
    camera.set(0,&manager.rate);
    stage.state.stage_number=6;
    stage.stage_camera_position_interpolated();
    assert(script.current==0&&camera.current==0);

    stage.align_replay_camera=true;
    stage.state.stage_number=5;
    stage.stage_camera_position_interpolated();
    assert(script.current==0&&camera.current==0);
    stage.state.stage_number=6;
    stage.stage_camera_position_interpolated();
    assert(script.current==-1&&script.fractional==-1.f);
    assert(camera.current==-1&&camera.fractional==-1.f);
    script.tick();
    camera.tick();
    stage.stage_camera_position_interpolated();
    assert(script.current==0&&camera.current==0);
    assert(script.fractional==0.f&&camera.fractional==0.f);
}

// Isolated submission timing with a sentinel context and GL window recreation.
#include "Scenario.hpp"
#ifndef PROBE_BASELINE
#include <eagler/input/LauncherKeyboard.hpp>
#include <eagler/overlay/RoomChat.hpp>
#include <eagler/overlay/RoomChatTransport.hpp>
#endif
#include <GLES3/gl3.h>
#include <GLES2/gl2ext.h>
#include <imgui.h>
#include <iostream>

using namespace overlay_probe;
using Json = nlohmann::json;
namespace {
SDL_Window* window;
SDL_GLContext gl;

void createWindow() {
    window = SDL_CreateWindow("Overlay probe", 960, 540, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
    check(window != nullptr, "window");
    gl = SDL_GL_CreateContext(window);
    check(gl != nullptr, "GLES context");
    SDL_GL_SetSwapInterval(0);
}

void destroyWindow() {
    SDL_GL_DestroyContext(gl);
    SDL_DestroyWindow(window);
}

#ifndef PROBE_BASELINE
void matchSamples() {
    using namespace eagler::overlay;
    MatchStatsBuffer stats;
    stats.Update(MatchStats{2,8,0,1});
    stats.Update(MatchStats{5,8,0,2});
    stats.Update(MatchStats{0,8,1,{}});
    const auto first = stats.Take();
    check(first && first->rollbackDepth==5 && first->inputDelay==1 && !first->lossPermille,"pending rollback peak");
    const auto repeated = stats.Take();
    check(repeated && repeated->rollbackDepth==0 && repeated->rollbackLimit==8,"repeated presentation");
    stats.Update(MatchStats{3,8,1,{}});
    stats.Update({});
    check(!stats.Take(),"end of match");
}

void roomRecreation(const char* font) {
    using namespace eagler::overlay;
    unsigned sent=0;
    std::int64_t selected=-1;
    AttachRoomChat({
        [](RoomChatView& view) {
            view.round=17;
            view.canSendFreeChat=true;
            view.messages={{"B","hello"},{"A","ok"},{"C","ready"}};
            return true;
        },
        [&](unsigned round, RoomChatAction action, std::string_view text) {
            check(round==17 && action==RoomChatAction::Quick && !text.empty(),"quick message");
            ++sent;
        },
        [](unsigned seat, PeerRoutes& choices, bool) {
            choices={{10,20},{"A","B"},0,false};
            return seat==1;
        },
        [&](unsigned seat, std::int64_t id) {
            check(seat==1,"wrong route peer");
            selected=id;
            return true;
        }
    },font,RoomChatLayout::Cooperative);
    auto key=[](SDL_WindowID id, SDL_EventType type, SDL_Scancode code) {
        SDL_Event event{};
        event.type=type;
        event.key.windowID=id;
        event.key.scancode=code;
        if (HandleRoomChatEvent(event)) return true;
        eagler::input::Keyboard().Handle(event);
        return false;
    };
    const auto old=SDL_GetWindowID(window);
    DrawRoomHud(window,160,30,640,480);
    SetRoomMatchStats(MatchStats{});
    SetRoomPeerLink(1,{"direct",1},0);
    constexpr RoomMenuBindings menu{1,2,4,8,16,32};
    auto step=[&](std::uint16_t held) {
        auto game=FilterRoomMenuInput(held,menu);
        DrawRoomHud(window,160,30,640,480);
        return game;
    };
    check(!key(old,SDL_EVENT_KEY_DOWN,SDL_SCANCODE_F6),"retired route shortcut");
    check(step(16)==16 && key(old,SDL_EVENT_KEY_DOWN,SDL_SCANCODE_TAB),"open routes");
    check(step(16)==0 && step(16)==0 && selected==-1,"held shot on entry");
    step(0);
    check(step(2)==0 && step(0)==0 && step(16)==0,"route navigation leaked");
    check(selected==20 && !RoomMenuOpen(),"confirm route");
    check(step(16)==0 && step(0)==0 && step(16)==16,"release after confirmation");
    step(0);
    check(key(old,SDL_EVENT_KEY_UP,SDL_SCANCODE_LALT),"expand chat");
    step(0);
    step(0);
    check(step(32)==0 && !RoomMenuOpen() && step(32)==0 && step(0)==0,"cancel leaked");
    check(key(old,SDL_EVENT_KEY_UP,SDL_SCANCODE_LALT),"reopen chat");
    check(key(old,SDL_EVENT_KEY_DOWN,SDL_SCANCODE_1) && sent==1,"send before recreation");
    destroyWindow();
    createWindow();
    DrawRoomHud(window,160,30,640,480);
    const auto current=SDL_GetWindowID(window);
    check(!key(old,SDL_EVENT_KEY_DOWN,SDL_SCANCODE_1) && sent==1,"retired chat window");
    check(key(current,SDL_EVENT_KEY_DOWN,SDL_SCANCODE_1) && sent==2,"send after recreation");
    // The hidden window cannot own the OS IME. Submit an empty draft twice
    // to exercise the key-up that arrives after the editor loses focus.
    for (int i=0;i<2;++i) {
        for (int frame=0;frame<26;++frame) step(0);
        for (auto type : {SDL_EVENT_FINGER_DOWN,SDL_EVENT_FINGER_UP}) {
            SDL_Event tap{};
            tap.type=type;
            tap.tfinger.windowID=current;
            tap.tfinger.fingerID=1;
            tap.tfinger.x=636.f/960;
            tap.tfinger.y=372.f/540;
            check(HandleRoomChatEvent(tap),"tap chat input");
            step(0);
        }
        step(0);
        check(RoomChatCapturesKeyboard(),"refocus chat input");
        check(key(current,SDL_EVENT_KEY_DOWN,SDL_SCANCODE_RETURN),"editor enter");
        step(0);
        check(!RoomChatCapturesKeyboard(),"release editor after enter");
        bool physical[SDL_SCANCODE_COUNT]{};
        physical[SDL_SCANCODE_RETURN]=true;
        check(!eagler::input::Keyboard().Sample(physical)[SDL_SCANCODE_RETURN],"editor enter leaked");
        key(current,SDL_EVENT_KEY_UP,SDL_SCANCODE_RETURN);
        check(eagler::input::Keyboard().Sample(physical)[SDL_SCANCODE_RETURN],"enter blocked after release");
        step(0);
    }
    DetachRoomChat();
    check(!key(current,SDL_EVENT_KEY_DOWN,SDL_SCANCODE_1) && sent==2,"send after detach");
}
#endif

void frame(bool chat) {
    glViewport(0,0,960,540);
    glClearColor(.05f,.1f,.2f,1.f);
    glClear(GL_COLOR_BUFFER_BIT);
    draw(chat);
}
}

int main(int argc, char** argv) try {
    check(argc==5,"probe separate|combined touch.json font.otf frame.bmp");
    const bool combined = std::string(argv[1])=="combined";
    SDL_SetHint(SDL_HINT_OPENGL_ES_DRIVER,"1");
    auto begin = SDL_GetTicksNS();
    check(SDL_Init(SDL_INIT_VIDEO),"SDL");
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_ES);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,0);
    createWindow();
    auto* previous = ImGui::CreateContext();
    open(window,argv[2],argv[3],combined);
    frame(false);
    glFinish();
    Json result{{"coldNs",SDL_GetTicksNS()-begin},{"mode",argv[1]}};
    describe(result);
    begin = SDL_GetTicksNS();
    frame(true);
    glFinish();
    result["expandNs"] = SDL_GetTicksNS()-begin;
    capture(argv[4]);
    const auto timer = SDL_GL_ExtensionSupported("GL_EXT_disjoint_timer_query")
        ? reinterpret_cast<PFNGLGETQUERYOBJECTUI64VEXTPROC>(SDL_GL_GetProcAddress("glGetQueryObjectui64vEXT"))
        : nullptr;
    GLuint query = 0;
    if (timer) glGenQueries(1,&query);
    // Isolated submissions, not presentation latency. The synchronous fence
    // fixes queue depth and makes extension availability explicit in the data.
    result["gpuTimer"] = query != 0;
    result["columns"] = {"cpuSubmitNs","finishWaitNs","gpuElapsedNs"};
    for (int i=0;i<160;++i) {
        if (query) glBeginQuery(GL_TIME_ELAPSED_EXT,query);
        begin = SDL_GetTicksNS();
        frame(true);
        const auto submitted=SDL_GetTicksNS();
        if (query) glEndQuery(GL_TIME_ELAPSED_EXT);
        glFinish();
        const auto finished=SDL_GetTicksNS();
        Json gpu = nullptr;
        if (query) {
            GLuint64 elapsed = 0;
            timer(query,GL_QUERY_RESULT,&elapsed);
            GLint disjoint = 0;
            glGetIntegerv(GL_GPU_DISJOINT_EXT,&disjoint);
            if (!disjoint && elapsed) gpu = elapsed;
        }
        if(i>=40) result["framesNs"].push_back({submitted-begin,finished-submitted,gpu});
    }
    if (query) glDeleteQueries(1,&query);
#ifndef PROBE_BASELINE
    auto* other=SDL_CreateWindow("Other window",320,240,SDL_WINDOW_HIDDEN);
    check(other!=nullptr,"secondary window");
    const auto otherId=SDL_GetWindowID(other);
    checkIsolation(otherId);
    SDL_DestroyWindow(other);
    checkIsolation(otherId);
    result["windowIsolation"]=true;
#endif
    exercise(result,argv[3]);
#ifndef PROBE_BASELINE
    destroyWindow();
    createWindow();
    recreate(window,argv[3]);
    result["recreated"]=true;
#endif
    overlay_probe::close();
#ifndef PROBE_BASELINE
    matchSamples();
    roomRecreation(argv[3]);
    result["chatRecreated"]=true;
#endif
    check(ImGui::GetCurrentContext()==previous,"sentinel lost");
    ImGui::DestroyContext(previous);
    destroyWindow();
    SDL_Quit();
    std::cout<<result.dump()<<'\n';
    return 0;
} catch (const std::exception& e) {
    std::cerr<<e.what()<<'\n';
    return 1;
}

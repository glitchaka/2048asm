#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <objbase.h>
#include <SDL.h>
#include <SDL_syswm.h>
#include <LiftoffAds.h>
#include <EventArguments/AdLoadCallback.h>
#include <EventArguments/InitializationCallback.h>
#include <EventArguments/AdLoadEventArgs.h>
#include <EventArguments/AdPlayCallback.h>
#include <atomic>
#include <chrono>
#include <future>
#include <iterator>
#include <optional>
#include <string>
#include <type_traits>
#include <utility>
#include "policy.h"

namespace {
using Future = decltype(LiftoffAds::InitializeAsync(
    std::declval<std::string&>(), std::declval<LiftoffSdkConfig&>(),
    std::declval<HWND>(), std::declval<InitializationCallback&>()));
using Sdk = std::decay_t<decltype(std::declval<Future&>().get())>;
struct State {
    AdPolicy policy;
    std::string placement;
    std::optional<Future> pending;
    Sdk sdk{};
    std::atomic<int> initialized{0}, loading{0}, playing{0};
    std::atomic<bool> started{false}, started_event{false};
    uint64_t epoch = GetTickCount64(), last_load = 0, play_requested = 0;
    bool disabled = false;
};
// Process lifetime: do not unload while vendor callbacks may still be running.
State* state = nullptr;
uint64_t seconds() { return (GetTickCount64() - state->epoch) / 1000; }
void log(const char* s) { OutputDebugStringA(s); }
void init_ok(const InitializationSuccessEventArgs&) { state->initialized.store(1); }
void init_fail(const InitializationFailureEventArgs&) { state->initialized.store(-1); log("JellyAds: initialization failed\n"); }
void load_ok(AdLoadEventArgs) { state->loading.store(0); }
void load_fail(AdLoadEventArgs) { state->loading.store(0); }
void play_start(AdPlayEventArgs) {
    state->started.store(true);
    state->started_event.store(true);
}
void play_end(AdPlayEventArgs) { state->playing.store(0); }
void play_fail(AdPlayEventArgs) {
    // A failure after playback begins is followed by OnAdEnd.
    if (!state->started.load()) state->playing.store(0);
}
std::wstring config_path() {
    wchar_t p[32768];
    DWORD n = GetModuleFileNameW(nullptr,p,static_cast<DWORD>(std::size(p)));
    if (!n || n >= std::size(p)) return {};
    std::wstring s(p,n);
    auto i=s.find_last_of(L"\\/");
    if (i==std::wstring::npos) return {};
    return s.substr(0,i+1)+L"JellyAds.ini";
}
std::string read_id(const std::wstring& path,const wchar_t* key) {
    wchar_t buf[256]{};
    DWORD n=GetPrivateProfileStringW(L"ads",key,L"",buf,256,path.c_str());
    if (!n || n>=255) return {};
    std::string s;
    for (DWORD i=0;i<n;++i) {
        if (buf[i]<33 || buf[i]>126) return {};
        s.push_back(static_cast<char>(buf[i]));
    }
    return s;
}
unsigned number(const std::wstring& p,const wchar_t* key,int def,int lo,int hi) {
    int v=static_cast<int>(GetPrivateProfileIntW(L"ads",key,def,p.c_str()));
    return static_cast<unsigned>(v<lo?lo:v>hi?hi:v);
}
void preload(uint64_t now) {
    if (!state->sdk || state->playing.load() || state->loading.load() ||
        now < state->last_load || state->sdk->IsAdPlayable(state->placement)) return;
    state->last_load = now+30; // backoff on no fill; not a frame-loop request
    state->loading.store(1);
    AdLoadCallback cb{};
    cb.OnAdLoadSuccess=load_ok;
    cb.OnAdLoadFailure=load_fail;
    state->sdk->LoadAd(state->placement,cb);
}
}

extern "C" __declspec(dllexport) int jelly_ads_init(SDL_Window* window) noexcept {
    try {
        const auto p=config_path();
        if (p.empty() || GetPrivateProfileIntW(L"ads",L"enabled",0,p.c_str())!=1) return 0;
        const auto app=read_id(p,L"app_id"), placement=read_id(p,L"interstitial_placement");
        const int coppa=static_cast<int>(GetPrivateProfileIntW(L"ads",L"coppa",-1,p.c_str()));
        if (app.empty() || placement.empty() || (coppa!=0 && coppa!=1)) return 0;
        const auto sdl=GetModuleHandleW(L"SDL2.dll");
        auto wm=reinterpret_cast<decltype(&SDL_GetWindowWMInfo)>(
            sdl?GetProcAddress(sdl,"SDL_GetWindowWMInfo"):nullptr);
        SDL_SysWMinfo info{}; SDL_VERSION(&info.version);
        if (!wm || !wm(window,&info) || info.subsystem!=SDL_SYSWM_WINDOWS) return 0;
        if (FAILED(CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED))) return 0;
        state=new State;
        state->placement=placement;
        state->policy.interval=number(p,L"every_n_games",5,1,100);
        state->policy.grace_seconds=number(p,L"first_ad_after_seconds",1800,0,86400);
        state->policy.cooldown_seconds=number(p,L"minimum_seconds_between_ads",1200,60,86400);
        LiftoffAds::SetCoppaStatus(coppa==1);
        if (GetPrivateProfileIntW(L"ads",L"ccpa_opt_out",1,p.c_str())!=0)
            LiftoffAds::SetCcpaStatus(CcpaConsentStatus::OptedOut);
        LiftoffSdkConfig cfg{};
        InitializationCallback cb{};
        cb.OnInitializationSuccess=init_ok;
        cb.OnInitializationFailure=init_fail;
        auto app_id=app;
        state->pending.emplace(LiftoffAds::InitializeAsync(app_id,cfg,info.info.win.window,cb));
        return 1;
    } catch (...) { log("JellyAds: unavailable\n"); return 0; }
}

extern "C" __declspec(dllexport) int jelly_ads_tick(int game_over) noexcept {
    if (!state || state->disabled) return 0;
    try {
        const auto now=seconds();
        if (state->started_event.exchange(false)) state->policy.started(now);
        const bool opportunity=state->policy.observe(game_over!=0,now);
        if (state->playing.load()) {
            // Fail open if a broken SDK never sends a terminal callback.
            if (now-state->play_requested>180) {
                state->disabled=true;
                log("JellyAds: playback timeout; disabled for session\n");
                return 0;
            }
            return 1;
        }
        if (state->pending && state->pending->wait_for(std::chrono::seconds(0))==std::future_status::ready) {
            state->sdk=state->pending->get();
            state->pending.reset();
        }
        if (state->initialized.load()<0) {state->disabled=true;return 0;}
        if (state->initialized.load()!=1 || !state->sdk) return 0;
        if (opportunity && state->sdk->IsAdPlayable(state->placement)) {
            AdPlayCallback cb{};
            cb.OnAdStart=play_start; cb.OnAdEnd=play_end; cb.OnAdPlayFailure=play_fail;
            AdConfig cfg{};
            state->started.store(false);
            state->play_requested=now;
            state->playing.store(1);
            state->sdk->PlayAd(state->placement,cb,cfg);
            return state->playing.load();
        }
        preload(now);
        return 0;
    } catch (...) {state->disabled=true;log("JellyAds: disabled after SDK exception\n");return 0;}
}

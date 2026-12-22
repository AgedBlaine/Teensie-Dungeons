#pragma once
#include "game_sounds.hpp"
bool launchStudio(const std::wstring &, bool);
namespace fx {
const fs::path studioHome = LR"(E:\Tools\Sound Studio)";
const fs::path projectFile = fs::path("E:/Games/Teensie Dungeons/Cpp/data/sounds.json");
bool linked = false;
struct Contact {
    float time;
    const char *event;
    float impulse;
};
vector<Contact> contacts;
// With unit mass and fixed simulation steps, normal impulse scales with impact force.
float impactGain(float impulse) {
    return .92f * (1.f - expf(-max(0.f, impulse - .72f) / 10.f));
}
void contact(float time, const char *event, float impulse) {
    if (impactGain(impulse) > .025f)
        contacts.push_back({time,event,impulse});
}
void floorHits(const Toss &toss, float offset, float duration) {
    for(int i=0; i<=144; ++i)
        contact(offset+duration*i/144.f, trayContact, toss.floorImpulse[i]);
}
void rollHits(const Toss &toss, float offset, float duration) {
    floorHits(toss, offset, duration);
    for(int i=0;i<=144;++i) {
        float when=offset+duration*i/144.f;
        contact(when,trayContact,toss.wallImpulse[i]);
        contact(when,diceContact,toss.pairImpulse[i]);
    }
}
// Place every transient on the replay clock. Render once so even contacts
// closer together than a display frame retain their relative timing.
PCM renderRoll() {
    stable_sort(contacts.begin(),contacts.end(),[](const Contact &a,const Contact &b){return a.time<b.time;});
    PCM mix;
    for(auto &c:contacts) {
        if (!live.pools.count(c.event)) continue;
        auto hit=mixEvent(live,c.event,last[c.event]);
        size_t start=size_t(lround(c.time*rate));
        mix.resize(max(mix.size(),start+hit.size()));
        float volume=impactGain(c.impulse);
        for(size_t i=0;i<hit.size();++i) mix[start+i]+=volume*hit[i];
    }
    // Keep quiet taps linear while cushioning coincident loud hits.
    for(auto &v:mix)
        if(abs(v)>.65f) v=copysignf(.65f+.31f*tanhf((abs(v)-.65f)/.31f),v);
    return mix;
}
void playRoll() {
    if(testing||mute||!IsAudioDeviceReady()||contacts.empty())return;
    auto mix=renderRoll();
    if(!mix.empty())playPCM(mix,1,false,&rollVoice);
}
Sound fireVoice{};
void ambience(bool camp) {
    if(testing || !IsAudioDeviceReady()) return;
    if(!camp || mute) { releaseVoice(fireVoice); return; }
    if(fireVoice.frameCount && IsSoundPlaying(fireVoice)) return;
    if(!live.pools.count(campfire)) return;
    auto mix=mixEvent(live,campfire,last[campfire]);
    if(!mix.empty()) playPCM(mix,1,false,&fireVoice);
}
fs::file_time_type loadedAt{};
void openEditor() {
    if (testing)
        return;
    if (!linked || !launchStudio(studioHome.wstring(), false))
        toast("Sound Studio is available on the development PC");
}
void refresh(bool force = false) {
    if (!linked)
        return;
    static double next = 0;
    if (!force && GetTime() < next)
        return;
    next = GetTime() + 1;
    error_code error;
    auto modified = fs::last_write_time(projectFile, error);
    if (error || (!force && loadedAt == modified))
        return;
    auto previous = live;
    try {
        applySettings(projectFile, projectFile.parent_path() / "Sounds");
        if (!force)
            toast("Sound Studio changes loaded");
    } catch (...) {
        live = move(previous);
        toast("Sound settings unavailable • kept previous mix");
    }
    loadedAt = modified;
}
void init(fs::path dir) {
    loadFolder("data/Sounds");
    defaultsForGame();
    if (testing)
        return;
    for (fs::path p : {fs::path("data/sounds.json"), dir / "sounds.json"})
        if (fs::exists(p))
            try {
                applySettings(p);
            } catch (...) {
                toast("Using fallback sound settings");
            }
    linked = fs::exists("SoundStudio.local") && fs::exists(studioHome / "Sound Studio.exe");
    refresh(true);
    InitAudioDevice();
}
} // namespace fx
void sound(string event) {
    if (testing || mute)
        return;
    if (!IsAudioDeviceReady())
        return;
    if (!fx::live.pools.count(event)) {
        static map<string, bool> warned;
        if (!warned[event])
            TraceLog(LOG_WARNING, "Missing sound event: %s", event.c_str());
        warned[event] = true;
        return;
    }
    auto mix = fx::mixEvent(fx::live, event, fx::last[event]);
    fx::playPCM(mix, 1, false);
}

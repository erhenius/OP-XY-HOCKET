#include <initializer_list>
#include <cstddef>
#include <cassert>
#include <cstdio>
#include <cstring>
#include "player_object_hocket.cpp"
#include "player_plans.hpp"
using namespace opxy;
static u32 stamp;
extern "C" u32 sdk_voice_ticks(){return stamp;}
struct MockTrack {
    u32 object[2];
    // The SDK mute gate reads the same record positions as the scheduler.
    unsigned char header[platform::kPlayerRecordsAt-2*sizeof(u32)];
    platform::PlayerChord records[8]; volatile u32 held;
    hocket::State state; player::Controls controls;
    unsigned attacks, releases, velocities[128], played[128]; bool sounding[128];
};
static_assert(offsetof(MockTrack, records)==platform::kPlayerRecordsAt,"record location");
static_assert(offsetof(MockTrack, held)==platform::kPlayerHeldAt,"chord count location");
static u32 sceneFlags[3]={};
static MockTrack tracks[3]={};
static bool installed[3]={true,true,true};
static void release_stock(void* obj,u32 note) {
    auto& t=*static_cast<MockTrack*>(obj);
    for(u32 i=0;i<t.held;++i) if(t.records[i].root==note && t.records[i].count) {
        for(u32 j=0;j<t.records[i].count;++j) {
            const auto& tone=t.records[i].tones[j];
            if(tone.delay<0) { assert(t.sounding[tone.pitch]); t.sounding[tone.pitch]=false; ++t.releases; }
        }
        t.records[i].count=0;
    }
}
static void advance_stock(void* obj) {
    auto& t=*static_cast<MockTrack*>(obj);
    for(u32 i=0;i<t.held;++i) for(u32 j=0;j<t.records[i].count;++j) {
        auto& tone=t.records[i].tones[j];
        if(tone.delay--==0) { assert(!t.sounding[tone.pitch] && tone.velocity>0 && tone.velocity<=127); t.sounding[tone.pitch]=true; if(t.attacks<128) t.velocities[t.attacks]=tone.velocity; ++t.played[tone.pitch]; ++t.attacks; }
    }
}
static void compact(MockTrack& t) {
    unsigned n=0;
    for(unsigned i=0;i<t.held;++i) if(t.records[i].count) t.records[n++]=t.records[i];
    t.held=n;
}
static void service_stock(void* obj) {
    advance_stock(obj);
    compact(*static_cast<MockTrack*>(obj));
}
// This fixture models the scheduler. The voice probe has a separate ABI fixture.
void sdk_hprobe_step(void* obj) { service_stock(obj); }
static unsigned fadeStarts;
void sdk_hprobe_release(u32,u32,u32 owner,u32 fade,u32) { assert(owner && fade>=1 && fade<=6); ++fadeStarts; }
void sdk_hprobe_stamp(void*,u32,u32,u32,u32,u32,u32) {}
static u32 activeProject=1, edits;
u32 platform::word(u32 address) { assert(address==0x840a0524); return activeProject; }
static void dirty() { ++edits; }
static void noop(void*){}
const void* stock_address(u32 a) {
    using namespace platform;
    if(a==0x8d585ee8) return reinterpret_cast<const void*>(&dirty);
    if(a==kMaestroRelease) return reinterpret_cast<const void*>(&release_stock);
    if(a==kMaestroStep) return reinterpret_cast<const void*>(&service_stock);
    assert(a==kMaestroReset||a==kMaestroAllOff); return reinterpret_cast<const void*>(&noop);
}
extern "C" const char hocket_player_id[]="";
namespace opxy {namespace platform{
void player_mute_gate(void* obj) { player_mute_gate_at(obj, [](u32 t) { assert(t<3); return sceneFlags[t]; }); }
void player_clock_pending(void* obj,bool pending) {
    auto& t=*static_cast<MockTrack*>(obj);
    player_clock_record(t.records,t.held,pending);
}
void* player_state(void* obj) {return &static_cast<MockTrack*>(obj)->state;}
player::Controls player_controls(void* obj) {return static_cast<MockTrack*>(obj)->controls;}
void* player_object(u32 n,const void* const* vt) {
    assert(vt==hocket_player()->vtable);return n<3 && installed[n] ? &tracks[n] : nullptr;
}
void player_output(void* obj,player::Display& d) {
    auto& t=*static_cast<MockTrack*>(obj); player_activity(t.records,t.held,d.played);
}
void play_plan(void* obj,u32 root,const player::Plan& plan) {
    auto& t=*static_cast<MockTrack*>(obj);
    player_store(t.records,t.held,root,plan,false,false,[obj](u32 r){release_stock(obj,r);});
}
}}
static void check_editor_recall() {
    sdk_hocket_clear();
    activeProject=1;
    auto* first=current_project();
    auto& a=settings(0);
    const auto start=edits;
    assert(editor_turn(0,0,2,true) && editor_turn(0,1,14,true)); // T2, 15/16
    assert(editor_turn(0,2,8,true) && editor_turn(0,3,19,true)); // T8, 500ms
    assert(editor_click(0,0) && editor_click(0,2) && editor_click(0,3));
    assert(editor_click(0,1) && editor_click(0,0)); // Grid, Shuffle
    assert(editor_turn(0,3,-48,true));
    assert(editor_click(0,3) && editor_turn(0,3,1,true));
    // Opening the capture/editor alone never changes the saved pattern.
    assert(editor_click(0,2) && a.grid.capture.record(68));
    u8 disk[hocket_settings::bytes], after[sizeof disk];
    // OS 1.2.1 passes its serialization snapshot into the save hook.
    auto* snapshot=reinterpret_cast<const void*>(0x85b7e3d4u);
    assert(sdk_hocket_save(snapshot,disk) && edits>start);
    assert(disk[0]==2 && disk[1]==17 && disk[2]==8 && disk[3]==22 && disk[4]==29);
    assert(disk[7]==143 && disk[15]==0 && disk[16]==19 && disk[17]==0 && disk[18]==0 && disk[19]==3);
    editor_init(0);
    assert(!a.grid.page && !a.grid.capture.armed());
    assert(sdk_hocket_save(first,after) && !std::memcmp(after,disk,sizeof disk));
    auto* second=reinterpret_cast<const void*>(2);
    sdk_hocket_load(second,nullptr);
    assert(sdk_hocket_save(first,after) && !std::memcmp(after,disk,sizeof disk));
    activeProject=2;
    assert(!sdk_hocket_save(first,after));
    assert(sdk_hocket_save(snapshot,after) && after[0]==0 && after[1]==3);
    assert(editor_turn(1,0,4,true));
    sdk_hocket_load(first,disk);
    activeProject=1;
    assert(sdk_hocket_save(first,after) && !std::memcmp(after,disk,sizeof disk));
    activeProject=0;
    assert(!sdk_hocket_save(snapshot,after));
    activeProject=1;
    sdk_hocket_clear();
    std::puts("PASS: encoder edits, 15/16 routing, track isolation, reselect, discard live capture and restore.");
}
static void check_timing_encoders() {
    const auto turn=hocket_player()->enum_turn;
    assert(turn);
    for (u32 slot : {2u,3u}) {
        const u32 count=slot==2?9:20;
        for (u32 old=0;old<4;++old) {
            const i32 word=opxy::platform::player_enum_turn(0,4,old?old:-1);
            const u32 index=slot==2?old*2:old*5+4;
            const i32 next=turn(slot,word,count,1);
            const u32 decoded=slot==2?hocket::timing_index<9>(next):hocket::timing_index<20>(next);
            assert(decoded==(index+1<count?index+1:count-1));
            assert(turn(slot,word,count,0)==word);
        }
        i32 value=turn(slot,0,count,-2147483647-1);
        for (u32 i=0;i<count;++i) {
            assert((slot==2?hocket::timing_index<9>(value):hocket::timing_index<20>(value))==i);
            value=turn(slot,value,count,1);
        }
        for (u32 i=count;i;--i) {
            assert((slot==2?hocket::timing_index<9>(value):hocket::timing_index<20>(value))==i-1);
            value=turn(slot,value,count,-1);
        }
    }
}
// Two senders converge on the same pitch of a third track. Drive the actual
// generated player methods; the mock boundary counts audible attacks and releases.
static void check_shared_destination() {
    const auto vt = hocket_player()->vtable;
    const auto on = reinterpret_cast<u32(*)(void*,u32,u32,u32,u32)>(const_cast<void*>(vt[5]));
    const auto off = reinterpret_cast<void(*)(void*,u32)>(const_cast<void*>(vt[6]));
    const auto tick = reinterpret_cast<void(*)(void*)>(const_cast<void*>(vt[13]));
    auto initialize = []() {
        sdk_hocket_clear();
        stamp = 0;
        for (u32 track = 0; track < 3; ++track) {
            tracks[track] = MockTrack{};
            tracks[track].object[1] = track;
            tracks[track].controls.bpm_x10 = 1200;
            editor_init(track);
        }
        for (u32 sender : {0u, 1u}) {
            settings(sender).routeWords[0] = hocket_settings::Track::centre(0, 3); // T3
            settings(sender).routeWords[1] = hocket_settings::Track::centre(1, 0);
        }
    };
    auto advance = [&]() {
        stamp += 6;
        for (auto& track : tracks) if (track.held) tick(&track);
    };

    auto& receiver = tracks[2];
    for (u32 first : {0u, 1u}) {
        // Release, reset and all-notes-off each relinquish only this sender's gate.
        for (u32 method : {6u, 7u, 10u}) {
            initialize();
            for (u32 sender : {0u, 1u}) assert(on(&tracks[sender], 60, 0, 0, 96) == 1);
            advance();
            assert(receiver.sounding[60] && receiver.attacks == 1);
            if (method == 6) off(&tracks[first], 60);
            else reinterpret_cast<void(*)(void*)>(const_cast<void*>(vt[method]))(&tracks[first]);
            advance();
            assert(receiver.sounding[60] && receiver.releases == 0);
            off(&tracks[1-first], 60);
            advance();
            assert(!receiver.sounding[60] && receiver.releases == 1);
            assert(!tracks[0].state.leaseCount && !tracks[1].state.leaseCount);
        }
    }

    // Rebuild T3 in the same slot while T1 still owns a gate to the old T3.
    // T2 immediately opens the same pitch on the replacement. T1's stale
    // release must leave that new gate sounding until T2 releases it.
    initialize();
    on(&tracks[0], 60, 0, 0, 96);
    advance();
    assert(receiver.sounding[60]);
    receiver = MockTrack{};
    receiver.object[1] = 2;
    receiver.controls.bpm_x10 = 1200;
    editor_init(2);
    on(&tracks[1], 60, 0, 0, 96);
    advance();
    off(&tracks[0], 60);
    advance();
    assert(receiver.attacks == 1 && receiver.sounding[60] && receiver.releases == 0);
    off(&tracks[1], 60);
    advance();
    assert(!receiver.sounding[60] && receiver.releases == 1);
    assert(!tracks[0].state.leaseCount && !tracks[1].state.leaseCount);
    std::puts("PASS: shared destination gate survives either sender's release, reset or all-off and same-slot receiver replacement.");
}
static void check_instance_changes() {
    const auto vt = hocket_player()->vtable;
    const auto on = reinterpret_cast<u32(*)(void*,u32,u32,u32,u32)>(const_cast<void*>(vt[5]));
    const auto off = reinterpret_cast<void(*)(void*,u32)>(const_cast<void*>(vt[6]));
    const auto tick = reinterpret_cast<void(*)(void*)>(const_cast<void*>(vt[13]));
    auto build = [](u32 track) {
        tracks[track] = MockTrack{};
        tracks[track].object[1] = track;
        tracks[track].controls.bpm_x10 = 1200;
        installed[track] = true;
        editor_init(track);
    };
    auto run = [&](unsigned count) {
        for (u32 n=0; n<count; ++n) {
            stamp += 6;
            for (u32 k=0;k<3;++k) if (installed[k] && tracks[k].held) tick(&tracks[k]);
        }
    };
    auto route = [](u32 source, u32 delay) {
        settings(source).routeWords[0]=hocket_settings::Track::centre(0,3);
        settings(source).routeWords[1]=hocket_settings::Track::centre(1,delay);
    };
    auto init = [&]() {
        sdk_hocket_clear();
        for (u32 i=0;i<3;++i) build(i);
    };
    auto& receiver=tracks[2];
    for (u32 method : {0u,7u,10u}) {
        init(); route(0,3);
        on(&tracks[0],60,0,0,88); run(5); off(&tracks[0],60);
        if (!method) build(2);
        else reinterpret_cast<void(*)(void*)>(const_cast<void*>(vt[method]))(&receiver);
        // A new local key remains independent of the old delayed T1 attack.
        on(&receiver,64,0,0,97); run(100);
        assert(!receiver.played[60] && receiver.played[64]==1 && receiver.sounding[64]);
        off(&receiver,64);
        on(&tracks[0],62,0,0,90); run(65); assert(receiver.sounding[62]);
        off(&tracks[0],62); run(66); assert(!receiver.sounding[62]);
    }
    for (bool another : {false,true}) {
        init(); route(0,0); route(1,0);
        on(&tracks[0],60,0,0,90);
        if (another) on(&tracks[1],60,0,0,85);
        run(2); assert(receiver.sounding[60]);
        // A factory replacement may remove T1's lease table before any
        // old-sender callback gets to release the remote note.
        installed[0]=false;
        run(2); assert(receiver.sounding[60]==another);
        if (another) off(&tracks[1],60);
        run(2); assert(!receiver.sounding[60] && receiver.releases==1);
        build(0); route(0,0); on(&tracks[0],60,0,0,80); run(2);
        assert(receiver.sounding[60]); off(&tracks[0],60); run(2);
        assert(!receiver.sounding[60] && receiver.releases==2);
    }
    std::puts("PASS: delayed gates across receiver rebuild/reset/all-off, source removal, shared ownership and immediate slot reuse.");
}
// Mixer mute belongs to the track sounding the note. A muted player keeps
// its clock and may still hand notes to another, unmuted instrument.
static void check_scene_mute() {
    const auto vt=hocket_player()->vtable;
    const auto on=reinterpret_cast<u32(*)(void*,u32,u32,u32,u32)>(const_cast<void*>(vt[5]));
    const auto off=reinterpret_cast<void(*)(void*,u32)>(const_cast<void*>(vt[6]));
    const auto tick=reinterpret_cast<void(*)(void*)>(const_cast<void*>(vt[13]));
    auto& a=tracks[0]; auto& b=tracks[1]; auto& c=tracks[2];
    unsigned time=0;
    auto route=[](u32 src,u32 dest,u32 delay) {
        settings(src).routeWords[0]=hocket_settings::Track::centre(0,dest+1);
        settings(src).routeWords[1]=hocket_settings::Track::centre(1,delay);
    };
    auto init=[&](u32 delay) {
        sdk_hocket_clear();
        stamp=time=0;
        for(u32 t=0;t<3;++t) {
            tracks[t]=MockTrack{};
            tracks[t].object[1]=t;
            tracks[t].controls.bpm_x10=1200;
            installed[t]=true;
            sceneFlags[t]=0;
            editor_init(t);
        }
        route(0,1,delay);
    };
    auto mute=[](unsigned t,bool m){sceneFlags[t]=m?platform::kTrackMuted:0;};
    for (bool reverse : {false,true}) {
        auto run=[&](unsigned steps) {
            for(unsigned s=0;s<steps;++s,++time) {
                stamp=time*7629u/1200u;
                for(unsigned n=0;n<3;++n) {
                    auto& t=tracks[reverse?2-n:n];
                    if (t.held) tick(&t);
                }
            }
        };
        auto drained=[&](){
            for(auto& t:tracks) {
                assert(t.attacks==t.releases);
                assert(!t.state.eventCount && !t.state.leaseCount && !t.state.sounding);
                for(bool sound:t.sounding) assert(!sound);
            }
        };
        for(unsigned bits=0;bits<4;++bits) {
            init(0);
            mute(0,bits&1); mute(1,bits&2);
            on(&a,60,0,0,96); run(3);
            assert(a.attacks==unsigned(!(bits&1)) && b.attacks==unsigned(!(bits&2)));
            mute(0,false); mute(1,false); run(6);
            assert(a.attacks==unsigned(!(bits&1)) && b.attacks==unsigned(!(bits&2)));
            off(&a,60); run(5); drained();
            on(&a,60,0,0,96); run(3);
            assert(a.sounding[60] && b.sounding[60]);
            off(&a,60); run(5); drained();
        }
        // A key already sounding on T2 keeps its normal release. A new
        // key on T1 may sound locally but must not start a second T2 voice.
        init(0); on(&a,60,0,0,96); run(3);
        mute(1,true); on(&a,64,0,0,96); run(3);
        assert(a.sounding[64] && b.sounding[60] && !b.sounding[64] && b.attacks==1);
        off(&a,60); off(&a,64); run(5); drained();
        // Compare opposite transitions between the original press and
        // the due time of the T2 handoff, one sixteenth later.
        for (bool mutedAtStart : {false,true}) {
            init(3); mute(1,mutedAtStart); on(&a,60,0,0,96); run(20);
            assert(a.attacks==1 && !b.attacks);
            mute(1,!mutedAtStart); run(50);
            assert(b.attacks==unsigned(mutedAtStart));
            mute(1,false); run(20); assert(b.attacks==unsigned(mutedAtStart));
            off(&a,60); run(100); drained();
        }
        // A silent middle track must not silence an unmuted destination.
        init(0); route(1,2,0); mute(1,true); on(&a,60,0,0,96); run(4);
        assert(a.attacks==1 && !b.attacks && c.attacks==1);
        off(&a,60); run(6); drained();
        // Two owners of one note cannot manufacture a note-off on a
        // receiver whose attack was dropped.
        init(0); route(0,2,0); route(1,2,0); mute(2,true);
        on(&a,60,0,0,96); on(&b,60,0,0,96); run(4);
        off(&a,60); run(4); mute(2,false); off(&b,60); run(4);
        assert(!c.attacks && !c.releases); drained();
        // Steps mode. Verify local and remote silence, continued phrase
        // time and resumption with the next subdivision, with no catch-up.
        for (bool spray : {false,true}) for (u32 muted : {0u,1u}) {
            init(0);
            a.controls.value[0]=spray?0x40000000:0x60000000;
            settings(0).flags=5;
            on(&a,60,0,0,96);run(10);
            auto& quiet=tracks[muted]; auto& live=tracks[1-muted];
            assert(quiet.attacks==1 && live.attacks==1);
            mute(muted,true);run(90);
            assert(quiet.attacks==1 && live.attacks==4);
            mute(muted,false); run(10); assert(quiet.attacks==1);
            run(20);assert(quiet.attacks==2 && live.attacks==5);
            off(&a,60);run(900);drained();
        }
    }
    std::puts("PASS: Hocket in Note mode, delayed handoffs, note ownership, muted relay, Arp and Spray. Both track orders.");
}


int main(){
    check_timing_encoders();
    check_editor_recall();
    tracks[1].object[1]=1;
    auto& a=tracks[0];auto& b=tracks[1];
    const auto vt=hocket_player()->vtable;
    auto on=reinterpret_cast<u32(*)(void*,u32,u32,u32,u32)>(const_cast<void*>(vt[5]));
    auto off=reinterpret_cast<void(*)(void*,u32)>(const_cast<void*>(vt[6]));
    auto tick=reinterpret_cast<void(*)(void*)>(const_cast<void*>(vt[13]));
    // The player ABI receives note-on velocity. Keep the instrument response
    // flat in this fixture and inspect stock player records on both branches.
    tracks[2].object[1]=2;
    sdk_hocket_clear();
    assert(editor_turn(0,1,7,false) && hocket::fork_threshold(settings(0).grid.fork)==64);
    settings(0).routeWords[0]=hocket_settings::Track::centre(0,2);
    settings(0).routeWords[2]=hocket_settings::Track::centre(2,3);
    settings(0).routeWords[1]=settings(0).routeWords[3]=hocket_settings::Track::centre(1,0);
    for (unsigned v:{1u,63u,64u,127u}) {
        assert(on(&a,60,0,0,v)==1);
        for (auto& t:tracks) tick(&t);
        assert(a.sounding[60] && b.sounding[60]==(v>=64) && tracks[2].sounding[60]==(v<64));
        off(&a,60);
        for (auto& t:tracks) { tick(&t); assert(!t.sounding[60]); }
    }
    a.controls.value[0]=0x60000000; assert(editor_turn(0,1,200,false) && settings(0).grid.swing==19);
    assert(editor_turn(0,1,-2147483647-1,false) && settings(0).grid.swing==-19);
    assert(editor_turn(0,1,19,false) && !settings(0).grid.swing);
    assert(editor_turn(0,1,2147483647,false) && settings(0).grid.swing==19);
    a.controls.value[0]=0x40000000; assert(editor_turn(0,1,200,false) && settings(0).grid.nudge==20);
    assert(settings(0).grid.fork==7 && settings(0).grid.swing==19);
    a=MockTrack{}; b=MockTrack{}; b.object[1]=1;
    // Capture at the adapter entry point with both tracks routed. Incoming
    // handoffs can sound on the armed track but never enter its take.
    sdk_hocket_clear(); editor_init(0); editor_init(1);
    auto& grid=settings(0).grid;
    settings(0).routeWords[1]=settings(1).routeWords[1]=hocket_settings::Track::centre(1,0);
    settings(0).routeWords[0]=0x20000000; // T2
    settings(1).routeWords[0]=0x14000000; // T1
    a.controls.value[0]=0x60000000; // Arp
    assert(editor_click(0,1) && editor_click(0,2) && grid.capture.armed());
    for (u32 n : {60u, 62u, 64u, 65u, 67u, 69u, 71u, 72u, 74u}) {
        on(&a,n,0,0,96); tick(&a);
        assert(a.sounding[n] && !b.attacks && !a.state.eventCount);
        off(&a,n); tick(&a); assert(!a.sounding[n]);
    }
    hocket::Take take={};
    assert(grid.capture.read(take) && take.count==8 && take.notes[0]==62 && take.notes[7]==74);
    assert(grid.mask()==15 && grid.pitch(1)==7);
    on(&b,45,0,0,96); tick(&b); tick(&a);
    assert(a.sounding[45] && grid.capture.read(take) && take.notes[7]==74);
    off(&b,45); tick(&a); tick(&b);
    on(&a,76,0,0,96); tick(&a);
    assert(editor_click(0,2) && !grid.capture.armed() && grid.mask()==255);
    assert(grid.pitch(0)==0 && grid.pitch(1)==1 && grid.pitch(7)==12);
    off(&a,76); tick(&a); assert(!a.sounding[76]);
    // Empty save, explicit cancel, page exit, and a held repeated pitch.
    assert(editor_click(0,2) && editor_click(0,2) && grid.mask()==255);
    assert(editor_click(0,2)); on(&a,10,0,0,96); tick(&a);
    assert(editor_click(0,3)); off(&a,10); tick(&a);
    assert(!grid.capture.armed() && grid.pitch(7)==12);
    assert(editor_click(0,2)); on(&a,40,0,0,96); tick(&a);
    assert(editor_click(0,1) && !grid.capture.armed() && grid.mask()==255);
    off(&a,40); tick(&a);
    a=MockTrack{}; b=MockTrack{}; b.object[1]=1;
    sdk_hocket_clear(); editor_init(0); editor_init(1); assert(editor_click(0,1) && editor_click(0,2));
    for (u32 n : {70u, 0u, 127u, 70u, 70u}) {
        on(&a,n,0,0,96); tick(&a); off(&a,n); tick(&a);
    }
    assert(editor_click(0,2));
    assert(grid.mask()==31 && grid.pitch(0)==0 && grid.pitch(1)==-48 && grid.pitch(2)==48);
    assert(grid.pitch(3)==0 && grid.pitch(4)==0 && a.attacks==5 && a.releases==5);
    assert(settings(1).grid.mask()==15 && settings(1).grid.pitch(1)==7);
    a.controls.value[0]=0x60000000; settings(0).flags=1;
    settings(0).routeWords[1]=hocket_settings::Track::centre(1,0);
    settings(0).routeWords[0]=0x20000000;
    on(&a,52,0,0,96);
    for(unsigned i=0;i<170;++i) {tick(&a); tick(&b);}
    off(&a,52); tick(&a); tick(&b);
    assert(b.played[4]==1 && b.played[100]==1 && b.played[52]==3);
    assert(b.attacks==b.releases);
    std::puts("PASS: capture monitoring, rolling eight, transposition, repeats, routes, key-up after keep, cancel, empty keep and bank exit.");
    a=MockTrack{}; b=MockTrack{}; b.object[1]=1;
    sdk_hocket_clear(); editor_init(0); editor_init(1);
    a.controls.value[0]=0x40000000; // Spray, between the old Note and Arp centres.
    assert(editor_turn(0,1,200,false) && settings(0).grid.nudge==20);
    assert(editor_turn(0,1,1,true) && settings(0).grid.nudge==20);
    assert(editor_turn(0,1,-12,false) && settings(0).grid.nudge==8);
    assert(editor_turn(0,1,-20,false) && settings(0).grid.nudge==0);
    // Walk every decay preset, then set one second.
    for(unsigned i=1;i<=6;++i) assert(editor_click(0,2) && settings(0).grid.tail==i%6);
    assert(editor_click(0,1) && editor_click(0,2) && settings(0).grid.capture.armed());
    assert(editor_click(0,3) && editor_click(0,1));
    settings(0).grid.pattern().changedMask=15^2; // Leading rest, then slot 2 (+7).
    settings(0).flags=9;
    settings(0).routeWords[0]=0x20000000; settings(0).routeWords[1]=(0x7fffffffu/23*3+0x7fffffffu/23/2); // T2, 1/16
    stamp=0;
    on(&a,60,0,0,96);
    for(unsigned time=0;time<1000;++time) {
        stamp=time*7629u/1200u;
        if(time==360) off(&a,60);
        if(a.held) tick(&a);
        if(b.held) tick(&b);
    }
    assert(a.played[67]==14 && b.played[67]==14 && a.releases==14 && b.releases==14);
    for(unsigned i=0;i<14;++i) {
        const unsigned at=30+60*i;
        const unsigned elapsed=at<=360?0:at*7629/1200-360*7629/1200;
        assert(a.velocities[i]==96 && b.velocities[i]==96*(3052-elapsed)/3052);
    }
    assert(fadeStarts==1 && !a.held && !b.held && !a.state.eventCount && !a.state.leaseCount);
    std::puts("PASS: six decay settings, held velocity, release through a leading rest, delayed Steps and idle cleanup.");
    for (unsigned rateIndex=0;rateIndex<4;++rateIndex) for (unsigned gateIndex=0;gateIndex<4;++gateIndex)
    for (unsigned delayIndex : {0u,3u,4u,5u}) for (unsigned pattern : {0x12u,0x11u})
    for (bool reverse : {false,true}) for (bool shuffle : {false,true}) {
        a=MockTrack{}; b=MockTrack{}; b.object[1]=1; sdk_hocket_clear(); editor_init(0); editor_init(1); stamp=0;
        auto word=[](unsigned k,unsigned n){return (0x7fffffffu/n)*k+0x7fffffffu/n/2;};
        a.controls.value[0]=word(1,2); a.controls.value[2]=word(rateIndex,4);
        a.controls.value[3]=word(gateIndex,4); a.controls.bpm_x10=b.controls.bpm_x10=1200;
        settings(0).flags=13;
        settings(0).routeWords[0]=word(2,9); settings(0).routeWords[1]=word(delayIndex,23);
        assert(editor_click(0,1) && editor_click(0,3));
        for (unsigned bank=0;bank<2;++bank) {
            for (unsigned k=0;k<4;++k)
                assert(editor_turn(0,k,(pattern&(1u<<(4*bank+k)))?1:-1,bank!=0));
        }
        if(shuffle) assert(editor_click(0,0));
        assert(editor_click(0,3) && editor_turn(0,0,12,true) && editor_click(0,1));
        const unsigned rate=hocket::rate_steps[2*rateIndex],gate=rate*(gateIndex+1)/4;
        const unsigned delay=hocket::delay_steps(delayIndex,1200);
        const unsigned first=(pattern==0x12)?rate:0, pitch=(pattern==0x12)?67:60;
        auto runTrack=[&](MockTrack& t){ if(t.held) tick(&t); };
        on(&a,60,0,0,96);
        const unsigned releaseAt=10*rate;
        unsigned firstPitch[2]={pitch,pitch};
        for(unsigned time=0;time<releaseAt+delay+gate+5;++time) {
            stamp=time*7629u/1200u;
            if(time==releaseAt) off(&a,60);
            if(reverse){runTrack(b);runTrack(a);} else {runTrack(a);runTrack(b);}
            for(unsigned pass=0;pass<2;++pass) {
                const unsigned offset=pass*5*rate;
                if(time==offset+first+1) {
                    assert(a.sounding[pitch]!=a.sounding[72]);
                    firstPitch[pass]=a.sounding[pitch]?pitch:72;
                    if(!shuffle) assert(firstPitch[pass]==pitch);
                }
                const unsigned secondPitch=firstPitch[pass]==pitch?72:pitch;
                if(time==offset+4*rate+1) assert(a.sounding[secondPitch]);
                if(time==offset+first+delay+1) assert(b.sounding[firstPitch[pass]]);
                if(time==offset+4*rate+delay+1) assert(b.sounding[secondPitch]);
                if(time==offset+first+gate+1) assert(!a.sounding[firstPitch[pass]]);
                if(time==offset+first+delay+gate+1) assert(!b.sounding[firstPitch[pass]]);
            }
        }
        assert(a.attacks==4 && b.attacks==4 && a.attacks==a.releases && b.attacks==b.releases);
        assert(!a.state.eventCount && !a.state.leaseCount && !a.held && !b.held);
        for(unsigned i=0;i<4;++i) assert(a.velocities[i]==96 && b.velocities[i]==96);
    }
    // A rest reserves no pitch or polyphony. Eight real roots can reuse all
    // eight stock records, including MIDI 0, and receive exactly one note-off.
    a=MockTrack{}; sdk_hocket_clear(); editor_init(0); stamp=0;
    platform::player_clock_pending(&a,true);
    assert(a.held==1 && !a.records[0].count);
    for(u32 n=0;n<8;++n) on(&a,n,0,0,96);
    assert(a.held==8); tick(&a);
    assert(a.attacks==8);
    for(u32 n=0;n<8;++n) off(&a,n);
    tick(&a);
    assert(!a.held && a.releases==8);
    check_shared_destination();
    check_instance_changes();
    check_scene_mute();
    std::puts("PASS: 512 held-key routing cases across Forward and Shuffle and eight-note capacity with a pending silent clock record.");
}

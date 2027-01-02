// Exercise the real input translation/detour and WGI paths with a fake XInput
// backend; no physical input is injected and no live hook is installed.
#include "../src/input.cpp"
#include <cstdlib>
#include <future>
#include <condition_variable>
#include <xinput.h>
#include <chrono>

static_assert(sizeof(fh3platform::PadState)==sizeof(XINPUT_STATE));
static_assert(offsetof(fh3platform::PadState,buttons)==offsetof(XINPUT_STATE,Gamepad));
static_assert(offsetof(fh3platform::PadState,ry)==offsetof(XINPUT_STATE,Gamepad)+offsetof(XINPUT_GAMEPAD,sThumbRY));

namespace fh3platform {
void log_line(const std::string&, const std::string&) {}
std::filesystem::path azimuth_dir() { return L"C:\\test"; }
std::string narrow(std::wstring_view s) { return std::string(s.begin(),s.end()); }
}
using namespace fh3platform;
void check(bool yes,const char* why) { if(!yes){std::fprintf(stderr,"FAIL: %s\n",why);std::exit(1);} }
DWORD WINAPI backend(DWORD idx,PadState* state) {
    if(idx) return ERROR_DEVICE_NOT_CONNECTED;
    if(!state) return ERROR_BAD_ARGUMENTS;
    *state=PadState{7,X_A,10,20,30,40,50,60};return ERROR_SUCCESS;
}
void consume(void* user,DWORD,void* raw) {
    if(*static_cast<bool*>(user)) {
        auto* p=static_cast<PadState*>(raw);
        *p=PadState{p->packet,0,0,0,0,0,0,0};
    }
}
// Small WinRT inventory fixture: exercise the production rescan path, not just
// a duplicate of its policy. All pointers refer to these local fake COM objects.
struct FakeCom { void** vt; };
FakeCom *fixture_raw, *fixture_view;
bool fixture_wheel=false, fixture_pad=true, fixture_list_fail=false, fixture_count_fail=false;
UINT32 fixture_count=1;
uint16_t fixture_vid=0x1234;
ULONG WINAPI fixture_ref(void*) { return 1; }
HRESULT WINAPI fixture_qi(void* self,REFIID,void** out) { *out=self; return S_OK; }
HRESULT WINAPI fixture_axes(void*,int32_t* out) { *out=6; return S_OK; }
HRESULT WINAPI fixture_buttons(void*,int32_t* out) { *out=12; return S_OK; }
HRESULT WINAPI fixture_switches(void*,int32_t* out) { *out=1; return S_OK; }
HRESULT WINAPI fixture_pid(void*,uint16_t* out) { *out=0x5678; return S_OK; }
HRESULT WINAPI fixture_vendor(void*,uint16_t* out) { *out=fixture_vid; return S_OK; }
HRESULT WINAPI fixture_list(void*,void** out) { *out=fixture_list_fail?nullptr:fixture_view; return fixture_list_fail?E_FAIL:S_OK; }
HRESULT WINAPI fixture_size(void*,UINT32* out) { *out=fixture_count; return fixture_count_fail?E_FAIL:S_OK; }
HRESULT WINAPI fixture_at(void*,UINT32,void** out) { *out=fixture_raw; return S_OK; }
HRESULT WINAPI fixture_as_wheel(void*,void*,void** out) { *out=fixture_wheel?fixture_raw:nullptr; return S_OK; }
HRESULT WINAPI fixture_as_pad(void*,void*,void** out) { *out=fixture_pad?fixture_raw:nullptr; return S_OK; }
void inventory_tests() {
    void* rawvt[14]{}; rawvt[0]=reinterpret_cast<void*>(&fixture_qi);rawvt[2]=reinterpret_cast<void*>(&fixture_ref);
    rawvt[6]=reinterpret_cast<void*>(&fixture_axes);rawvt[7]=reinterpret_cast<void*>(&fixture_buttons);
    rawvt[9]=reinterpret_cast<void*>(&fixture_pid);rawvt[10]=reinterpret_cast<void*>(&fixture_vendor);rawvt[11]=reinterpret_cast<void*>(&fixture_switches);
    void* viewvt[8]{};viewvt[2]=reinterpret_cast<void*>(&fixture_ref);viewvt[6]=reinterpret_cast<void*>(&fixture_at);viewvt[7]=reinterpret_cast<void*>(&fixture_size);
    void* listvt[11]{};listvt[10]=reinterpret_cast<void*>(&fixture_list);
    void* wheelvt[7]{};wheelvt[6]=reinterpret_cast<void*>(&fixture_as_wheel);
    void* padvt[7]{};padvt[6]=reinterpret_cast<void*>(&fixture_as_pad);
    FakeCom raw{rawvt},view{viewvt},list{listvt},wheel{wheelvt},pad{padvt};
    fixture_raw=&raw;fixture_view=&view;g_wheel_statics=&wheel;g_gamepad_statics=&pad;
    rescan(&list);check(!g_native_peripheral && !g_devs[0].skip,"confirmed pad permits translation");
    fixture_count=0;rescan(&list);check(g_devs.empty() && !g_native_peripheral,"empty successful inventory releases priority");
    fixture_count=1;fixture_wheel=true;fixture_vid=0x045e;
    rescan(&list);check(g_native_peripheral && g_devs[0].skip,"Xbox VID cannot bypass wheel priority");
    rescan(&list);check(g_native_peripheral,"cached wheel retains priority");
    g_kb_on=true;g_kb_joined=true;g_present=true;g_virt=Virt{true,9,X_B,0,200,0,0,0,0};
    check(!combine().present,"wheel priority suppresses joined keyboard and stale raw state");
    fixture_count=0;rescan(&list);check(!g_native_peripheral,"wheel disconnect releases priority on next scan");
    fixture_count=1;fixture_wheel=false;fixture_pad=false;fixture_vid=0x1234;
    rescan(&list);check(g_native_peripheral && g_devs[0].skip,"unknown pedal or shifter requests native priority");
    fixture_count=0;rescan(&list);
    fixture_list_fail=true;rescan(&list);check(g_native_peripheral,"failed inventory cannot enable translation");fixture_list_fail=false;
    fixture_count_fail=true;rescan(&list);check(g_native_peripheral,"failed count cannot enable translation");fixture_count_fail=false;
    rescan(&list);check(!g_native_peripheral,"successful rescan recovers from inventory failure");
    g_wheel_statics=g_gamepad_statics=nullptr;g_kb_on=false;g_kb_joined=false;g_present=false;g_virt={};
}
int main() {
    inventory_tests();
    g_real=backend;g_kb_on=false;g_kb_joined=false;g_present=true;g_native_peripheral=false;
    g_virt=Virt{true,3,X_B,0,200,0,0,0,0};
    PadState st{};
    check(read_state(0,&st,false)==ERROR_SUCCESS && st.buttons==X_A && st.rt==20,"native callers retain real XInput");
    check(capture_read(0,&st)==ERROR_SUCCESS && st.buttons==(X_A|X_B) && st.rt==200,"bridge polling sees translated input");
    bool visible=false,other=false;
    check(capture_register(&visible,consume)==1,"first capture owner registers");
    check(capture_register(&other,consume)==0,"second owner cannot replace capture");
    g_self=nullptr;g_mods_dir=L"z:\\none\\";g_game_dir=L"z:\\none\\";
    check(detour_get_state(0,&st)==ERROR_SUCCESS && st.buttons==X_A,"closed menu leaves native input unchanged");
    visible=true;
    check(detour_get_state(0,&st)==ERROR_SUCCESS && st.buttons==X_A && st.rt==20,"open menu leaves unrelated native callers untouched");
    g_self=GetModuleHandleW(nullptr); // this test's caller now represents a platform/mod caller
    check(detour_get_state(0,&st)==ERROR_SUCCESS && st.buttons==0 && st.rt==0,"open menu captures intended mod callers");
    check(capture_read(0,&st)==ERROR_SUCCESS && st.buttons==(X_A|X_B),"capture owner polling bypasses its own suppression");
    WgiReading w{};
    check(pad_reading(nullptr,&w)==S_OK && w.buttons==0 && w.rt==0,"virtual WGI gamepad is also captured");
    check(detour_get_state(1,&st)==ERROR_DEVICE_NOT_CONNECTED,"disconnected slot keeps original error");
    capture_unregister(&other);
    check(detour_get_state(0,&st)==ERROR_SUCCESS && st.buttons==0,"unrelated owner cannot unregister capture");
    g_native_peripheral=true;
    check(detour_get_state(0,&st)==ERROR_SUCCESS && st.buttons==X_A && st.rt==20,"wheel priority bypasses mod translation and capture");
    check(capture_read(0,&st)==ERROR_SUCCESS && st.buttons==X_A,"capture owner also gets native state with wheel priority");
    check(pad_reading(nullptr,&w)==S_OK && w.buttons==0 && w.rt==0,"wheel priority neutralizes virtual gamepad");
    g_native_peripheral=false;
    capture_unregister(&visible);
    check(detour_get_state(0,&st)==ERROR_SUCCESS && st.buttons==(X_A|X_B),"unregister restores mod translation");
    check(pad_reading(nullptr,&w)==S_OK && w.buttons==W_B,"unregister restores translated WGI input");
    g_present=false;g_virt={};
    check(pad_reading(nullptr,&w)==S_OK && w.buttons==0 && w.rt==0,"dropped raw peripheral leaves no stale virtual controls");
    check(input_devices::eligible(nullptr,nullptr,nullptr,0x046d,0xc29b)==false,"unknown wheel stays outside translation");
    // Hot-unload must wait for an in-flight capture before returning to the
    // caller that will unload the DLL containing that callback.
    struct Barrier {std::promise<void> entered;std::shared_future<void> leave;};
    std::promise<void> leave;
    Barrier barrier{{},leave.get_future().share()};
    check(capture_register(&barrier,[](void* p,DWORD,void*){
        auto& b=*static_cast<Barrier*>(p);b.entered.set_value();b.leave.wait();
    })==1,"hot-unload capture registers");
    auto active=std::async(std::launch::async,[&]{g_capture.apply(0,&st);});
    barrier.entered.get_future().wait();
    std::promise<void> removing;
    auto removed=std::async(std::launch::async,[&]{removing.set_value();capture_unregister(&barrier);});
    removing.get_future().wait();
    check(removed.wait_for(std::chrono::milliseconds(20))==std::future_status::timeout,"unregister waits for active callback");
    leave.set_value();active.get();removed.get();
    check(capture_register(&visible,consume)==1,"new capture can register after unload");
    capture_unregister(&visible);
    std::puts("PASS: native caller isolation, translated polling, capture bypass, virtual WGI capture and release");
}

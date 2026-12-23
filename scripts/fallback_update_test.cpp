// Test the actual copy and launch arguments with inert input. Only the OS
// process boundary is simulated in this test translation unit.
#include <windows.h>
#include <shellapi.h>
#include <cassert>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>
#include <type_traits>
#include "../runtime/proton_update.h"
#ifdef NDEBUG
#error The fallback regression requires assertions
#endif
static std::vector<std::wstring> invocation;
static std::filesystem::path working_dir;
static bool reject_start = false;
static unsigned launches = 0;
static BOOL WINAPI capture_start(LPCWSTR app, LPWSTR command, LPSECURITY_ATTRIBUTES pa,
    LPSECURITY_ATTRIBUTES ta, BOOL inherit, DWORD flags, LPVOID env, LPCWSTR cwd,
    LPSTARTUPINFOW startup, LPPROCESS_INFORMATION child) {
    assert(app && command && cwd && startup && child);
    assert(!pa && !ta && !inherit && !env && flags == CREATE_NO_WINDOW);
    assert(startup->cb == sizeof(STARTUPINFOW));
    working_dir = cwd;
    assert(std::filesystem::path(app) == working_dir / L"UpdateHelper.exe");
    std::ifstream copied(std::filesystem::path(app), std::ios::binary);
    std::string marker;
    assert(std::getline(copied, marker) && marker == "inert fixture data" && copied.eof());
    int count = 0;
    auto args = CommandLineToArgvW(command, &count);
    assert(args && count == 7);
    invocation.assign(args, args + count);
    LocalFree(args);
    assert(invocation[0] == app && invocation[1] == L"--update-download");
    ++launches;
    if (reject_start) return FALSE;
    // Manual-reset events supply real waitable handles for poll() and cleanup.
    child->hThread = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    child->hProcess = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    assert(child->hThread && child->hProcess);
    return TRUE;
}
static_assert(std::is_same_v<decltype(&capture_start), decltype(&CreateProcessW)>);
#define CreateProcessW capture_start
#include "../runtime/update_module.h"
#undef CreateProcessW
#include <iostream>
#include <iterator>
static unsigned closes=0;
static LRESULT CALLBACK window_proc(HWND window,UINT message,WPARAM w,LPARAM l){if(message==WM_CLOSE){++closes;return 0;}return DefWindowProcW(window,message,w,l);}
static HWND make_window(HWND owner=nullptr,bool visible=true){return CreateWindowExW(WS_EX_NOACTIVATE,L"SSCFallbackUpdateFixture",L"Updater test",WS_POPUP|(visible?WS_VISIBLE:0),-32000,-32000,64,64,owner,nullptr,GetModuleHandleW(nullptr),nullptr);}
static void pump(){MSG message{};while(PeekMessageW(&message,nullptr,0,0,PM_REMOVE)){TranslateMessage(&message);DispatchMessageW(&message);}}
static void status(const std::string& text){std::ofstream out(ssc_update::job/L"status.txt",std::ios::binary|std::ios::trunc);out<<text;out.close();assert(out);}
int main(int argc,char** argv){
 WNDCLASSW wc{};wc.lpfnWndProc=window_proc;wc.hInstance=GetModuleHandleW(nullptr);wc.lpszClassName=L"SSCFallbackUpdateFixture";assert(RegisterClassW(&wc));
 assert(argc==4);using namespace ssc_update;const std::string target=argv[2];assert(valid_version(target));
 version.clear();assert(!notification_due(true));version=target;assert(!notification_due(false)&&notification_due(true));ignored_version=target;assert(!notification_due(true));ignored_version.clear();notified=true;assert(!notification_due(true));notified=false;applying=true;assert(!notification_due(true));applying=false;
 auto own=make_window();assert(own&&fallback_window()==own);auto hidden=make_window(nullptr,false);auto owned=make_window(own);assert(fallback_window()==own);
 auto second=make_window();assert(second&&!fallback_window());DestroyWindow(second);assert(fallback_window()==own);
 assert(fallback_direct_update());linux_install=true;assert(!fallback_direct_update());linux_desktop=true;assert(fallback_direct_update());linux_install=linux_desktop=false;
 auto foreign=reinterpret_cast<HWND>(std::stoull(argv[3]));
 DWORD other=0;
 assert(IsWindow(foreign)&&IsWindowVisible(foreign)&&GetWindowThreadProcessId(foreign,&other));
 assert(other && other!=GetCurrentProcessId() && fallback_window()==own && !request_game_close(foreign));
 wchar_t exe[32768]{};
 assert(GetModuleFileNameW(nullptr,exe,32768));
 const auto base=std::filesystem::path(argv[1]);
 const auto marker=base/L"test input.txt";
 job=base/L"copy failure";
 assert(std::filesystem::create_directory(job));
 helper=marker;
 begin_fallback_update();
 assert(!process&&!applying&&!launches&&message==L"Could not prepare the update helper.");
 {std::ofstream out(marker,std::ios::binary);out<<"inert fixture data";assert(out);}
 reject_start=true;
 begin_fallback_update();
 assert(launches==1&&!process&&!applying&&message==L"Could not start the update helper.");
 reject_start=false;
 job=base/L"job with spaces";
 assert(std::filesystem::create_directory(job));
 helper=marker;
 begin_fallback_update();
 assert(launches==2&&process&&applying&&!closing);
 assert(working_dir==job&&invocation[5]==job.wstring());
 assert(invocation[2]==std::filesystem::path(exe).parent_path().wstring());
 assert(invocation[3]==std::to_wstring(GetCurrentProcessId()));
 assert(invocation[6]==std::wstring(target.begin(),target.end()));
 FILETIME created,exited,kernel,user;
 assert(GetProcessTimes(GetCurrentProcess(),&created,&exited,&kernel,&user));
 ULARGE_INTEGER ticks;
 ticks.LowPart=created.dwLowDateTime;
 ticks.HighPart=created.dwHighDateTime;
 assert(invocation[4]==std::to_wstring(ticks.QuadPart+504911232000000000ULL));
 begin_fallback_update();
 assert(launches==2);
 status("downloading Simulated transfer");
 poll(own,true);pump();assert(!closes&&!closing);
 status("readyish not an installer-ready status");poll(own,true);pump();assert(!closes&&!closing);
 status("ready Fixture installer ready");poll(own,false);pump();assert(!closes&&!closing);poll(nullptr,true);pump();assert(!closes&&!closing);
 second=make_window();assert(!fallback_window());poll(fallback_window(),true);pump();assert(!closes&&!closing);DestroyWindow(second);
 poll(foreign,true);pump();assert(!closes&&!closing);poll(fallback_window(),true);pump();assert(closing&&closes==1);poll(own,true);pump();assert(closes==1);
 assert(SetEvent(process));assert(WaitForSingleObject(process,5000)==WAIT_OBJECT_0);poll(own,true);assert(!process);
 closing=false;applying=true;version=target;result.clear();process=CreateEventW(nullptr,TRUE,FALSE,nullptr);status("error Installer checksum rejected");poll(own,true);pump();assert(!applying&&version.empty()&&!closing&&closes==1);CloseHandle(process);process=nullptr;
 applying=true;version=target;result.clear();process=CreateEventW(nullptr,TRUE,TRUE,nullptr);status("downloading Interrupted fixture helper");poll(own,true);pump();assert(!process&&!applying&&version.empty()&&!closing&&closes==1);assert(message.find(L"game was left open")!=std::wstring::npos);
 DestroyWindow(owned);DestroyWindow(hidden);DestroyWindow(own);
 std::cout<<"PASS fallback checks simulated helper launch, copy/start failures, exact root/PID/start time/version; unique current-process window only; downloading, malformed readiness, no restart permission, absent/ambiguous/foreign windows, errors and stopped helper leave game open; verified readiness closes once; Linux manual/native routes retained\n";
}

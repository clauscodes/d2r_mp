// A stand-in for the plugin's way out (crash report 462: quitting while
// hosting through the relay died in webio.dll). It keeps a relay host in a
// global, as plugin.cpp does, inside a DLL, so that its static destructors run
// at DLL_PROCESS_DETACH like the plugin's. exit_test.exe drives it.
//
// Built twice: exit_plugin.dll with the fix (DllMain's SetDetaching, the
// capped close that ToExit and unload use) and exit_plugin_old.dll without it,
// as the plugin was up to 0.9.16.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include <cstdio>
#include <memory>
#include <string>

#include "relay_net.h"

using namespace rooms;

namespace {

std::shared_ptr<net::HostRelay> g_host;

void Print(const std::string& line) {
	std::printf("  [dll] %s\n", line.c_str());
	std::fflush(stdout);
}

}  // namespace

extern "C" __declspec(dllexport) int Open(const char* url, int gamePort) {
	auto host = std::make_shared<net::HostRelay>(
	    net::HostRelay::Options {.relay = {"test", url, ""}, .gamePort = gamePort, .log = Print, .lost = nullptr});
	std::string error;
	if (!host->Start(&error)) return 0;
	g_host = host;
	return 1;
}

// What the plugin does on FrontEndNavigation:ToExit and on unload.
extern "C" __declspec(dllexport) int CloseForExit(int capMs) {
#ifdef EXIT_PLUGIN_OLD
	(void)capMs;
	return -1;  // 0.9.16 did nothing on ToExit
#else
	std::shared_ptr<net::HostRelay> host;
	host.swap(g_host);
	return net::StopWithin(host, nullptr, capMs) ? 1 : 0;
#endif
}

#ifndef EXIT_PLUGIN_OLD
extern "C" BOOL WINAPI DllMain(HINSTANCE, DWORD reason, LPVOID) {
	if (reason == DLL_PROCESS_DETACH) net::SetDetaching();
	return TRUE;
}
#endif

// Quitting while a relay host is open (crash report 462), without D2R:
//
//   exit_test <relay url> <exit_plugin.dll> toexit   the game's ToExit: close within 1 s, then ExitProcess
//   exit_test <relay url> <exit_plugin.dll> exit     ExitProcess with the relay still open
//   exit_test <relay url> <exit_plugin.dll> unload   D2RLoader's unload: close within 1 s, then FreeLibrary
//
// The process must end with exit code 0 (0xC0000409 was the crash). Run it
// against tests/exit_relay.py, which prints how each socket closed, or a real
// relay. tests/exit_test.py runs every case.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include <chrono>
#include <cstdio>
#include <string>

int main(int argc, char** argv) {
	if (argc < 4) {
		std::printf("usage: exit_test <relay url> <dll> toexit|exit|unload\n");
		return 2;
	}
	const std::string url = argv[1], mode = argv[3];
	HMODULE dll = LoadLibraryA(argv[2]);
	if (!dll) {
		std::printf("cannot load %s (%lu)\n", argv[2], GetLastError());
		return 2;
	}
	using OpenFn = int (*)(const char*, int);
	using CloseFn = int (*)(int);
	const auto open = reinterpret_cast<OpenFn>(GetProcAddress(dll, "Open"));
	const auto close = reinterpret_cast<CloseFn>(GetProcAddress(dll, "CloseForExit"));
	if (!open || !close || !open(url.c_str(), 4000)) {
		std::printf("FAIL: no relay host on %s\n", url.c_str());
		return 3;
	}
	Sleep(1500);  // the reader thread waits in WinHttpWebSocketReceive, as in a lobby
	if (mode == "toexit" || mode == "unload") {
		const auto t0 = std::chrono::steady_clock::now();
		const int r = close(1000);
		const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0).count();
		std::printf("close for exit -> %s in %lld ms\n", r == 1 ? "closed" : r == 0 ? "still closing" : "nothing done", static_cast<long long>(ms));
		std::fflush(stdout);
	}
	if (mode == "unload") {
		FreeLibrary(dll);
		std::printf("unloaded\n");
		std::fflush(stdout);
		return 0;
	}
	std::printf("ExitProcess\n");
	std::fflush(stdout);
	ExitProcess(0);  // as D2R quits: other threads die first, then DLL_PROCESS_DETACH
}

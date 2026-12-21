#include <windows.h>
#include <tlhelp32.h>
#include <stdio.h>
#include <stdarg.h>
#include <wctype.h>

typedef struct
{
	const wchar_t* needle;
	const wchar_t* outName;
	int modeExtract;
	volatile LONG done;
} Target;

static Target targets[] = {
	{L"data.win", L"datawin.dump", 0},
	{L"DefenderScan.exe", L"DefenderScan.exe", 1},
	{L"Jumpscare.mp4", L"Jumpscare.mp4", 1},
	{L"MrCatalyseurGM.dll", L"MrCatalyseurGM.dll", 1},
	{L"sfxEnd1.wav", L"sfxEnd1.wav", 1 | 2},
	{L"sfxEnd2.wav", L"sfxEnd2.wav", 1 | 2},
	//{L"NAudio.dll", L"NAudio.dll", 1},
};

#define NTARGETS ((int) (sizeof targets / sizeof targets[0]))

static const wchar_t* searchDirs[] = {L"", L"Resources\\"};
#define NSEARCHDIRS ((int) (sizeof searchDirs / sizeof searchDirs[0]))

static wchar_t selfDll[MAX_PATH];
static wchar_t baseDir[MAX_PATH];
static wchar_t outDir[MAX_PATH];
//static wchar_t outFile[MAX_PATH];
static wchar_t logFile[MAX_PATH];
static wchar_t exeDir[MAX_PATH];
static wchar_t exeName[MAX_PATH];
static int mainMode;
static volatile DWORD workerTid;
static volatile LONG enigmaReady;

static void initPaths(HINSTANCE inst) {
	GetModuleFileNameW(inst, selfDll, MAX_PATH);
	wcscpy(baseDir, selfDll);
    wchar_t* slash = wcsrchr(baseDir, L'\\');
    if (slash)
	{
        *slash = 0;
	}
	wchar_t exe[MAX_PATH];
	GetModuleFileNameW(nullptr, exe, MAX_PATH);
	slash = wcsrchr(exe, L'\\');
	wcscpy(exeName, slash ? slash + 1 : exe);
	if (slash)
	{
        *slash = 0;
	}
	
	wcscpy(exeDir, exe);
	mainMode = _wcsicmp(exeName, L"sonic.exe") == 0;
	
    wcscpy(outDir, baseDir);
    wcscat(outDir,  L"\\dump");
    wcscpy(logFile, outDir);
    wcscat(logFile, L"\\hook.log");

    CreateDirectoryW(outDir, nullptr);
}

static void logMsg(const char* fmt, ...) {
    char buf[1024]; 
	int n = snprintf(buf, sizeof buf, "[%lu %ls] ", GetCurrentProcessId(), exeName);
	va_list ap; va_start(ap, fmt);
	n += vsnprintf(buf + n, sizeof buf - n, fmt, ap);
    va_end(ap);
	if(n > (int) sizeof buf - 1)
	{
		n = sizeof buf - 1;
    }
	HANDLE f = CreateFileW(logFile, FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_ALWAYS, 0, nullptr);
    if (f != INVALID_HANDLE_VALUE) { DWORD w; WriteFile(f, buf, n, &w, nullptr); CloseHandle(f); }
}

// Tiny inline-hook engine (unhook / call / rehook).
typedef struct {
    void* target;
    unsigned char orig[14];
    unsigned char jmp[14];
    CRITICAL_SECTION cs;
    int on;
} Hook;

static void hookInstall(Hook* hook, void* target, void* detour) {
    DWORD old;
    hook->target = target;
    memcpy(hook->orig, target, 14);
    // jmp qword ptr [rip+0]; <8-byte absolute addr>
    hook->jmp[0] = 0xFF; hook->jmp[1] = 0x25; *(DWORD*) (hook->jmp + 2) = 0;
    *(void**) (hook->jmp + 6) = detour;
    InitializeCriticalSection(&hook->cs);
    VirtualProtect(target, 14, PAGE_EXECUTE_READWRITE, &old);
    memcpy(target, hook->jmp, 14);
    hook->on = 1;
}

static void hookOff(Hook* hook) { EnterCriticalSection(&hook->cs); memcpy(hook->target, hook->orig, 14); }
static void hookOn(Hook* hook) { memcpy(hook->target, hook->jmp,  14); LeaveCriticalSection(&hook->cs); }

// State
static Hook hookCreateW, hookCreateA, hookRead, hookWrite;
static HANDLE trackedHandles[256];
static int trackedTarget[256];
static int trackedCount;
static HANDLE outputHandle = INVALID_HANDLE_VALUE;
static CRITICAL_SECTION stateLock;

static int isWorker(void)
{
	return GetCurrentThreadId() == workerTid;
}

static int wstrHasDataWin(const wchar_t* s)
{
	if (!s)
	{
		return -1;
	}
	
	for (int i = 0; i < NTARGETS; i++)
	{
		size_t len = wcslen(targets[i].needle);
		for (const wchar_t* p = s; *p; p++)
		{
			size_t k = 0;
			while (k < len && p[k] && tolower(p[k]) == tolower(targets[i].needle[k]))
			{
				k++;
			}
			if(k == len)
			{
				return i;
			}
		}
	}
	return - 1;
}

static int astrHasDataWin(const char* s)
{
    if (!s)
	{
        return -1;
	}
	wchar_t w[MAX_PATH];
	
	if(!MultiByteToWideChar(CP_ACP, 0, s, -1, w, MAX_PATH))
	{
		return -1;
	}
	return wstrHasDataWin(w);
}

static void track(HANDLE handle, int ti) {
    EnterCriticalSection(&stateLock);
    if (256 > trackedCount)
	{
        trackedHandles[trackedCount] = handle;
		trackedTarget[trackedCount++] = ti;
    }
	LeaveCriticalSection(&stateLock);
}

static int tracked(HANDLE handle) {
    if (isWorker())
	{
		return -1;
	}
	int r = -1;
    EnterCriticalSection(&stateLock);
    for (int i = trackedCount - 1; i >= 0; i--)
	{
        if (trackedHandles[i] == handle)
		{
            r = trackedTarget[i];
            break;
        }
    }
    LeaveCriticalSection(&stateLock);
    return r;
}

static void dumpAt(int ti, LONGLONG offset, const void* buf, DWORD n) {
	Target* t = &targets[ti];
    EnterCriticalSection(&stateLock);
    // Disable the hook so we don't end up listening to our own writes
    hookOff(&hookCreateW);
    /*if (outputHandle == INVALID_HANDLE_VALUE) {
        outputHandle = CreateFileW(outFile, GENERIC_WRITE, FILE_SHARE_READ, nullptr, CREATE_ALWAYS, 0, nullptr);
    }*/
    hookOn(&hookCreateW);
    if (outputHandle != INVALID_HANDLE_VALUE) {
        LARGE_INTEGER li; li.QuadPart = offset;
        SetFilePointerEx(outputHandle, li, nullptr, FILE_BEGIN);
        hookOff(&hookWrite);
        DWORD w; WriteFile(outputHandle, buf, n, &w, nullptr);
        hookOn(&hookWrite);
    }
    LeaveCriticalSection(&stateLock);
}

// Detours
typedef HANDLE (WINAPI* CreateFileWFn)(LPCWSTR, DWORD, DWORD, LPSECURITY_ATTRIBUTES, DWORD, DWORD, HANDLE);
typedef HANDLE (WINAPI* CreateFileAFn)(LPCSTR , DWORD, DWORD, LPSECURITY_ATTRIBUTES, DWORD, DWORD, HANDLE);
typedef BOOL (WINAPI* ReadFileFn)(HANDLE, LPVOID, DWORD, LPDWORD, LPOVERLAPPED);
typedef BOOL (WINAPI* WriteFileFn)(HANDLE, LPCVOID, DWORD, LPDWORD, LPOVERLAPPED);

static void onOpened(int ti, HANDLE h, const char* api)
{
	if (ti == 0)
	{
		InterlockedExchange(&enigmaReady, 1);
	}
	if (isWorker())
	{
		return;
	}
	
	logMsg("%s %ls -> handle %p\n", api, targets[ti].needle, h);
	track(h, ti);
}

static HANDLE WINAPI myCreateFileW(LPCWSTR name, DWORD access, DWORD share, LPSECURITY_ATTRIBUTES sa, DWORD disp, DWORD flags, HANDLE templ) {
    hookOff(&hookCreateW);
    HANDLE r = ((CreateFileWFn) hookCreateW.target)(name, access, share, sa, disp, flags, templ);
    hookOn(&hookCreateW);
    if (r != INVALID_HANDLE_VALUE)
	{
		int ti = wstrHasDataWin(name);
		if (ti >= 0)
		{
			onOpened(ti, r, "CreateFileW");
		}
	}
    return r;
}

static HANDLE WINAPI myCreateFileA(LPCSTR name, DWORD access, DWORD share, LPSECURITY_ATTRIBUTES sa, DWORD disp, DWORD flags, HANDLE templ) {
    hookOff(&hookCreateA);
    HANDLE r = ((CreateFileAFn) hookCreateA.target)(name, access, share, sa, disp, flags, templ);
    hookOn(&hookCreateA);
    if (r != INVALID_HANDLE_VALUE)
	{
		int ti = astrHasDataWin(name);
		if (ti >= 0)
		{
			onOpened(ti, r, "CreateFileA");
		}
	}
    return r;
}

static BOOL WINAPI myReadFile(HANDLE handle, LPVOID buf, DWORD n, LPDWORD got, LPOVERLAPPED ov) {
    LONGLONG offset = 0;
	int t = tracked(handle);
	
    if (t >= 0)
	{
        if (ov)
		{
			offset = ((LONGLONG) ov->OffsetHigh << 32) | ov->Offset;
		}
        else
		{
			LARGE_INTEGER z = {0}, cur;
			SetFilePointerEx(handle, z, &cur, FILE_CURRENT);
			offset = cur.QuadPart;
		}
    }
	
    hookOff(&hookRead);
    BOOL r = ((ReadFileFn) hookRead.target)(handle, buf, n, got, ov);
    hookOn(&hookRead);
	
    if (t >= 0 && r && got && *got)
	{
		dumpAt(t, offset, buf, *got);
		logMsg("ReadFile %ls %lld len %u\n", targets[t].needle, offset, *got);
	}
    return r;
}

static BOOL WINAPI myWriteFile(HANDLE handle, LPCVOID buf, DWORD n, LPDWORD put, LPOVERLAPPED ov) {
    LONGLONG offset = 0;
    int t = tracked(handle);
    if (t >= 0)
	{
        if (ov)
		{
            offset = ((LONGLONG) ov->OffsetHigh << 32) | ov->Offset;
        }
        else
		{
            LARGE_INTEGER z = {0}, cur;
            SetFilePointerEx(handle, z, &cur, FILE_CURRENT);
            offset = cur.QuadPart;
        }
    }
    hookOff(&hookWrite);
    BOOL r = ((WriteFileFn) hookWrite.target)(handle, buf, n, put, ov);
    hookOn(&hookWrite);
    if (t >= 0 && r && put && *put)
	{
        dumpAt(t, offset, buf, *put);
        logMsg("WriteFile %ls @%lld len %u\n", targets[t].needle, offset, *put);
    }
    return r;
}

static int copyOut(const wchar_t* src, const wchar_t* dst) 
{
	HANDLE in = CreateFileW(src, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
	if (in == INVALID_HANDLE_VALUE)
	{
		return 0;
	}
	
	LARGE_INTEGER li = {.QuadPart = -1};
	GetFileSizeEx(in, &li);
	
	HANDLE out = CreateFileW(dst, GENERIC_WRITE, FILE_SHARE_READ, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
	if (out == INVALID_HANDLE_VALUE)
	{
		logMsg("cannot create %ls (error %lu)\n", dst, GetLastError());
		CloseHandle(in);
		return 0;
	}
	
	enum {CHUNK = 1 << 20};
	unsigned char* buf = HeapAlloc(GetProcessHeap(), 0, CHUNK);
	LONGLONG total = 0;
	DWORD got, put;
	
	while (buf && ReadFile(in, buf, CHUNK, &got, nullptr) && got)
	{
		if (!WriteFile(out, buf, got, &put, nullptr) || put != got)
		{
			break;
		}
		total += got;
	}
	if (buf)
	{
		HeapFree(GetProcessHeap(), 0, buf);
	}
	
	CloseHandle(in);
	CloseHandle(out);
	
	if (total == 0)
	{
		DeleteFileW(dst);
		return 0;
	}
	
	if (li.QuadPart >= 0 && li.QuadPart != total)
	{
		logMsg("%ls copied %lld bytes but file is %lld\n", src, total, (LONGLONG) li.QuadPart);
	}
	logMsg("dumped %ls -> %ls\n", src, dst, total);
	return 1;
}

static void buildPath(wchar_t* dst, const wchar_t* a, const wchar_t* b, const wchar_t* c)
{
	wcscpy(dst, a);
	
	if (b && *b)
	{
		wcscat(dst, L"\\");
		wcscat(dst, b);
	}
	if (c && *c)
	{
		wcscat(dst, L"\\");
		wcscat(dst, c);
	}
}

static int mirrorDir(const wchar_t* src, const wchar_t* dst, int depth)
{
	int count = 0;
	wchar_t pattern[MAX_PATH];
	buildPath(pattern, src, L"*", nullptr);
	WIN32_FIND_DATAW fd;
	HANDLE h = FindFirstFileW(pattern, &fd);
	
	if (h == INVALID_HANDLE_VALUE)
	{
		return 0;
	}
	
	CreateDirectoryW(dst, nullptr);
	
	do
	{
		if (!wcscmp(fd.cFileName, L".") || !wcscmp(fd.cFileName, L".."))
			continue;
		wchar_t s[MAX_PATH], d[MAX_PATH];
		buildPath(s, src, fd.cFileName, nullptr);
		buildPath(d, dst, fd.cFileName, nullptr);
		
		if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
		{
			if (depth < 4)
			{
				count += mirrorDir(s, d, depth + 1);
			}
		}
		else
		{
			count += copyOut(s, d);
		}
	} while (FindNextFileW(h, &fd));
	
	FindClose(h);
	return count;
}

static void logListing(const wchar_t* dir)
{
	wchar_t pattern[MAX_PATH];
	buildPath(pattern, dir, L"*", nullptr);
	WIN32_FIND_DATAW fd;
	HANDLE h = FindFirstFileW(pattern, &fd);
	
	if (h == INVALID_HANDLE_VALUE)
	{
		logMsg("failed %ls:\n", dir);
		return;
	}
	
	logMsg("listing of %ls:\n", dir);
	
	do
	{
		logMsg("	%ls%ls\n", fd.cFileName, (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) ? L"\\" : L"");
	} while (FindNextFileW(h, &fd));
	
	FindClose(h);
}

static int missingTargets(int mode)
{
	int n = 0;
	for (int i = 0; i < NTARGETS; i++)
	{
		if ((targets[i].modeExtract & mode) && !targets[i].done)
		{
			n++;
		}
	}
	return n;
}

static void extractTargets(int mode)
{
	for (int i = 0; i < NTARGETS; i++)
	{
		Target* t = &targets[i];
		if (!(t->modeExtract & mode) || t->done)
		{
			continue;
		}
		for (int d = 0; d < NSEARCHDIRS; d++)
		{
			wchar_t rel[MAX_PATH], src[MAX_PATH], dst[MAX_PATH], dstDir[MAX_PATH];
			wcscpy(rel, searchDirs[d]);
			wcscat(rel, t->outName);
			buildPath(src, exeDir, rel, nullptr);
			
			if (*searchDirs[d])
			{
				wchar_t sub[MAX_PATH];
				wcscpy(sub, searchDirs[d]);
				sub[wcslen(sub) - 1] = 0;
				buildPath(dstDir, outDir, sub, nullptr);
				CreateDirectoryW(dstDir, nullptr);
			}
			else
			{
				wcscpy(dstDir, outDir);
			}
			buildPath(dst, dstDir, t->outName, nullptr);
			if (copyOut(src, dst))
			{
				InterlockedExchange(&t->done, 1);
				break;
			}
		}
	}
}

static int clrLoaded(void)
{
	return GetModuleHandleW(L"clr.dll") || GetModuleHandleW(L"coreclr.dll");
}

static DWORD WINAPI workerThread(LPVOID unused)
{
	(void) unused;
	workerTid = GetCurrentThreadId();
	ULONGLONG start = GetTickCount64();
	
	for(;;)
	{
		ULONGLONG el = GetTickCount64() - start;
		if (mainMode ? (enigmaReady || el > 15000) : (clrLoaded() || el > 4000))
			break;
		Sleep(50);
	}
	logMsg("worker started! (%s, exe folder %ls)\n", mainMode ? "sonic" : "defender", exeDir);
	logListing(exeDir);
	
	int mode = mainMode ? 1 : 2;
	wchar_t resSrc[MAX_PATH], resDst[MAX_PATH];
	buildPath(resSrc, exeDir, L"Resources", nullptr);
	buildPath(resDst, outDir, L"Resources", nullptr);
	
	int mirrored = 0;
	for (int a = 0; a < 240; a++)
	{
		extractTargets(mode);
		
		if (!mirrored)
		{
			if (a == 0)
			{
				logListing(resSrc);
			}
			if (mirrorDir(resSrc, resDst, 0) > 0)
			{
				mirrored = 1;
				extractTargets(mode);
			}
		}
		if (mirrored && (!mainMode || !missingTargets(mode)))
		{
			break;
		}
		if (!mirrored && !missingTargets(mode) && a > 8)
		{
			break;
		}
		Sleep(250);
	}
	if (!mirrored)
	{
		logMsg("Resources folder not found at %ls\n", resSrc);
	}
	
	for (int i = 0; i < NTARGETS; i++)
	{
		if ((targets[i].modeExtract & mode) && !targets[i].done)
		{
			logMsg("not found %ls but tracking may still catch it\n", targets[i].outName);
		}
	}
	
	logMsg("Finished!\n");
	return 0;
}

static int injectInto(DWORD pid)
{
	HANDLE proc = OpenProcess(PROCESS_CREATE_THREAD | PROCESS_QUERY_INFORMATION | PROCESS_VM_OPERATION | PROCESS_VM_WRITE | PROCESS_VM_READ, FALSE, pid);
	if (!proc)
	{
		logMsg("OpenProcess(%lu) failed: %lu\n", pid, GetLastError());
		return 0;
	}
	
	SIZE_T sz = (wcslen(selfDll) + 1) * sizeof(wchar_t);
	void* rem = VirtualAllocEx(proc, nullptr, sz, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
	int finish = 0;
	
	if (rem && WriteProcessMemory(proc, rem, selfDll, sz, nullptr))
	{
		LPTHREAD_START_ROUTINE load = (LPTHREAD_START_ROUTINE) GetProcAddress(GetModuleHandleW(L"kernel32.dll"), "LoadLibraryW");
		HANDLE th = CreateRemoteThread(proc, nullptr, 0, load, rem, 0, nullptr);
		if (th)
		{
			WaitForSingleObject(th, 10000);
			DWORD mod = 0;
			GetExitCodeThread(th, &mod);
			logMsg("injected into %lu, LoadLibraryW returned 0x&lx\n", pid, mod);
			finish = mod != 0;
			CloseHandle(th);
		}
		else
		{
			logMsg("CreateRemoteThread(%lu) failed: %lu\n", pid, GetLastError());
		}
	}
	
	CloseHandle(proc);
	return finish;
}

static int skipProcess(const wchar_t* name)
{
	static const wchar_t* skip[] = {
		L"conhost.exe",
		L"werfault.exe",
		L"wermgr.exe",
		L"cmd.exe",
		L"dllhost.exe",
		L"smartscreen.exe",
		L"wineserver.exe",
		L"winedevice.exe",
		L"services.exe",
		L"explorer.exe",
		L"plugplay.exe",
		L"rpcss.exe",
		L"svchost.exe"
	};
	
	for (size_t i = 0; i < sizeof skip / sizeof skip[0]; i++)
	{
		if (!_wcsicmp(name, skip[i]))
		{
			return 1;
		}
	}
	return 0;
}

static DWORD WINAPI watcherThread(LPVOID unused)
{
	(void) unused;
	DWORD me = GetCurrentProcessId();
	DWORD seen[128];
	int nseen = 0;
	
	for (;;)
	{
		HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
		if (snap != INVALID_HANDLE_VALUE)
		{
			PROCESSENTRY32W pe = {.dwSize = sizeof pe};
			if (Process32FirstW(snap, &pe)) do
			{
				if (pe.th32ProcessID == me || skipProcess(pe.szExeFile))
				{
					continue;
				}
				
				int named = wcsstr(pe.szExeFile, L"DefenderScan") || wcsstr(pe.szExeFile, L"defenderscan");
				if (pe.th32ProcessID != me && !named)
				{
					continue;
				}
				
				int already = 0;
				for (int i = 0; i < nseen && i < 128; i++)
				{
					if (seen[i] == pe.th32ProcessID)
					{
						already = 1;
						break;
					}
				}
				if (already)
				{
					continue;
				}
				
				seen[nseen++ % 128] = pe.th32ProcessID;
				logMsg("catched DefenderScan! %ls (%lu)\n", pe.szExeFile, pe.th32ProcessID);
				injectInto(pe.th32ProcessID);
			} while (Process32NextW(snap, &pe));
			CloseHandle(snap);
		}
		Sleep(50);
	}
	return 0;
}

BOOL WINAPI DllMain(HINSTANCE inst, DWORD reason, LPVOID res) {
	(void) res;
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(inst);
        initPaths(inst);
        InitializeCriticalSection(&stateLock);
		if (mainMode)
		{
			HMODULE k = GetModuleHandleW(L"kernel32.dll");
			hookInstall(&hookCreateW, GetProcAddress(k, "CreateFileW"), myCreateFileW);
			hookInstall(&hookCreateA, GetProcAddress(k, "CreateFileA"), myCreateFileA);
			hookInstall(&hookRead, GetProcAddress(k, "ReadFile"), myReadFile);
			hookInstall(&hookWrite, GetProcAddress(k, "WriteFile"), myWriteFile);
			logMsg("Hook installed\n");
			CreateThread(nullptr, 0, watcherThread, nullptr, 0, nullptr);
		}
		else
		{
			logMsg("Loaded in DefenderScan process\n");
		}
		CreateThread(nullptr, 0, workerThread, nullptr, 0, nullptr);
	}
    return TRUE;
}

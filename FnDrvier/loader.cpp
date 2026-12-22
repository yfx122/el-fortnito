// Minimal SCM loader for nik.sys (\\.\WinKernelInterface).
// Usage (admin console):
//   load_driver.exe            install + start service "nikctl" from .\nik.sys
//   load_driver.exe unload     stop + delete service
// Must be started from an elevated prompt; unsigned drivers additionally need
// test signing enabled (`bcdedit /set testsigning on` + reboot) or kdmapper.

#include <windows.h>
#include <cstdio>
#include <string>

static const wchar_t* kSvcName = L"nikctl";
static const wchar_t* kDrvPath = L"nik.sys";

static std::wstring exe_dir() {
    wchar_t buf[MAX_PATH]{};
    DWORD n = GetModuleFileNameW(nullptr, buf, MAX_PATH);
    std::wstring p(buf, n);
    size_t s = p.find_last_of(L"\\/");
    return s == std::wstring::npos ? L"." : p.substr(0, s);
}

static bool stop_and_delete(SC_HANDLE scm) {
    SC_HANDLE svc = OpenServiceW(scm, kSvcName, SERVICE_STOP | DELETE | SERVICE_QUERY_STATUS);
    if (!svc) {
        wprintf(L"service not present: %lu\n", GetLastError());
        return true;
    }
    SERVICE_STATUS ss{};
    ControlService(svc, SERVICE_CONTROL_STOP, &ss);
    bool ok = DeleteService(svc) != 0;
    if (!ok) wprintf(L"DeleteService failed: %lu\n", GetLastError());
    CloseServiceHandle(svc);
    return ok;
}

int wmain(int argc, wchar_t** argv) {
    SC_HANDLE scm = OpenSCManagerW(nullptr, nullptr, SC_MANAGER_ALL_ACCESS);
    if (!scm) {
        wprintf(L"OpenSCManager failed (%lu): run this elevated.\n", GetLastError());
        return 1;
    }

    if (argc > 1 && _wcsicmp(argv[1], L"unload") == 0) {
        bool ok = stop_and_delete(scm);
        CloseServiceHandle(scm);
        wprintf(ok ? L"nikctl unloaded\n" : L"unload failed\n");
        return ok ? 0 : 1;
    }

    const std::wstring sys = exe_dir() + L"\\" + kDrvPath;
    if (GetFileAttributesW(sys.c_str()) == INVALID_FILE_ATTRIBUTES) {
        wprintf(L"missing %ls\n", sys.c_str());
        CloseServiceHandle(scm);
        return 1;
    }

    stop_and_delete(scm); // replace an older copy

    SC_HANDLE svc = CreateServiceW(scm, kSvcName, kSvcName, DELETE | SERVICE_START | SERVICE_STOP,
                                   SERVICE_KERNEL_DRIVER, SERVICE_DEMAND_START,
                                   SERVICE_ERROR_NORMAL, sys.c_str(), nullptr, nullptr,
                                   nullptr, nullptr, nullptr);
    if (!svc) {
        wprintf(L"CreateService failed: %lu\n", GetLastError());
        CloseServiceHandle(scm);
        return 1;
    }

    if (!StartServiceW(svc, 0, nullptr)) {
        DWORD e = GetLastError();
        if (e == ERROR_SERVICE_ALREADY_RUNNING) {
            wprintf(L"service already running\n");
        } else {
            wprintf(L"StartService failed: %lu\n", e);
            if (e == ERROR_INVALID_IMAGE_HASH) {
                wprintf(L"  -> unsigned driver blocked. Reboot into Startup Settings and press 7/F7\n");
                wprintf(L"     (Disable driver signature enforcement), then run this again.\n");
            }
            DeleteService(svc);
            CloseServiceHandle(svc);
            CloseServiceHandle(scm);
            return 1;
        }
    } else {
        wprintf(L"nikctl started from %ls\n", sys.c_str());
    }

    CloseServiceHandle(svc);
    CloseServiceHandle(scm);
    return 0;
}

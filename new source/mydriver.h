#pragma once
// Usermode bridge between the Fortnite external and nik.sys (mapped with kdmapper).
// Wire contract mirrors FnDrvier\nigctl: same IOCTL codes, same struct layouts,
// same device name. Change one side and you must change the other.

#include <windows.h>
#include <tlhelp32.h>
#include <cstdint>
#include <cstring>
#include <cstdio>
#include <cwchar>

namespace Driver
{
    inline HANDLE   handle      = INVALID_HANDLE_VALUE;
    inline DWORD    process_id  = 0;
    inline uintptr_t base_address = 0;
    inline uint64_t cr3_value   = 0;
    inline DWORD    last_error  = 0;
}

namespace drv
{
    // \\Device\\{...} on the kernel side, \\DosDevices\\{...} for the link,
    // \\\\.\\{...} from usermode.
    inline constexpr wchar_t kDevicePath[] =
        L"\\\\.\\{7E2A9C4B-1F3D-4A6E-9B0C-5D8E2F1A3C7B}";

    inline constexpr ULONG kIoctlGetImage   = 0x1888;
    inline constexpr ULONG kIoctlReadWrite = 0x1998;
    inline constexpr ULONG kIoctlGetCr3    = 0x1298;
    inline constexpr ULONG kIoctlBatchRead = 0x2998;
    inline constexpr ULONG kIoctlGetPeb    = 0x4298;
    inline constexpr ULONG kIoctlGetDtb    = 0x5298;

    inline constexpr INT32 kSecurity = 0x1E2E3F;

    // Largest payload the kernel accepts in one read/write request.
    inline constexpr SIZE_T kMaxTransfer = 0x4000000;

#pragma pack(push, 8)
    struct ImageRequest
    {
        INT32     Security;
        INT32     ProcessID;
        ULONGLONG Address; // out: image base, written back by the kernel
    };

    struct ReadWriteRequest
    {
        INT32     Security;
        INT32     ProcessID;
        ULONGLONG Address;
        ULONGLONG Buffer;
        ULONGLONG Size;
        BOOLEAN   Write;
        BOOLEAN   Eac;
    };

    struct DtbRequest
    {
        INT32     Security;
        INT32     ProcessID;
        ULONGLONG Address; // out: KPROCESS.DirectoryTableBase
    };

    struct PebRequest
    {
        INT32     Security;
        INT32     ProcessID;
        ULONGLONG Operation;
        ULONGLONG Address; // out: PEB address
    };
#pragma pack(pop)

    inline bool ioctl(ULONG code, void* buffer, DWORD size)
    {
        if (Driver::handle == INVALID_HANDLE_VALUE)
            return false;
        DWORD returned = 0;
        return DeviceIoControl(Driver::handle, code, buffer, size,
                               buffer, size, &returned, nullptr) != FALSE;
    }
}

inline bool IsValidAddr(uintptr_t addr)
{
    // Usermode canonical range, page zero excluded.
    return addr >= 0x10000 && addr < 0x800000000000ULL;
}

namespace DriverKernel
{
    inline void PrintDiagnostics()
    {
        std::printf("[-] driver device unreachable (error %lu)\n", Driver::last_error);
        std::printf("    map nik.sys with kdmapper first, then relaunch.\n");
    }
}

namespace mem
{
    inline bool get_driver()
    {
        if (Driver::handle != INVALID_HANDLE_VALUE)
            return true;

        Driver::handle = CreateFileW(drv::kDevicePath,
                                     GENERIC_READ | GENERIC_WRITE,
                                     FILE_SHARE_READ | FILE_SHARE_WRITE,
                                     nullptr, OPEN_EXISTING,
                                     FILE_ATTRIBUTE_NORMAL, nullptr);
        Driver::last_error = (Driver::handle == INVALID_HANDLE_VALUE) ? GetLastError() : ERROR_SUCCESS;
        return Driver::handle != INVALID_HANDLE_VALUE;
    }

    inline bool get_process(const wchar_t* process_name)
    {
        HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
        if (snap == INVALID_HANDLE_VALUE)
            return false;

        PROCESSENTRY32W entry{};
        entry.dwSize = sizeof(entry);
        bool found = false;
        if (Process32FirstW(snap, &entry))
        {
            do
            {
                if (lstrcmpiW(entry.szExeFile, process_name) == 0)
                {
                    Driver::process_id = entry.th32ProcessID;
                    found = true;
                    break;
                }
            } while (Process32NextW(snap, &entry));
        }
        CloseHandle(snap);
        return found;
    }

    inline uintptr_t find_base_address()
    {
        if (!Driver::process_id)
            return 0;

        drv::ImageRequest req{};
        req.Security  = drv::kSecurity;
        req.ProcessID = static_cast<INT32>(Driver::process_id);
        if (!drv::ioctl(drv::kIoctlGetImage, &req, sizeof(req)))
            return 0;

        const uintptr_t base = static_cast<uintptr_t>(req.Address);
        if (!IsValidAddr(base))
            return 0;

        Driver::base_address = base;
        return base;
    }

    inline bool CR3()
    {
        if (!Driver::process_id)
            return false;

        drv::DtbRequest req{};
        req.Security  = drv::kSecurity;
        req.ProcessID = static_cast<INT32>(Driver::process_id);
        if (!drv::ioctl(drv::kIoctlGetDtb, &req, sizeof(req)))
            return false;

        Driver::cr3_value = req.Address;
        return Driver::cr3_value != 0;
    }

    inline uintptr_t get_peb()
    {
        if (!Driver::process_id)
            return 0;

        drv::PebRequest req{};
        req.Security  = drv::kSecurity;
        req.ProcessID = static_cast<INT32>(Driver::process_id);
        if (!drv::ioctl(drv::kIoctlGetPeb, &req, sizeof(req)))
            return 0;
        return static_cast<uintptr_t>(req.Address);
    }

    inline bool ReadBlockRaw(uintptr_t address, void* out, SIZE_T size)
    {
        if (!Driver::process_id || !out || !size || !IsValidAddr(address))
            return false;

        SIZE_T done = 0;
        while (done < size)
        {
            const SIZE_T chunk = (size - done > drv::kMaxTransfer) ? drv::kMaxTransfer : (size - done);

            drv::ReadWriteRequest req{};
            req.Security  = drv::kSecurity;
            req.ProcessID = static_cast<INT32>(Driver::process_id);
            req.Address   = address + done;
            req.Buffer    = reinterpret_cast<ULONGLONG>(static_cast<uint8_t*>(out) + done);
            req.Size      = chunk;
            req.Write     = FALSE;

            if (!drv::ioctl(drv::kIoctlReadWrite, &req, sizeof(req)))
                return false;
            done += chunk;
        }
        return true;
    }

    inline bool WriteBlockRaw(uintptr_t address, const void* in, SIZE_T size)
    {
        if (!Driver::process_id || !in || !size || !IsValidAddr(address))
            return false;

        SIZE_T done = 0;
        while (done < size)
        {
            const SIZE_T chunk = (size - done > drv::kMaxTransfer) ? drv::kMaxTransfer : (size - done);

            drv::ReadWriteRequest req{};
            req.Security  = drv::kSecurity;
            req.ProcessID = static_cast<INT32>(Driver::process_id);
            req.Address   = address + done;
            req.Buffer    = reinterpret_cast<ULONGLONG>(static_cast<const uint8_t*>(in) + done);
            req.Size      = chunk;
            req.Write     = TRUE;

            if (!drv::ioctl(drv::kIoctlReadWrite, &req, sizeof(req)))
                return false;
            done += chunk;
        }
        return true;
    }

    template <typename T>
    inline bool ReadBlock(uintptr_t address, T* out, size_t count = 1)
    {
        if (!out || count == 0 || count > (SIZE_T(-1) / sizeof(T)))
            return false;
        return ReadBlockRaw(address, out, count * sizeof(T));
    }

    template <typename T>
    inline T Read1(uintptr_t address)
    {
        T value{};
        if (!ReadBlock<T>(address, &value, 1))
            value = T{};
        return value;
    }

    template <typename T>
    inline bool Write1(uintptr_t address, const T& value)
    {
        return WriteBlockRaw(address, &value, sizeof(T));
    }
}

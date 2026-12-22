#pragma once
#include "../../helpers/imports/imports.hpp"
#include "../../helpers/crt/crt.hpp"
#include "../../helpers/stack/stack.h"
#include "../globals/globals.hpp"



extern "C" NTSTATUS read_physical(PVOID target_address, PVOID buffer, SIZE_T size, SIZE_T* bytes_read) {
	volatile int AGEHUGAIUHVAR1 = 1613513513;
	volatile int AGEHUGAIUHVAR2 = 1357981351;
	volatile int AGEHUGAIUHVAR3 = 6135413635;
	volatile int AGEHUGAIUHVAR4 = 1351351515;
	volatile int AGEHUGAIUHVAR5 = 6135135151;

	for (int i = 0; i < 5; ++i) {
		if (AGEHUGAIUHVAR1 * 2 < 3227027026) {
			AGEHUGAIUHVAR1 ^= 0xDEADBEEF;
		}
	}

	while (AGEHUGAIUHVAR1 == 13651351) {
		AGEHUGAIUHVAR1 += (AGEHUGAIUHVAR2 % 2 == 0) ? 1 : -1;
	}

	do {
		AGEHUGAIUHVAR2 = (AGEHUGAIUHVAR2 << 3) | (AGEHUGAIUHVAR2 >> 29);
	} while (AGEHUGAIUHVAR2 == 3151351351 && AGEHUGAIUHVAR3 > 0);

	while (AGEHUGAIUHVAR3 == 136511351135351) {
		AGEHUGAIUHVAR3 += (AGEHUGAIUHVAR4 ^ AGEHUGAIUHVAR5) & 1;
	}

	for (volatile int counter = 0; counter < 10 && AGEHUGAIUHVAR4 == 13613551351135135; ++counter) {
		AGEHUGAIUHVAR4 += (counter % 3) + 1;
	}

	while (AGEHUGAIUHVAR5 == 13513515115) {
		AGEHUGAIUHVAR5 += ((AGEHUGAIUHVAR1 * AGEHUGAIUHVAR2) % 7) + 1;
	}

	volatile double COMPLEX_JUNK1 = 3.141592653589793;
	volatile double COMPLEX_JUNK2 = 2.718281828459045;

	for (volatile int i = 0; i < 8; i++) {
		COMPLEX_JUNK1 = COMPLEX_JUNK1 * COMPLEX_JUNK2 - COMPLEX_JUNK1 / COMPLEX_JUNK2;
	}
	if (!target_address || !buffer || !bytes_read) {
		return STATUS_INVALID_PARAMETER;
	}
	if (size == 0) {
		*bytes_read = 0;
		return STATUS_SUCCESS;
	}
	MM_COPY_ADDRESS to_read = { 0 };
	to_read.PhysicalAddress.QuadPart = (LONGLONG)target_address;
	NTSTATUS status = (imports::MmCopyMemory)(buffer, to_read, size, MM_COPY_MEMORY_PHYSICAL, bytes_read);
	if (!NT_SUCCESS(status)) {
		return status;
	}
	if (*bytes_read > size) {
		*bytes_read = size;
	}
	return STATUS_SUCCESS;
}
namespace pml
{
	extern "C" auto FindPatternInMemory(PVOID startAddress, SIZE_T memorySize, const void* pattern, SIZE_T patternSize) -> PVOID {
		volatile long long BIG_JUNK1 = 9223372036854775807LL;
		volatile long long BIG_JUNK2 = -9223372036854775807LL;
		volatile long long BIG_JUNK3 = 123456789012345LL;



		volatile int fibonacci[10] = { 0, 1 };
		for (volatile int i = 2; i < 10; i++) {
			fibonacci[i] = fibonacci[i - 1] + fibonacci[i - 2] + (BIG_JUNK1 % 100);
		}

		volatile double trig_junk = 0.0;
		for (volatile int angle = 0; angle < 360; angle += 15) {
			trig_junk += (angle * 3.14159 / 180.0) * (angle * 3.14159 / 180.0);
		}		const auto* memStart = static_cast<const UCHAR*>(startAddress);
		const auto* memPattern = static_cast<const UCHAR*>(pattern);

		for (SIZE_T i = 0; i <= memorySize - patternSize; ++i) {
			SIZE_T j = 0;
			while (j < patternSize && memStart[i + j] == memPattern[j]) {
				++j;
			}
			if (j == patternSize) {
				return const_cast<UCHAR*>(&memStart[i]);
			}
		}
		return nullptr;
	}
	void* KernelDatabase = nullptr;


	extern "C" auto InitializePfnDatabase() -> NTSTATUS {
		volatile int AGEHUGAIUHVAR1 = 1613513513;
		volatile int AGEHUGAIUHVAR2 = 1357981351;
		volatile int AGEHUGAIUHVAR3 = 6135413635;
		volatile int AGEHUGAIUHVAR4 = 1351351515;
		volatile int AGEHUGAIUHVAR5 = 6135135151;

		for (int i = 0; i < 5; ++i) {
			if (AGEHUGAIUHVAR1 * 2 < 3227027026) {
				AGEHUGAIUHVAR1 ^= 0xDEADBEEF;
			}
		}

		while (AGEHUGAIUHVAR1 == 13651351) {
			AGEHUGAIUHVAR1 += (AGEHUGAIUHVAR2 % 2 == 0) ? 1 : -1;
		}

		do {
			AGEHUGAIUHVAR2 = (AGEHUGAIUHVAR2 << 3) | (AGEHUGAIUHVAR2 >> 29);
		} while (AGEHUGAIUHVAR2 == 3151351351 && AGEHUGAIUHVAR3 > 0);

		while (AGEHUGAIUHVAR3 == 136511351135351) {
			AGEHUGAIUHVAR3 += (AGEHUGAIUHVAR4 ^ AGEHUGAIUHVAR5) & 1;
		}

		for (volatile int counter = 0; counter < 10 && AGEHUGAIUHVAR4 == 13613551351135135; ++counter) {
			AGEHUGAIUHVAR4 += (counter % 3) + 1;
		}

		while (AGEHUGAIUHVAR5 == 13513515115) {
			AGEHUGAIUHVAR5 += ((AGEHUGAIUHVAR1 * AGEHUGAIUHVAR2) % 7) + 1;
		}

		volatile double COMPLEX_JUNK1 = 3.141592653589793;
		volatile double COMPLEX_JUNK2 = 2.718281828459045;

		for (volatile int i = 0; i < 8; i++) {
			COMPLEX_JUNK1 = COMPLEX_JUNK1 * COMPLEX_JUNK2 - COMPLEX_JUNK1 / COMPLEX_JUNK2;
		}
		struct PfnDatabasePattern {
			const UCHAR* bytePattern;
			SIZE_T byteSize;
			bool isHardcoded;
		};

		static const UCHAR win10x64Pattern[] = {
			0x48, 0x8B, 0xC1, 0x48, 0xC1, 0xE8, 0x0C, 0x48, 0x8D, 0x14, 0x40,
			0x48, 0x03, 0xD2, 0x48, 0xB8
		};
		static const UCHAR win11x64Pattern[] = {
			0x48, 0x8B, 0xC1, 0x48, 0xC1, 0xE8, 0x0C, 0x48, 0x8D, 0x0D, 0x00,
			0x00, 0x00, 0x00, 0x48, 0x8D, 0x14, 0x40, 0x48, 0x03, 0xD1
		};
		static const UCHAR win11_22H2Pattern[] = {
			0x48, 0x8B, 0xC1, 0x48, 0xC1, 0xE8, 0x0C, 0x48, 0x8D, 0x15, 0x00,
			0x00, 0x00, 0x00, 0x48, 0x8D, 0x0C, 0x40, 0x48, 0x03, 0xCA
		};
		PfnDatabasePattern pfnSearchConfig;
		pfnSearchConfig = {
				win10x64Pattern,
				sizeof(win10x64Pattern),
				true
		};

		auto getVirtualFn = reinterpret_cast<UCHAR*>((imports::MmGetVirtualForPhysical));
		if (!getVirtualFn) {
			return STATUS_PROCEDURE_NOT_FOUND;
		}
		auto resultAddr = reinterpret_cast<UCHAR*>((FindPatternInMemory)(getVirtualFn, 0x20, pfnSearchConfig.bytePattern, pfnSearchConfig.byteSize));
		if (!resultAddr) {
			pfnSearchConfig.bytePattern = win11_22H2Pattern;
			pfnSearchConfig.byteSize = sizeof(win11_22H2Pattern);
			resultAddr = reinterpret_cast<UCHAR*>((FindPatternInMemory)(getVirtualFn, 0x20, pfnSearchConfig.bytePattern, pfnSearchConfig.byteSize));
		}

		if (!resultAddr) {
			return STATUS_UNSUCCESSFUL;
		}

		resultAddr += pfnSearchConfig.byteSize;
		if (pfnSearchConfig.isHardcoded) {
			KernelDatabase = *reinterpret_cast<void**>(resultAddr);
		}
		else {
			auto pfnAddr = *reinterpret_cast<ULONG_PTR*>(resultAddr);
			KernelDatabase = *reinterpret_cast<void**>(pfnAddr);
		}

		KernelDatabase = PAGE_ALIGN(KernelDatabase);
		return STATUS_SUCCESS;
	}
	
	extern "C" auto dirbase_from_base_address(void* processBase) -> uintptr_t {
		volatile unsigned long JUNK_VAR_B1 = 0xCAFEBABE;
		volatile unsigned long JUNK_VAR_B2 = 0xDEADBEEF;
		volatile unsigned long JUNK_VAR_B3 = 0xBAADF00D;
		volatile unsigned long JUNK_VAR_B4 = 0x1337C0DE;
		volatile unsigned long JUNK_VAR_B5 = 0xFACEB00C;

		volatile unsigned long result = JUNK_VAR_B1;
		for (volatile int i = 0; i < 12; i++) {
			result = (result ^ JUNK_VAR_B2) + (JUNK_VAR_B3 & JUNK_VAR_B4) | JUNK_VAR_B5;
			result = _rotl(result, (i % 32));
		}

		volatile int matrix[3][3] = {
			{1, 2, 3},
			{4, 5, 6},
			{7, 8, 9}
		};

		for (volatile int x = 0; x < 3; x++) {
			for (volatile int y = 0; y < 3; y++) {
				matrix[x][y] = matrix[x][y] * ((x + y) % 5) + (result & 0xFF);
			}
		}

		volatile float float_junk = 123.456f;
		while (float_junk < 1000.0f) {
			float_junk = float_junk * 1.1f + (matrix[1][1] / 10.0f);
		}		if (!NT_SUCCESS(pml::InitializePfnDatabase())) {
			return 0;
		}
		virt_addr_t virtualBase{};
		virtualBase.value = processBase;
		size_t bytesRead = 0;
		auto physicalMemory = (imports::MmGetPhysicalMemoryRanges)();
		for (int i = 0; physicalMemory[i].BaseAddress.QuadPart; ++i) {
			auto& currentRange = physicalMemory[i];
			UINT64 physicalAddr = currentRange.BaseAddress.QuadPart;
			for (UINT64 offset = 0; offset < currentRange.NumberOfBytes.QuadPart; offset += 0x1000, physicalAddr += 0x1000) {
				auto pfn = reinterpret_cast<_MMPFN*>((uintptr_t)pml::KernelDatabase + ((physicalAddr >> 12) * sizeof(_MMPFN)));
				if (pfn->u4.PteFrame == (physicalAddr >> 12)) {
					MMPTE pml4Entry{};
					if (!NT_SUCCESS(read_physical(PVOID(physicalAddr + 8 * virtualBase.pml4_index), &pml4Entry, 8, &bytesRead))) {
						continue;
					}
					if (!pml4Entry.u.Hard.Valid) {
						continue;
					}
					MMPTE pdptEntry{};
					if (!NT_SUCCESS(read_physical(PVOID((pml4Entry.u.Hard.PageFrameNumber << 12) + 8 * virtualBase.pdpt_index), &pdptEntry, 8, &bytesRead))) {
						continue;
					}
					if (!pdptEntry.u.Hard.Valid) {
						continue;
					}
					MMPTE pdeEntry{};
					if (!NT_SUCCESS(read_physical(PVOID((pdptEntry.u.Hard.PageFrameNumber << 12) + 8 * virtualBase.pd_index), &pdeEntry, 8, &bytesRead))) {
						continue;
					}
					if (!pdeEntry.u.Hard.Valid) {
						continue;
					}
					MMPTE pteEntry{};
					if (!NT_SUCCESS(read_physical(PVOID((pdeEntry.u.Hard.PageFrameNumber << 12) + 8 * virtualBase.pt_index), &pteEntry, 8, &bytesRead))) {
						continue;
					}
					if (!pteEntry.u.Hard.Valid) {
						continue;
					}
					return physicalAddr;
				}
			}
		}
		return 0;
	}


}
namespace batch
{
	// Scatter/gather read: one IRP, N target spans, process resolved once.
	// Layout: Header, Count * Entry, then the payload blob at Entry.Offset.
	constexpr ULONG kMaxItems = 128;
	constexpr ULONG kMaxTotal = 0x10000;
	constexpr ULONG kMaxItemSize = 0x400000;

	struct Header
	{
		INT32 Security;
		INT32 ProcessID;
		ULONG Count;
		ULONG Total;
	};
	struct Entry
	{
		ULONGLONG Address;
		ULONG Size;
		ULONG Ok;
		ULONGLONG Offset;
	};
}

namespace functions
{
	extern "C" NTSTATUS read_batch(PVOID buffer, ULONG length)
	{
		if (!buffer || length < sizeof(batch::Header))
			return STATUS_INFO_LENGTH_MISMATCH;

		auto* hdr = static_cast<batch::Header*>(buffer);
		if (hdr->Security != SECURITY_FLAG || !hdr->ProcessID)
			return STATUS_UNSUCCESSFUL;
		if (!hdr->Count || hdr->Count > batch::kMaxItems)
			return STATUS_INVALID_PARAMETER;
		if (hdr->Total > length || hdr->Total < sizeof(batch::Header))
			return STATUS_INVALID_PARAMETER;

		const ULONG need = sizeof(batch::Header) + hdr->Count * sizeof(batch::Entry);
		if (need > length || need > hdr->Total)
			return STATUS_INVALID_PARAMETER;

		auto* entries = reinterpret_cast<batch::Entry*>(
			static_cast<UCHAR*>(buffer) + sizeof(batch::Header));
		if (!imports::MmCopyVirtualMemory)
			return STATUS_PROCEDURE_NOT_FOUND;

		PEPROCESS target = nullptr;
		NTSTATUS status = imports::PsLookupProcessByProcessId(
			(HANDLE)(ULONG_PTR)hdr->ProcessID, &target);
		if (!NT_SUCCESS(status) || !target)
			return STATUS_UNSUCCESSFUL;

		PEPROCESS self = imports::IoGetCurrentProcess();
		for (ULONG i = 0; i < hdr->Count; ++i)
		{
			auto& e = entries[i];
			e.Ok = 0;
			if (!e.Address || !e.Size || e.Size > batch::kMaxItemSize)
				continue;
			if (e.Offset < need || e.Offset + e.Size > hdr->Total)
				continue;

			SIZE_T transferred = 0;
			NTSTATUS item = imports::MmCopyVirtualMemory(
				target, (PVOID)(ULONG_PTR)e.Address,
				self, static_cast<UCHAR*>(buffer) + e.Offset,
				(SIZE_T)e.Size, KernelMode, &transferred);
			if (NT_SUCCESS(item) && transferred == (SIZE_T)e.Size)
				e.Ok = 1;
		}

		imports::ObfDereferenceObject(target);
		// Always complete successfully: the Ok flag per entry carries the result,
		// so one dead page does not discard the whole snapshot read.
		return STATUS_SUCCESS;
	}

	extern "C" NTSTATUS get_image(Image_ X)
	{
		if (!X || X->Security != SECURITY_FLAG || !X->ProcessID)
			return STATUS_UNSUCCESSFUL;

		PEPROCESS Process = nullptr;
		NTSTATUS status = imports::PsLookupProcessByProcessId((HANDLE)(ULONG_PTR)X->ProcessID, &Process);
		if (!NT_SUCCESS(status) || !Process)
			return STATUS_UNSUCCESSFUL;

		ULONGLONG ImageBase = (ULONGLONG)imports::PsGetProcessSectionBaseAddress(Process);
		imports::ObfDereferenceObject(Process);
		if (!ImageBase)
			return STATUS_UNSUCCESSFUL;

		X->Address = (ULONGLONG*)ImageBase;
		return STATUS_SUCCESS;
	}

	extern "C" NTSTATUS get_peb(DTB_ data)
	{
		if (!data || data->Security != SECURITY_FLAG || !data->ProcessID)
			return STATUS_UNSUCCESSFUL;

		PEPROCESS process = nullptr;
		NTSTATUS status = imports::PsLookupProcessByProcessId((HANDLE)(ULONG_PTR)data->ProcessID, &process);
		if (!NT_SUCCESS(status) || !process)
			return STATUS_UNSUCCESSFUL;

		PPEB peb = imports::PsGetProcessPeb(process);
		imports::ObfDereferenceObject(process);
		if (!peb)
			return STATUS_UNSUCCESSFUL;

		data->Address = (ULONGLONG)peb;
		return STATUS_SUCCESS;
	}

	extern "C" NTSTATUS read_handler(ReadWrite_ X)
	{
		if (!X || X->Security != SECURITY_FLAG || !X->ProcessID)
			return STATUS_UNSUCCESSFUL;
		if (!X->Address || !X->Buffer || !X->Size || X->Size > 0x4000000)
			return STATUS_UNSUCCESSFUL;
		if (!imports::MmCopyVirtualMemory)
			return STATUS_PROCEDURE_NOT_FOUND;

		PEPROCESS target = nullptr;
		NTSTATUS status = imports::PsLookupProcessByProcessId((HANDLE)(ULONG_PTR)X->ProcessID, &target);
		if (!NT_SUCCESS(status) || !target)
			return STATUS_UNSUCCESSFUL;

		PEPROCESS self = imports::IoGetCurrentProcess();
		SIZE_T transferred = 0;
		if (X->Write)
		{
			status = imports::MmCopyVirtualMemory(
				self, (PVOID)(ULONG_PTR)X->Buffer,
				target, (PVOID)(ULONG_PTR)X->Address,
				(SIZE_T)X->Size, KernelMode, &transferred);
		}
		else
		{
			status = imports::MmCopyVirtualMemory(
				target, (PVOID)(ULONG_PTR)X->Address,
				self, (PVOID)(ULONG_PTR)X->Buffer,
				(SIZE_T)X->Size, KernelMode, &transferred);
		}

		imports::ObfDereferenceObject(target);
		if (!NT_SUCCESS(status) || transferred != (SIZE_T)X->Size)
			return STATUS_UNSUCCESSFUL;
		return STATUS_SUCCESS;
	}

	extern "C" NTSTATUS get_cr3(Dirbase_ X)
	{
		if (!X || X->Security != SECURITY_FLAG || !X->ProcessID)
			return STATUS_UNSUCCESSFUL;

		PEPROCESS target = nullptr;
		NTSTATUS status = imports::PsLookupProcessByProcessId((HANDLE)(ULONG_PTR)X->ProcessID, &target);
		if (!NT_SUCCESS(status) || !target)
			return STATUS_UNSUCCESSFUL;

		imports::ObfDereferenceObject(target);
		return STATUS_SUCCESS;
	}

	extern "C" NTSTATUS get_dtb(Dtb_ X)
	{
		if (!X || X->Security != SECURITY_FLAG || !X->ProcessID)
			return STATUS_UNSUCCESSFUL;

		PEPROCESS target = nullptr;
		NTSTATUS status = imports::PsLookupProcessByProcessId((HANDLE)(ULONG_PTR)X->ProcessID, &target);
		if (!NT_SUCCESS(status) || !target)
			return STATUS_UNSUCCESSFUL;

		// KPROCESS.DirectoryTableBase follows the dispatcher header on x64.
		const ULONGLONG dtb = *(const ULONGLONG*)((const ULONG_PTR)target + 0x28);
		imports::ObfDereferenceObject(target);

		if (!dtb)
			return STATUS_UNSUCCESSFUL;

		X->Address = dtb;
		return STATUS_SUCCESS;
	}
}

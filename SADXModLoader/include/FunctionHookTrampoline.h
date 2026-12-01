#pragma once
/**
 * Support for FunctionHook::Original() without rewriting the hooked function.
 *
 * Original() used to copy the original five bytes back over the hooked
 * function, call it, and write the hook jump back. That is cheap on an x86 CPU,
 * but every write to code makes a binary translator (Rosetta 2 on macOS, FEX
 * and Box64 on ARM Linux, Windows on ARM) discard and retranslate the
 * function. A hook called for every model every frame then costs most of the
 * frame: SADX with Dreamcast Conversion runs at about 18 FPS instead of 60
 * under Rosetta.
 *
 * Instead, Hook() builds two small pieces of code once:
 *   - a trampoline: the hooked function's first instructions (from the saved
 *     original bytes), relocated, followed by a jump back into the function;
 *   - a dispatch stub, which the hook jump now targets. It goes to the hook,
 *     except while an Original() call is in progress, when it goes to the
 *     trampoline.
 * The in-progress check is a process-wide counter, so calls into the hooked
 * function made while Original() runs still reach the original code, exactly
 * as when the original bytes were temporarily written back.
 *
 * If the function's prologue cannot be relocated safely (a short branch in it,
 * or an instruction this decoder does not know), no trampoline is built and
 * Original() keeps the previous byte-swapping behaviour for that hook.
 */
#include <cstdint>
#include <cstring>
#include "MemAccess.h"

namespace FunctionHookDetail
{
	// Length of the x86-32 instruction at code, or 0 if it is not understood.
	// relKind is set to 1 for a rel8 branch and 4 for a rel32 branch or call,
	// with relOffset the offset of the displacement within the instruction.
	inline size_t InstructionLength(const uint8_t* code, int& relKind, size_t& relOffset)
	{
		const uint8_t* p = code;
		bool opsize16 = false, addr16 = false;
		relKind = 0;
		relOffset = 0;

		for (;;)
		{
			uint8_t prefix = *p;
			if (prefix == 0x66) opsize16 = true;
			else if (prefix == 0x67) addr16 = true;
			else if (prefix != 0xF0 && prefix != 0xF2 && prefix != 0xF3 && prefix != 0x2E && prefix != 0x36 &&
				prefix != 0x3E && prefix != 0x26 && prefix != 0x64 && prefix != 0x65)
				break;
			if (++p - code > 4) return 0;
		}

		auto modrm = [addr16](const uint8_t* m) -> size_t
		{
			uint8_t mod = m[0] >> 6, rm = m[0] & 7;
			if (addr16)
			{
				if (mod == 0 && rm == 6) return 3;
				return mod == 1 ? 2 : mod == 2 ? 3 : 1;
			}
			size_t len = 1;
			if (mod != 3 && rm == 4)
			{
				len++;
				if (mod == 0 && (m[1] & 7) == 5) len += 4;
			}
			if (mod == 0 && rm == 5) len += 4;
			else if (mod == 1) len += 1;
			else if (mod == 2) len += 4;
			return len;
		};

		const uint8_t op = *p++;
		const size_t immZ = opsize16 ? 2 : 4;
		const size_t head = p - code;

		if (op == 0x0F)
		{
			const uint8_t op2 = *p++;
			const size_t head2 = p - code;
			if (op2 >= 0x80 && op2 <= 0x8F) { relKind = 4; relOffset = head2; return head2 + 4; }
			if ((op2 >= 0x40 && op2 <= 0x4F) || (op2 >= 0x90 && op2 <= 0x9F) || op2 == 0xAF ||
				op2 == 0xB6 || op2 == 0xB7 || op2 == 0xBE || op2 == 0xBF || op2 == 0xA3 || op2 == 0xAB ||
				op2 == 0xB3 || op2 == 0xBB || op2 == 0xBC || op2 == 0xBD || op2 == 0xA5 || op2 == 0xAD ||
				op2 == 0xB0 || op2 == 0xB1 || op2 == 0xC0 || op2 == 0xC1 ||
				(op2 >= 0x10 && op2 <= 0x17) || (op2 >= 0x28 && op2 <= 0x2F) ||
				(op2 >= 0x51 && op2 <= 0x7F && op2 != 0x77) || op2 == 0x1F || op2 == 0x18 ||
				(op2 >= 0xD1 && op2 <= 0xFE))
				return head2 + modrm(p);
			if (op2 == 0xA4 || op2 == 0xAC || op2 == 0xBA || (op2 >= 0x70 && op2 <= 0x73) ||
				op2 == 0xC2 || op2 == 0xC4 || op2 == 0xC5 || op2 == 0xC6)
				return head2 + modrm(p) + 1;
			if (op2 == 0xA2 || op2 == 0x31 || (op2 >= 0xC8 && op2 <= 0xCF) || op2 == 0x77 ||
				op2 == 0xA0 || op2 == 0xA1 || op2 == 0xA8 || op2 == 0xA9)
				return head2;
			return 0;
		}

		if (op < 0x40)
		{
			switch (op & 7)
			{
			case 0: case 1: case 2: case 3: return head + modrm(p);
			case 4: return head + 1;
			case 5: return head + immZ;
			default:
				return (op == 0x06 || op == 0x07 || op == 0x0E || op == 0x16 || op == 0x17 || op == 0x1E ||
					op == 0x1F || op == 0x27 || op == 0x2F || op == 0x37 || op == 0x3F) ? head : 0;
			}
		}
		if (op <= 0x61) return head;                                  // inc/dec/push/pop/pusha/popa
		if (op == 0x68) return head + immZ;
		if (op == 0x6A) return head + 1;
		if (op == 0x69) return head + modrm(p) + immZ;
		if (op == 0x6B) return head + modrm(p) + 1;
		if (op >= 0x70 && op <= 0x7F) { relKind = 1; relOffset = head; return head + 1; }
		if (op == 0x80 || op == 0x82 || op == 0x83) return head + modrm(p) + 1;
		if (op == 0x81) return head + modrm(p) + immZ;
		if (op >= 0x84 && op <= 0x8F) return head + modrm(p);
		if ((op >= 0x90 && op <= 0x99) || (op >= 0x9B && op <= 0x9F)) return head;
		if (op >= 0xA0 && op <= 0xA3) return head + (addr16 ? 2 : 4);
		if ((op >= 0xA4 && op <= 0xA7) || (op >= 0xAA && op <= 0xAF)) return head;
		if (op == 0xA8) return head + 1;
		if (op == 0xA9) return head + immZ;
		if (op >= 0xB0 && op <= 0xB7) return head + 1;
		if (op >= 0xB8 && op <= 0xBF) return head + immZ;
		if (op == 0xC0 || op == 0xC1 || op == 0xC6) return head + modrm(p) + 1;
		if (op == 0xC7) return head + modrm(p) + immZ;
		if (op == 0xC2) return head + 2;
		if (op == 0xC3 || op == 0xC9 || op == 0xCC) return head;
		if (op == 0xC8) return head + 3;
		if ((op >= 0xD0 && op <= 0xD3) || (op >= 0xD8 && op <= 0xDF)) return head + modrm(p);
		if (op == 0xE8 || op == 0xE9) { relKind = 4; relOffset = head; return head + 4; }
		if (op == 0xEB || (op >= 0xE0 && op <= 0xE3)) { relKind = 1; relOffset = head; return head + 1; }
		if (op == 0xF6 || op == 0xF7)
		{
			const size_t len = head + modrm(p);
			if (((p[0] >> 3) & 7) < 2) return len + (op == 0xF6 ? 1 : immZ);
			return len;
		}
		if (op == 0xF5 || (op >= 0xF8 && op <= 0xFD)) return head;
		if (op == 0xFE || op == 0xFF) return head + modrm(p);
		return 0;
	}

	// A counter in memory that never holds code. It is written on every
	// Original() call, so it must not share a page with code: under a binary
	// translator that write would discard the page's translations, which is
	// the cost this file exists to avoid. One read/write region per module,
	// one cache line per counter. Returns nullptr when the region is exhausted.
	inline volatile LONG* AllocateDepthCounter()
	{
		static constexpr size_t RegionSize = 0x10000;
		static constexpr size_t Stride = 64;
		static void* volatile region = nullptr;
		static volatile LONG next = 0;

		if (!region)
		{
			void* fresh = VirtualAlloc(nullptr, RegionSize, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
			if (!fresh)
				return nullptr;
			if (InterlockedCompareExchangePointer(&region, fresh, nullptr) != nullptr)
				VirtualFree(fresh, 0, MEM_RELEASE);
		}
		const LONG index = InterlockedIncrement(&next) - 1;
		if (static_cast<size_t>(index) >= RegionSize / Stride)
			return nullptr;
		return reinterpret_cast<volatile LONG*>(static_cast<uint8_t*>(region) + index * Stride);
	}

	// The trampoline and dispatch stub of one hook. Lives for the rest of the
	// process, like the hook jump that points at it.
	class OriginalCaller
	{
	public:
		// Writes the hook jump to target. Returns true if a trampoline was
		// built (Original() can call trampoline()), false if the hook jump
		// points straight at the hook and Original() must swap bytes as before.
		bool Install(void* target, const uint8_t (&origbytes)[5], void* hook)
		{
			depth = AllocateDepthCounter();
			code = depth ? BuildCode(static_cast<uint8_t*>(target), origbytes, hook, depth) : nullptr;
			WriteJump(target, code ? code + StubOffset : hook);
			return code != nullptr;
		}

		void* trampoline() const
		{
			return code ? code + TrampolineOffset : nullptr;
		}

		// Marks an Original() call in progress for its lifetime.
		class Scope
		{
		public:
			explicit Scope(const OriginalCaller& caller) : depth(caller.depth)
			{
				InterlockedIncrement(depth);
			}
			~Scope()
			{
				InterlockedDecrement(depth);
			}
			Scope(const Scope&) = delete;
			Scope& operator=(const Scope&) = delete;
		private:
			volatile LONG* depth;
		};

	private:
		static constexpr size_t StubOffset = 0;
		static constexpr size_t TrampolineOffset = 32;
		static constexpr size_t CodeSize = 64;

		uint8_t* code = nullptr;
		volatile LONG* depth = nullptr;     // in-progress Original() calls, in a data-only page

		static void WriteRel32(uint8_t* at, const void* target, const uint8_t* next)
		{
			const intptr_t rel = reinterpret_cast<intptr_t>(target) - reinterpret_cast<intptr_t>(next);
			memcpy(at, &rel, 4);
		}

		static uint8_t* BuildCode(uint8_t* target, const uint8_t (&origbytes)[5], void* hook, volatile LONG* depth)
		{
			// The instructions covering the first five bytes: the saved original
			// bytes, then whatever follows them in the function, unchanged.
			uint8_t original[32];
			memcpy(original, origbytes, 5);
			memcpy(original + 5, target + 5, sizeof(original) - 5);

			uint8_t* block = static_cast<uint8_t*>(VirtualAlloc(nullptr, CodeSize, MEM_RESERVE | MEM_COMMIT,
				PAGE_EXECUTE_READWRITE));
			if (!block)
				return nullptr;

			uint8_t* tramp = block + TrampolineOffset;
			size_t pos = 0;
			while (pos < 5)
			{
				int relKind;
				size_t relOffset;
				const size_t len = InstructionLength(original + pos, relKind, relOffset);
				if (!len || pos + len > 24 || relKind == 1 || original[pos] == 0xC3 || original[pos] == 0xC2)
				{
					VirtualFree(block, 0, MEM_RELEASE);
					return nullptr;
				}
				memcpy(tramp + pos, original + pos, len);
				if (relKind == 4)
				{
					intptr_t rel;
					memcpy(&rel, original + pos + relOffset, 4);
					const uint8_t* destination = target + pos + len + rel;
					WriteRel32(tramp + pos + relOffset, destination, tramp + pos + len);
				}
				pos += len;
			}
			tramp[pos] = 0xE9;                              // jmp back into the function
			WriteRel32(tramp + pos + 1, target + pos, tramp + pos + 5);

			// Dispatch stub:
			//     cmp dword ptr [depth], 0
			//     jne trampoline
			//     jmp hook
			uint8_t* stub = block + StubOffset;
			stub[0] = 0x83; stub[1] = 0x3D;
			memcpy(stub + 2, &depth, 4);
			stub[6] = 0x00;
			stub[7] = 0x0F; stub[8] = 0x85;
			WriteRel32(stub + 9, tramp, stub + 13);
			stub[13] = 0xE9;
			WriteRel32(stub + 14, hook, stub + 18);

			FlushInstructionCache(GetCurrentProcess(), block, CodeSize);
			return block;
		}
	};
}

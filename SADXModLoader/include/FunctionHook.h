#pragma once
#include "MemAccess.h"
#include "FunctionHookTrampoline.h"

// Class defining a function that can be hooked and unhooked dynamically.
template<typename TRet, typename... TArgs>
class FunctionHook
{
public:
	typedef TRet(*FuncType)(TArgs...);

	FunctionHook(FuncType address) : origaddr(address) {	}

	FunctionHook(intptr_t address) : origaddr(reinterpret_cast<FuncType>(address)) {	}

	// Initialize the object and immediately apply a hook.
	FunctionHook(FuncType address, FuncType hook) : FunctionHook(address)
	{
		Hook(hook);
	}

	// Initialize the object and immediately apply a hook.
	FunctionHook(intptr_t address, FuncType hook) : FunctionHook(address)
	{
		Hook(hook);
	}

	FunctionHook() = delete;
	FunctionHook(FunctionHook&) = delete;
	FunctionHook(FunctionHook&&) = delete;

	// Apply a hook to the unhooked function.
	void Hook(FuncType hook)
	{
		if (hookaddr)
			throw new std::exception("Cannot apply hook to already hooked function!");
		memcpy(origbytes, origaddr, 5);
		hookaddr = hook;
		caller.Install(reinterpret_cast<void*>(origaddr), origbytes, reinterpret_cast<void*>(hook));
	}

	// Call the original function, bypassing the hook.
	TRet Original(TArgs... args)
	{
		if (hookaddr)
		{
			// Call a relocated copy of the original code; see FunctionHookTrampoline.h.
			if (void* trampoline = caller.trampoline())
			{
				FunctionHookDetail::OriginalCaller::Scope scope(caller);
				return reinterpret_cast<FuncType>(trampoline)(args...);
			}
			uint8_t hookbytes[5];
			memcpy(hookbytes, origaddr, 5);
			memcpy(origaddr, origbytes, 5);
			TRet retval = origaddr(args...);
			memcpy(origaddr, hookbytes, 5);
			return retval;
		}
		else
			return origaddr(args...);
	}

	// Get the address of the function this object is attached to.
	FuncType GetFunctionAddress()
	{
		return origaddr;
	}

	// Get the address of the currently applied hook.
	FuncType GetCurrentHook()
	{
		return hookaddr;
	}

private:
	uint8_t origbytes[5];
	const FuncType origaddr;
	FuncType hookaddr = nullptr;
	FunctionHookDetail::OriginalCaller caller;
};

// Class defining a function that can be hooked and unhooked dynamically.
template<typename... TArgs>
class FunctionHook<void, TArgs...>
{
public:
	typedef void(*FuncType)(TArgs...);

	FunctionHook(FuncType address) : origaddr(address) {	}

	FunctionHook(intptr_t address) : origaddr(reinterpret_cast<FuncType>(address)) {	}

	// Initialize the object and immediately apply a hook.
	FunctionHook(FuncType address, FuncType hook) : FunctionHook(address)
	{
		Hook(hook);
	}

	// Initialize the object and immediately apply a hook.
	FunctionHook(intptr_t address, FuncType hook) : FunctionHook(address)
	{
		Hook(hook);
	}

	FunctionHook() = delete;
	FunctionHook(FunctionHook&) = delete;
	FunctionHook(FunctionHook&&) = delete;

	// Apply a hook to the unhooked function.
	void Hook(FuncType hook)
	{
		if (hookaddr)
			throw new std::exception("Cannot apply hook to already hooked function!");
		memcpy(origbytes, origaddr, 5);
		hookaddr = hook;
		caller.Install(reinterpret_cast<void*>(origaddr), origbytes, reinterpret_cast<void*>(hook));
	}

	// Call the original function, bypassing the hook.
	void Original(TArgs... args)
	{
		if (hookaddr)
		{
			// Call a relocated copy of the original code; see FunctionHookTrampoline.h.
			if (void* trampoline = caller.trampoline())
			{
				FunctionHookDetail::OriginalCaller::Scope scope(caller);
				reinterpret_cast<FuncType>(trampoline)(args...);
				return;
			}
			uint8_t hookbytes[5];
			memcpy(hookbytes, origaddr, 5);
			memcpy(origaddr, origbytes, 5);
			origaddr(args...);
			memcpy(origaddr, hookbytes, 5);
		}
		else
			origaddr(args...);
	}

	// Get the address of the function this object is attached to.
	constexpr FuncType GetFunctionAddress()
	{
		return origaddr;
	}

	// Get the address of the currently applied hook.
	FuncType GetCurrentHook()
	{
		return hookaddr;
	}

private:
	uint8_t origbytes[5];
	const FuncType origaddr;
	FuncType hookaddr = nullptr;
	FunctionHookDetail::OriginalCaller caller;
};

// Class defining a function that can be hooked and unhooked dynamically.
template<typename TRet, typename... TArgs>
class StdcallFunctionHook
{
public:
	typedef TRet(__stdcall* FuncType)(TArgs...);

	StdcallFunctionHook(FuncType address) : origaddr(address) {	}

	StdcallFunctionHook(intptr_t address) : origaddr(reinterpret_cast<FuncType>(address)) {	}

	// Initialize the object and immediately apply a hook.
	StdcallFunctionHook(FuncType address, FuncType hook) : StdcallFunctionHook(address)
	{
		Hook(hook);
	}

	// Initialize the object and immediately apply a hook.
	StdcallFunctionHook(intptr_t address, FuncType hook) : StdcallFunctionHook(address)
	{
		Hook(hook);
	}

	StdcallFunctionHook() = delete;
	StdcallFunctionHook(StdcallFunctionHook&) = delete;
	StdcallFunctionHook(StdcallFunctionHook&&) = delete;

	// Apply a hook to the unhooked function.
	void Hook(FuncType hook)
	{
		if (hookaddr)
			throw new std::exception("Cannot apply hook to already hooked function!");
		memcpy(origbytes, origaddr, 5);
		hookaddr = hook;
		caller.Install(reinterpret_cast<void*>(origaddr), origbytes, reinterpret_cast<void*>(hook));
	}

	// Call the original function, bypassing the hook.
	TRet Original(TArgs... args)
	{
		if (hookaddr)
		{
			// Call a relocated copy of the original code; see FunctionHookTrampoline.h.
			if (void* trampoline = caller.trampoline())
			{
				FunctionHookDetail::OriginalCaller::Scope scope(caller);
				return reinterpret_cast<FuncType>(trampoline)(args...);
			}
			uint8_t hookbytes[5];
			memcpy(hookbytes, origaddr, 5);
			memcpy(origaddr, origbytes, 5);
			TRet retval = origaddr(args...);
			memcpy(origaddr, hookbytes, 5);
			return retval;
		}
		else
			return origaddr(args...);
	}

	// Get the address of the function this object is attached to.
	constexpr FuncType GetFunctionAddress()
	{
		return origaddr;
	}

	// Get the address of the currently applied hook.
	FuncType GetCurrentHook()
	{
		return hookaddr;
	}

private:
	uint8_t origbytes[5];
	const FuncType origaddr;
	FuncType hookaddr = nullptr;
	FunctionHookDetail::OriginalCaller caller;
};

// Class defining a function that can be hooked and unhooked dynamically.
template<typename... TArgs>
class StdcallFunctionHook<void, TArgs...>
{
public:
	typedef void(__stdcall* FuncType)(TArgs...);

	StdcallFunctionHook(FuncType address) : origaddr(address) {	}

	StdcallFunctionHook(intptr_t address) : origaddr(reinterpret_cast<FuncType>(address)) {	}

	// Initialize the object and immediately apply a hook.
	StdcallFunctionHook(FuncType address, FuncType hook) : StdcallFunctionHook(address)
	{
		Hook(hook);
	}

	// Initialize the object and immediately apply a hook.
	StdcallFunctionHook(intptr_t address, FuncType hook) : StdcallFunctionHook(address)
	{
		Hook(hook);
	}

	StdcallFunctionHook() = delete;
	StdcallFunctionHook(StdcallFunctionHook&) = delete;
	StdcallFunctionHook(StdcallFunctionHook&&) = delete;

	// Apply a hook to the unhooked function.
	void Hook(FuncType hook)
	{
		if (hookaddr)
			throw new std::exception("Cannot apply hook to already hooked function!");
		memcpy(origbytes, origaddr, 5);
		hookaddr = hook;
		caller.Install(reinterpret_cast<void*>(origaddr), origbytes, reinterpret_cast<void*>(hook));
	}

	// Call the original function, bypassing the hook.
	void Original(TArgs... args)
	{
		if (hookaddr)
		{
			// Call a relocated copy of the original code; see FunctionHookTrampoline.h.
			if (void* trampoline = caller.trampoline())
			{
				FunctionHookDetail::OriginalCaller::Scope scope(caller);
				reinterpret_cast<FuncType>(trampoline)(args...);
				return;
			}
			uint8_t hookbytes[5];
			memcpy(hookbytes, origaddr, 5);
			memcpy(origaddr, origbytes, 5);
			origaddr(args...);
			memcpy(origaddr, hookbytes, 5);
		}
		else
			origaddr(args...);
	}

	// Get the address of the function this object is attached to.
	constexpr FuncType GetFunctionAddress()
	{
		return origaddr;
	}

	// Get the address of the currently applied hook.
	FuncType GetCurrentHook()
	{
		return hookaddr;
	}

private:
	uint8_t origbytes[5];
	const FuncType origaddr;
	FuncType hookaddr = nullptr;
	FunctionHookDetail::OriginalCaller caller;
};

// Class defining a function that can be hooked and unhooked dynamically.
template<typename TRet, typename... TArgs>
class FastcallFunctionHook
{
public:
	typedef TRet(__fastcall* FuncType)(TArgs...);

	FastcallFunctionHook(FuncType address) : origaddr(address) {	}

	FastcallFunctionHook(intptr_t address) : origaddr(reinterpret_cast<FuncType>(address)) {	}

	// Initialize the object and immediately apply a hook.
	FastcallFunctionHook(FuncType address, FuncType hook) : FastcallFunctionHook(address)
	{
		Hook(hook);
	}

	// Initialize the object and immediately apply a hook.
	FastcallFunctionHook(intptr_t address, FuncType hook) : FastcallFunctionHook(address)
	{
		Hook(hook);
	}

	FastcallFunctionHook() = delete;
	FastcallFunctionHook(FastcallFunctionHook&) = delete;
	FastcallFunctionHook(FastcallFunctionHook&&) = delete;

	// Apply a hook to the unhooked function.
	void Hook(FuncType hook)
	{
		if (hookaddr)
			throw new std::exception("Cannot apply hook to already hooked function!");
		memcpy(origbytes, origaddr, 5);
		hookaddr = hook;
		caller.Install(reinterpret_cast<void*>(origaddr), origbytes, reinterpret_cast<void*>(hook));
	}

	// Call the original function, bypassing the hook.
	TRet Original(TArgs... args)
	{
		if (hookaddr)
		{
			// Call a relocated copy of the original code; see FunctionHookTrampoline.h.
			if (void* trampoline = caller.trampoline())
			{
				FunctionHookDetail::OriginalCaller::Scope scope(caller);
				return reinterpret_cast<FuncType>(trampoline)(args...);
			}
			uint8_t hookbytes[5];
			memcpy(hookbytes, origaddr, 5);
			memcpy(origaddr, origbytes, 5);
			TRet retval = origaddr(args...);
			memcpy(origaddr, hookbytes, 5);
			return retval;
		}
		else
			return origaddr(args...);
	}

	// Get the address of the function this object is attached to.
	constexpr FuncType GetFunctionAddress()
	{
		return origaddr;
	}

	// Get the address of the currently applied hook.
	FuncType GetCurrentHook()
	{
		return hookaddr;
	}

private:
	uint8_t origbytes[5];
	const FuncType origaddr;
	FuncType hookaddr = nullptr;
	FunctionHookDetail::OriginalCaller caller;
};

// Class defining a function that can be hooked and unhooked dynamically.
template<typename... TArgs>
class FastcallFunctionHook<void, TArgs...>
{
public:
	typedef void(__fastcall* FuncType)(TArgs...);

	FastcallFunctionHook(FuncType address) : origaddr(address) {	}

	FastcallFunctionHook(intptr_t address) : origaddr(reinterpret_cast<FuncType>(address)) {	}

	// Initialize the object and immediately apply a hook.
	FastcallFunctionHook(FuncType address, FuncType hook) : FastcallFunctionHook(address)
	{
		Hook(hook);
	}

	// Initialize the object and immediately apply a hook.
	FastcallFunctionHook(intptr_t address, FuncType hook) : FastcallFunctionHook(address)
	{
		Hook(hook);
	}

	FastcallFunctionHook() = delete;
	FastcallFunctionHook(FastcallFunctionHook&) = delete;
	FastcallFunctionHook(FastcallFunctionHook&&) = delete;

	// Apply a hook to the unhooked function.
	void Hook(FuncType hook)
	{
		if (hookaddr)
			throw new std::exception("Cannot apply hook to already hooked function!");
		memcpy(origbytes, origaddr, 5);
		hookaddr = hook;
		caller.Install(reinterpret_cast<void*>(origaddr), origbytes, reinterpret_cast<void*>(hook));
	}

	// Call the original function, bypassing the hook.
	void Original(TArgs... args)
	{
		if (hookaddr)
		{
			// Call a relocated copy of the original code; see FunctionHookTrampoline.h.
			if (void* trampoline = caller.trampoline())
			{
				FunctionHookDetail::OriginalCaller::Scope scope(caller);
				reinterpret_cast<FuncType>(trampoline)(args...);
				return;
			}
			uint8_t hookbytes[5];
			memcpy(hookbytes, origaddr, 5);
			memcpy(origaddr, origbytes, 5);
			origaddr(args...);
			memcpy(origaddr, hookbytes, 5);
		}
		else
			origaddr(args...);
	}

	// Get the address of the function this object is attached to.
	constexpr FuncType GetFunctionAddress()
	{
		return origaddr;
	}

	// Get the address of the currently applied hook.
	FuncType GetCurrentHook()
	{
		return hookaddr;
	}

private:
	uint8_t origbytes[5];
	const FuncType origaddr;
	FuncType hookaddr = nullptr;
	FunctionHookDetail::OriginalCaller caller;
};

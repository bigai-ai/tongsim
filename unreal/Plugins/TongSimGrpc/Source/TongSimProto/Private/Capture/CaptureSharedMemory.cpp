#include "CaptureSharedMemory.h"

#if PLATFORM_LINUX
#include <cerrno>
#include <fcntl.h>
#include <sys/file.h>
#include <sys/mman.h>
#include <unistd.h>
#endif

namespace
{
constexpr uint64 HeaderBytes = 64;
constexpr uint64 SlotHeaderBytes = 64;
constexpr uint64 MetadataCapacity = 4096;
constexpr uint32 SlotCount = 3;

void WriteLE(uint8* Destination, uint64 Value, uint32 Bytes)
{
	for (uint32 Index = 0; Index < Bytes; ++Index)
	{
		Destination[Index] = static_cast<uint8>(Value >> (Index * 8));
	}
}
}

FCaptureSharedMemory::~FCaptureSharedMemory()
{
	Close();
}

bool FCaptureSharedMemory::Open(const FString& SessionId, int32 Width, int32 Height, bool bDepth, bool bInstance, FString& Error)
{
#if PLATFORM_LINUX
	SlotBytes = SlotHeaderBytes + MetadataCapacity + static_cast<uint64>(Width) * Height * 4 * (1 + bDepth + bInstance);
	MappedSize = HeaderBytes + SlotCount * SlotBytes;
	if (MappedSize > 512ull * 1024 * 1024)
	{
		Error = TEXT("Shared capture exceeds the 512 MiB per-stream limit; reduce resolution or modalities");
		return false;
	}
	Path = TEXT("/dev/shm/tongsim_capture_") + SessionId;
	FileDescriptor = open(TCHAR_TO_UTF8(*Path), O_CREAT | O_EXCL | O_RDWR | O_CLOEXEC, 0600);
	if (FileDescriptor < 0)
	{
		Error = TEXT("Cannot create capture mapping in /dev/shm");
		Path.Empty(); // Never unlink a file we did not create.
		return false;
	}
	// Reserve backing pages before mmap to report ENOSPC instead of SIGBUS.
	const int AllocationError = posix_fallocate(FileDescriptor, 0, static_cast<off_t>(MappedSize));
	if (AllocationError != 0)
	{
		Error = FString::Printf(TEXT("Cannot reserve %llu bytes in /dev/shm (errno=%d)"),
			static_cast<unsigned long long>(MappedSize), AllocationError);
		Close();
		return false;
	}
	void* Address = mmap(nullptr, MappedSize, PROT_READ | PROT_WRITE, MAP_SHARED, FileDescriptor, 0);
	if (Address == MAP_FAILED)
	{
		Error = TEXT("Cannot mmap capture buffer");
		Close();
		return false;
	}
	Mapping = static_cast<uint8*>(Address);
	FMemory::Memzero(Mapping, HeaderBytes);
	FMemory::Memcpy(Mapping, "TSCSHM01", 8);
	WriteLE(Mapping + 8, Version, 4);
	WriteLE(Mapping + 12, SlotCount, 4);
	WriteLE(Mapping + 16, SlotBytes, 8);
	return true;
#else
	Error = TEXT("Shared-memory capture currently requires Linux; use the grpc image transport on this platform");
	return false;
#endif
}

bool FCaptureSharedMemory::Publish(uint64 FrameId, const std::string& Metadata,
	const uint8* Color, uint32 ColorBytes, const uint8* Depth, uint32 DepthBytes, const uint8* Instance, uint32 InstanceBytes)
{
#if PLATFORM_LINUX
	const uint64 PayloadBytes = Metadata.size() + static_cast<uint64>(ColorBytes) + DepthBytes + InstanceBytes;
	if (!Mapping || Metadata.size() > MetadataCapacity || PayloadBytes + SlotHeaderBytes > SlotBytes
		|| flock(FileDescriptor, LOCK_EX | LOCK_NB) != 0)
	{
		return false; // Drop rather than blocking UE on a slow consumer.
	}
	const uint64 NextSequence = Sequence + 1;
	const uint32 SlotIndex = static_cast<uint32>((NextSequence - 1) % SlotCount);
	uint8* Slot = Mapping + HeaderBytes + SlotIndex * SlotBytes;
	WriteLE(Slot, FrameId, 8);
	WriteLE(Slot + 8, Metadata.size(), 4);
	WriteLE(Slot + 12, ColorBytes, 4);
	WriteLE(Slot + 16, DepthBytes, 4);
	WriteLE(Slot + 20, InstanceBytes, 4);
	uint8* Payload = Slot + SlotHeaderBytes;
	FMemory::Memcpy(Payload, Metadata.data(), Metadata.size());
	Payload += Metadata.size();
	FMemory::Memcpy(Payload, Color, ColorBytes);
	Payload += ColorBytes;
	if (DepthBytes) { FMemory::Memcpy(Payload, Depth, DepthBytes); }
	Payload += DepthBytes;
	if (InstanceBytes) { FMemory::Memcpy(Payload, Instance, InstanceBytes); }
	WriteLE(Mapping + 32, SlotIndex, 4);
	WriteLE(Mapping + 24, NextSequence, 8); // Publish only after every plane is complete.
	Sequence = NextSequence;
	flock(FileDescriptor, LOCK_UN);
	return true;
#else
	return false;
#endif
}

void FCaptureSharedMemory::Close()
{
#if PLATFORM_LINUX
	if (Mapping)
	{
		if (flock(FileDescriptor, LOCK_EX | LOCK_NB) == 0)
		{
			WriteLE(Mapping + 36, 1, 4);
			flock(FileDescriptor, LOCK_UN);
		}
		munmap(Mapping, MappedSize);
		Mapping = nullptr;
	}
	if (FileDescriptor >= 0) { close(FileDescriptor); FileDescriptor = -1; }
	if (!Path.IsEmpty()) { unlink(TCHAR_TO_UTF8(*Path)); Path.Empty(); }
#endif
}

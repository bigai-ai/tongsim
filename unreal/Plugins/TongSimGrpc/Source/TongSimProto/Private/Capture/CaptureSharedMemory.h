#pragma once

#include "CoreMinimal.h"
#include <string>

// Linux tmpfs-backed ring. All UE calls happen on the game thread. flock is
// shared with Python; publishing never waits for a reader or the filesystem.
class FCaptureSharedMemory
{
public:
	~FCaptureSharedMemory();
	bool Open(const FString& SessionId, int32 Width, int32 Height, bool bDepth, bool bInstance, FString& Error);
	bool Publish(uint64 FrameId, const std::string& Metadata, const uint8* Color, uint32 ColorBytes,
		const uint8* Depth, uint32 DepthBytes, const uint8* Instance, uint32 InstanceBytes);
	void Close();
	const FString& GetPath() const { return Path; }
	uint64 GetSize() const { return MappedSize; }
	static constexpr uint32 Version = 1;

private:
	FString Path;
	int FileDescriptor = -1;
	uint8* Mapping = nullptr;
	uint64 MappedSize = 0;
	uint64 SlotBytes = 0;
	uint64 Sequence = 0;
};

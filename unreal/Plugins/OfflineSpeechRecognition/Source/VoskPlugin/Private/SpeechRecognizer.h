// Copyright Ilgar Lunin. All Rights Reserved.
#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "vosk_api.h"
#include "VoskComponent.h"
#include "HAL/Runnable.h"
#include "HAL/RunnableThread.h"
#include "Containers/Queue.h"
#include <atomic>

#include "SpeechRecognizer.generated.h"

class USpeechRecognizer;


DECLARE_DELEGATE_OneParam(FOnRecognitionReady, const FString&);

struct VoicePacket {
	TArray<uint8> voice_data = {};
	uint32 size = 0;
};

class RecognizeThread : public FRunnable {
	friend class USpeechRecognizer;

public:

	FOnRecognitionReady onReady;

	RecognizeThread(USpeechRecognizer* RecognizerComponent)
		: RecognizerComponent_(RecognizerComponent)
	{
		Thread = FRunnableThread::Create(this, TEXT("RecognizerThread"));
	}

	void resetPacketsQueue() {
		packetsSection.Lock();
		packets.Empty();
		packetsSection.Unlock();
	}

	void pushPacket(const VoicePacket& packet) {
		packets.Enqueue(packet);
	}

	void requestFinalResult() {
		want_final_result_ = true;
	}

	void resetFinalResultRequest() {
		want_final_result_ = false;
	}

	bool wantFinalResult() { return want_final_result_; }

	virtual bool Init() { return true; }

	virtual uint32 Run();

	virtual void Stop() {
		bShutdown = true;
	}

	virtual void Exit() { }

	bool bShutdown = false;

	FRunnableThread* Thread = nullptr;

	~RecognizeThread() {
		if (Thread) {
			Thread->Kill();
			delete Thread;
			Thread = nullptr;
		}
	}

private:
	USpeechRecognizer* RecognizerComponent_ = nullptr;
	TQueue<VoicePacket> packets = {};
	std::atomic_bool want_final_result_ = false;
	FCriticalSection packetsSection;

};


UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class USpeechRecognizer : public UActorComponent
{
	friend class USpeechRecognizerInitialize;
	friend class RecognizeThread;

	GENERATED_BODY()

public:
	// Sets default values for this component's properties
	USpeechRecognizer();

	UPROPERTY(BlueprintReadOnly, Category = "SpeechRecognizer")
		bool bIsCaptureActive = false;

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "SpeechRecognizer")
		bool bSendVoiceDataWhenRecording = true;

	UPROPERTY(BlueprintAssignable, Category = "SpeechRecognizer")
		FOnPartialResultReceived OnPartialResultReceived;

	UPROPERTY(BlueprintAssignable, Category = "SpeechRecognizer")
		FOnFinalResultReceived OnFinalResultReceived;

	UFUNCTION(BlueprintCallable, Category = "SpeechRecognizer")
		void Uninitialize();

	UFUNCTION(BlueprintCallable, Category = "SpeechRecognizer")
		void ResetRecognizer();

	UFUNCTION(BlueprintCallable, Category = "SpeechRecognizer")
		bool BeginCapture();

	UFUNCTION(BlueprintCallable, Category = "SpeechRecognizer")
		void RequestFinalResult();

	UFUNCTION(BlueprintCallable, Category = "SpeechRecognizer")
		void FinishCapture(TArray<uint8>& CaptureData, int32& SamplesRecorded);

protected:
	// Called when the game starts
	virtual void BeginPlay() override;

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason);

public:	
	// Called every frame
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	void ParseRawResultAndDecode(const uint8* data, int32 size);

	void DecodeRresult(const FString& raw);
	void Initialize(const FString& PathToLanguageModel);

	VoskModel* model_ = nullptr;
	VoskRecognizer* recognizer_ = nullptr;

	TSharedPtr<class IVoiceCapture> _voice_capture;
	const int32 _sample_rate = 16000;
	TArray<uint8> _recorded_samples;

	bool initialization_in_progress = false;

	RecognizeThread* recognizeThread = nullptr;
};

// Copyright Ilgar Lunin. All Rights Reserved.

#include "SpeechRecognizer.h"
#include "Voice.h"
#include "Serialization/JsonSerializer.h"
#include "Async/Async.h"
#include <string>


// Sets default values for this component's properties
USpeechRecognizer::USpeechRecognizer()
{
	// Set this component to be initialized when the game starts, and to be ticked every frame.  You can turn these features
	// off to improve performance if you don't need them.
	PrimaryComponentTick.bCanEverTick = true;

	// ...
}


// Called when the game starts
void USpeechRecognizer::BeginPlay()
{
	Super::BeginPlay();

	recognizeThread = new RecognizeThread(this);
	recognizeThread->onReady.BindUObject(this, &USpeechRecognizer::DecodeRresult);
}

void USpeechRecognizer::EndPlay(const EEndPlayReason::Type EndPlayReason) {
	Super::EndPlay(EndPlayReason);

	if (_voice_capture.IsValid())
		_voice_capture->Stop();
	bIsCaptureActive = false;

	if (recognizeThread != nullptr)
	{
		recognizeThread->Stop();
		delete recognizeThread;
		recognizeThread = nullptr;
	}


	Uninitialize();
}

void USpeechRecognizer::ParseRawResultAndDecode(const uint8* data, int32 size)
{
}

void USpeechRecognizer::DecodeRresult(const FString& raw)
{
	TSharedPtr<FJsonObject> result;
	TSharedRef<TJsonReader<>> reader = TJsonReaderFactory<>::Create(raw);

	if (FJsonSerializer::Deserialize(reader, result))
	{
		FString _res;
		if (result->TryGetStringField(TEXT("partial"), _res))
		{
			OnPartialResultReceived.Broadcast(_res);
		}
		else if (result->TryGetStringField(TEXT("text"), _res))
		{
			OnFinalResultReceived.Broadcast(_res);
			_recorded_samples.Empty();
		}
	}
}

void USpeechRecognizer::Initialize(const FString& PathToLanguageModel) {

	if (model_ != nullptr || recognizer_ != nullptr) {
		Uninitialize();
	}

	// TODO: this is blocking call, mote to async
	std::string model_path = std::string(TCHAR_TO_UTF8(*PathToLanguageModel));
	model_ = vosk_model_new(model_path.c_str());
	recognizer_ = vosk_recognizer_new(model_, 16000);
	vosk_recognizer_set_max_alternatives(recognizer_, 0);
	vosk_recognizer_set_words(recognizer_, false);
}

void USpeechRecognizer::Uninitialize()
{
	if (recognizer_ != nullptr) {
		vosk_recognizer_free(recognizer_);
		recognizer_ = nullptr;
	}

	if (model_ != nullptr) {
		vosk_model_free(model_);
		model_ = nullptr;
	}

}

void USpeechRecognizer::ResetRecognizer()
{
	if (recognizer_) {
		vosk_recognizer_reset(recognizer_);
	}
}

bool USpeechRecognizer::BeginCapture()
{
	if (bIsCaptureActive) return false;
	if (model_ == nullptr || recognizer_ == nullptr) return false;

	if (!FVoiceModule::Get().DoesPlatformSupportVoiceCapture())
	{
		UE_LOG(LogTemp, Log, TEXT("%s"), TEXT("VoiceCapture is not supported on this platform!"));
	}

	if (!_voice_capture.IsValid())
	{
		_voice_capture = FVoiceModule::Get().CreateVoiceCapture("");
		if (_voice_capture.IsValid())
		{
			FString DeviceName;
			if (!_voice_capture->Init(DeviceName, _sample_rate, 1))
				return false;
			UE_LOG(LogTemp, Log, TEXT("IVoiceCapture initialized"));
		}
		else
		{
			UE_LOG(LogTemp, Error, TEXT("Failed to obtain IVoiceCapture, no voice available!"));
			return false;
		}
	}

	UE_LOG(LogTemp, Log, TEXT("Capture started"));
	_recorded_samples.Empty();
	_voice_capture->Start();
	bIsCaptureActive = true;

	return true;
}

void USpeechRecognizer::RequestFinalResult()
{
	recognizeThread->requestFinalResult();
}

void USpeechRecognizer::FinishCapture(TArray<uint8>& CaptureData, int32& SamplesRecorded)
{
	bIsCaptureActive = false;

	SamplesRecorded = _recorded_samples.Num();
	CaptureData = MoveTemp(_recorded_samples);

	if (_voice_capture.IsValid())
		_voice_capture->Stop();

	recognizeThread->resetPacketsQueue();
}

// Called every frame
void USpeechRecognizer::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (_voice_capture.IsValid() && bIsCaptureActive)
	{
		uint32 VoiceCaptureBytesAvailable = 0;
		EVoiceCaptureState::Type CaptureState = _voice_capture->GetCaptureState(VoiceCaptureBytesAvailable);

		if (CaptureState == EVoiceCaptureState::Ok && VoiceCaptureBytesAvailable > 0) {
			uint32 VoiceCaptureReadBytes = 0;

			TArray<uint8> _recorded_chunk;
			uint32 record_start = _recorded_chunk.AddUninitialized(VoiceCaptureBytesAvailable);

			EVoiceCaptureState::Type microphone_state = _voice_capture->GetVoiceData(
				_recorded_chunk.GetData(), VoiceCaptureBytesAvailable, VoiceCaptureReadBytes);

			if (microphone_state == EVoiceCaptureState::Ok) {
				if (VoiceCaptureReadBytes > 0) {
					_recorded_samples += _recorded_chunk;
					if (recognizer_ && recognizeThread) {
						recognizeThread->pushPacket(VoicePacket{ _recorded_chunk, VoiceCaptureReadBytes});
					}
				}
			}
		}
	}

}

uint32 RecognizeThread::Run()
{
	while (!bShutdown) {
		while (RecognizerComponent_->recognizer_) {
			if (bShutdown) break;

			VoicePacket p;
			FString recognition_result;
			if (packets.Dequeue(p)) {
				uint32 size = p.size;
				const char* voice_data = reinterpret_cast<const char*>(p.voice_data.GetData());
				if (want_final_result_) {
					recognition_result = UTF8_TO_TCHAR(vosk_recognizer_final_result(RecognizerComponent_->recognizer_));
					want_final_result_ = false;
				}
				else if (vosk_recognizer_accept_waveform(RecognizerComponent_->recognizer_, voice_data, size)) {
					recognition_result = UTF8_TO_TCHAR(vosk_recognizer_result(RecognizerComponent_->recognizer_));
				}
				else {
					recognition_result = UTF8_TO_TCHAR(vosk_recognizer_partial_result(RecognizerComponent_->recognizer_));
				}

				AsyncTask(ENamedThreads::GameThread, [this, recognition_result]() {
					onReady.ExecuteIfBound(recognition_result);
				});
			}

			if (want_final_result_) {
				recognition_result = UTF8_TO_TCHAR(vosk_recognizer_final_result(RecognizerComponent_->recognizer_));
				want_final_result_ = false;

				AsyncTask(ENamedThreads::GameThread, [this, recognition_result]() {
					onReady.ExecuteIfBound(recognition_result);
				});
			}
		}
	}
	return 0;
}

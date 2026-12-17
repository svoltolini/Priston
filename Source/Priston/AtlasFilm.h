#pragma once
#if !UE_BUILD_SHIPPING
#include "ISubmixBufferListener.h"
#include "AudioDevice.h"
#include "Engine/GameViewportClient.h"
#include "HAL/FileManager.h"
#include "UnrealClient.h"

// Optional local evidence for a Development build. Capture the engine's own
// master mix, never the desktop or microphone. Video timestamps count samples
// actually delivered to the mixer so a slow readback cannot change playback speed.
struct FAtlasFilm final : ISubmixBufferListener
{
    TUniquePtr<FArchive> Video,Clock;
    FCriticalSection Guard;
    TArray<float> Mix;
    FDelegateHandle Capture;
    int W=0,H=0,Rate=0,Channels=0,Frames=0;
    bool Listening=false;
    double Last=0;
    static FString Path() { return FPaths::ProjectSavedDir()/TEXT("Atlas"); }
    virtual void OnNewSubmixBuffer(const USoundSubmix*,float* Buffer,int32 N,int32 C,int32 Hz,double) override
    {
        FScopeLock Lock(&Guard);
        if((Channels && (Channels!=C || Rate!=Hz)) || Mix.Num()>Hz*C*360) return;
        Channels=C;
        Rate=Hz;
        Mix.Append(Buffer,N);
    }
    virtual bool IsRenderingAudio() const override { return true; }
    void Record(int32 Width,int32 Height,const TArray<FColor>& Pixels)
    {
        if(Frames && (W!=Width || H!=Height)) return;
        W=Width; H=Height;
        int64 Time;
        {
            FScopeLock Lock(&Guard);
            Time=Mix.Num()/FMath::Max(1,Channels);
        }
        Clock->Serialize(&Time,sizeof(Time));
        Video->Serialize(const_cast<FColor*>(Pixels.GetData()),int64(Pixels.Num())*sizeof(FColor));
        ++Frames;
    }
    void Start(UWorld* World)
    {
        Video.Reset(IFileManager::Get().CreateFileWriter(*(Path()+TEXT(".bgra"))));
        Clock.Reset(IFileManager::Get().CreateFileWriter(*(Path()+TEXT(".time"))));
        if(!Video || !Clock) return;
        if(auto Device=World->GetAudioDevice())
        {
            Capture=UGameViewportClient::OnScreenshotCaptured().AddRaw(this,&FAtlasFilm::Record);
            Device->RegisterSubmixBufferListener(AsShared(),Device->GetMainSubmixObject());
            Listening=true;
        }
    }
    void Tick(double Now)
    {
        if(!Listening || Now-Last<.039 || FScreenshotRequest::IsScreenshotRequested()) return;
        Last=Now;
        FScreenshotRequest::RequestScreenshot(false);
    }
    void Finish(UWorld* World)
    {
        if(!Listening) return;
        UGameViewportClient::OnScreenshotCaptured().Remove(Capture);
        if(auto Device=World->GetAudioDevice())
            Device->UnregisterSubmixBufferListener(AsShared(),Device->GetMainSubmixObject());
        Video.Reset();
        Clock.Reset();
        FScopeLock Lock(&Guard);
        TUniquePtr<FArchive> Audio(IFileManager::Get().CreateFileWriter(*(Path()+TEXT(".f32"))));
        if(Audio) Audio->Serialize(Mix.GetData(),Mix.Num()*sizeof(float));
        UE_LOG(LogTemp,Display,TEXT("AtlasFilm %dx%d frames=%d samples=%d channels=%d rate=%d"),W,H,Frames,Mix.Num(),Channels,Rate);
        Listening=false;
    }
};
#endif

#include "RaceGame.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"

#if !UE_BUILD_SHIPPING
// Non-interactive regression run, using the same PlayerController as keyboard play.
void ANightDriver::CheckRun(APlayerController* PC)
{
    using namespace Night;
    auto Key=[&](FKey K,bool On)
    {
        if (PC->IsInputKeyDown(K)!=On)
            PC->InputKey(FInputKeyEventArgs::CreateSimulated(K,On ? IE_Pressed : IE_Released,On ? 1.f : 0.f));
    };
    auto Verify=[](bool Pass,const TCHAR* What)
    {
        if (!Pass)
        {
            UE_LOG(LogTemp,Error,TEXT("RACE CHECK FAILED - %s"),What);
            FPlatformMisc::RequestExitWithStatus(false,1);
        }
        else UE_LOG(LogTemp,Display,TEXT("RACE CHECK OK - %s"),What);
    };
    int N=++Frames;
    const Driver& P=Run.Cars[0];
    if (N==10) { Verify(Run.State==Phase::Grid,TEXT("Grid loaded")); Key(EKeys::Enter,true); }
    if (N==12) { Key(EKeys::Enter,false); Verify(Run.State==Phase::Countdown,TEXT("Enter starts countdown")); Key(EKeys::W,true); }
    if (N==65)
    {
        Verify(Run.Clock>2 && P.Speed>20 && P.S>20,TEXT("W accelerates after lights out"));
        Key(EKeys::P,true); TestTime=Run.Clock;
    }
    if (N==67) Key(EKeys::P,false);
    if (N==71)
    {
        Verify(Run.Paused && TestTime==Run.Clock,TEXT("Pause freezes timer"));
        Key(EKeys::P,true);
    }
    if (N==73) { Key(EKeys::P,false); Key(EKeys::LeftShift,true); Key(EKeys::A,true); }
    if (N==77)
    {
        Verify(!Run.Paused && Run.Boosting && Run.Fuel<1 && Run.Steer<0,TEXT("Resume, boost and left steer"));
        Key(EKeys::LeftShift,false); Key(EKeys::SpaceBar,true);
    }
    if (N==80) Verify(Run.Drifting && P.Braking,TEXT("Handbrake initiates drift"));
    if (N==103)
    {
        Verify(Run.Hits>0 && FMath::Abs(P.Lane)<5.2,TEXT("Barrier contact contained"));
        Key(EKeys::SpaceBar,false); Key(EKeys::A,false); Key(EKeys::W,false);
        Key(EKeys::S,true); TestTime=P.Speed;
    }
    if(N==109)
    {
        Verify(P.Speed<TestTime,TEXT("Brake reduces speed"));
        Key(EKeys::S,false); Key(EKeys::R,true);
    }
    if(N==111)
    {
        Verify(Run.State==Phase::Countdown && Run.Clock==0 && P.S==0 && Run.Fuel==1,TEXT("Restart restores grid"));
        Key(EKeys::R,false); Key(EKeys::W,true);
    }
    if(N>111 && Stage==0)
    {
        if (N>2000) {Verify(false,TEXT("Finish timeout")); return;}
        if (Run.State==Phase::Finished)
        {
            Verify(Run.Lap==2 && Run.LastLap>0 && Run.BestLap>0 && Run.Clock>Run.LastLap &&
                   Run.Place>=1 && Run.Place<=4 && P.S>=Run.Track.Length*Laps,TEXT("Two complete timed laps and final place"));
            UE_LOG(LogTemp,Display,TEXT("RACE RESULT %.3f s, P%d, PB lap %.3f, hits %d"),Run.Clock,Run.Place,Run.BestLap,Run.Hits);
            Key(EKeys::W,false); Key(EKeys::LeftShift,false); Key(EKeys::D,false); Key(EKeys::A,false);
            Stage=1; Frames=0;
            return;
        }
        // Taps rather than a hidden steering override. Aim for a clear lane past slower cars.
        double Target=0;
        for (int I=1;I<Drivers;++I)
        {
            double D=Run.Track.Gap(Run.Cars[I].S,P.S);
            if (D>-6 && D<25) Target=Run.Cars[I].Lane>0 ? -3.2 : 3.2;
        }
        double Correction=Target-P.Lane-.27*P.Slide+.031*Run.Track.Bend(P.S+5)*P.Speed*P.Speed;
        Key(EKeys::D,Correction>.48);
        Key(EKeys::A,Correction<-.48);
        Key(EKeys::LeftShift,Run.Fuel>.85 || (Run.Boosting && Run.Fuel>.1));
        if (P.Lane>5.121 || P.Lane< -5.121 || !FMath::IsFinite(P.S) || P.Speed>77.001)
            Verify(false,TEXT("Physics bounds"));
    }
    if (Stage==1 && N==6) Key(EKeys::Tab,true);
    if (Stage==1 && N==8)
    {
        Verify(Run.State==Phase::Grid && P.S==0,TEXT("Return to grid"));
        UE_LOG(LogTemp,Display,TEXT("RACE CHECK COMPLETE"));
        FPlatformMisc::RequestExit(false);
    }
}
#endif

#if WITH_EDITOR
// Capture one simulation with three excerpts. Frame numbers are deterministic so the
// soundtrack can be rendered directly from the same synthesizer at 1000 samples/frame.
void ANightDriver::FilmFrame()
{
    using namespace Night;
    if (FScreenshotRequest::IsScreenshotRequested()) return;
    if (Frames==0)
    {
        const FString Directory=FPaths::ProjectSavedDir()/TEXT("Film");
        IFileManager::Get().MakeDirectory(*Directory,true);
        AudioPath=Directory/TEXT("mix.pcm");
        FFileHelper::SaveArrayToFile(TArray<uint8>(),*AudioPath);
        Run.Reset(false);
        Clean=true;
    }
    if (++Frames<=75) return;
    int N=Frames-76;
    if(N>=24*33)
    {
        UE_LOG(LogTemp,Display,TEXT("REEL COMPLETE %d frames at %.1f m"),Stage,Run.Cars[0].S);
        FPlatformMisc::RequestExit(false);
        return;
    }
    if (N==0) Run.State=Phase::Race;
    const Driver& P=Run.Cars[0];
    Input C;
    double Target=-1.15;
    double Nearest=32;
    for (int I=1;I<Drivers;++I)
    {
        double D=Run.Track.Gap(Run.Cars[I].S,P.S);
        if(D>=-5 && D<Nearest)
        {
            Nearest=D;
            Target=Run.Cars[I].Lane>0 ? -2.82 : 2.82;
        }
    }
    double Curve=Run.Track.Bend(P.S+5)*P.Speed*P.Speed;
    C.Steer=FMath::Clamp(.19*(Target-P.Lane)-.086*P.Slide+.0112*Curve,-1.,1.);
    C.Throttle=P.Speed<49 ? 1. : .67;
    C.Boost=N>24*30 && N<24*32;
    Run.Advance(1./24,C);
    // Use the opening, tunnel and bridge from the very same race.
    CaptureFrame=N<24*7 || (N>=24*15 && N<24*20) || N>=24*28;
    Clean=N<24*15;
    if (CaptureFrame)
    {
        if(Stage%24==0) UE_LOG(LogTemp,Display,TEXT("REEL %d: %.1f m, %.0f km/h, place %d"),Stage,P.S,P.Speed*3.6,Run.Place);
        FString Path=FPaths::ProjectSavedDir()/TEXT("Film")/FString::Printf(TEXT("Frame%04d.png"),Stage++);
        FScreenshotRequest::RequestScreenshot(Path,false,false);
    }
}
#endif

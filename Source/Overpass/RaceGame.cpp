#include "RaceGame.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundWaveProcedural.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/ConfigCacheIni.h"
#include "UnrealClient.h"

using namespace Night;

static FTransform GridOrigin(const Circuit& Road)
{
    Frame First=Road.Sample(0);
    FQuat Align=FRotator(0,-First.F.Rotation().Yaw,0).Quaternion();
    return FTransform(Align,V(1055,0,0)-Align.RotateVector(First.P)*100);
}

AExpresswayPreview::AExpresswayPreview()
{
    RootComponent=CreateDefaultSubobject<USceneComponent>(TEXT("PreviewOrigin"));
#if WITH_EDITOR
    PrimaryActorTick.bCanEverTick=true;
#endif
}

#if WITH_EDITOR
void AExpresswayPreview::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (GetWorld()->WorldType!=EWorldType::Editor || IsRunningCommandlet() || RootComponent->GetAttachChildren().Num()) return;
    Art Palette(this);
    Race Grid;
    BuildCity(Palette,Grid.Track);
    FTransform Origin=GridOrigin(Grid.Track);
    for(int I=0;I<Drivers;++I)
    {
        Model Car=BuildCar(Palette,I);
        const auto& D=Grid.Cars[I];
        Frame T=Grid.Track.Sample(D.S);
        Car.Hull->SetRelativeLocationAndRotation(T.At(0,D.Lane,.025)*100,T.Rotation());
        Car.Brake->SetVisibility(false);
        Car.Jet->SetVisibility(false);
    }
    for(USceneComponent* Component:RootComponent->GetAttachChildren())
        Component->SetRelativeTransform(Component->GetRelativeTransform()*Origin);
}
#endif

AOverpassMode::AOverpassMode()
{
    DefaultPawnClass=ANightDriver::StaticClass();
    HUDClass=AExpressHUD::StaticClass();
}

ANightDriver::ANightDriver()
{
    PrimaryActorTick.bCanEverTick=true;
    RootComponent=CreateDefaultSubobject<USceneComponent>(TEXT("WorldOrigin"));
    Lens=CreateDefaultSubobject<UCameraComponent>(TEXT("ChaseCamera"));
    Lens->SetupAttachment(RootComponent);
    Lens->bConstrainAspectRatio=false;
    Lens->bUsePawnControlRotation=false;
    auto& PP=Lens->PostProcessSettings;
    PP.bOverride_AutoExposureMethod=true; PP.AutoExposureMethod=AEM_Manual;
    PP.bOverride_AutoExposureApplyPhysicalCameraExposure=true; PP.AutoExposureApplyPhysicalCameraExposure=false;
    PP.bOverride_AutoExposureBias=true; PP.AutoExposureBias=0;
    PP.bOverride_ToneCurveAmount=true; PP.ToneCurveAmount=0;
    PP.bOverride_ExpandGamut=true; PP.ExpandGamut=0;
    PP.bOverride_BloomIntensity=true; PP.BloomIntensity=.41;
    PP.bOverride_BloomThreshold=true; PP.BloomThreshold=.72;
    PP.bOverride_VignetteIntensity=true; PP.VignetteIntensity=.33;
    PP.bOverride_FilmGrainIntensity=true; PP.FilmGrainIntensity=.19;
    PP.bOverride_MotionBlurAmount=true; PP.MotionBlurAmount=0;
}

void ANightDriver::BeginPlay()
{
    Super::BeginPlay();
    SetActorTransform(GridOrigin(Run.Track));
    auto* Transfer=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Art/M_CelTransfer.M_CelTransfer"));
    if(Transfer) Lens->PostProcessSettings.AddBlendable(Transfer,1.f);
    Art Palette(this);
    Sky=BuildCity(Palette,Run.Track);
    for(int I=0;I<Drivers;++I) Models[I]=BuildCar(Palette,I);
#if !UE_BUILD_SHIPPING
    Checking=FParse::Param(FCommandLine::Get(),TEXT("RaceCheck"));
    Tour=FParse::Param(FCommandLine::Get(),TEXT("RaceTour"));
#endif
#if WITH_EDITOR
    Film=FParse::Param(FCommandLine::Get(),TEXT("RaceFilm"));
#endif
    GConfig->GetDouble(TEXT("Overpass"),TEXT("PersonalBest"),Run.Record,GGameUserSettingsIni);
    if (auto* PC=Cast<APlayerController>(GetController()))
    {
        PC->SetInputMode(FInputModeGameOnly());
        PC->bShowMouseCursor=false;
    }
    Pose(1.);
    StartSound();
    UE_LOG(LogTemp,Display,TEXT("Overpass ready. Course %.1fm, %d cars."),Run.Track.Length,Drivers);
}

void ANightDriver::Pose(double Dt)
{
    Driver& P=Run.Cars[0];
    for(int I=0;I<Drivers;++I)
    {
        const Driver& D=Run.Cars[I];
        Frame T=Run.Track.Sample(D.S);
        FRotator Body((D.Braking ? -.84 : 0.),D.Yaw,D.Slide*.18);
        Models[I].Hull->SetRelativeLocationAndRotation(T.At(0,D.Lane,.025)*100,T.Rotation()*Body.Quaternion());
        double Gap=Run.Track.Gap(D.S,P.S);
        bool Visible=I==0 || Gap>-3.5 || Gap<-16. || FMath::Abs(D.Lane-CameraLane)>2.64;
        Models[I].Hull->SetVisibility(Visible);
        for(int Wheel=0;Wheel<4;++Wheel)
        {
            auto* Rim=Models[I].Wheels[Wheel];
            Rim->SetVisibility(Visible);
            double Turn=Wheel<2 ? 0. : I==0 ? Run.Steer*.072 : D.Slide*.013;
            Rim->SetRelativeRotation(FQuat(Up,Turn)*FQuat(V::RightVector,D.S/.336));
        }
        // Reflection exposures alternate like hand-painted cels. The physics and camera keep full precision.
        static const FName TravelName(TEXT("StreetPass"));
        Models[I].Lacquer->SetScalarParameterValue(TravelName,FMath::FloorToFloat(D.S*.75)*1.333333f+9.f);
        Models[I].Brake->SetVisibility(Visible && D.Braking);
        Models[I].Jet->SetVisibility(I==0 && Run.Boosting);
    }
    const Circuit& Track=Run.Track;
    const double Speed=P.Speed/65;
    CameraLane+=(P.Lane-CameraLane)*(1.-exp(-Dt*8.));
    BoostFX+=((Run.Boosting ? 1. : 0.)-BoostFX)*(1.-exp(-Dt*5.));
    Zoom+=((Far ? 1. : 0.)-Zoom)*(1.-exp(-Dt*5.));
    const double Shake=Run.Impact*.063;
    const double Back=10.55+Speed*.23+1.35*Zoom;
    const double Height=1.51+.54*Speed+1.52*Zoom;
    Frame Cam=Track.Sample(P.S-Back);
    V Origin=Cam.At(0,CameraLane+sin(Time*73)*Shake,Height+sin(Time*93)*Shake);
    const Frame Here=Track.Sample(P.S);
    V Look=Here.At(0,CameraLane*.31+P.Lane*.69,Height)+Here.R*Run.Steer*.18;
    V Ahead=(Look-Origin).GetSafeNormal();
    FRotator Rot=FRotationMatrix::MakeFromXZ(Ahead,Cam.U).Rotator();
    Rot.Pitch+=7.7-Speed*3.65-Zoom*8.9;
    Rot.Roll+=P.Slide*.173;
    Lens->SetRelativeLocationAndRotation(Origin*100,Rot);
    Lens->SetFieldOfView(70.+Speed*5+BoostFX*6.);
    Sky->SetRelativeLocation(Origin*100);
}

void ANightDriver::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    auto* PC=Cast<APlayerController>(GetController());
    if (!PC) return;
    const double Dt=Film ? 1./24 : Checking ? .1 : FMath::Min(.1f,DeltaSeconds);
#if WITH_EDITOR
    if (Film) FilmFrame();
    else
#endif
    if (Tour) Capture();
    else
    {
        auto Press=[&](FKey Key){return PC->WasInputKeyJustPressed(Key);};
        auto Down=[&](FKey Key){return PC->IsInputKeyDown(Key);};
        bool Start=Press(EKeys::Enter) || Press(EKeys::Gamepad_FaceButton_Bottom);
        if (Press(EKeys::M)) Music=!Music;
        if (Press(EKeys::C) || Press(EKeys::Gamepad_FaceButton_Top)) Far=!Far;
        if (Press(EKeys::H)) Clean=!Clean;
        if (Press(EKeys::Escape) || Press(EKeys::P) || Press(EKeys::Gamepad_Special_Right) || (Run.Paused && Start))
        {
            if (Run.State==Phase::Race || Run.State==Phase::Countdown) Run.Paused=!Run.Paused;
        }
        if (Press(EKeys::R) || (Run.State==Phase::Grid && (Start || Down(EKeys::W) || Down(EKeys::Up))) ||
            (Run.State==Phase::Finished && Start))
        {
            Run.Reset(true);
            CameraLane=0;
        }
        if (Press(EKeys::Tab)) { Run.Reset(false); CameraLane=0; Clean=false; }
        Input C;
        C.Throttle=Down(EKeys::W) || Down(EKeys::Up) ? 1.0 : PC->GetInputAnalogKeyState(EKeys::Gamepad_RightTriggerAxis);
        C.Brake=Down(EKeys::S) || Down(EKeys::Down) ? 1.0 : PC->GetInputAnalogKeyState(EKeys::Gamepad_LeftTriggerAxis);
        C.Steer=int(Down(EKeys::D) || Down(EKeys::Right))-int(Down(EKeys::A) || Down(EKeys::Left));
        double Axis=PC->GetInputAnalogKeyState(EKeys::Gamepad_LeftX);
        if (C.Steer==0 && FMath::Abs(Axis)>.12) C.Steer=Axis;
        C.Boost=Down(EKeys::LeftShift) || Down(EKeys::RightShift) || Down(EKeys::Gamepad_FaceButton_Bottom);
        C.Drift=Down(EKeys::SpaceBar) || Down(EKeys::Gamepad_FaceButton_Left);
        const double Old=Run.Record;
        Run.Advance(Dt,C);
        if (!Checking && Run.Record!=Old)
        {
            GConfig->SetDouble(TEXT("Overpass"),TEXT("PersonalBest"),Run.Record,GGameUserSettingsIni);
            GConfig->Flush(false,GGameUserSettingsIni);
        }
    }
    if (!Run.Paused)
    {
        Time+=Dt;
        Pose(Dt);
    }
    FeedSound();
#if !UE_BUILD_SHIPPING
    if (Checking) CheckRun(PC);
#endif
}

void ANightDriver::Capture()
{
    // Reproducible in-engine art review, invoked only with -RaceTour.
    if (FScreenshotRequest::IsScreenshotRequested()) return;
    if (Frames==0)
    {
        constexpr double Progress[]={0,0,.074,.336,.687,.537,.934};
        if(Stage>=UE_ARRAY_COUNT(Progress)) { FPlatformMisc::RequestExit(false); return; }
        Run.Reset(false);
        Clean=Stage==1;
        if(Stage>1)
        {
            Run.State=Phase::Race; Run.Clock=Progress[Stage]*45;
            for(auto& D:Run.Cars) { D.S+=Run.Track.Length*Progress[Stage]; D.Speed=51.8; }
            Run.Cars[0].Lane=-1.15;
            Run.Fuel=.74;
            Run.Boosting=Stage==4;
        }
        CameraLane=Run.Cars[0].Lane;
    }
    if (++Frames> (Stage==0 ? 165 : 38))
    {
        FString Path=FPaths::Combine(FPaths::ProjectSavedDir(),FString::Printf(TEXT("Tour-%d.png"),Stage));
        FScreenshotRequest::RequestScreenshot(Path,false,false);
        ++Stage; Frames=0;
    }
}

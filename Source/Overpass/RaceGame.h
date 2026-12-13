#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "Geometry.h"
#include "RaceGame.generated.h"

class UCameraComponent;
class USoundWaveProcedural;
class UAudioComponent;

UCLASS()
class AOverpassMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    AOverpassMode();
};

UCLASS()
class ANightDriver : public APawn
{
    GENERATED_BODY()
public:
    ANightDriver();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;

    Night::Race Run;
    bool Clean=false, Music=true, Far=false;
    double Time=0;
private:
    UPROPERTY() TObjectPtr<UCameraComponent> Lens;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Sky;
    UPROPERTY() TObjectPtr<USoundWaveProcedural> Wave;
    UPROPERTY() TObjectPtr<UAudioComponent> Speaker;
    Night::Model Models[Night::Drivers];
    double CameraLane=0, BoostFX=0, Zoom=0;
    bool Tour=false, Checking=false;
    double TestTime=0;
    void CheckRun(APlayerController* PC);
    int Stage=0, Frames=0;
    void Pose(double Dt);
    void Capture();
    void StartSound();
    void FilmFrame();
    bool Film=false, CaptureFrame=false;
    FString AudioPath;
    double Tape=0, EngineFilter=0;
    void FeedSound();
    double AudioTime=0, MotorCycle=0, Rpm=0;
    FRandomStream Noise{420};
};

UCLASS()
class AExpressHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
};

// The map shows the same procedurally authored course when opened in the editor.
// PIE and packaged games get their own live geometry from the race pawn.
UCLASS()
class AExpresswayPreview : public AActor
{
    GENERATED_BODY()
public:
    AExpresswayPreview();
#if WITH_EDITOR
    virtual bool ShouldTickIfViewportsOnly() const override { return true; }
    virtual void Tick(float DeltaSeconds) override;
#endif
};

#pragma once
#include "CoreMinimal.h"

namespace Night
{
constexpr int Drivers = 4;
constexpr int Laps = 2;
constexpr double Edge = 6.2;
inline const FVector Up(0,0,1);

struct Frame
{
    FVector P, F, R, U;
    FVector At(double X, double Y, double Z) const { return P+F*X+R*Y+U*Z; }
    FQuat Rotation() const { return FRotationMatrix::MakeFromXZ(F,U).ToQuat(); }
};

// Arc-length parametrisation keeps lane offsets, speeds and lap times in metres.
class Circuit
{
public:
    Circuit();
    double Length = 0;
    double Wrap(double S) const { return S - FMath::FloorToDouble(S/Length)*Length; }
    FVector Pos(double S) const;
    Frame Sample(double S) const;
    double Bend(double S) const;
    double Gap(double A, double B) const { return Wrap(A-B+Length*0.5)-Length*0.5; }
    bool Tunnel(double S) const { double T=Wrap(S)/Length; return T>0.29 && T<0.41; }
    bool Bridge(double S) const { double T=Wrap(S)/Length; return T>0.64 && T<0.78; }
private:
    TArray<FVector> Stations;
};

enum class Phase { Grid, Countdown, Race, Finished };
struct Driver
{
    double S=0, Lane=0, Speed=0, Slide=0, Yaw=0;
    double Contact=0;
    bool Braking=false;
};

struct Input
{
    double Throttle=0, Brake=0, Steer=0;
    bool Boost=false, Drift=false;
};

class Race
{
public:
    Circuit Track;
    Driver Cars[Drivers];
    Phase State=Phase::Grid;
    bool Paused=false, Boosting=false, Drifting=false;
    double Count=3, Clock=0, LastLine=0, LastLap=0, BestLap=0, Record=0;
    double Fuel=1, Impact=0, Steer=0, Split=0;
    int Lap=1, Place=Drivers, Hits=0;
    Race();
    void Reset(bool Start);
    void Advance(double Dt,const Input& Controls);
private:
    void Step(double Dt,const Input& Controls);
};
}

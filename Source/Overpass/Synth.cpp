#include "RaceGame.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundWaveProcedural.h"
#include "Kismet/GameplayStatics.h"

namespace
{
constexpr int SampleHz=24000;
constexpr double TwoPi=2.*UE_DOUBLE_PI;

double Keys(double T, double White)
{
    // Four bars of electric piano, a syncopated bass and a half-time drum pattern.
    constexpr double Chords[4][5]={
        {65.406,164.814,196.00,246.941,293.665},
        {55.000,130.813,164.814,196.00,246.941},
        {73.416,174.614,220.000,261.626,329.628},
        {49.000,146.832,174.614,220.00,246.941}
    };
    double Beat=T*1.4;
    int Bar=int(Beat*.25)%4;
    double B=fmod(Beat,4.);
    double Pad=0;
    for (int I=1;I<=4;++I)
    {
        double Age=B-I*.022;
        if (Age<0) continue;
        if (Age>2.63) Age-=2.63;
        double Phase=TwoPi*Chords[Bar][I]*Age/1.4+.092*sin(16*T)+.037*sin(31.4*T);
        Pad+=(sin(Phase+.32*sin(Phase*2.007)*exp(-Age*4))+.24*sin(Phase*1.002)) *
             exp(-Age*1.67)*FMath::Min(Age*45,1.);
    }
    double Step=fmod(B,2.);
    double Pulse=Step>1.64 ? Step-1.64 : Step;
    double Bass=sin(TwoPi*Chords[Bar][0]*Pulse/1.4)*exp(-Pulse*1.15)*FMath::Min(1.,Pulse*57.);
    double Kick=sin(TwoPi*(36.*Pulse+1.85*(1.-exp(-Pulse*29.))))*exp(-Pulse*13);
    double Clap=Step>1.02 ? (White+.35*sin(TwoPi*Step*138.))*exp(-(Step-1.02)*19) : 0;
    double Hat=White*exp(-fmod(Beat+.45,.5)*57.);
    constexpr double Tune[]={493.88,440,392,329.63,293.66,329.63,392,0,440,523.25,493.88,440,392,293.66,329.63,0};
    double Age=fmod(Beat,1.);
    double Pluck=sin(TwoPi*Tune[int(Beat)%16]*Age/1.4)*exp(-Age*4.8)*FMath::Min(1.,Age*26);
    return Pad*.035+Bass*.105+Kick*.17+Clap*.068+Hat*.036+Pluck*.044;
}
}

void ANightDriver::StartSound()
{
    if (FParse::Param(FCommandLine::Get(),TEXT("NoSound"))) return;
    Wave=NewObject<USoundWaveProcedural>(this);
    Wave->SetSampleRate(SampleHz);
    Wave->NumChannels=1;
    Wave->Duration=INDEFINITELY_LOOPING_DURATION;
    Wave->bLooping=false;
    FeedSound();
    Speaker=UGameplayStatics::SpawnSound2D(this,Wave,.79f,1.f,0,nullptr,false,false);
}

void ANightDriver::FeedSound()
{
    if ((!Wave && !Film) || (Film && !CaptureFrame)) return;
    int Need=Film ? SampleHz/24 : SampleHz/8-Wave->GetAvailableAudioByteCount()/2;
    if (Need<192) return;
    TArray<int16> Buffer;
    Buffer.SetNumUninitialized(Need);
    const double Speed=Run.Cars[0].Speed;
    double MotorHz=34+Speed*1.65+fmod(Speed,13.)*3.42;
    if (Run.Paused || Run.State==Night::Phase::Finished) MotorHz=32;
    for (int I=0;I<Need;++I)
    {
        double White=2.*Noise.FRand()-1.;
        Tape+=.346*((Music ? Keys(AudioTime,White) : 0.)-Tape);
        double Mix=Tape;
        Rpm+=(MotorHz-Rpm)*.00072;
        MotorCycle=fmod(MotorCycle+TwoPi*Rpm/SampleHz,TwoPi*2);
        if (!Run.Paused && Run.State!=Night::Phase::Finished)
        {
            double Roar=sin(MotorCycle)+.47*sin(2*MotorCycle)+.42*sin(1.5*MotorCycle)+.25*sin(3*MotorCycle);
            Mix+=Roar*(.026+Speed*.0011)+White*(Speed*.00039+Run.Impact*Run.Impact*.39);
            if (Run.Boosting) Mix+=White*.069;
            if (Run.Drifting) Mix+=.06*sin(5200*AudioTime+1.4*White);
            bool Launch=Run.State==Night::Phase::Race && Run.Clock<.42;
            if (Launch || Run.State==Night::Phase::Countdown)
            {
                double Age=(Launch ? Run.Clock : fmod(3-Run.Count,1.))+double(I)/SampleHz;
                Mix+=.18*sin(TwoPi*AudioTime*(Launch ? 990 : 660))*exp(-Age*(Launch ? 9 : 18));
            }
        }
        EngineFilter+=.56*(Mix-EngineFilter);
        Buffer[I]=int16(FMath::Clamp(EngineFilter,-1.,1.)*28200);
        AudioTime+=1./SampleHz;
    }
#if WITH_EDITOR
    if(Film)
    {
        TArrayView<const uint8> Bytes(reinterpret_cast<const uint8*>(Buffer.GetData()),Need*2);
        FFileHelper::SaveArrayToFile(Bytes,*AudioPath,&IFileManager::Get(),FILEWRITE_Append);
        CaptureFrame=false;
        return;
    }
#endif
    Wave->QueueAudio(reinterpret_cast<const uint8*>(Buffer.GetData()),Need*2);
}

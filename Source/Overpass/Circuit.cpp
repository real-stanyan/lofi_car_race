#include "Circuit.h"

namespace Night
{
Circuit::Circuit()
{
    TArray<FVector> Points;
    TArray<double> Arc;
    constexpr int N=4096;
    constexpr double Tau=2*UE_DOUBLE_PI;
    for (int I=0;I<=N;++I)
    {
        double T=I*Tau/N;
        double Radius=294+55*cos(3*T-0.2)+31*sin(5*T)+17*cos(2*T);
        FVector P(Radius*sin(T)*1.16,Radius*cos(T)*0.88,4*sin(T*3+0.3)+3.4*sin(T*2-1.45));
        if (I) Length+=(P-Points.Last()).Size();
        Points.Add(P);
        Arc.Add(Length);
    }
    int J=1;
    for (int I=0;I<N;++I)
    {
        double D=I*Length/N;
        while (J<N && Arc[J]<D) ++J;
        Stations.Add(FMath::Lerp(Points[J-1],Points[J],(D-Arc[J-1])/(Arc[J]-Arc[J-1])));
    }
}

FVector Circuit::Pos(double S) const
{
    const double Index=Wrap(S)*Stations.Num()/Length;
    const int A=FMath::FloorToInt(Index);
    return FMath::Lerp(Stations[A%Stations.Num()],Stations[(A+1)%Stations.Num()],Index-A);
}

double Circuit::Bend(double S) const
{
    FVector A=(Pos(S)-Pos(S-6)).GetSafeNormal2D();
    FVector B=(Pos(S+6)-Pos(S)).GetSafeNormal2D();
    return (A^B).Z/6;
}

Frame Circuit::Sample(double S) const
{
    FVector F=(Pos(S+1)-Pos(S-1)).GetSafeNormal();
    FVector R=FQuat(F,FMath::Clamp(-Bend(S)*4.0,-0.09,0.09)).RotateVector((Up^F).GetSafeNormal());
    return {Pos(S),F,R,F^R};
}

Race::Race() { Reset(false); }

void Race::Reset(bool Start)
{
    State=Start ? Phase::Countdown : Phase::Grid;
    Paused=Boosting=Drifting=false;
    Count=3; Clock=LastLine=LastLap=BestLap=Split=Impact=Steer=0;
    Lap=1; Place=Drivers; Hits=0; Fuel=1;
    for (Driver& Car:Cars) Car=Driver();
    Cars[1].S=6.5; Cars[1].Lane=3.1;
    Cars[2].S=17.5; Cars[2].Lane=-3.15;
    Cars[3].S=26.0; Cars[3].Lane=0.7;
}

void Race::Advance(double Dt,const Input& Controls)
{
    if (Paused || State==Phase::Grid || State==Phase::Finished) return;
    if (State==Phase::Countdown)
    {
        Count-=Dt;
        if (Count>0) return;
        State=Phase::Race;
        Dt=-Count;
    }
    while (Dt>1.e-7 && State==Phase::Race)
    {
        double Slice=FMath::Min(Dt,1.0/120.0);
        Step(Slice,Controls);
        Dt-=Slice;
    }
}

void Race::Step(double Dt,const Input& C)
{
    Driver& P=Cars[0];
    Clock+=Dt;
    Impact=FMath::Max(0.,Impact-2.5*Dt);
    Split=FMath::Max(0.,Split-Dt);
    for (Driver& Car:Cars) Car.Contact=FMath::Max(0.,Car.Contact-Dt);
    double Curve=Track.Bend(P.S+5);
    Steer+=(C.Steer-Steer)*(1-exp(-11*Dt));
    Drifting=C.Drift && P.Speed>12 && FMath::Abs(Steer)>0.18;
    Boosting=C.Boost && Fuel>0 && C.Brake<0.1 && !Drifting;
    Fuel=FMath::Clamp(Fuel+Dt*(Boosting ? -0.235 : Drifting ? 0.173 : C.Boost ? 0. : 0.038),0.,1.);
    P.Braking=C.Brake>0.1 || Drifting;
    double Drive=Boosting ? 19 : 10.7*C.Throttle;
    double Drag=1.15+0.00242*P.Speed*P.Speed+(Drifting ? 3.8 : 0.);
    P.Speed=FMath::Clamp(P.Speed+(Drive-Drag-21*C.Brake)*Dt,0.,Boosting ? 77. : FMath::Max(63.,P.Speed-8*Dt));
    // Lateral tyre grip plus gentle steering assistance. Fast corners still push outwards.
    const double Grip=Drifting ? 2.75 : 5.6;
    double Target=Steer*FMath::Min(P.Speed*0.52,Drifting ? 14.0 : 10.8);
    double Pull=FMath::Clamp(-Curve*P.Speed*P.Speed*0.121,-12.,12.);
    P.Slide+=(Target+Pull-P.Slide)*(1-exp(-Dt*Grip));
    P.Lane+=P.Slide*Dt;
    P.Yaw+=(Steer*(Drifting ? 22. : 4.) + P.Slide*0.52 - P.Yaw)*(1-exp(-Dt*8.0));
    constexpr double Limit=Edge-1.08;
    if (FMath::Abs(P.Lane)>Limit)
    {
        double Side=FMath::Sign(P.Lane);
        P.Lane=Side*Limit;
        if (P.Contact<=0 && P.Speed>6)
        {
            P.Speed*=0.74;
            P.Contact=0.63;
            Impact=0.92; ++Hits;
        }
        P.Slide=-Side*FMath::Min(P.Speed*.23,5.0);
    }
    P.S+=sqrt(FMath::Max(0.,P.Speed*P.Speed-P.Slide*P.Slide))*Dt;
    for (int I=1;I<Drivers;++I)
    {
        Driver& A=Cars[I];
        double Bend=Track.Bend(A.S+27);
        double Ideal=44+3.4*I+3.6*sin(Clock*0.55+I*2.27)-FMath::Min(16.,FMath::Abs(Bend)*770.);
        A.Braking=A.Speed>Ideal+1;
        A.Speed+=FMath::Clamp(Ideal-A.Speed,-10.*Dt,(7.2+I*.63)*Dt);
        double Lane=3.45*sin(A.S*.010+I*2.17)+0.76*sin(Clock*.77+I);
        for (int J=0;J<Drivers;++J)
        {
            if (I==J) continue;
            const Driver& Other=Cars[J];
            const double Ahead=Track.Gap(Other.S,A.S);
            if (Ahead>-3 && Ahead<17 && FMath::Abs(A.Lane-Other.Lane)<2.4)
            {
                const double Side=FMath::Abs(Other.Lane)>3 ? -FMath::Sign(Other.Lane) : (A.Lane>=Other.Lane ? 1. : -1.);
                Lane=Other.Lane+Side*3.1;
                if (Ahead>4.6 && Ahead<9 && A.Speed>Other.Speed && FMath::Abs(A.Lane-Other.Lane)<1.95)
                    A.Speed=FMath::Max(Other.Speed,A.Speed-22*Dt);
            }
        }
        A.Slide=FMath::Clamp((Lane-A.Lane)*1.12,-4.5,4.5);
        A.Lane=FMath::Clamp(A.Lane+A.Slide*Dt,-Limit,Limit);
        A.Yaw=A.Slide*1.25;
        A.S+=A.Speed*Dt;
        for (int J=0;J<I;++J)
        {
            Driver& B=Cars[J];
            double Gap=Track.Gap(A.S,B.S), Lat=A.Lane-B.Lane;
            if (FMath::Abs(Gap)>=4.5 || FMath::Abs(Lat)>=1.96) continue;
            if (J==0 && P.Contact<=0)
            {
                Impact=0.68; P.Contact=.46; ++Hits;
            }
            if (4.5-FMath::Abs(Gap)<1.96-FMath::Abs(Lat))
            {
                Driver& Rear=Gap>=0 ? B : A;
                Driver& Front=Gap>=0 ? A : B;
                Front.S+=4.51-FMath::Abs(Gap);
                Rear.Speed=FMath::Min(Rear.Speed,Front.Speed*0.87);
            }
            else
            {
                double Side=Lat>=0 ? 1. : -1.;
                A.Lane=FMath::Clamp(B.Lane+Side*2.,-Limit,Limit);
                B.Lane=A.Lane-Side*2.;
                if (J==0) P.Slide=-Side*2.8;
            }
        }
    }
    Place=1;
    for (int I=1;I<Drivers;++I) if (Cars[I].S>P.S) ++Place;
    if (P.S>=Track.Length*Lap)
    {
        LastLap=Clock-LastLine; LastLine=Clock; Split=3;
        if (BestLap==0 || LastLap<BestLap) BestLap=LastLap;
        if (Lap==Laps)
        {
            State=Phase::Finished;
            Boosting=Drifting=false;
            if (Record==0 || Clock<Record) Record=Clock;
        }
        else ++Lap;
    }
}
}

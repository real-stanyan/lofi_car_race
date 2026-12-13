#include "Geometry.h"

namespace Night
{
static void CityBlocks(const Art& ArtSet,const Circuit& Track)
{
    Paint M,G;
    FRandomStream RNG(310387);
    auto Rand=[&](double A,double B){ return RNG.FRandRange(A,B); };
    // Distant layers have wider blocks of glass. Each tower takes four tiled faces.
    for (int X=-19;X<=19;++X)
    {
        for (int Y=-18;Y<=18;++Y)
        {
            V P(X*46+Rand(-5,5),Y*46+Rand(-5,5),0);
            double Dist=10000,S0=0;
            for (double D=0;D<Track.Length;D+=9)
            {
                double L=(P-Track.Pos(D)).Size2D();
                if (L<Dist) {Dist=L; S0=D;}
            }
            if (Dist>510 || Dist<39 || (Track.Bridge(S0) && Dist<116) || RNG.FRand()<.08) continue;
            if (Track.Wrap(S0+110)<245 && Dist<78) continue;
            double Top=Rand(13,65) + (Rand(0,1)>.83 ? Rand(16,61) : 0);
            if (Dist<68) Top*=.76;
            if (Track.Wrap(S0+44)<245 && Dist<200) Top*=.47;
            double W=Rand(8,18), H=Rand(9,18);
            V R(W,0,0), F(0,H,0);
            double Seed=Rand(2,29);
            Ink Wall=RNG.FRand()<.5 ? 0x120f20 : 0x0b0b16;
            V Base=P-Up*27, Cap=P+Up*Top;
            double Luminance=Rand(.54,1.22);
            for (int K=0; K<4; ++K)
            {
                V A=K<2 ? R : F, B=K<2 ? F : R;
                if (K%2) B=-B;
                M.Fog=Seed;
                M.Quad(Base+B-A,Base+B+A,Cap+B+A,Cap+B-A,Wall,Luminance*(K<2 ? .8 : 1.),
                       round(A.Size()*Rand(1.01,1.48)),round((Top+27)/Rand(2.9,4.3)));
                M.Fog=1;
                for (int I=-1;I<=1;I+=2)
                    M.Panel(P+B*1.004+A*I*.985+Up*(Top-27)*.5,A*.02,Up*(Top+27)*.5,0x100e1c);
                if (Seed<13)
                    for (double Z=Top-11;Z>0;Z-=11.5)
                        M.Panel(P+B*1.005+Up*Z,A,Up*.48,0x141420);
            }
            M.Box(Cap+Up*.45,R*1.005,F*1.005,Up*.46,0x161623,0x0f0e19,0x292439);
            if (Rand(0,1)>.36)
            {
                M.Box(Cap+Up*2.35,R*.64,F*.6,Up*1.5,0x12121b,0x100f1a,0x393850);
                M.Panel(Cap+Up*4,R*.65,F*.62,0x0a0b15);
                if (Seed>16)
                {
                    M.Beam(Cap+Up*4,Cap+Up*10,.14,0x0e0e1c,0x181629);
                    M.Box(Cap+Up*10,R*.014,F*.014,Up*.19,0xff3a32,0xff3a32,0xff453b);
                    G.Panel(Cap+Up*10,V(3,0,0),Up*3,0xff2621,1.8);
                    G.Panel(Cap+Up*10,V(0,3,0),Up*3,0xff2621,1.8);
                }
            }
        }
        if ((X+19)%4==3 || X==19) ArtSet.Finish(M,G);
    }
}

static void Deck(Paint& M, V A,V B,V C,V D,double Thickness)
{
    V Z=Up*Thickness;
    M.Quad(A,B,C,D,0x100d19);
    M.Quad(A,D,D+Z,A+Z,0x1b1829);
    M.Quad(B,C,C+Z,B+Z,0x201c2f);
    M.Quad(A+Z,B+Z,C+Z,D+Z,0x323045);


}

static void Junction(const Frame& T,Paint& M,Paint& G,const Circuit& Track)
{
    // Two sweeping viaducts forming an oculus above the approach.
    auto Clear=[&](V P){
        for (double S=0;S<Track.Length;S+=2.)
            if ((Track.Pos(S)-P).Size2D()<11.5) return false;
        return true;
    };
    auto Loop=[&](double T0,double Span)
    {
        return T.At(29+cos(T0)*(24+Span),1.6+sin(T0)*(19+Span),11+1.7*sin(T0));
    };
    for (int I=0;I<88;++I)
    {
        double A=I*UE_DOUBLE_PI/44,B=(I+1)*UE_DOUBLE_PI/44;
        Deck(M,Loop(A,-5),Loop(A,5),Loop(B,5),Loop(B,-5),2.15);
        for (int K=-1;K<=1;K+=2)
        {
            V Z=T.U*0.75;
            V P=Loop(A,3.2*K), Q=Loop(B,3.2*K);
            M.Quad(P,Q,Q-Z,P-Z,0x171423);
            M.Quad(P-Z,Q-Z,Q-Z-T.R*.28,P-Z-T.R*.28,0x0b0912);
        }
        if (I%11==6 && I!=50 && I!=83 && I!=17)
        {
            V Pos=Loop(A,-4.4)-T.U*.34;
            M.Panel(Pos,T.R*.419,T.F*.38,0xff8858,3.2);
            M.Panel(Pos-T.F*.52,T.R*.396,Up*.107,0xff744e,3.46);
            V Center=Pos-T.F*.5;
            V ToCamera=(T.At(-10,0,1.5)-Center).GetSafeNormal();
            G.Panel(Center+ToCamera*2.75,T.R*3.45,Up*3.36,0xff4922,.576);
        }
        if (I%11==0 && FMath::Abs(sin(A))>.6)
        {
            V P=Loop(A,0);
            if (!Clear(P-T.U*11)) continue;
            M.Box(P-T.U*17,T.F*1.15,T.R*1.4,T.U*17,0x151223,0x0d0b14,0x242239);
            for (int K=-1;K<=1;K+=2)
                {
                    V A0=P-T.U*5;
                    for(int N=1;N<=6;++N)
                    {
                        double H=N*UE_DOUBLE_PI/12.;
                        V Next=P+T.R*K*4*(1.-cos(H))-T.U*(5.-4.74*sin(H));
                        M.Beam(A0,Next,.8,0x161422,0x252238);
                        A0=Next;
                    }
                }
        }
    }
    for (int I=0;I<2;++I)
    {
        double X=65+I*47,Z=9+I*6;
        V P=T.At(X,0,Z),D=(T.R+T.F*(I ? .78 : -.4))*175.;
        Deck(M,P-D-T.F*5,P-D+T.F*5,P+D+T.F*5,P+D-T.F*5,2.);
        for (int K=-1;K<=1;K+=2)
        {
            V A=P+D.GetSafeNormal()*K*23;
            if (!Clear(A)) continue;
            M.Box(A-Up*16,T.F*1.8,T.R*1.5,Up*16,0x141222,0x201c31,0x201e2f);
            M.Beam(A-Up*6,A-T.R*K*5,1.15,0x100e19,0x211d2f);
        }
    }
}

static void Lamp(Paint& M,Paint& G,const Frame& T,double K)
{
    V P=T.At(0,K*6.58,0), Head=T.At(0,K*3.15,7.22);
    M.Beam(P,P+T.U*6.05,.093,0x100f1c,0x40384e);
    M.Beam(P+T.U*6,P+T.U*7.32-T.R*K*1.18,.086,0x12111e,0x302a40);
    M.Beam(P+T.U*7.32-T.R*K*1.18,Head+T.U*.1,.073,0x10101c,0x322e44);
    M.Box(Head,T.F*.37,T.R*.65,T.U*.12,0x231827,0x171320,0x181724);
    M.Panel(Head-T.F*.376-T.U*.064,T.R*.5,T.U*.071,0xff9760,4.4);
    M.Panel(Head-T.U*.13,T.R*.54,T.F*.32,0xffba76,3.5);
    G.Panel(Head-T.F*.42-T.U*.14,T.R*3.24,T.U*3.15,0xff481a,.472);
    G.Panel(Head-T.F*.42-T.U*.14,T.R*1.42,T.U*.76,0xff6527,.78);
    G.Panel(T.At(0,K*2.7,.037),T.F*7,T.R*4.6,0xff8b54,.073);
}

static void DirectionSign(Paint& M,Paint& G,const Frame& T,double K)
{
    V P=T.At(0,0,6.9);
    for (int I=-1;I<=1;I+=2)
        M.Beam(T.At(0,I*6.65,-.1),T.At(0,I*6.65,8.5),.14,0x1c1928,0x292d44);
    M.Beam(P-T.R*7,P+T.R*7,.24,0x181724,0x393348);
    M.Beam(P-T.R*7+Up*1.3,P+T.R*7+Up*1.3,.14,0x171527,0x393348);
    P-=T.F*.32;
    M.Panel(P,T.R*4.48,T.U*1.3,0x99beb3);
    M.Panel(P-T.F*.025,T.R*4.4,T.U*1.23,0x14483f);
    for(int I=-1;I<=1;I++)
    {
        V O=P+T.R*I*2.79-T.F*.06;
        V A=T.R*K*.63, B=T.U*.78;
        M.Quad(O-A-B,O-A*.37-B,O+A*1.0,O+A*.37,0xd1efda,1.25);
        M.Quad(O-A+B,O-A*.37+B,O+A*1.0,O+A*.37,0xd1efda,1.25);
        M.Panel(O+T.U*1.47,T.R*.38,T.U*.08,0xffddac,2.1);
        G.Panel(O+T.U*1.47,T.R*1.36,T.U*.89,0xffb469,.44);
    }
}

// Sodium fixture cantilevered from the underside of the viaduct.
static void UnderpassLight(Paint& M,Paint& G,const Frame& T)
{
    V L=T.At(0,-1.6,6.62);
    V A=T.At(0,-6.65,4.91);
    M.Beam(A-T.U*5.,A,.09,0x0a0a14,0x131220);
    for(int I=1;I<=9;++I)
    {
        double Angle=I*UE_DOUBLE_PI/18.;
        V B=T.At(0,-6.65+1.98*(1.-cos(Angle)),4.91+1.9*sin(Angle));
        M.Beam(A,B,.082,0x100e1a,0x161420);
        A=B;
    }
    M.Beam(A,L+T.U*.205,.065,0x120f1b,0x191523);
    M.Box(L+T.U*.09,T.F*.37,T.R*.42,T.U*.087,0x1a1423,0x0e0c18,0x181522);
    M.Panel(L-T.F*.384,T.R*.292,T.U*.049,0xff6c32,3.4);
    M.Panel(L-T.U*.02,T.R*.293,T.F*.36,0xff8851,3.52);
    G.Panel(L-T.F*.48-T.U*.05,T.R*1.77,T.U*1.64,0xff421b,.919);
    G.Panel(L-T.F*.48-T.U*.05,T.R*.99,T.U*.55,0xff6a34,1.132);
}

// Narrow striped shoulder at the entrance to the interchange.
static void Merge(Paint& M,const Circuit& Track,double S)
{
    for(int I=0;I<92;++I)
    {
        const Frame A=Track.Sample(S+I*.64), B=Track.Sample(S+(I+1)*.64);
        const double Width=FMath::Clamp(FMath::Min(I*.055,(92-I)*.042),0.,1.37);
        M.Quad(A.At(0,-5.54,.013),A.At(0,-5.54+Width,.013),B.At(0,-5.54+Width,.013),B.At(0,-5.54,.013),0x1c1b2c);
        M.Quad(A.At(0,-5.54,.028),A.At(.17,-5.54,.028),A.At(.58,-5.54+Width,.028),A.At(.42,-5.54+Width,.028),0x55536b);
    }
}

static void Road(const Art& Palette,const Circuit& Track)
{
    Paint M,G;
    const int N=FMath::RoundToInt(Track.Length/2);
    const double Step=Track.Length/N;
    for (int I=0;I<N;++I)
    {
        const double S=I*Step;
        const Frame T=Track.Sample(S), B=Track.Sample(S+Step);
        const bool InTube=Track.Tunnel(S), OnBridge=Track.Bridge(S);
        auto Strip=[&](double Y,double H,double W,double Z,Ink ColorId,double Gain=1.)
        {
            M.Quad(T.At(0,Y,H),T.At(0,W,Z),B.At(0,W,Z),B.At(0,Y,H),ColorId,Gain);
        };
        Strip(-6.85,-1.35,6.85,-1.35,0x110f1d);
        Strip(-6.8,0,6.8,0,InTube ? 0x392933 : 0x24243a);
        if (I%12==0) M.Panel(T.At(0,0,.007),T.R*6.3,T.F*.03,0x121320);
        for(int K=-1;K<=1;K+=2)
        {
            if (I%6<2) Strip(K*1.9,.018,K*2.09,.018,InTube ? 0xb4a597 : 0x848499);
            Strip(K*5.56,.018,K*5.72,.018,0xa5a0af);
            Strip(K*5.75,.008,K*6.22,.008,0x161424);
            Strip(K*6.2,-1.35,K*6.2,.23,0x0e0d19);
            Strip(K*6.2,.23,K*6.38,.63,InTube ? 0x503643 : 0x353550);
            Strip(K*6.38,.63,K*6.38,1.04,InTube ? 0x523a44 : 0x303452);
            Strip(K*6.38,1.04,K*6.38,1.12,0x100f20);
            Strip(K*6.38,1.12,K*6.9,1.12,0x4b485f);
            Strip(K*6.9,1.12,K*6.9,-1.35,0x191728);
            if(I%4==0)
            {
                M.Panel(T.At(0,K*6.355,.82),T.F*.041,T.U*.25,0x12101c);
                M.Panel(T.At(0,K*6.34,.87),T.F*.21,T.U*.049,0xffad6d,1.35);
                G.Panel(T.At(0,K*6.31,.87),T.F*.92,T.U*.48,0xff5026,.44);
                M.Panel(T.At(0,K*5.86,.044),T.F*.14,T.R*.08,0xbba786,1.12);
            }
            if (InTube)
            {
                Strip(K*6.8,1.1,K*6.8,5.25,0x392736);
                Strip(K*6.8,5.25,K*4.65,7.26,0x271e2e);
                Strip(K*4.65,7.26,0,7.26,0x1a1423);
                Strip(K*6.73,1.46,K*6.73,1.61,0xd66a43);
                Strip(K*6.73,3.33,K*6.73,3.4,0x10101c);
                if(I%4<3)
                {
                    Strip(K*5.69,6.24,K*5.98,5.95,0xffb074,3.05);
                    G.Panel(T.At(0,K*5.79,5.99),T.F*3.5,T.U*1.89,0xff5825,.45);
                }
                if(I%4==0)
                {
                    M.Beam(T.At(0,K*6.68,1.14),T.At(0,K*6.68,5.28),.085,0x171424,0x201928);
                    M.Beam(T.At(0,K*6.68,5.28),T.At(0,K*4.6,7.23),.085,0x171424,0x201928);
                    G.Panel(T.At(0,K*3.3,.036),T.F*6,T.R*3.9,0xff8352,.114);
                }
            }
            if (OnBridge)
            {
                Strip(K*6.85,2.55,K*6.85,2.83,0x612d3e);
                Strip(K*6.9,9.5,K*6.9,9.98,0x452135);
                Strip(K*6.87,9.36,K*6.87,9.45,0xb15a55);
                if(I%4==0)
                {
                    Frame Next=Track.Sample(S+Step*4);
                    double Z=I%8 ? 1.1 : 9.75;
                    M.Beam(T.At(0,K*6.92,Z),Next.At(0,K*6.92,10.85-Z),.205,0x522334,0x9d4246);
                    M.Beam(T.At(0,K*6.92,.5),T.At(0,K*6.92,9.84),.235,0x582438,0xa85855);
                    if (K==1) M.Beam(T.At(0,-6.92,9.73),T.At(0,6.92,9.73),.23,0x462132,0x964841);
                    M.Panel(T.At(0,K*6.56,2.73),T.R*.14,T.U*.07,0xff3521,4.);
                    G.Panel(T.At(0,K*6.45,2.73),T.R*1.7,T.U*1.7,0xff1b0d,1.);
                }
            }
        }
        if (!InTube && I%12==6 && S>26 && FMath::Abs(S-Track.Length*.53)>23) Lamp(M,G,T,I%24==6 ? -1 : 1);
        if (!InTube && !OnBridge && I%137==91) DirectionSign(M,G,T,Track.Bend(S+70)>0 ? 1. : -1.);
        if (I%80==79 || I==N-1) Palette.Finish(M,G);
    }
    UnderpassLight(M,G,Track.Sample(2.55));
    Merge(M,Track,-23.);
    Merge(M,Track,Track.Length*.53-18.);
    Frame Start=Track.Sample(1.42);
    for(int I=-14;I<14;++I)
        for(int J=0;J<2;++J)
            M.Panel(Start.At(J*.4,(I+.5)*.4,.036),Start.F*.2,Start.R*.2,(I+J)%2 ? 0x898699 : 0x171425);
    Junction(Track.Sample(0),M,G,Track);
    Junction(Track.Sample(Track.Length*.53),M,G,Track);
    Palette.Finish(M,G);
}

UProceduralMeshComponent* BuildCity(const Art& Palette,const Circuit& Track)
{
    CityBlocks(Palette,Track);
    Road(Palette,Track);
    Paint Sky,Glow;
    Sky.Fog=0;
    constexpr double Radius=1250;
    constexpr double Z[]={-600,-130,-10,89,326,770,2600};
    constexpr Ink C[]={0x28203b,0x363550,0x565d7c,0x3b405f,0x282c4b,0x181931,0x0d0c1d};
    auto Ray=[](double A){return V(cos(A),sin(A),0);};
    for (int I=0;I<96;++I)
    {
        V A=Ray(I*UE_DOUBLE_PI/48)*Radius, B=Ray((I+1)*UE_DOUBLE_PI/48)*Radius;
        for(int J=0;J<6;++J)
            Sky.Grad(A+Up*Z[J],B+Up*Z[J],B+Up*Z[J+1],A+Up*Z[J+1],C[J],C[J+1]);
    }
    FRandomStream Stream(777);
    for (int I=0;I<332;++I)
    {
        double A=Stream.FRandRange(0.,6.284);
        V D=Ray(A);
        double Scale=Stream.FRandRange(.15,.76);
        Sky.Panel(D*1200+Up*Stream.FRandRange(128.,820.), (D^Up)*Scale,Up*Scale,0x8790b6);
    }
    return Palette.Finish(Sky,Glow);
}
}

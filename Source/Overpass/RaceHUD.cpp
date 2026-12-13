#include "RaceGame.h"
#include "Engine/Canvas.h"
#include "CanvasItem.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "GameFramework/PlayerController.h"

namespace
{
using namespace Night;
FLinearColor Tint(Ink C,float A=1)
{
    FLinearColor L=FLinearColor::FromSRGBColor(Color(C));
    L.A=A;
    return L;
}
constexpr Ink Ivory=0xfff6e9, Hot=0xff4862, Peach=0xff9974, Ice=0x8de3ed, Dim=0xbcc2d9, NightBlue=0x0c0c1a;

FString Timer(double Seconds)
{
    const int Total=FMath::FloorToInt(Seconds*1000.);
    return FString::Printf(TEXT("%02d:%02d.%03d"),Total/60000,(Total/1000)%60,Total%1000);
}

struct CanvasUI
{
    AHUD* Hud;
    UCanvas* Surface;
    float S,W,H;
    CanvasUI(AHUD* Host,UCanvas* In) : Hud(Host),Surface(In)
    {
        S=FMath::Min(In->SizeX/1440.f,In->SizeY/810.f);
        W=In->SizeX/S;
        H=In->SizeY/S;
    }
    void Rect(float L,float T,float Width,float Height,Ink C,float Alpha=1)
    {
        Hud->DrawRect(Tint(C,Alpha),L*S,T*S,Width*S,Height*S);
    }
    void Stroke(float X,float Y,float A,float B,float Weight,Ink C,float Alpha=1)
    {
        Hud->DrawLine(X*S,Y*S,A*S,B*S,Tint(C,Alpha),Weight*S);
    }
    void Label(const FString& Value,float X,float Y,float Size,Ink C,bool Center=false,const TCHAR* Style=TEXT("Bold"),float Alpha=1)
    {
        auto Font=FSlateFontInfo(GEngine->GetLargeFont(),FMath::Max(7.f,Size*S*.75f),FName(Style));
        FCanvasTextItem Item(FVector2D(X*S,Y*S),FText::FromString(Value),Font,Tint(C,Alpha));
        Item.bCentreX=Center;
        Item.EnableShadow(Tint(0x080810,.83f*Alpha),FVector2D(1.5*S,2*S));
        Surface->DrawItem(Item);
    }
    void Logo(float L,float T)
    {
        // Original seven-row italic wordmark, with a staggered cut through the baseline.
        static constexpr int Rows[][7] = {
            {14,17,17,17,17,17,14},{17,17,17,17,17,10,4},{31,16,16,30,16,16,31},
            {30,17,17,30,20,18,17},{30,17,17,30,16,16,16},{14,17,17,31,17,17,17},
            {15,16,16,14,1,1,30},{15,16,16,14,1,1,30},{14,17,19,21,25,17,14},{30,1,1,14,1,1,30}
        };
        for(int Pass=0;Pass<2;++Pass)
            for(int I=0;I<10;++I)
                for(int R=0;R<7;++R)
                {
                    float X=L+I*56+(6-R)*2.75+(I>=8 ? 17 : 0);
                    float Y=T+R*10+(Pass ? 0 : 5);
                    Ink C=Pass ? (I>=8 ? Hot : Ivory) : (I>=8 ? 0x781833 : 0x41394f);
                    for(int J=0;J<5;++J)
                        if(Rows[I][R] & (16>>J)) Rect(X+J*9,Y,11.75,10.5,C);
                }
    }
    void Map(const Race& Run)
    {
        auto XY=[&](double D){
            V P=Run.Track.Pos(D);
            return FVector2D(139+P.X*.227,H-117-P.Y*.227);
        };
        double Progress=Run.Track.Wrap(Run.Cars[0].S);
        for(int Pass=0;Pass<2;++Pass)
            for(int I=0;I<128;++I)
            {
                const double D=I*Run.Track.Length/128.;
                auto A=XY(D),B=XY(D+Run.Track.Length/128.);
                Stroke(A.X,A.Y,B.X,B.Y,Pass ? 3.3 : 7.9,Pass ? (D<Progress ? Hot : Dim) : NightBlue,.92);
            }
        for(int I=Drivers-1;I>=0;--I)
        {
            auto P=XY(Run.Cars[I].S);
            float R=I ? 3.6f : 6.f;
            Rect(P.X-R-2,P.Y-R-2,2*R+4,2*R+4,NightBlue);
            Rect(P.X-R,P.Y-R,2*R,2*R,I ? Peach : Ivory);
        }
    }
};
}

void AExpressHUD::DrawHUD()
{
    Super::DrawHUD();
    ANightDriver* Pilot=PlayerOwner ? Cast<ANightDriver>(PlayerOwner->GetPawn()) : nullptr;
    if (!Canvas || !Pilot || Canvas->SizeX<16 || Canvas->SizeY<16) return;
    const Race& R=Pilot->Run;
    CanvasUI UI(this,Canvas);
    float W=UI.W,H=UI.H;
    if (Pilot->Clean && !R.Paused && R.State!=Phase::Finished && R.State!=Phase::Countdown) return;

    if (R.State==Phase::Grid)
    {
        UI.Logo(59,58);
        UI.Label(TEXT("环 城 高 速     /     深 夜 竞 速"),64,150,22,Ivory);
        UI.Rect(353,155,2,18,Hot);
        UI.Label(TEXT("2 LAPS    4 CARS"),377,150,20,Dim,false,TEXT("BoldItalic"));
        for(int I=0;I<5;++I)
        {
            float Size=Pilot->Music ? 7+13*FMath::Square(sin(Pilot->Time*4.8+I*5.9)) : 3;
            UI.Rect(W-250+I*6,77-Size,3,Size,Hot);
        }
        UI.Label(Pilot->Music ? TEXT("M   /   LO-FI   ON") : TEXT("M   /   LO-FI   OFF"),W-207,55,18,Ivory);
        float Pulse=.73f+.25f*sin(Pilot->Time*3.);
        UI.Rect(59,H-159,216,55,0x100e1e,.92);
        UI.Rect(59,H-159,6,55,Hot);
        UI.Label(TEXT("ENTER"),83,H-148,28,Ivory,false,TEXT("BoldItalic"));
        UI.Label(TEXT("发车"),189,H-145,22,Ivory);
        UI.Stroke(246,H-139,253,H-131,3,Hot,Pulse);
        UI.Stroke(253,H-131,246,H-123,3,Hot,Pulse);
        UI.Label(TEXT("W S  加速 / 刹车      A D  转向      SPACE  漂移      SHIFT  氮气"),60,H-75,18,Ivory);
        if (R.Record>0)
        {
            UI.Label(TEXT("PERSONAL BEST"),W-244,H-113,16,Peach);
            UI.Label(Timer(R.Record),W-246,H-89,30,Ivory,false,TEXT("BoldItalic"));
        }
        return;
    }
    if (R.Paused || R.State==Phase::Finished)
    {
        UI.Rect(0,0,W,H,NightBlue,.71);
        const float Mid=W*.5, Top=H*.5-175;
        UI.Rect(Mid-41,Top,82,5,Hot);
        if(R.Paused)
        {
            UI.Label(TEXT("PAUSED"),Mid,Top+21,68,Ivory,true,TEXT("BoldItalic"));
            UI.Label(TEXT("已暂停"),Mid,Top+115,22,Peach,true);
            UI.Label(TEXT("P  继续       R  重新开始       TAB  回到起点"),Mid,Top+208,23,Ivory,true);
            UI.Label(TEXT("C  切换视角       H  隐藏界面       M  音乐"),Mid,Top+262,19,Dim,true);
        }
        else
        {
            UI.Label(FString::Printf(TEXT("FINISH   /   P%d"),R.Place),Mid,Top+15,66,Ivory,true,TEXT("BoldItalic"));
            UI.Label(R.Place==1 ? TEXT("冠军") : TEXT("比赛结束"),Mid,Top+102,24,Peach,true);
            UI.Label(Timer(R.Clock),Mid,Top+141,44,Ivory,true,TEXT("BoldItalic"));
            UI.Label(FString(TEXT("最快单圈    "))+Timer(R.BestLap)+TEXT("      个人纪录    ")+Timer(R.Record),Mid,Top+213,20,Dim,true);
            UI.Label(TEXT("ENTER  再跑一场       TAB  回到起点"),Mid,Top+304,22,Ivory,true);
        }
        return;
    }
    if(R.State==Phase::Countdown || R.Clock<.73)
    {
        bool Ready=R.State==Phase::Countdown;
        UI.Label(Ready ? FString::FromInt(FMath::CeilToInt(R.Count)) : FString(TEXT("GO")),W*.5,H*.26,115,Ready ? Ivory : Hot,true,TEXT("BoldItalic"));
        if (Ready) UI.Label(TEXT("按住 W 加速"),W*.5,H*.26+142,21,Ivory,true);
    }
    if (Pilot->Clean) return;
    UI.Rect(48,44,5,72,Hot);
    UI.Label(TEXT("POS"),69,42,17,Peach);
    UI.Label(FString::FromInt(R.Place),67,56,51,Ivory,false,TEXT("BoldItalic"));
    UI.Label(TEXT("/ 4"),104,79,24,Dim,false,TEXT("BoldItalic"));
    UI.Label(TEXT("LAP"),183,42,17,Peach);
    UI.Label(FString::FromInt(R.Lap),181,56,51,Ivory,false,TEXT("BoldItalic"));
    UI.Label(TEXT("/ 2"),218,79,24,Dim,false,TEXT("BoldItalic"));
    UI.Label(TEXT("TIME"),W-250,43,16,Peach);
    UI.Label(Timer(R.Clock),W-252,63,37,Ivory,false,TEXT("BoldItalic"));
    if (R.Split>0) UI.Label(FString(TEXT("单圈   "))+Timer(R.LastLap),W*.5,126,26,Ice,true);
    if (R.Impact>.15) UI.Rect(0,0,W,H,Hot,.134*R.Impact);
    UI.Map(R);
    const int Kph=FMath::RoundToInt(R.Cars[0].Speed*3.6);
    UI.Label(FString::Printf(TEXT("%03d"),Kph),W-296,H-194,86,Ivory,false,TEXT("BoldItalic"));
    UI.Label(TEXT("KM/H"),W-117,H-135,21,Dim,false,TEXT("BoldItalic"));
    UI.Label(R.Drifting ? TEXT("DRIFT") : TEXT("N2O"),W-288,H-74,16,R.Drifting ? Peach : Ice);
    for(int I=0;I<22;++I)
    {
        float A=W-227+I*8.1f;
        UI.Stroke(A,H-56,A+4,H-71,5,(I+.5)<22*R.Fuel ? (R.Boosting ? Ivory : Ice) : 0x4e526d);
    }
}

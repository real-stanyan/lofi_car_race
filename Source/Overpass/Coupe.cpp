#include "Geometry.h"

namespace Night
{
static const V X(1,0,0),Y(0,1,0),Z(0,0,1);
static constexpr Ink Black=0x090812;

static void Wheel(Paint& M, V Hub,double Sign)
{
    auto Ring=[&](int I,double Radius,double Offset)
    {
        double A=I*UE_DOUBLE_PI/12;
        return Hub+V(sin(A)*Radius,Sign*Offset,cos(A)*Radius);
    };
    for (int I=0;I<24;++I)
    {
        int J=I+1;
        M.Quad(Ring(I,.336,-.15),Ring(J,.336,-.15),Ring(J,.336,.14),Ring(I,.336,.14),0x0b0912);
        M.Quad(Ring(I,.336,.14),Ring(J,.336,.14),Ring(J,.239,.156),Ring(I,.239,.156),0x13121d);
        M.Quad(Ring(I,.239,.156),Ring(J,.239,.156),Ring(J,.212,.16),Ring(I,.212,.16),0x777389);
        M.Quad(Ring(I,.212,.16),Ring(J,.212,.16),Ring(J,0,.16),Ring(I,0,.16),I%4==0 ? 0x767188 : Black);
        M.Quad(Ring(I,.05,.168),Ring(J,.05,.168),Ring(J,0,.168),Ring(I,0,.168),0xb2a3a7);
    }
}

static void Plate(Paint& M,double Rear)
{
    V P(Rear-.026,0,.51);
    M.Panel(P,Y*.294,Z*.088,Black);
    M.Panel(P-X*.003,Y*.24,Z*.057,0xd9b8ae,1.1);
    // Stamped plate number 03, drawn in the mesh to stay sharp in replays.
    for (int K=-1;K<=1;K+=2)
    {
        V O=P-X*.006+Y*K*.056;
        M.Panel(O+Y*.026,Y*.007,Z*.04,0x38303b);
        M.Panel(O+Z*.034,Y*.026,Z*.006,0x38303b);
        M.Panel(O-Z*.034,Y*.026,Z*.006,0x38303b);
        if (K<0) M.Panel(O-Y*.026,Y*.007,Z*.04,0x38303b);
        else M.Panel(O,Y*.022,Z*.006,0x38303b);
    }
}

Model BuildCar(const Art& Palette,int Id)
{
    constexpr Ink Colors[][5]={
        {0x151320,0x211f34,0x37344e,0x696782,0x9798b1},
        {0x271827,0x36223b,0x574158,0x83687b,0xddb6a4},
        {0x471527,0x671932,0x962741,0xc3464c,0xfc9867},
        {0x1b1831,0x27294a,0x484a72,0x646889,0x9c9ec4}
    };
    auto [Base,Panel,Face,Line,Flash]=Colors[Id];
    Paint M,G;
    Model Out;
    double Height=Id==1 ? -.085 : Id==3 ? .085 : 0.;
    M.Panel(V(0,0,.024),X*2.24,Y*.91,0x100e1a);
    M.Quad(V(-2.39,-.69,.027),V(-2.39,.69,.027),V(-2.07,.947,.027),V(-2.07,-.947,.027),0x100e19);
    // Profile sections from rear bumper to nose. Flat colour breaks trace the fenders.
    struct Profile { double L,W,H; };
    const Profile Body[]={{-2.22,.865,.865},{-2.08,.956,.902},{-1.52,.997,.92},{-.79,.96,.868},
                          {.6,.944,.84},{1.41,.98,.846},{1.94,.963,.728},{2.24,.865,.59}};
    for (int K=-1;K<=1;K+=2)
    {
        auto Shape=[&](Profile A,int Layer)
        {
            const double W[]={.94,.99,1,1,.973,.884,0};
            const double H[]={.16,.239,.39,.68,.917,1,1.025};
            return V(A.L,A.W*K*W[Layer],A.H*H[Layer]);
        };
        Ink Tones[]={Black,Base,Panel,Base,Face,Panel};
        for (int I=0;I<7;++I)
        {
            Profile A=Body[I], B=Body[I+1];
            for (int J=0;J<6;++J)
            {
                M.Fog=J>2 ? -2. : 1.;
                M.Quad(Shape(A,J),Shape(B,J),Shape(B,J+1),Shape(A,J+1),Tones[J]);
                M.Fog=1;
            }
            M.Beam(Shape(A,5),Shape(B,5),.009,Line,Flash);
            M.Beam(Shape(A,2),Shape(B,2),.01,0x110e1e,Line);
        }
        // Door seam, recessed grip, and thin wheel-arch ink on the side facing the camera.
        M.Panel(V(-.42,.967*K,.739),X*.113,Z*.021,Black);
        M.Panel(V(-.42,.97*K,.75),X*.082,Z*.007,Line);
        M.Beam(V(-.82,.967*K,.86),V(-.8,.969*K,.22),.009,Black,Black);
        for (double L : {-1.43,1.43})
        {
            V Hub(L,1.013*K,.343);
            for (int I=0; I<12; ++I)
            {
                double Angle=I*UE_DOUBLE_PI/12,Next=(I+1)*UE_DOUBLE_PI/12;
                M.Beam(Hub+V(cos(Angle),0,sin(Angle))*.358,Hub+V(cos(Next),0,sin(Next))*.358,.017,Black,Base);
            }
        }
        V A(-1.68,.8*K,.92),B(-.75,.65*K,1.358+Height),C(.34,.624*K,1.349+Height),D(1.25,.816*K,.835);
        M.Quad(A,B,C,D,Face);
        M.Quad(V(-1.36,.81*K,.938),B+V(.074,.017*K,-.048),C+V(-.07,.02*K,-.043),V(1.057,.83*K,.905),0x0e1120);
        M.Beam(B,C,.028,Face,Line);
        M.Beam(B,A,.038,Panel,Face);
        M.Beam(D,C,.025,Face,Line);
        M.Beam(V(-.468,.67*K,1.31+Height),V(-.441,.813*K,.91),.032,Panel,Panel);
        V Mirror(.725,1.046*K,.982);
        M.Beam(Mirror,V(.773,.84*K,.893),.037,Black,Panel);
        M.Box(Mirror,X*.1,Y*.122,Z*.048,Base,Panel,Line);
        M.Panel(Mirror-X*.102,Y*.102,Z*.034,0x262440);
        M.Panel(V(2.244,K*.613,.49),Y*.207,Z*.049,0xfff1d5,3.5);
        G.Panel(V(2.27,K*.613,.49),Y*1.21,Z*.73,0xfff2c6,1.7);
        G.Panel(V(4.6,K*.84,.055),X*4.1,Y*1.7,0xccdeff,.135);
    }
    M.Panel(V(2.24,0,.372),Y*.87,Z*.22,Panel);
    M.Panel(V(2.25,0,.287),Y*.62,Z*.059,Black);
    M.Quad(V(-.75,-.65,1.358+Height),V(-.75,.65,1.358+Height),V(.34,.624,1.349+Height),V(.34,-.624,1.349+Height),Face);
    M.Panel(V(-.734,0,1.36+Height),Y*.637,X*.014,Flash);
    M.Quad(V(.34,.62,1.35+Height),V(.34,-.62,1.35+Height),V(1.265,-.82,.865),V(1.265,.82,.865),0x1b1c31);
    // Tinted hatch glass and thin lines of reflected sky.
    auto Glass=[&](double T,double Side)
    {
        return V(-1.69+.94*T,Side*(.787-.148*T),.937+(.421+Height)*T);
    };
    M.Fog=-1;
    M.Grad(Glass(0,-1),Glass(0,1),Glass(1,1),Glass(1,-1),0x0b0a15,0x191b30);
    M.Fog=1;
    for (int I=1;I<=6;++I)
    {
        double T=.113*I;
        M.Beam(Glass(T,-.979),Glass(T,.979),.004,0x100f1c,0x181223);
    }
    M.Quad(Glass(.84,-.94)+Z*.006,Glass(.84,-.73)+Z*.006,Glass(.957,-.32)+Z*.006,Glass(.957,-.88)+Z*.006,0x464361);
    M.Beam(Glass(.96,-.99),Glass(.96,.99),.009,Black,Line);
    M.Fog=-2;
    M.Panel(V(-2.222,0,.525),Y*.866,Z*.349,Base);
    M.Fog=1;
    M.Quad(V(-2.226,-.865,.286),V(-2.226,-.61,.299),V(-2.226,-.18,.594),V(-2.226,-.855,.61),0x15111f);
    M.Panel(V(-2.227,0,.715),Y*.869,Z*.13,Black);
    M.Panel(V(-2.229,0,.555),Y*.813,Z*.029,Panel);
    M.Panel(V(-2.232,0,.724),Y*.061,Z*.013,Line);
    M.Panel(V(-2.23,0,.333),Y*.871,Z*.055,Panel);
    M.Panel(V(-2.235,0,.217),Y*.851,Z*.081,Black);
    M.Panel(V(-2.24,0,.164),Y*.814,Z*.012,Face);
    M.Panel(V(-2.24,0,.871),Y*.853,Z*.018,Line);
    Plate(M,-2.228);
    for(int K=-1;K<=1;K+=2)
    {
        M.Beam(V(-2.22,.87*K,.16),V(-2.22,.87*K,.854),.01,Black,Face);
        M.Beam(V(-2.22,.876*K,.84),V(-2.08,.947*K,.838),.014,Line,Flash);
        M.Panel(V(-2.237,.618*K,.335),Y*.103,Z*.015,0x9c1f36);
        V Pipe(-2.275,.657*K,.223);
        for (int J=0;J<14;++J)
        {
            auto Point=[&](int I,double R){return Pipe+V(0,sin(I*UE_DOUBLE_PI/7)*R,cos(I*UE_DOUBLE_PI/7)*R);};
            M.Quad(Point(J,.067),Point(J+1,.067),Point(J+1,.048),Point(J,.048),0x494055);
        }
        if (Id!=1)
        {
            M.Box(V(-2.034,.627*K,.962),X*.066,Y*.026,Z*.096,Black,Panel,Base);
            M.Box(V(-2.066,.9*K,1.055),X*.155,Y*.017,Z*.045,Face,Panel,Line);
        }
        auto Lens=[&](double Width,double H,double L,Ink ColorId,double Gain)
        {
            double W=Id==1 ? .455 : .614;
            double Skew=Id==1 ? .027 : .038;
            double O=Id==1 ? .04 : 0.;
            M.Quad(V(L,(W-Width+Skew)*K,.717-H+O),V(L,(W+Width+Skew)*K,.717-H),
                   V(L,(W+Width-Skew)*K,.717+H),V(L,(W-Width-Skew)*K,.717+H+O),ColorId,Gain);
        };
        double W=Id==1 ? .377 : .193;
        Lens(W+.032,.126,-2.24,0x631128,1.2);
        Lens(W+.012,.101,-2.248,0xff0b36,2.7);
        Lens(W-.019,.074,-2.253,0xff5060,4.25);
        Lens(W-.039,.054,-2.258,0xffc0a3,2.6);
        if (Id==1) {
            M.Panel(V(-2.264,0,.802),Y*.181,Z*.048,0xff3548,3.75);
            M.Panel(V(-2.27,0,.818),Y*.133,Z*.016,0xff8480,3.5);
        }
        V Core(-2.283,.62*K,.72);
        G.Panel(Core,Y*.863,Z*.785,0xff092d,.862);
        G.Panel(Core,Y*1.44,Z*.278,0xff2841,.54);
        G.Panel(Core,Y*1.38,Z*1.35,0xfa102f,.184);
        G.Panel(V(-2.68,.63*K,.055),Y*.65,X*1.82,0xff1336,.092);
    }
    if (Id!=1) M.Box(V(-2.05,0,1.053),X*.112,Y*.902,Z*.022,Base,Black,Line);
    Out.Hull=Palette.Finish(M,G);
    Out.Lacquer=Out.Hull->CreateDynamicMaterialInstance(0,Palette.InkMat);
    for(int I=0;I<4;++I)
    {
        double Sign=I%2 ? 1. : -1.;
        Wheel(M,V::ZeroVector,Sign);
        Out.Wheels[I]=Palette.Finish(M,G,Out.Hull);
        Out.Wheels[I]->SetRelativeLocation(V((I<2 ? -1.43 : 1.43),.868*Sign,.343)*100);
    }
    M.Panel(Glass(.076,0)-X*.02,Y*.291,Z*.024,0xff1922,3.6);
    G.Panel(Glass(.076,0)-X*.025,Y*.56,Z*.26,0xff0b19,1.73);
    for(int K=-1;K<=1;K+=2)
        G.Panel(V(-2.29,.62*K,.72),Y*1.55,Z*1.34,0xff0a16,1.22);
    Out.Brake=Palette.Finish(M,G,Out.Hull);
    for(int K=-1;K<=1;K+=2)
    {
        V P(-2.29,.657*K,.223);
        M.Panel(P,Y*.042,Z*.042,0x94dcff,5.3);
        G.Panel(P-X*.06,Y*.58,Z*.59,0x507aff,3.);
        G.Panel(P-X*.63-Z*.153,Y*.42,X*1.75,0x2b79ff,1.72);
    }
    Out.Jet=Palette.Finish(M,G,Out.Hull);
    return Out;
}
}

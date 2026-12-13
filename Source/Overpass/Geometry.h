#pragma once
#include "Circuit.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace Night
{
using V=FVector;
using UV=FVector2D;
using Ink=uint32;

inline FColor Color(Ink C) { return FColor((C>>16)&255,(C>>8)&255,C&255); }

struct Paint
{
    TArray<V> Position;
    TArray<int32> Index;
    TArray<FColor> Colors;
    TArray<UV> Settings, Coord;
    double Fog=1.;

    void Quad(V A,V B,V C,V D, Ink RGB,double Power=1.,double Width=1., double Height=1.)
    {
        int I=Position.Num();
        Position.Append({A*100,B*100,C*100,D*100});
        Index.Append({I,I+1,I+2,I,I+2,I+3});
        FColor Col=Color(RGB);
        Colors.Append({Col,Col,Col,Col});
        UV S(Power,Fog);
        Settings.Append({S,S,S,S});
        Coord.Append({UV(0,0),UV(Width,0),UV(Width,Height),UV(0,Height)});
    }
    void Grad(V A,V B,V C,V D,Ink Bottom,Ink Top)
    {
        Quad(A,B,C,D,Bottom);
        Colors.Last(0)=Colors.Last(1)=Color(Top);
    }
    void Panel(V P,V R,V U,Ink C,double Power=1)
    {
        Quad(P-R-U,P+R-U,P+R+U,P-R+U,C,Power);
    }
    void Box(V P,V X,V Y,V Z,Ink Face,Ink Side,Ink Top)
    {
        Panel(P-X,Y,Z,Face); Panel(P+X,Y,Z,Face);
        Panel(P-Y,X,Z,Side); Panel(P+Y,X,Z,Side);
        Panel(P+Z,X,Y,Top); Panel(P-Z,X,Y,Side);
    }
    void Beam(V A,V B,double Radius,Ink C,Ink EdgeColor)
    {
        V D=(B-A).GetSafeNormal(), X=FMath::Abs(D.Z)>.95 ? V(1,0,0) : (Up^D).GetSafeNormal();
        Box((A+B)*.5,(B-A)*.5,X*Radius,(D^X)*Radius,C,C,EdgeColor);
    }
    void Submit(UProceduralMeshComponent* Mesh,int Slot,UMaterialInterface* Mat)
    {
        if (!Position.Num()) return;
        Mesh->CreateMeshSection(Slot, Position, Index, {}, Settings, Coord, {}, {}, Colors, {}, false);
        Mesh->SetMaterial(Slot,Mat);
    }
};

struct Art
{
    UMaterialInterface *InkMat=nullptr, *GlowMat=nullptr;
    AActor* Owner=nullptr;
    Art(AActor* Actor)
    {
        Owner=Actor;
        InkMat=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Art/M_Ink.M_Ink"));
        GlowMat=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Art/M_Halo.M_Halo"));
        check(InkMat && GlowMat);
    }
    UProceduralMeshComponent* Finish(Paint& Solid,Paint& Glow,USceneComponent* Parent=nullptr) const
    {
        auto* Mesh=NewObject<UProceduralMeshComponent>(Owner,NAME_None,RF_Transient|RF_DuplicateTransient|RF_TextExportTransient);
        Mesh->SetupAttachment(Parent ? Parent : Owner->GetRootComponent());
        Mesh->SetCastShadow(false);
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetCanEverAffectNavigation(false);
        Solid.Submit(Mesh,0,InkMat);
        Glow.Submit(Mesh,1,GlowMat);
        Mesh->RegisterComponent();
        Solid=Paint(); Glow=Paint();
        return Mesh;
    }
};

struct Model
{
    UMaterialInstanceDynamic* Lacquer=nullptr;
    UProceduralMeshComponent* Wheels[4]={};
    UProceduralMeshComponent *Hull=nullptr,*Brake=nullptr,*Jet=nullptr;
};
Model BuildCar(const Art& Palette,int Id);
UProceduralMeshComponent* BuildCity(const Art& Palette,const Circuit& Track);
}

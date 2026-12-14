#include "MarketPlay.h"
#include "TownFigure.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"

bool AMarketHUD::OverClose(float X, float Y) const
{
    return X>=CloseMin.X && Y>=CloseMin.Y && X<=CloseMax.X && Y<=CloseMax.Y;
}

void AMarketHUD::DrawHUD()
{
    Super::DrawHUD();
    auto* Controller = Cast<AMarketController>(PlayerOwner);
    if (!Controller || !Canvas) return;

    const float W=Canvas->SizeX, H=Canvas->SizeY;
    const float Scale = FMath::Max(.45f,FMath::Min(W/1360,H/765));
    const FLinearColor Ink(.010f,.021f,.035f,.93f), Teal(.016f,.13f,.14f,.96f);
    const FLinearColor Gold(1,.65f,.23f), Ivory(1,.94f,.78f), Pale(.70f,.81f,.78f);
    auto* Font=GEngine->GetMediumFont();
    auto Width = [&](const FString& Text, float Size)
    {
        float X,Y;
        GetTextSize(Text,X,Y,Font,Scale*Size);
        return X;
    };
    auto Label = [&](const FString& Text, float X, float Y, float Size, FLinearColor Color)
    {
        DrawText(Text,Color,X-Width(Text,Size)*.5f,Y,Font,Size*Scale);
    };
    auto Diamond = [&](float X, float Y, float Radius)
    {
        for (int Side:{-1,1})
        {
            DrawLine(X,Y-Radius,X+Side*Radius,Y,Gold,1.6f*Scale);
            DrawLine(X,Y+Radius,X+Side*Radius,Y,Gold,1.6f*Scale);
        }
    };
    const float S = Scale;
    const float Margin = 24*S;
    DrawRect(Ink,Margin,Margin,211*S,51*S);
    DrawRect(Gold,Margin,Margin,3*S,51*S);
    Diamond(Margin+26*S,Margin+25*S,11*S);
    Diamond(Margin+26*S,Margin+25*S,5*S);
    Label(TEXT("SUNWELL MARKET"),Margin+119*S,Margin+9*S,1.03f,Gold);
    Label(TEXT("P R I S T O N"),Margin+119*S,Margin+28*S,.75f,Pale);

    if (Controller->Route().Num())
    {
        const FVector Target = Controller->Route().Last()+FVector(0,0,6);
        for (int I=0; I<16; ++I)
        {
            auto Point = [&](int J) { return Project(Target+FVector(29,0,0).RotateAngleAxis(J*22.5f,FVector::UpVector)); };
            FVector A=Point(I),B=Point(I+1);
            if (A.Z>0 && B.Z>0) DrawLine(A.X,A.Y,B.X,B.Y,Ivory,2*S);
        }
    }

    NameBounds.Init();
    ATownGuide* Guide=Controller->Guide();
    if (!Controller->InDialogue())
    {
        if (Guide)
        {
            const FVector Tag = Project(Guide->GetActorLocation()+FVector(0,0,157));
            if (Tag.Z>0 && Controller->LineOfSightTo(Guide))
            {
                const float NameWidth = Width(Guide->DisplayName.ToString(),1.2f)+46*S;
                NameBounds = FBox2D(FVector2D(Tag.X-NameWidth/2,Tag.Y-25*S),FVector2D(Tag.X+NameWidth/2,Tag.Y+8*S));
                DrawRect(Ink,Tag.X-NameWidth/2,Tag.Y-25*S,NameWidth,29*S);
                Label(Guide->DisplayName.ToString(),Tag.X,Tag.Y-22*S,1.2f,Ivory);
                DrawLine(Tag.X-NameWidth/2,Tag.Y+3*S,Tag.X+NameWidth/2,Tag.Y+3*S,Gold,S);
                Diamond(Tag.X,Tag.Y+7*S,4*S);
            }
        }
        if (GetWorld()->GetTimeSeconds()<18)
        {
            const FString Hint=TEXT("Click to move     /     A D to orbit     /     W S to tilt     /     Scroll to zoom     /     N time     /     R rain");
            float Bar=Width(Hint,1.f)+44*S;
            DrawRect(Ink,(W-Bar)/2,H-60*S,Bar,36*S);
            Label(Hint,W*.5f,H-51*S,1.f,Ivory);
        }
        return;
    }

    const float PanelWidth = FMath::Min(W-32*S,640*S);
    const float X=(W-PanelWidth)/2;
    TArray<FString> Words,Lines;
    Guide->Greeting.ToString().ParseIntoArrayWS(Words);
    FString Line;
    for (const auto& Word:Words)
    {
        FString Candidate=Line.IsEmpty()?Word:Line+TEXT(" ")+Word;
        if (!Line.IsEmpty() && Width(Candidate,1.18f)>PanelWidth-64*S)
        {
            Lines.Add(Line);
            Line=Word;
        }
        else Line=Candidate;
    }
    Lines.Add(Line);
    const float Height = (121+Lines.Num()*25)*S;
    const float Y = H-Height-42*S;
    DrawRect(Ink,X,Y,PanelWidth,Height);
    DrawRect(Gold,X,Y,PanelWidth,2*S);
    Diamond(X+30*S,Y+32*S,8*S);
    DrawText(Guide->DisplayName.ToString(),Gold,X+49*S,Y+16*S,Font,1.65f*S);
    for (int I=0; I<Lines.Num(); ++I)
        DrawText(Lines[I],Ivory,X+30*S,Y+(59+25*I)*S,Font,1.18f*S);
    CloseMax=FVector2D(X+PanelWidth-22*S,Y+Height-14*S);
    CloseMin=CloseMax-FVector2D(115*S,35*S);
    float MX=-1, MY=-1;
    Controller->GetMousePosition(MX,MY);
    DrawRect(OverClose(MX,MY)?Gold:Teal,CloseMin.X,CloseMin.Y,115*S,35*S);
    Label(TEXT("Close"),CloseMin.X+57*S,CloseMin.Y+7*S,1.1f,OverClose(MX,MY)?Ink:Ivory);
}

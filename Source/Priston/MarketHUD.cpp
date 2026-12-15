#include "MarketPlay.h"
#include "MarketRoutes.h"
#include "SunwellCast.h"
#include "MarketPortal.h"
#include "MarketSquare.h"
#include "EngineUtils.h"
#include "MarketPlaces.h"
#include "CivicSquare.h"
#include "TownFigure.h"
#include "PristonClimate.h"
#include "Engine/GameInstance.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"

ATownGuide* AMarketHUD::PersonAt(FVector2D Cursor) const
{
    for(const auto& Tag:NameTags)
        if(Tag.Rect.IsInside(Cursor)) return Tag.Owner.Get();
    return nullptr;
}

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
    const FLinearColor Gold(1,.65f,.23f), Ivory(1,.94f,.78f);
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
    const FVector Place=Controller->GetPawn() ? Controller->GetPawn()->GetActorLocation() : FVector::ZeroVector;
    const bool bCivic=CivicSquare::Contains(Place);
    const bool bCollege=CivicSquare::OnCampus(Place);
    const int Room=Controller->Hall();
    if(!Controller->InDialogue())
    {
        DrawRect(Ink,Margin,Margin,211*S,51*S);
        DrawRect(Gold,Margin,Margin,3*S,51*S);
        const auto* Calendar=GetGameInstance()->GetSubsystem<UPristonClimate>()->GetCalendar();
        const float Time=Calendar->Hour;
        const int Minutes=FMath::FloorToInt(Calendar->Hour*60);
        const TCHAR* Names[]={TEXT("Spring"),TEXT("Summer"),TEXT("Autumn"),TEXT("Winter")};
        const FString Date=FString::Printf(TEXT("%s %d   /   %02d:%02d"),Names[int32(Calendar->Season())],
            Calendar->DayOfSeason(),Minutes/60,Minutes%60);
        // Match the gilded hands on the belfry, including fractional hours.
        const FVector2D Pivot(Margin+27*S,Margin+25*S);
        auto Dial=[&](double Turn,float R)
        {
            return Pivot+FVector2D(FMath::Sin(2*UE_DOUBLE_PI*Turn),-FMath::Cos(2*UE_DOUBLE_PI*Turn))*(R*S);
        };
        auto Stroke=[&](FVector2D A,FVector2D B,float Size,FLinearColor Color)
        {
            DrawLine(A.X,A.Y,B.X,B.Y,Color,S*Size);
        };
        for (int K=0;K<48;++K)
            Stroke(Dial(K/48.,15),Dial((K+1)/48.,15),1.f,Gold);
        for (int K=0;K<12;++K)
            Stroke(Dial(K/12.,K%3?13:11),Dial(K/12.,15),1.4f,Gold);
        Stroke(Pivot,Dial(Time/12.,8),2.2f,Gold);
        Stroke(Pivot,Dial(Time,11),1.2f,Ivory);
        const TCHAR* Ward=Room ? MarketPlaces::Name(Room) : bCollege ? TEXT("UNIVERSITY") : bCivic ? TEXT("CIVIC SQUARE") : Place.Y>5850 ? TEXT("LAKE SUNWELL") :
            Place.Y<-5950 ? TEXT("UPPER RIVER") : Place.X>5950 ? TEXT("LINDEN HILL") :
            Place.X<-5950 ? TEXT("ORCHARD WARD") : TEXT("SUNWELL MARKET");
        Label(Ward,Margin+123*S,Margin+7*S,1.01f,Gold);
        Label(Date,Margin+123*S,Margin+26*S,.92f,Ivory);
    }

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

    // A mouse destination uses the ordinary walking path. Re-clicking
    // the ground or pressing Escape cancels the trip at any point.
    PortalBounds.Init();
    HallBounds.Init();
    RouteBounds.Init();
    BankBounds.Init();
    CampusBounds.Init();
    if (!Controller->InDialogue())
    {
        const bool bAtLake=Place.Y>5850 || bCollege;
        Destination=bAtLake ? MarketRoutes::Market : MarketRoutes::Landing;
        float MX=0,MY=0;
        const bool bPointer=Controller->GetMousePosition(MX,MY);
        auto Link=[&](float Top,FBox2D& Bounds,const TCHAR* Text)
        {
            const FVector2D Start(Margin,Top);
            Bounds=FBox2D(Start,Start+FVector2D(211*S,31*S));
            const bool Hover=bPointer && Bounds.IsInside(FVector2D(MX,MY));
            DrawRect(Hover?Teal:Ink,Margin,Top,211*S,31*S);
            DrawRect(Gold,Margin,Top,3*S,31*S);
            Diamond(Margin+27*S,Top+15*S,7*S);
            Label(Text,Margin+123*S,Top+7*S,.98f,Hover?Gold:Ivory);
        };
        if(Room) Link(Margin+54*S,HallBounds,TEXT("Return outside"));
        else
        {
            Link(Margin+54*S,RouteBounds,bAtLake?TEXT("Walk to market"):TEXT("Walk to lake"));
            if(!bCivic) Link(Margin+88*S,BankBounds,TEXT("Walk to bank"));
            if(!bCollege) Link(Margin+(bCivic?88:122)*S,CampusBounds,TEXT("Walk to university"));
            const int Door=MarketPlaces::Nearby(Place);
            const bool ShowInn=Door || Place.Size2D()<4800;
            const float Top=Margin+(bCivic||bCollege?122:156)*S;
            if(ShowInn) Link(Top,HallBounds,Door ? MarketPlaces::Prompt(Door) : TEXT("Walk to tavern"));
            if(!MarketPortal::Near(Place)) Link(Top+(ShowInn?34*S:0),PortalBounds,TEXT("Walk to portal"));
        }
    }
    NameTags.Reset();
    ReplayBounds.Init();
    ATownGuide* Guide=Controller->Guide();
    if (!Controller->InDialogue())
    {
        if(!Room)
        {
            for(TActorIterator<ATownGuide> It(GetWorld());It;++It)
            {
                const FVector At=It->GetActorLocation();
                if(FVector::DistSquared2D(Place,At)>FMath::Square(2350.)) continue;
                const FVector Tag=Project(At+FVector(0,0,It->HasOutfit()?124:153));
                if(Tag.Z<=0 || Tag.Y<40*S || Tag.Y>H-64*S || !Controller->LineOfSightTo(*It)) continue;
                const FString Name=It->DisplayName.ToString();
                const float Span=Width(Name,1.05f)+34*S;
                float X=Tag.X-Span*.5f,Y=Tag.Y-25*S;
                if(X<0 || X+Span>W || (X<Margin+215*S && Y<Margin+224*S)) continue;
                if(MarketPortal::Near(Place) && Y<Margin+85*S && FMath::Abs(Tag.X-W*.5)<240*S) continue;
                FBox2D Rect(FVector2D(X,Y),FVector2D(X+Span,Y+32*S));
                if(NameTags.ContainsByPredicate([&](const FNameTag& A){return A.Rect.Intersect(Rect);})) continue;
                NameTags.Add(FNameTag{*It,Rect});
                DrawRect(Ink,X,Y,Span,27*S);
                DrawRect(Gold,X,Y+26*S,Span,S);
                Label(Name,Tag.X,Y+4*S,1.05f,Ivory);
                Diamond(Tag.X,Y+30*S,4*S);
            }
        }
        if(Controller->MusicNotice()>GetWorld()->GetTimeSeconds())
        {
            TActorIterator<AMarketSquare> Town(GetWorld());
            DrawRect(Ink,W*.5f-95*S,H-67*S,190*S,38*S);
            Label(Town && Town->MusicEnabled() ? TEXT("City music on") : TEXT("City music off"),W*.5f,H-59*S,1.f,Gold);
        }
        else if(!Room && MarketPortal::Near(Place))
        {
            const float X=W*.5f;
            DrawRect(Ink,X-167*S,Margin,334*S,70*S);
            DrawRect(Gold,X-167*S,Margin,334*S,1.5f*S);
            Diamond(X-125*S,Margin+23*S,7*S);
            Diamond(X+125*S,Margin+23*S,7*S);
            Label(TEXT("STARWATER PORTAL"),X,Margin+11*S,1.15f,Gold);
            Label(TEXT("No other cities are linked yet."),X,Margin+40*S,1.f,Ivory);
        }
        else if (GetWorld()->GetTimeSeconds()<18)
        {
            const FString Hint=TEXT("Click to move     /     A D to orbit     /     W S to tilt     /     Scroll to zoom     /     N time     /     F season     /     R rain or snow     /     M music");
            float Bar=Width(Hint,1.f)+44*S;
            DrawRect(Ink,(W-Bar)/2,H-60*S,Bar,36*S);
            Label(Hint,W*.5f,H-51*S,1.f,Ivory);
        }
        return;
    }

    const float PanelWidth = FMath::Min(W-32*S,665*S);
    const float X=(W-PanelWidth)/2;
    TArray<FString> Words,Lines;
    Controller->Line().ToString().ParseIntoArrayWS(Words);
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
    const float Height=(119+Lines.Num()*25)*S;
    const float Y=H-Height-36*S;
    const FLinearColor Edge(.26f,.154f,.064f), Walnut(.019f,.011f,.009f,.965f);
    DrawRect(FLinearColor(0,0,0,.46f),X-5*S,Y-5*S,PanelWidth+10*S,Height+10*S);
    DrawRect(Edge,X,Y,PanelWidth,Height);
    DrawRect(Walnut,X+2*S,Y+2*S,PanelWidth-4*S,Height-4*S);
    DrawRect(Gold,X+18*S,Y,PanelWidth-36*S,1.5f*S);
    for(float End:{X,X+PanelWidth})
        for(float Top:{Y,Y+Height}) Diamond(End,Top,5*S);
    const float Middle=X+PanelWidth*.5f;
    const FString Name=Guide->DisplayName.ToString();
    const FString Trade=SunwellCast::All()[Guide->ResidentIndex].Trade.ToString();
    const float Span=Width(Name,1.48f)+Width(Trade,1.f)+42*S;
    const float Left=Middle-Span*.5f;
    DrawText(Name,Gold,Left,Y+14*S,Font,1.48f*S);
    Diamond(Left+Width(Name,1.48f)+21*S,Y+28*S,4*S);
    DrawText(Trade,Ivory,Left+Width(Name,1.48f)+42*S,Y+20*S,Font,S);
    for(int I=0;I<Lines.Num();++I)
        Label(Lines[I],Middle,Y+(55+25*I)*S,1.18f,Ivory);
    float MX=-1,MY=-1;
    Controller->GetMousePosition(MX,MY);
    auto Button=[&](float Start,const TCHAR* Caption)
    {
        const float Top=Y+Height-49*S;
        FBox2D Box(FVector2D(Start,Top),FVector2D(Start+128*S,Top+34*S));
        const bool Over=Box.IsInside(FVector2D(MX,MY));
        DrawRect(Over?Gold:Edge,Start,Top,128*S,34*S);
        DrawRect(Over?Edge:Ink,Start+S,Top+S,126*S,32*S);
        Label(Caption,Start+64*S,Top+7*S,1.03f,Over?Ivory:Gold);
        return Box;
    };
    ReplayBounds=Button(Middle-134*S,TEXT("Hear again"));
    const FBox2D Close=Button(Middle+6*S,TEXT("Farewell"));
    CloseMin=Close.Min;
    CloseMax=Close.Max;
}

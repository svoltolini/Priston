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
#include "CanvasItem.h"
#include "SceneView.h"
#include "GlobalRenderResources.h"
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

    // Canvas draws relative to the picture. Screen traces still start
    // at the top left of the full viewport, even during a camera blend.
    CanvasOrigin=Canvas->SceneView ? FVector2D(Canvas->SceneView->UnscaledViewRect.Min):FVector2D::ZeroVector;
    FVector2D Screen;
    const bool bPointer=Controller->Pointer(Screen);
    const FVector2D Cursor=bPointer ? LocalPixel(Screen):FVector2D(-1,-1);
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
    LessonButtons.Reset();
    GraphicsButton.Init();
    for(auto& Bounds:ProfileBounds) Bounds.Init();
    auto FinishPointer=[&]()
    {
        if(!bPointer || !Controller->DrawCursorOnCanvas()) return;
        const bool Hover=Controller->InDialogue() ? OverClose(Cursor.X,Cursor.Y) || OverReplay(Cursor) ||
            LessonAt(Cursor)!=EWaylightAction::None :
            OverControl(Cursor);
        DrawPointer(Cursor,S,Hover,Controller->IsInputKeyDown(EKeys::LeftMouseButton));
    };
    const float Margin = 24*S;
    const FVector Place=Controller->GetPawn() ? Controller->GetPawn()->GetActorLocation() : FVector::ZeroVector;
    const bool bCivic=CivicSquare::Contains(Place);
    const bool bCollege=CivicSquare::OnCampus(Place);
    const int Room=Controller->Hall();
    if(!Room && !Controller->InDialogue()) DrawTrail(*Controller,S);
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
        const TCHAR* Ward=Room ? MarketPlaces::Name(Room) : bCollege ? TEXT("UNIVERSITY") : bCivic ? TEXT("CIVIC SQUARE") :
            MarketPortal::InCourt(Place) ? TEXT("STARWATER COURT") : Place.Y>5850 ? TEXT("LAKE SUNWELL") :
            Place.Y<-5950 ? TEXT("UPPER RIVER") : Place.X>5950 ? TEXT("LINDEN HILL") :
            Place.X<-5950 ? TEXT("ORCHARD WARD") : TEXT("SUNWELL MARKET");
        Label(Ward,Margin+123*S,Margin+7*S,1.01f,Gold);
        Label(Date,Margin+123*S,Margin+26*S,.92f,Ivory);
    }

    if(!Controller->InDialogue()) DrawDestination(*Controller,S);

    // A mouse destination uses the ordinary walking path. Re-clicking
    // the ground or pressing Escape cancels the trip at any point.
    MillBounds.Init();
    PortalBounds.Init();
    HallBounds.Init();
    RouteBounds.Init();
    BankBounds.Init();
    CampusBounds.Init();
    if (!Controller->InDialogue())
    {
        const bool bAtLake=Place.Y>5850 || bCollege;
        Destination=bAtLake ? MarketRoutes::Market : MarketRoutes::Landing;
        auto Link=[&](float Top,FBox2D& Bounds,const TCHAR* Text)
        {
            const FVector2D Start(Margin,Top);
            Bounds=FBox2D(Start,Start+FVector2D(211*S,31*S));
            const bool Hover=bPointer && Bounds.IsInside(Cursor);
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
            const float Next=Top+(ShowInn?34*S:0);
            const bool ShowPortal=!MarketPortal::Near(Place);
            if(ShowPortal) Link(Next,PortalBounds,TEXT("Walk to portal"));
            if(FVector::Dist2D(Place,MarketRoutes::Mill)>1050)
                Link(Next+(ShowPortal?34*S:0),MillBounds,TEXT("Walk to mill"));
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
                const auto& Resident=SunwellCast::All()[It->ResidentIndex];
                const bool Service=Resident.Service!=SunwellCast::EService::None;
                const FString Name=It->DisplayName.ToString();
                const float Span=Width(Name,1.13f)+15*S;
                float X=Tag.X-Span*.5f,Y=Tag.Y-25*S;
                if(X<0 || X+Span>W || (X<Margin+215*S && Y<Margin+260*S)) continue;
                if(X+Span>W-Margin-298*S && Y<Margin+(Controller->GraphicsOpen()?274:39)*S) continue;
                if(MarketPortal::Near(Place) && Y<Margin+85*S && FMath::Abs(Tag.X-W*.5)<240*S) continue;
                FBox2D Rect(FVector2D(X,Y),FVector2D(X+Span,Y+32*S));
                if(NameTags.ContainsByPredicate([&](const FNameTag& A){return A.Rect.Intersect(Rect);})) continue;
                NameTags.Add(FNameTag{*It,Rect});
                const float Left=Tag.X-Width(Name,1.13f)*.5f;
                for(int DX:{-1,1}) for(int DY:{-1,1})
                    DrawText(Name,Ink,Left+DX*S,Y+(2+DY)*S,Font,1.13f*S);
                DrawText(Name,Rect.IsInside(Cursor)?Gold:Ivory,Left,Y+2*S,Font,1.13f*S);
                for(int Side:{-1,1})
                    DrawLine(Tag.X+Side*6*S,Y+26*S,Tag.X,Y+32*S,Ink,4*S);
                Diamond(Tag.X,Y+26*S,5*S);
                if(Service && Rect.IsInside(Cursor))
                {
                    const FString Role=Resident.Trade.ToString();
                    const float RoleX=Tag.X-Width(Role,.96f)*.5f;
                    for(int DX:{-1,1}) for(int DY:{-1,1})
                        DrawText(Role,Ink,RoleX+DX*S,Y+(-18+DY)*S,Font,.96f*S);
                    DrawText(Role,Gold,RoleX,Y-18*S,Font,.96f*S);
                }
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
        else if (GetWorld()->GetTimeSeconds()<18 &&
                 !GetGameInstance()->GetSubsystem<UWaylightSession>()->Learned() &&
                 !GetGameInstance()->GetSubsystem<UWaylightSession>()->Bottles())
        {
            const FString Hint=TEXT("Click or hold to move     /     A D to orbit     /     W S to tilt     /     Scroll to zoom     /     N time     /     F season     /     R rain or snow     /     M music");
            float Bar=Width(Hint,1.f)+44*S;
            DrawRect(Ink,(W-Bar)/2,H-60*S,Bar,36*S);
            Label(Hint,W*.5f,H-51*S,1.f,Ivory);
        }
        // Draw after nameplates. The hit test uses these same canvas rectangles.
        const float Right=W-Margin;
        const float Top=Margin;
        const float Left=Right-140*S;
        GraphicsButton=FBox2D(FVector2D(Left,Top),FVector2D(Right,Top+35*S));
        const bool Open=Controller->GraphicsOpen();
        const bool Hot=OverGraphics(Cursor);
        DrawRect(Open||Hot ? Teal : Ink,Left,Top,140*S,35*S);
        DrawRect(Gold,Right-2*S,Top,2*S,35*S);
        DrawRect(Gold,Left+8*S,Top+7*S,22*S,21*S);
        DrawRect(Ink,Left+9*S,Top+8*S,20*S,19*S);
        Label(TEXT("G"),Left+19*S,Top+9*S,.88f,Gold);
        Label(Open ? TEXT("Close") : TEXT("Graphics"),Left+82*S,Top+8*S,1.02f,Hot?Gold:Ivory);
        if(Open)
        {
            const float X=Right-288*S, Y=Top+41*S;
            const FLinearColor Bronze(.30f,.17f,.07f),Walnut(.017f,.012f,.009f,.98f);
            DrawRect(Bronze,X,Y,288*S,232*S);
            DrawRect(Walnut,X+S,Y+S,286*S,230*S);
            DrawRect(Gold,X+15*S,Y,258*S,1.5f*S);
            Diamond(X+26*S,Y+21*S,4*S);
            Diamond(Right-26*S,Y+21*S,4*S);
            Label(TEXT("GRAPHICS QUALITY"),X+144*S,Y+11*S,1.09f,Gold);
            for(int32 I=0;I<PristonGraphics::Count;++I)
            {
                const auto& P=PristonGraphics::Profiles[I];
                const float Row=Y+(43+52*I)*S;
                auto& Box=ProfileBounds[I];
                Box=FBox2D(FVector2D(X+10*S,Row),FVector2D(Right-10*S,Row+48*S));
                const bool Active=Controller->GraphicsChoice()==I, Hover=Box.IsInside(Cursor);
                DrawRect(Active||Hover ? Gold:Bronze,Box.Min.X,Row,268*S,48*S);
                DrawRect(Active ? Teal:Ink,Box.Min.X+S,Row+S,266*S,46*S);
                const float Mark=X+32*S;
                Diamond(Mark,Row+24*S,7*S);
                if(Active) DrawRect(Gold,Mark-3*S,Row+21*S,6*S,6*S);
                DrawText(P.Name,Active||Hover ? Gold:Ivory,X+51*S,Row+4*S,Font,1.05f*S);
                DrawText(P.Description,Ivory,X+51*S,Row+25*S,Font,.84f*S);
                Label(FString::Printf(TEXT("%d%%"),P.Scale),Right-39*S,Row+6*S,.87f,Gold);
            }
            Label(Controller->GraphicsSaved() ? TEXT("Render scale    /    Esc to close") : TEXT("Applied for this session only"),
                X+144*S,Y+205*S,.88f,Ivory);
        }
        if(!Open && !Room) DrawLesson(*Controller,Cursor,S,0);
        FinishPointer();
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
    const bool Service=SunwellCast::All()[Guide->ResidentIndex].Service!=SunwellCast::EService::None;
    const float Height=(119+Lines.Num()*25+(Service?83:0))*S;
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
    if(Service) DrawLesson(*Controller,Cursor,S,Y+Height-139*S);
    auto Button=[&](float Start,const TCHAR* Caption)
    {
        const float Top=Y+Height-49*S;
        FBox2D Box(FVector2D(Start,Top),FVector2D(Start+128*S,Top+34*S));
        const bool Over=Box.IsInside(Cursor);
        DrawRect(Over?Gold:Edge,Start,Top,128*S,34*S);
        DrawRect(Over?Edge:Ink,Start+S,Top+S,126*S,32*S);
        Label(Caption,Start+64*S,Top+7*S,1.03f,Over?Ivory:Gold);
        return Box;
    };
    ReplayBounds=Button(Middle-134*S,TEXT("Hear again"));
    const FBox2D Close=Button(Middle+6*S,TEXT("Farewell"));
    CloseMin=Close.Min;
    CloseMax=Close.Max;
    FinishPointer();
}

int32 AMarketHUD::ProfileAt(FVector2D P) const
{
    for(int32 I=0;I<PristonGraphics::Count;++I)
        if(ProfileBounds[I].bIsValid && ProfileBounds[I].IsInside(P)) return I;
    return INDEX_NONE;
}

bool AMarketHUD::OverControl(FVector2D P) const
{
    if(OverGraphics(P)) return true;
    const auto* Controller=Cast<AMarketController>(PlayerOwner);
    if(Controller && Controller->GraphicsOpen()) return ProfileAt(P)!=INDEX_NONE;
    return LessonAt(P)!=EWaylightAction::None || OverRoute(P) || OverCollege(P) || OverBank(P) || OverMill(P) || OverPortal(P) || OverHall(P) || PersonAt(P);
}

// An ivory compass needle with a bronze setting and a cut lake-glass stone.
// The tip is the sole hotspot. Pressing folds the tail in towards it.
void AMarketHUD::DrawPointer(FVector2D Tip,float Scale,bool Highlight,bool Pressed)
{
    const float S=FMath::Max(.84f,Scale)*(Pressed?.88f:1.f);
    const FLinearColor Edge(.025,.012,.008), Brass(.73,.37,.08), Pearl(1,.93,.69);
    const FLinearColor Glass=Highlight ? FLinearColor(1,.72,.12):FLinearColor(.015,.72,.76);
    auto P=[&](float X,float Y){return Tip+FVector2D(X,Y)*S;};
    auto Tri=[&](FVector2D A,FVector2D B,FVector2D C,FLinearColor Colour)
    {
        FCanvasTriangleItem Part(A,B,C,GWhiteTexture);
        Part.SetColor(Colour);
        Canvas->DrawItem(Part);
    };
    Tri(Tip,P(5,29),P(13,17),Edge);
    Tri(Tip,P(13,19),P(25,14),Edge);
    Tri(P(2,3),P(6,25),P(11,15),Brass);
    Tri(P(2,3),P(11,16),P(21,14),Pearl);
    Tri(P(3,5),P(8,19),P(11,15),Highlight?Glass:Pearl);
    Tri(P(3,5),P(11,15),P(17,14),Brass);
    Tri(P(9,17),P(13,23),P(18,12),Edge);
    Tri(P(9,17),P(16,13),P(19,20),Edge);
    Tri(P(10,16),P(14,22),P(21,27),Edge);
    Tri(P(12,16),P(19,20),P(21,27),Edge);
    Tri(P(13,17),P(18,20),P(20,25),Brass);
    Tri(P(10,16),P(15,13),P(18,18),Glass);
    Tri(P(10,16),P(18,18),P(13,21),Glass*.45f);
    Tri(P(10,16),P(15,13),P(13,16),Pearl);
}

void AMarketHUD::DrawDestination(const AMarketController& Controller,float S)
{
    const double Age=Controller.MarkerAge();
    if(Controller.Route().IsEmpty() && Age>=.66) return;
    const FLinearColor Gold(1,.68,.19), Glass(.15,1,.98), Edge(.02,.04,.05,.83);
    auto Point=[&](FVector Centre,double Radius,double Angle)
    {
        return Project(Centre+FVector(0,0,7)+FVector(Radius,0,0).RotateAngleAxis(Angle,FVector::UpVector));
    };
    struct FMarkStroke { FVector A,B; FLinearColor Tint; float Width; };
    TArray<FMarkStroke,TInlineAllocator<96>> Marks;
    auto Stroke=[&](FVector A,FVector B,FLinearColor Tint,float Width)
    {
        if(A.Z<=0 || B.Z<=0) return;
        Marks.Add({A,B,Tint,Width});
    };
    if(Age>=0 && Age<.66)
    {
        const double T=Age/.66, R=14.+72.*(1.-FMath::Square(1.-T));
        const FVector Centre=Controller.Marker();
        const auto Glow=Glass.CopyWithNewOpacity(1.-T*T);
        for(int I=0;I<48;++I)
            Stroke(Point(Centre,R,I*7.5),Point(Centre,R,(I+1)*7.5),Glow,2.3f-T);
    }
    if(!Controller.Route().IsEmpty())
    {
        const FVector Goal=Controller.Route().Last();
        const double R=30.+2.*FMath::Sin(GetWorld()->GetTimeSeconds()*4.5);
        for(int K=0;K<4;++K)
        {
            const double A=K*90.;
            const FVector Tip=Point(Goal,R-11,A);
            for(int Side:{-1,1}) Stroke(Tip,Point(Goal,R+11,A+Side*15),Gold,2.f);
            for(int I=0;I<8;++I)
                Stroke(Point(Goal,R,A+15+I*7.5),Point(Goal,R,A+22.5+I*7.5),Controller.Steering()?Glass:Gold,1.5f);
        }
    }
    // Draw the complete outline first so adjacent segments meet cleanly.
    for(const auto& M:Marks)
        DrawLine(M.A.X,M.A.Y,M.B.X,M.B.Y,Edge.CopyWithNewOpacity(M.Tint.A*.72f),S*(M.Width+1.7f));
    for(const auto& M:Marks)
        DrawLine(M.A.X,M.A.Y,M.B.X,M.B.Y,M.Tint,S*M.Width);
}

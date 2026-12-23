
#include "MultiplayerSessionSubsystem.h"
#include "OnlineSubsystem.h"
#include "OnlineSessionSettings.h"
#include "Engine/Engine.h"
#include "Engine/World.h"


void printstring(const FString& str)
{
    if (GEngine)
    {
        GEngine->AddOnScreenDebugMessage(
            -1,
            15.0f,
            FColor::Red,
            str
        );
    }
}

UMultiplayerSessionSubsystem::UMultiplayerSessionSubsystem()
{
    CreateServerAfterDestroy = false;
    DestroyServerName = "";
    ServerNameToFind = "";
    MySessionName = FName("Co-Op Adventure session Name");

}

void UMultiplayerSessionSubsystem::Initialize(
    FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);

    IOnlineSubsystem* OnlineSubsystem = IOnlineSubsystem::Get();

    if (!OnlineSubsystem)
    {
        printstring(TEXT("Online Subsystem not found"));
        return;
    }

    FString SubSystemName =
        OnlineSubsystem->GetSubsystemName().ToString();

    printstring(SubSystemName);

    SessionInterface = OnlineSubsystem->GetSessionInterface();

    if (SessionInterface.IsValid())
    {
        SessionInterface->OnCreateSessionCompleteDelegates.AddUObject(
            this,
            &UMultiplayerSessionSubsystem::OnCreateSessionComplete
        );
        SessionInterface->OnDestroySessionCompleteDelegates.AddUObject(this, &UMultiplayerSessionSubsystem::OnDestroySessionComplete);

        printstring(TEXT("Session Interface Initialized"));
        SessionInterface->OnFindSessionsCompleteDelegates.AddUObject(this, &UMultiplayerSessionSubsystem::OnFindSessionsComplete);

        SessionInterface->OnJoinSessionCompleteDelegates.AddUObject(this, &UMultiplayerSessionSubsystem::OnJoinSessionComplete);
    }
    else
    {
        printstring(TEXT("Session Interface is invalid"));
    }
}

void UMultiplayerSessionSubsystem::Deinitialize()
{
   
    if (SessionInterface.IsValid())
    {
        SessionInterface->OnCreateSessionCompleteDelegates.RemoveAll(this);
    }

    Super::Deinitialize();

    UE_LOG(LogTemp, Warning, TEXT("MSS Deinitialized"));
    

    CreateServerAfterDestroy = false;


}

void UMultiplayerSessionSubsystem::createserver(FString ServerName)
{
    printstring(TEXT("Creating session"));

    if (ServerName.IsEmpty())
    {
        printstring(TEXT("Server name cannot be empty"));
        ServerCreateDel.Broadcast(false);

        return;
    }

    if (!SessionInterface.IsValid())
    {
        printstring(TEXT("Session Interface is invalid"));
        return;
    }

   
    FNamedOnlineSession *ExistingSession = SessionInterface->GetNamedSession(MySessionName);
    if (ExistingSession)
    {
        FString Msg = FString::Printf(TEXT("Session with name %s already exists, destroying it."), * MySessionName.ToString());

        printstring(Msg);
        CreateServerAfterDestroy = true;
        DestroyServerName = ServerName;
        SessionInterface->DestroySession(MySessionName);
        return;

    }

    FOnlineSessionSettings SessionSettings;

    SessionSettings.bAllowJoinInProgress = true;
    SessionSettings.bIsDedicated = false;
    SessionSettings.bShouldAdvertise = true;
    SessionSettings.NumPublicConnections = 2;
    SessionSettings.bUseLobbiesIfAvailable = true;
    SessionSettings.bUsesPresence = true;
    SessionSettings.bAllowJoinViaPresence = true;

    IOnlineSubsystem* OnlineSubsystem = IOnlineSubsystem::Get();

    if (!OnlineSubsystem)
    {
        printstring(TEXT("Online Subsystem not found"));
        return;
    }

    SessionSettings.bIsLANMatch = IsLAN;

    SessionSettings.Set(FName("ServerName"), ServerName, EOnlineDataAdvertisementType::ViaOnlineServiceAndPing);

        

    const bool bStarted = SessionInterface->CreateSession(
        0,
        MySessionName,
        SessionSettings
    );

    if (!bStarted)
    {
        printstring(TEXT("CreateSession request failed to start"));
    }
}

void UMultiplayerSessionSubsystem::joinserver(FString ServerName)
{
    printstring(TEXT("joining server"));

    if (ServerName.IsEmpty())
    {
        printstring("Server can not be empty");
        ServerJoinDel.Broadcast(false);
        return;
    }
    SessionSearch = MakeShared<FOnlineSessionSearch>();

     IsLAN = false;
    if (IOnlineSubsystem::Get()->GetSubsystemName() == "NULL")
    {
        IsLAN = true;

    }
    SessionSearch->bIsLanQuery = IsLAN;
    SessionSearch->MaxSearchResults = 9999;
    SessionSearch->QuerySettings.Set(SEARCH_PRESENCE, true, EOnlineComparisonOp::Equals);

    ServerNameToFind = ServerName;


        SessionInterface->FindSessions(0,SessionSearch.ToSharedRef() );

}

void UMultiplayerSessionSubsystem::OnCreateSessionComplete(
    FName SessionName,
    bool WasSuccessful)
{
   printstring(
        FString::Printf(
            TEXT("OnCreateSessionComplete: %s"),
            WasSuccessful ? TEXT("Success") : TEXT("Failed")
        )
    );

   ServerCreateDel.Broadcast(WasSuccessful);

    if (WasSuccessful)
    {
        UWorld* World = GetWorld();

        if (World)
        {
            World->ServerTravel(
                TEXT("/Game/ThirdPerson/Maps/ThirdPersonMap?listen")
            );
        }
    }
  
    
}

void UMultiplayerSessionSubsystem::OnDestroySessionComplete(FName SessionName, bool WasSuccessful)
{  
    FString msg = FString::Printf(TEXT("OnDestroySessioComplte,SessionName:%s,Success:%d"), *SessionName.ToString(), WasSuccessful);
    printstring(msg);

    if (CreateServerAfterDestroy)
    {  
        CreateServerAfterDestroy = false;
        createserver(DestroyServerName);
    }
}

void UMultiplayerSessionSubsystem::OnFindSessionsComplete(bool WasSuccessful)
{   
    if (!WasSuccessful) return;
    if (ServerNameToFind.IsEmpty()) return;

    TArray<FOnlineSessionSearchResult> Results = SessionSearch->SearchResults;
    FOnlineSessionSearchResult CorrectResult ;

    if (Results.Num() > 0)
    {
        FString msg = FString::Printf(TEXT("%d sessions found."),Results.Num());
        printstring(msg);

        for (FOnlineSessionSearchResult& Result : Results)
        {
            if (Result.IsValid())
            {
                FString ServerName = "No Name";

                Result.Session.SessionSettings.Get(FName("SERVER_NAME"), ServerName);


                if (ServerName.Equals(ServerNameToFind))
                {
                    CorrectResult = Result;
                    FString msg2 = FString::Printf(TEXT("Server Name Found With Name: %s"), *ServerName);
                    printstring(msg2);
                    break;
                }
                
            }
        }
        if (CorrectResult.IsValid())
        {
            SessionInterface->JoinSession(0, MySessionName,CorrectResult);

        }
        else
        {
            FString msg2 = FString::Printf(TEXT("Coudnt Found ServerName: %s"), *ServerNameToFind);
            ServerNameToFind = " ";
            ServerJoinDel.Broadcast(false);
        }
    }
    else
    {
        printstring("zero sessions found");
        ServerJoinDel.Broadcast(false);
    }
}

void UMultiplayerSessionSubsystem::OnJoinSessionComplete(FName SessionName, EOnJoinSessionCompleteResult::Type Result)
{  
    ServerJoinDel.Broadcast(Result == EOnJoinSessionCompleteResult::Success);

    if (Result == EOnJoinSessionCompleteResult::Success)
    {
        FString msg = FString::Printf(TEXT("Session joined Successfuly : % s"), *SessionName.ToString());
        printstring(msg);

        FString Address = " ";
        bool Success = SessionInterface->GetResolvedConnectString(MySessionName, Address);

        if (Success)
        {
            printstring(FString::Printf(TEXT("Address: % s"), *Address));
            APlayerController* PlayerController = GetGameInstance()->GetFirstLocalPlayerController();
            if (PlayerController)
            {
                PlayerController->ClientTravel(Address, ETravelType::TRAVEL_Absolute);
            }
        }
        else
        {
            printstring("GetResolvedConnectString Returend false!");

        }
    }
    else
    {
        printstring("onjoinsessioncomplete failed");
    }
}
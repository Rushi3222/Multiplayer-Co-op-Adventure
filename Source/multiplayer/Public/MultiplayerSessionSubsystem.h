
#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Interfaces/OnlineSessionInterface.h"
#include "OnlineSessionSettings.h"
#include "Online/OnlineSessionNames.h"
#include "MultiplayerSessionSubsystem.generated.h"


DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FServerCreateDelegate, bool, WasSuccessful);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FJoinDelegate, bool, WasSuccessful);

UCLASS()
class MULTIPLAYER_API UMultiplayerSessionSubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()

public:

    UMultiplayerSessionSubsystem();

    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;

    UFUNCTION(BlueprintCallable)
    void createserver(FString ServerName);

    UFUNCTION(BlueprintCallable)
    void joinserver(FString ServerName);

private:

    IOnlineSessionPtr SessionInterface;

    void OnCreateSessionComplete(FName SessionName, bool WasSuccessful);
    void OnDestroySessionComplete(FName SessionName, bool WasSuccessful);
    void OnFindSessionsComplete(bool WasSuccessful);
    void OnJoinSessionComplete(FName SessionName, EOnJoinSessionCompleteResult::Type Result);

    bool CreateServerAfterDestroy = false;
    FString DestroyServerName;

    FString ServerNameToFind;
    FName MySessionName;


    bool IsLAN = false;

    TSharedPtr<FOnlineSessionSearch> SessionSearch;
public:
    UPROPERTY(BlueprintAssignable)
    FServerCreateDelegate  ServerCreateDel;

    UPROPERTY(BlueprintAssignable)
    FJoinDelegate  ServerJoinDel;
};

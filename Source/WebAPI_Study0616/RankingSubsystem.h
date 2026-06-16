// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Http.h"
#include "RankingSubsystem.generated.h"

//헤더 3덩이
//1. 모델(구조체)
//2. 콜백(델리게이트)
//3. 클래스 구현

//모델
USTRUCT(BlueprintType)
struct FGameResult
{
	GENERATED_BODY()

    UPROPERTY(BlueprintReadWrite,EditAnywhere)
    int32 Id=0;
    UPROPERTY(BlueprintReadWrite, EditAnywhere)
    FString UserID;
    UPROPERTY(BlueprintReadWrite, EditAnywhere)
    FString UserName;
    UPROPERTY(BlueprintReadWrite, EditAnywhere)
    int32 Score=0;
    UPROPERTY(BlueprintReadWrite, EditAnywhere)
    FString Date; //굳이 Date타입 안씀
};

//콜백
//ADD,UPDATE,DELETE 결과용
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnActionSuccessSignature,bool,bSuccess);
// 전체 랭킹 조회 결과용
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnGetRankingSignature, const TArray<FGameResult>&, RankingList);
// 단일 랭킹 조회
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnGetSingleRankingSignature, bool, bSuccess, const FGameResult&, SingleRanking);

//클래스
UCLASS()
class WEBAPI_STUDY0616_API URankingSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()
public:
    //CRUD 구현
    UFUNCTION(BlueprintCallable, Category = "Ranking")
    void AddGameResult(const FGameResult& NewResult);

    UFUNCTION(BlueprintCallable, Category = "Ranking")
    void GetGameResults();

    UFUNCTION(BlueprintCallable, Category = "Ranking")
    void GetGameResult(int32 targetId);

    UFUNCTION(BlueprintCallable, Category = "Ranking")
    void UpdateGameResult(const FGameResult& NewResult);

    UFUNCTION(BlueprintCallable, Category = "Ranking")
    void DeleteGameResult(int32 targetId);


    UPROPERTY(BlueprintAssignable, Category = "Ranking|Event")
    FOnActionSuccessSignature OnActionCompleted;

    UPROPERTY(BlueprintAssignable, Category = "Ranking|Event")
    FOnGetRankingSignature OnGetRankingCompleted;

    UPROPERTY(BlueprintAssignable, Category = "Ranking|Event")
    FOnGetSingleRankingSignature OnGetSingleRankingCompleted;
private:
    //WebAPI URL
    FString BaseURL = TEXT("https://localhost:7777/api/");

    //FGameResult를 JSON 문자열로 변환하는 함수
    FString MakeJsonFromGameResult(const FGameResult& NewResult);

    //CRUD 응답처리 함수
    void OnAddGameRusultResponse(FHttpRequestPtr Request, FHttpResponsePtr Response, bool bConnectedSuccessfully);
    void OnGetGameRusultsResponse(FHttpRequestPtr Request, FHttpResponsePtr Response, bool bConnectedSuccessfully);
    void OnGetGameRusultResponse(FHttpRequestPtr Request, FHttpResponsePtr Response, bool bConnectedSuccessfully);
    void OnUpdateGameRusultResponse(FHttpRequestPtr Request, FHttpResponsePtr Response, bool bConnectedSuccessfully);
    void OnDeleteGameRusultResponse(FHttpRequestPtr Request, FHttpResponsePtr Response, bool bConnectedSuccessfully);
};

#include "RankingSubsystem.h"
#include "Dom/JsonValue.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"

//전역함수 
//Json을 GameResult로 매핑
static void JsonObjectToGameResult(const TSharedPtr<FJsonObject>& JsonObject, OUT FGameResult& OutReuslt)
{
	if (!JsonObject.IsValid())
	{
		return;
	}
	double ResultValue = -1.0f;
	if (JsonObject->TryGetNumberField(TEXT("Id"), ResultValue))//Id라는 키가 있으면 그 값을 IdValue에 넣음
	{
		OutReuslt.Id = static_cast<int32>(ResultValue);
	}; 

	JsonObject->TryGetStringField(TEXT("UserID"), OutReuslt.UserID);
	JsonObject->TryGetStringField(TEXT("UserName"), OutReuslt.UserName);
	if (JsonObject->TryGetNumberField(TEXT("Score"), ResultValue))
	{
		OutReuslt.Score = static_cast<int32>(ResultValue);
	};
	JsonObject->TryGetStringField(TEXT("Date"), OutReuslt.Date);
	JsonObject->TryGetStringField(TEXT("FixDate"), OutReuslt.FixDate);
}

//FGameResult를 JSON 문자열로 변환하는 함수
static FString MakeJsonFromGameResult(const FGameResult& NewResult)
{
	TSharedRef<FJsonObject> JsonObject = MakeShared<FJsonObject>();

	JsonObject->SetNumberField(TEXT("Id"), (double)NewResult.Id);
	JsonObject->SetStringField(TEXT("UserID"), NewResult.UserID);
	JsonObject->SetStringField(TEXT("UserName"), NewResult.UserName);
	JsonObject->SetNumberField(TEXT("Score"), (double)NewResult.Score);
	JsonObject->SetStringField(TEXT("Date"), NewResult.Date);
	JsonObject->SetStringField(TEXT("FixDate"), NewResult.FixDate);

	//제이슨오브젝트 -> 제이슨문자열로 변환
	FString JsonString;
	TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&JsonString);
	FJsonSerializer::Serialize(JsonObject, Writer);

	return JsonString;
};

void URankingSubsystem::AddGameResult(FGameResult& NewResult)
{
	if (NewResult.Date.IsEmpty())
	{
		NewResult.Date = FDateTime::UtcNow().ToIso8601(); //국제 표준시
	}
	//Json 생성
	FString JsonBody = MakeJsonFromGameResult(NewResult);
	
	//HTTP 요청 객체를 생성
	TSharedRef<IHttpRequest, ESPMode::ThreadSafe> Request = FHttpModule::Get().CreateRequest(); 
	Request->SetURL(BaseURL); //엔드포인트
	Request->SetVerb(TEXT("POST")); //요청 방식
	Request->SetHeader(TEXT("Content-Type"), TEXT("Application/json")); //제이슨 형태로 데이터 보낸다
	Request->SetContentAsString(JsonBody);

	//HTTP 요청 완료시 콜백 설정
	Request->OnProcessRequestComplete().BindUObject(this, &URankingSubsystem::OnAddGameRusultResponse);

	//HTTP 요청 실행
	Request->ProcessRequest();

}

void URankingSubsystem::GetGameResults()
{
	//HTTP 요청 객체를 생성
	TSharedRef<IHttpRequest, ESPMode::ThreadSafe> Request = FHttpModule::Get().CreateRequest();
	Request->SetURL(BaseURL);
	Request->SetVerb(TEXT("GET"));
	Request->SetHeader(TEXT("Content-Type"), TEXT("Application/json"));

	//HTTP 요청 완료시 콜백 설정
	Request->OnProcessRequestComplete().BindUObject(this, &URankingSubsystem::OnGetGameRusultsResponse);

	//HTTP 요청 실행
	Request->ProcessRequest();

}

void URankingSubsystem::GetGameResult(int32 TargetId)
{
	//HTTP 요청 객체를 생성
	TSharedRef<IHttpRequest, ESPMode::ThreadSafe> Request = FHttpModule::Get().CreateRequest();
	FString Url = BaseURL + FString::FromInt(TargetId);
	Request->SetURL(Url);
	Request->SetVerb(TEXT("GET"));
	Request->SetHeader(TEXT("Content-Type"), TEXT("Application/json"));

	//HTTP 요청 완료시 콜백 설정
	Request->OnProcessRequestComplete().BindUObject(this, &URankingSubsystem::OnGetGameRusultResponse);

	//HTTP 요청 실행
	Request->ProcessRequest();
}

void URankingSubsystem::UpdateGameResult(int32 TargetId, FGameResult& NewResult)
{
	if (NewResult.FixDate.IsEmpty())
	{
		NewResult.FixDate = FDateTime::UtcNow().ToIso8601(); //국제 표준시
	}
	//Json 생성
	FString JsonBody = MakeJsonFromGameResult(NewResult);

	//HTTP 요청 객체를 생성
	TSharedRef<IHttpRequest, ESPMode::ThreadSafe> Request = FHttpModule::Get().CreateRequest();
	FString Url = BaseURL + FString::FromInt(TargetId);
	Request->SetURL(Url);
	Request->SetVerb(TEXT("PUT"));
	Request->SetHeader(TEXT("Content-Type"), TEXT("Application/json"));
	Request->SetContentAsString(JsonBody);

	//HTTP 요청 완료시 콜백 설정
	Request->OnProcessRequestComplete().BindUObject(this, &URankingSubsystem::OnUpdateGameRusultResponse);

	//HTTP 요청 실행
	Request->ProcessRequest();
}

void URankingSubsystem::DeleteGameResult(int32 TargetId)
{
	//HTTP 요청 객체를 생성
	TSharedRef<IHttpRequest, ESPMode::ThreadSafe> Request = FHttpModule::Get().CreateRequest();
	FString Url = BaseURL + FString::FromInt(TargetId);
	Request->SetURL(Url);
	Request->SetVerb(TEXT("DELETE"));
	Request->SetHeader(TEXT("Content-Type"), TEXT("Application/json"));

	//HTTP 요청 완료시 콜백 설정
	Request->OnProcessRequestComplete().BindUObject(this, &URankingSubsystem::OnDeleteGameRusultResponse);

	//HTTP 요청 실행
	Request->ProcessRequest();
}

void URankingSubsystem::OnAddGameRusultResponse(FHttpRequestPtr Request, FHttpResponsePtr Response, bool bConnectedSuccessfully)
{
	//통신실패처리
	if (!bConnectedSuccessfully || !Response.IsValid())
	{
		OnAddCompleted.Broadcast(false);
		return;
	}
	
	//서버 응답 문자열 가져오기
	FString ResponseString = Response->GetContentAsString();

	//서버 응답이 true인지 확인
	bool bSuccess = ResponseString.Equals(TEXT("true"),ESearchCase::IgnoreCase);

	OnAddCompleted.Broadcast(bSuccess);
}

void URankingSubsystem::OnGetGameRusultsResponse(FHttpRequestPtr Request, FHttpResponsePtr Response, bool bConnectedSuccessfully)
{
	//Json 데이터로 저장할 변수
	TArray<FGameResult> RankingList;
	
	//통신실패처리
	if (!bConnectedSuccessfully || !Response.IsValid())
	{
		OnGetRankingCompleted.Broadcast(RankingList);
		return;
	}
	
	//응답받은 데이터
	FString ResponseString = Response->GetContentAsString();
	
	//Json 배열을 저장할 변수
	TArray<TSharedPtr<FJsonValue>> JsonArray;
	//제이슨 문자열 읽는 객체 생성
	TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(ResponseString);

	bool bParseSuccess = FJsonSerializer::Deserialize(Reader, JsonArray);

	if (!bParseSuccess)
	{
		//실패시 빈 배열 넣기
		OnGetRankingCompleted.Broadcast(RankingList); 	
		return;
	}
	
	for (TSharedPtr<FJsonValue> JsonValue : JsonArray)
	{
		TSharedPtr<FJsonObject> JsonObject = JsonValue->AsObject();

		FGameResult Result;

		JsonObjectToGameResult(JsonObject,Result);

		RankingList.Add(Result);
	}
	OnGetRankingCompleted.Broadcast(RankingList);
}

void URankingSubsystem::OnGetGameRusultResponse(FHttpRequestPtr Request, FHttpResponsePtr Response, bool bConnectedSuccessfully)
{
	FGameResult Result;
	//통신실패처리
	if (!bConnectedSuccessfully || !Response.IsValid())
	{
		OnGetSingleRankingCompleted.Broadcast(false,Result);
		return;
	}

	//응답받은 데이터
	FString ResponseString = Response->GetContentAsString();

	if (ResponseString.IsEmpty() || ResponseString.Equals(TEXT("null"),ESearchCase::IgnoreCase))
	{
		OnGetSingleRankingCompleted.Broadcast(false, Result);
	}

	TSharedPtr<FJsonObject> JsonObject;

	TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(ResponseString);

	bool bParseSuccess = FJsonSerializer::Deserialize(Reader, JsonObject);

	if (!bParseSuccess)
	{
		//실패시 빈 배열 넣기
		OnGetSingleRankingCompleted.Broadcast(false, Result);
		return;
	}

	JsonObjectToGameResult(JsonObject, Result);
	OnGetSingleRankingCompleted.Broadcast(true, Result);

}

void URankingSubsystem::OnUpdateGameRusultResponse(FHttpRequestPtr Request, FHttpResponsePtr Response, bool bConnectedSuccessfully)
{
	//통신실패처리
	if (!bConnectedSuccessfully || !Response.IsValid())
	{
		OnUpdateCompleted.Broadcast(false);
		return;
	}

	//서버 응답 문자열 가져오기
	FString ResponseString = Response->GetContentAsString();

	//서버 응답이 true인지 확인
	bool bSuccess = ResponseString.Equals(TEXT("true"), ESearchCase::IgnoreCase);

	OnUpdateCompleted.Broadcast(bSuccess);
}

void URankingSubsystem::OnDeleteGameRusultResponse(FHttpRequestPtr Request, FHttpResponsePtr Response, bool bConnectedSuccessfully)
{
	//통신실패처리
	if (!bConnectedSuccessfully || !Response.IsValid())
	{
		OnDeleteCompleted.Broadcast(false);
		return;
	}

	//서버 응답 문자열 가져오기
	FString ResponseString = Response->GetContentAsString(); 

	//서버 응답이 true인지 확인
	bool bSuccess = ResponseString.Equals(TEXT("true"), ESearchCase::IgnoreCase); 

	OnDeleteCompleted.Broadcast(bSuccess);
}

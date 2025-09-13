// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "ViewFrustumColison.generated.h"

class UNiagaraComponent;

UCLASS()
class PHOTO_API UViewFrustumColison : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()
public:
 /**
	* 액터의 단순 충돌 구체가 플레이어의 뷰 프러스텀과 교차하는지 확인합니다.
	* @param WorldContextObject 월드 컨텍스트를 얻기 위한 오브젝트입니다.
	* @param TargetActor 검사할 액터입니다.
	* return 액터의 충돌 구체가 프러스텀 내에 일부라도 있으면 true를 반환합니다.
 */
 UFUNCTION(BlueprintCallable, Category = "Photo|ViewfrustumForActor", meta = (WorldContext ="WorldContextObject"))
 static bool IsActorInFrustum_Simple(const UObject * WorldContextObject, AActor * TargetActor, float EdgePadding);


 /**
     * 여러 에미터를 가진 NiagaraComponent가 프러스텀에 완전히 들어오는지 확인
     * @param WorldContextObject  월드 컨텍스트
     * @param NiagaraComponent    검사할 나이아가라 컴포넌트
     * @param ParticlePositionsDINames  각 에미터의 Position Array DataInterface 이름 배열
     * @param PassRatio           포함 판정 비율 (1.0 = 100%, 0.9 = 90% 이상 성공)
     * @return 모든 에미터가 PassRatio 기준을 만족하면 true
 */
 UFUNCTION(BlueprintCallable, Category = "Photo|ViewFrustumForNiagara", meta = (WorldContext ="WorldContextObject"))
 static bool IsNiagaraFullyInFrustum(const UObject * WorldContextObject, UNiagaraComponent * NiagaraComponent, const TArray<FName>& ParticlePositionsDIName, float PassRatio = 1.0f);

 UFUNCTION(BlueprintCallable, category = "Photo|GridSystem", meta = (WorldContext = "WorldContextObject"))
 static bool PhotoGridCheck_Manual(const UObject* WorldContextObject, AActor* TargetActor, const TArray<FName>& SocketNames, const TArray<FIntPoint>& GridCells);
 UFUNCTION(BlueprintCallable, category = "Photo|GridSystem", meta = (WorldContext = "WorldContextObject"))
 static bool PhotoGridCheck_Auto(const UObject* WorldContextObject, AActor* TargetActor, const TArray<FIntPoint>& GridCells);

};



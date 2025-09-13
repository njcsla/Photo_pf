// Fill out your copyright notice in the Description page of Project Settings.


#include "ViewFrustumColison.h"

#include "Engine/world.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/Actor.h"
#include "GameFramework/PlayerController.h"
#include "SceneView.h"

#include "NiagaraComponent.h"
#include "NiagaraDataInterfaceArray.h"
#include "NiagaraDataInterfaceArrayFloat.h"
#include "NiagaraDataInterfaceArrayFunctionLibrary.h"
#include "Engine/SkeletalMeshSocket.h"

bool UViewFrustumColison::IsActorInFrustum_Simple(
    const UObject * WorldContextObject,
    AActor * TargetActor,
    float EdgePadding)
{
	if (!WorldContextObject || !TargetActor)
	{
		return false;
	}
	const UWorld* World = WorldContextObject->GetWorld();
	if (!World)
	{
		return false;
	}
	
	ULocalPlayer* LocalPlayer = World->GetFirstLocalPlayerFromController();
	if(LocalPlayer != nullptr && LocalPlayer->ViewportClient != nullptr && LocalPlayer->ViewportClient->Viewport)
	{
		FSceneViewFamilyContext ViewFamily(FSceneViewFamily::ConstructionValues(
			LocalPlayer->ViewportClient->Viewport,
			World->Scene,
			LocalPlayer->ViewportClient->EngineShowFlags)
			.SetRealtimeUpdate(true));
		
		FVector ViewLocation;
		FRotator ViewRotation;

		FSceneView* SceneView = LocalPlayer->CalcSceneView(&ViewFamily, ViewLocation, ViewRotation, LocalPlayer->ViewportClient->Viewport);
		if (SceneView)
		{
			const float BaseRadius = TargetActor->GetSimpleCollisionRadius();
			const float Radius = BaseRadius - EdgePadding;
			if (Radius <= 0.0f)
			{
				return false;
			}
			return SceneView->ViewFrustum.IntersectSphere(TargetActor->GetActorLocation(), Radius);
		}
	}
	return false;
}

bool UViewFrustumColison::IsNiagaraFullyInFrustum(
    const UObject* WorldContextObject,
    UNiagaraComponent* NiagaraComponent,
    const TArray<FName>& ParticlePositionsDIName,
    float PassRatio)
{
    if (!WorldContextObject || !NiagaraComponent || ParticlePositionsDIName.Num() == 0)
    {
        return false;
    }
    const UWorld* World = WorldContextObject->GetWorld();
    if (!World) { return false; }

    ULocalPlayer* LocalPlayer = World->GetFirstLocalPlayerFromController();
    if (!LocalPlayer || !LocalPlayer->ViewportClient || !LocalPlayer->ViewportClient->Viewport) { return false; }

    FSceneViewFamilyContext ViewFamily(FSceneViewFamily::ConstructionValues(
        LocalPlayer->ViewportClient->Viewport,
        World->Scene,
        LocalPlayer->ViewportClient->EngineShowFlags)
        .SetRealtimeUpdate(true));

    FVector ViewLocation;
    FRotator ViewRotation;
    FSceneView* SceneView = LocalPlayer->CalcSceneView(&ViewFamily, ViewLocation, ViewRotation, LocalPlayer->ViewportClient->Viewport);

    if (!SceneView) { return false; }

    const FTransform& ComponentTransform = NiagaraComponent->GetComponentTransform();

    // 각 에미터(DataInterface)별로 검사
    for (const FName& ParticlePositionsDIName : ParticlePositionsDIName)
    {
        if (ParticlePositionsDIName.IsNone()) { continue; }

        const TArray<FVector> ParticleLocalPositions = UNiagaraDataInterfaceArrayFunctionLibrary::GetNiagaraArrayPosition(NiagaraComponent, ParticlePositionsDIName);
        if (ParticleLocalPositions.Num() == 0) { return false; }

        int32 InFrustumCount = 0;
        for (const FVector& LocalPosition : ParticleLocalPositions)
        {
            const FVector WorldPosition = ComponentTransform.TransformPosition(LocalPosition);
            if (SceneView->ViewFrustum.IntersectPoint(WorldPosition))
            {
                InFrustumCount++;
            }
        }
        // 이 에미터에서 PassRatio 미만이면 바로 실패
        if (InFrustumCount < ParticleLocalPositions.Num() * PassRatio)
        {
            return false;
        }
    }
    // 모든 에미터가 성공 기준을 만족하면 true
    return true;
}
bool UViewFrustumColison::PhotoGridCheck_Manual(const UObject* WorldContextObject, AActor* TargetActor, const TArray<FName>& SocketNames, const TArray<FIntPoint>& GridCells)
{

	if (!TargetActor || !WorldContextObject || SocketNames.Num() == 0)return false;

    USkeletalMeshComponent* SkeletalMesh = TargetActor->FindComponentByClass<USkeletalMeshComponent>();
	if (!SkeletalMesh)return false;

	UWorld* World = GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::LogAndReturnNull);
	APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
	if (!PC) return false;

	FVector2D ViewportSize;
	World->GetGameViewport()->GetViewportSize(ViewportSize);


   /* 
   if (GEngine)
    {
        GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Yellow, FString::Printf(TEXT("InitialViewportSize: X = % .2f, Y = % .2f"), ViewportSize.X, ViewportSize.Y));
    }
    */


    if(ViewportSize.X <= 0 || ViewportSize.Y <= 0)
    {
        UE_LOG(LogTemp, Warning, TEXT("Viewport size is invalid."));
        return false;
	}

    const float CameraAspectRatio = PC->PlayerCameraManager->GetCameraCachePOV().AspectRatio;
	const float ViewportAspectRatio = ViewportSize.X / ViewportSize.Y;

    int32 MinX, MaxX, MinY, MaxY;
    MinX = 0;
    MaxX = ViewportSize.X;
    MinY = 0;
    MaxY = ViewportSize.Y;

    if(!FMath::IsNearlyEqual(CameraAspectRatio, ViewportAspectRatio))
    {
        
        
        if (ViewportAspectRatio > CameraAspectRatio)
        {
			const int32 RenderedWidth = FMath::RoundToInt(ViewportSize.Y * CameraAspectRatio);
			const int32 BorderWidth = FMath::RoundToInt((ViewportSize.X - RenderedWidth) / 2.0f);
            MinX = BorderWidth;
            MaxX = BorderWidth + RenderedWidth;

        }
        else
        {
			const int32 RenderedHeight = FMath::RoundToInt(ViewportSize.X / CameraAspectRatio);
			const int32 BorderHeight = FMath::RoundToInt((ViewportSize.Y - RenderedHeight) / 2.0f);
            MinY = BorderHeight;
            MaxY = BorderHeight + RenderedHeight;

        }
    }
    const FIntRect RenderedViewRect(MinX, MinY, MaxX, MaxY);

    const int32 GridRows = 4;
	const int32 GridCols = 4;
    const float CellWidth = (float)RenderedViewRect.Width() / GridCols;
    const float CellHeight = (float)RenderedViewRect.Height() / GridRows;

    // 디버그용
    /*
    if (GEngine)
    {
        GEngine->AddOnScreenDebugMessage(1, 30.0f, FColor::Cyan,
            FString::Printf(TEXT("Renderd Rect: Min(X=%d, Y=%d), Max(X=%d, Y=%d)"), 
                RenderedViewRect.Min.X, RenderedViewRect.Min.Y,
                RenderedViewRect.Max.X, RenderedViewRect.Max.Y));
		GEngine->AddOnScreenDebugMessage(2, 30.0f, FColor::Cyan,FString::Printf(TEXT("Cell Size: W=%d, H=%d"), 
			CellWidth, CellHeight));
    }
    */

    for (const FName& SocketName : SocketNames)
    {
		const FVector SocketWorldLocation = SkeletalMesh->GetSocketLocation(SocketName);

        FVector2D ScreenLocation;
        if(!PC->ProjectWorldLocationToScreen(SocketWorldLocation, ScreenLocation))
        {
            UE_LOG(LogTemp, Warning, TEXT("Failed to project socket location to screen."));
            return false;
		}

        if (!RenderedViewRect.Contains(FIntPoint(ScreenLocation.X, ScreenLocation.Y)))
        {
            UE_LOG(LogTemp, Warning, TEXT("Socket %s is not within the rendered view rectangle."), *SocketName.ToString());
            return false;
        }

        const float RelativeX = ScreenLocation.X - RenderedViewRect.Min.X;
        const float RelativeY = ScreenLocation.Y - RenderedViewRect.Min.Y;
        const int32 GridX = FMath::Clamp(FMath::FloorToInt(RelativeX / CellWidth), 0, GridCols- 1);
        const int32 GridY = FMath::Clamp(FMath::FloorToInt(RelativeY / CellHeight), 0,GridRows - 1);

        /*
        if (GEngine)
        {
            GEngine->AddOnScreenDebugMessage(3, 30.0f, FColor::White,
                FString::Printf(TEXT("Socket '%s' is in Grid (%d, %d)"), *SocketName.ToString(), GridX, GridY));

            GEngine->AddOnScreenDebugMessage(4, 30.0f, FColor::White, FString::Printf(TEXT(" ->Screen Pos: (X=%.2f, Y=%.2f)"), ScreenLocation.X, ScreenLocation.Y));
        }
        */

        if (!GridCells.Contains(FIntPoint(GridX, GridY)))
        {
            /*
            if (GEngine)
            {
                GEngine->AddOnScreenDebugMessage(5, 30.0f, FColor::Red, FString::Printf(TEXT(
                    "FAIL! Socket '%s' in Grid (%d, %d) is NOT in the required area."), *SocketName.ToString(),
                    GridX, GridY));
            }
            */

            return false;
		}

    }

	return true;
}



bool UViewFrustumColison::PhotoGridCheck_Auto(const UObject* WorldContextObject, AActor* TargetActor, const TArray<FIntPoint>& GridCells) {
	if (!TargetActor) return false;

	USkeletalMeshComponent* SkeletalMesh = TargetActor->FindComponentByClass<USkeletalMeshComponent>();
	if (!SkeletalMesh)
    {
		UE_LOG(LogTemp, Warning, TEXT("TargetActor does not have a SkeletalMeshComponent."));
		return false;
    }

	USkeletalMesh* SkeletalMeshAsset = SkeletalMesh->GetSkeletalMeshAsset();
    if (!SkeletalMeshAsset)
    {
		UE_LOG(LogTemp, Warning, TEXT("SkeletalMeshAsset is null."));
		return false;
    }

    TArray<FName> SocketsNames;
	const FString SocketPrefix = TEXT("Grid_");

	const int32 TotalSockets = SkeletalMeshAsset->NumSockets();
    for (int32 SocketIndex = 0; SocketIndex < TotalSockets; ++SocketIndex)
    {
        const USkeletalMeshSocket* Socket = SkeletalMeshAsset->GetSocketByIndex(SocketIndex);
        if (Socket->SocketName.ToString().StartsWith(SocketPrefix))
        {
            SocketsNames.Add(Socket->SocketName);
        }
	}

    if (SocketsNames.Num() == 0)
    {
        UE_LOG(LogTemp, Warning, TEXT("No sockets found with the specified prefix."));
        return false;
    }

	return PhotoGridCheck_Manual(WorldContextObject, TargetActor, SocketsNames, GridCells);

}
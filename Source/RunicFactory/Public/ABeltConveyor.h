// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Components/SplineComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "ItemBase.h"
#include "ItemManager.h"
#include "SaveSystem.h"
#include "ABeltConveyor.generated.h"


struct FBeltItem {
	FBeltItem() {}
	FBeltItem(UStaticMesh* mesh, int64 itemID, float distance) : mesh(mesh), itemID(itemID), distance(distance) {}
	int64 itemID;
	float distance;
	UStaticMesh* mesh;
};

UCLASS()
class RUNICFACTORY_API AABeltConveyor : public AActor, public ISaveableActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	AABeltConveyor();

	UFUNCTION(BlueprintCallable, Category = "Belt")
	bool AddItemOnBelt(const FItemBase& item);


	UFUNCTION(BlueprintCallable, Category = "Belt")
	void MoveItemsOnBelt(float deltaTime);

	// Regle speed = TierThroughput[BeltTier-1] * ItemSpacing (ADR-086)
	UFUNCTION(BlueprintCallable, Category = "Belt|Debit")
	void ApplyTierSpeed();

	// Change le tier (clamp 1..3) et recalcule la vitesse tout de suite (ADR-086, Realisation 3)
	UFUNCTION(BlueprintCallable, Category = "Belt|Debit")
	void SetBeltTier(int32 NewTier);

	// Debit theorique actuel en objets/s (speed / ItemSpacing)
	UFUNCTION(BlueprintPure, Category = "Belt|Debit")
	float GetThroughputPerSecond() const;

	UFUNCTION(BlueprintCallable, Category = "Belt")
	void RemoveItemFromBelt(int32 index);

	UFUNCTION(BlueprintCallable, Category = "Belt")
	bool GetItemFromBelt(int32 itemIndex, FItemBase& outItem);

	//UFUNCTION(BlueprintCallable, Category = "Belt")
	//bool GetAndRemoveItemFromBelt(int32 itemIndex, FItemBase& outItem);

	//UFUNCTION(BlueprintCallable, Category = "Belt")


	UFUNCTION(BlueprintCallable, Category = "Belt")
	bool TransferItem(AABeltConveyor* receiver, int32 itemIndex);

	bool ReceiveItem(FBeltItem&& beltItem, FItemBase&& item);

	// Called every frame
	virtual void Tick(float DeltaTime) override;

	// Sauvegarde (ADR-092) : tier + objets du tapis (item, mesh, distance sur la spline)
	virtual void GetSaveData_Implementation(TMap<FName, FString>& OutValues) const override;
	virtual void ApplySaveData_Implementation(const TMap<FName, FString>& InValues) override;

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

	// Retire les instances visuelles des items du tapis quand le belt est detruit (ADR-045)
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

#if WITH_EDITOR
	// Modifier BeltTier (ou le debit) dans le panneau Details pendant le jeu rappelle ApplyTierSpeed
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
#endif

	// La construction est rejouee (changement d'une propriete, deplacement) : les composants du BP sont recrees,
	// il faut reprendre la nouvelle spline (ADR-086, Realisation 3)
	virtual void OnConstruction(const FTransform& Transform) override;


	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	USplineComponent* BeltSpline;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float speed = 10;

	// Debit du tapis (ADR-086) : debit en objets/s = speed / ItemSpacing.
	// Espacement minimal entre deux objets, en uu (centre a centre).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Belt|Debit")
	float ItemSpacing = 118.6f;

	// Tier du convoyeur (1 a 3). Choisit le debit dans TierThroughput.
	// Lecture seule dans Details : on le change uniquement via SetBeltTier (ADR-086, Realisation 4).
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Belt|Debit")
	int32 BeltTier = 1;

	// Debit cible par tier, en objets/s (index 0 = tier 1). GDD : 2 / 4 / 8 (proposition).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Belt|Debit")
	TArray<float> TierThroughput = { 2.f, 4.f, 8.f };

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	UItemManager* itemManager;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 itemIndexToAchieveTheEnd = -1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 MaxItemNbrOnBelt = 1;

	// Echelle des items sur le tapis, independante de l'echelle de la spline (ADR-046)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Belt")
	float ItemScale = 1.f;

	// Decalage vertical des items au-dessus de la spline, en uu (ADR-046)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Belt")
	float ItemHeightOffset = 0.f;

private: 
	// Reprend la spline si BeltSpline est nulle ou perimee (composant recree par RerunConstructionScripts).
	// Renvoie true si le belt a une spline utilisable (au moins 2 points).
	bool EnsureSpline();

	// Transform d'un item a une distance donnee : position et rotation de la spline, sans son echelle
	FTransform GetItemTransformAtDistance(float distance) const;

	TArray<FBeltItem> itemsOnBelt;
	TMap<int64, FItemBase> ItemIndexToItem;
};

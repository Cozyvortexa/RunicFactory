// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Components/SplineComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "ItemBase.h"
#include "ItemManager.h"
#include "ABeltConveyor.generated.h"


struct FBeltItem {
	FBeltItem() {}
	FBeltItem(UStaticMesh* mesh, int64 itemID, float distance) : mesh(mesh), itemID(itemID), distance(distance) {}
	int64 itemID;
	float distance;
	UStaticMesh* mesh;
};

UCLASS()
class RUNICFACTORY_API AABeltConveyor : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	AABeltConveyor();

	UFUNCTION(BlueprintCallable, Category = "Belt")
	bool AddItemOnBelt(const FItemBase& item);


	UFUNCTION(BlueprintCallable, Category = "Belt")
	void MoveItemsOnBelt(float deltaTime);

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

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

	// Retire les instances visuelles des items du tapis quand le belt est detruit (ADR-045)
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;


	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	USplineComponent* BeltSpline;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float speed = 10;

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
	// Transform d'un item a une distance donnee : position et rotation de la spline, sans son echelle
	FTransform GetItemTransformAtDistance(float distance) const;

	TArray<FBeltItem> itemsOnBelt;
	TMap<int64, FItemBase> ItemIndexToItem;
};

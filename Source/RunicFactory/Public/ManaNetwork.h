// Reseau de mana : pylones, generateurs, machines consommatrices (ADR-078).

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Subsystems/WorldSubsystem.h"
#include "UObject/Interface.h"
#include "ManaNetwork.generated.h"

class AManaPylon;
class UManaNetworkSubsystem;
class UStaticMesh;
class UStaticMeshComponent;
class UMaterialInterface;
class USceneComponent;

// Etat d'un reseau (un ensemble de pylones relies entre eux)
USTRUCT(BlueprintType)
struct FManaNetworkStats
{
	GENERATED_BODY()

	// Mana produit par seconde par les generateurs du reseau
	UPROPERTY(BlueprintReadOnly, Category = "Mana")
	float Production = 0.f;

	// Mana demande par seconde par les machines du reseau
	UPROPERTY(BlueprintReadOnly, Category = "Mana")
	float Demand = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "Mana")
	int32 PylonCount = 0;

	// Machines consommatrices raccordees (sans les generateurs)
	UPROPERTY(BlueprintReadOnly, Category = "Mana")
	int32 MachineCount = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Mana")
	int32 GeneratorCount = 0;

	// Reseau coupe (disjoncteur ouvert)
	UPROPERTY(BlueprintReadOnly, Category = "Mana")
	bool bTripped = false;
};

// Interface a implementer en Blueprint par toute machine alimentee par le reseau (BP_BaseFactory).
UINTERFACE(MinimalAPI, Blueprintable)
class UManaConsumer : public UInterface
{
	GENERATED_BODY()
};

class IManaConsumer
{
	GENERATED_BODY()

public:
	// Mana par seconde que la machine veut recevoir maintenant (0 si elle n'a pas besoin de mana)
	UFUNCTION(BlueprintImplementableEvent, BlueprintCallable, Category = "Mana")
	float GetManaDemandPerSecond();

	// Le reseau livre `Amount` mana a la machine (a appliquer comme ReceiveMana)
	UFUNCTION(BlueprintImplementableEvent, BlueprintCallable, Category = "Mana")
	void SupplyMana(float Amount);
};

// Pylone : se relie automatiquement aux pylones voisins et aux machines proches.
UCLASS(Blueprintable)
class RUNICFACTORY_API AManaPylon : public AActor
{
	GENERATED_BODY()

public:
	AManaPylon();

	// Distance maximale de liaison avec un autre pylone (uu)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mana|Pylon", meta = (ClampMin = "0"))
	float LinkRange = 1500.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mana|Pylon", meta = (ClampMin = "0"))
	int32 MaxPylonLinks = 4;

	// Distance maximale pour raccorder une machine ou un generateur (uu)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mana|Pylon", meta = (ClampMin = "0"))
	float MachineRange = 1000.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mana|Pylon", meta = (ClampMin = "0"))
	int32 MaxMachines = 8;

	// Point d'attache des arcs, relatif au pylone
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mana|Liens")
	FVector LinkAnchorOffset = FVector(0.f, 0.f, 200.f);

	// Epaisseur des arcs (uu)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mana|Liens", meta = (ClampMin = "0.1"))
	float LinkThickness = 6.f;

	// Mesh des arcs : un cylindre de 100 uu de haut (par defaut /Engine/BasicShapes/Cylinder)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mana|Liens")
	TObjectPtr<UStaticMesh> LinkMesh;

	// Materiau des arcs quand le reseau fonctionne (violet, ADR GDD : couleur du mana)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mana|Liens")
	TObjectPtr<UMaterialInterface> LinkMaterial;

	// Materiau des arcs quand le disjoncteur a saute (facultatif)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mana|Liens")
	TObjectPtr<UMaterialInterface> LinkMaterialTripped;

	// Disque au sol montrant la portee de liaison entre pylones (materiau translucide a regler en Blueprint)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mana|Portee")
	TObjectPtr<UMaterialInterface> LinkRangeMaterial;

	// Disque au sol montrant la portee de raccordement des machines
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mana|Portee")
	TObjectPtr<UMaterialInterface> MachineRangeMaterial;

	// Affiche ou masque les deux disques de portee (pose, panneau du pylone)
	UFUNCTION(BlueprintCallable, Category = "Mana|Portee")
	void SetRangeVisible(bool bVisible);

	UFUNCTION(BlueprintPure, Category = "Mana|Portee")
	bool AreRangesVisible() const { return bRangesVisible; }

	// Pendant la pose (apercu), le pylone ne rejoint pas le reseau et montre ses portees.
	// A appeler avec vrai depuis SetPreviewState et avec faux quand il est pose.
	UFUNCTION(BlueprintCallable, Category = "Mana|Pylon")
	void SetPreviewMode(bool bPreview);

	// Pylones a portee de liaison, liaison active ou non (pour choisir les liens)
	UFUNCTION(BlueprintCallable, Category = "Mana|Liens")
	TArray<AManaPylon*> GetCandidatePylons() const;

	// Vrai si le joueur a interdit le lien avec ce pylone
	UFUNCTION(BlueprintPure, Category = "Mana|Liens")
	bool IsLinkBlocked(const AManaPylon* Other) const;

	// Autorise (false) ou interdit (true) le lien entre ce pylone et un autre ; symetrique
	UFUNCTION(BlueprintCallable, Category = "Mana|Liens")
	void SetLinkBlocked(AManaPylon* Other, bool bBlocked);

	// Vrai si ce pylone est actuellement relie a l'autre
	UFUNCTION(BlueprintPure, Category = "Mana|Liens")
	bool IsLinkedTo(const AManaPylon* Other) const;

	UFUNCTION(BlueprintPure, Category = "Mana|Pylon")
	bool IsTripped() const { return bTripped; }

	// Disjoncteur : relance tout le reseau auquel ce pylone appartient
	UFUNCTION(BlueprintCallable, Category = "Mana|Pylon")
	void ResetBreaker();

	// Coupe tout le reseau (utile pour tester)
	UFUNCTION(BlueprintCallable, Category = "Mana|Pylon")
	void TripBreaker();

	UFUNCTION(BlueprintCallable, Category = "Mana|Pylon")
	FManaNetworkStats GetNetworkStats() const;

	UFUNCTION(BlueprintCallable, Category = "Mana|Pylon")
	TArray<AManaPylon*> GetLinkedPylons() const;

	UFUNCTION(BlueprintCallable, Category = "Mana|Pylon")
	TArray<AActor*> GetConnectedMachines() const;

	// Appele quand le disjoncteur change d'etat
	UFUNCTION(BlueprintImplementableEvent, Category = "Mana|Pylon")
	void OnBreakerChanged(bool bNewTripped);

	// Appele quand les liens ont ete recalcules
	UFUNCTION(BlueprintImplementableEvent, Category = "Mana|Pylon")
	void OnLinksChanged();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	friend class UManaNetworkSubsystem;

	void ApplyTopology(const TArray<AManaPylon*>& NewLinks, const TArray<AActor*>& NewMachines);
	void SetTrippedInternal(bool bNewTripped);
	void RefreshLinkVisuals();
	void ApplyLinkMaterial();
	void RefreshRangeDiscs();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mana|Pylon", meta = (AllowPrivateAccess = "true"))
	bool bTripped = false;

	UPROPERTY()
	TObjectPtr<USceneComponent> Root;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> LinkMeshes;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> LinkRangeDisc;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> MachineRangeDisc;

	bool bRangesVisible = false;
	bool bPreviewMode = false;

	TSet<TWeakObjectPtr<AManaPylon>> BlockedLinks;
	TArray<TWeakObjectPtr<AManaPylon>> LinkedPylons;
	TArray<TWeakObjectPtr<AActor>> ConnectedMachines;
};

// Generateur de mana provisoire (tier 2) : produit ManaPerSecond tant qu'il est actif.
// Se raccorde a un pylone proche comme une machine. Les sous-classes (chaudiere runique...)
// peuvent surcharger GetCurrentOutput pour tenir compte du combustible.
UCLASS(Blueprintable)
class RUNICFACTORY_API AManaGenerator : public AActor
{
	GENERATED_BODY()

public:
	AManaGenerator();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mana|Generateur", meta = (ClampMin = "0"))
	float ManaPerSecond = 300.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mana|Generateur")
	bool bActive = true;

	// Production actuelle en mana par seconde
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Mana|Generateur")
	float GetCurrentOutput();
	virtual float GetCurrentOutput_Implementation();

	// Pendant la pose (apercu), le generateur ne rejoint pas le reseau.
	// A appeler avec vrai depuis SetPreviewState et avec faux quand il est pose.
	UFUNCTION(BlueprintCallable, Category = "Mana|Generateur")
	void SetPreviewMode(bool bPreview);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UPROPERTY()
	TObjectPtr<USceneComponent> Root;

	bool bPreviewMode = false;
};

// Calcule le graphe de pylones et distribue le mana. La topologie n'est recalculee que
// lorsqu'elle change ; l'equilibre production / demande est evalue 5 fois par seconde.
UCLASS()
class RUNICFACTORY_API UManaNetworkSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintPure, Category = "Mana", meta = (WorldContext = "WorldContextObject"))
	static UManaNetworkSubsystem* GetManaNetwork(const UObject* WorldContextObject);

	// A appeler au BeginPlay de chaque machine alimentee (acteur qui implemente ManaConsumer)
	UFUNCTION(BlueprintCallable, Category = "Mana")
	void RegisterMachine(AActor* Machine);

	// A appeler a l'EndPlay de chaque machine
	UFUNCTION(BlueprintCallable, Category = "Mana")
	void UnregisterMachine(AActor* Machine);

	void RegisterPylon(AManaPylon* Pylon);
	void UnregisterPylon(AManaPylon* Pylon);

	UFUNCTION(BlueprintCallable, Category = "Mana")
	void MarkTopologyDirty();

	// Pylone auquel la machine est raccordee (nullptr si aucune)
	UFUNCTION(BlueprintCallable, Category = "Mana")
	AManaPylon* GetPylonOf(AActor* Machine) const;

	UFUNCTION(BlueprintCallable, Category = "Mana")
	FManaNetworkStats GetStatsForPylon(const AManaPylon* Pylon) const;

	// Pylones a portee de liaison d'un pylone (sans tenir compte des liens interdits)
	UFUNCTION(BlueprintCallable, Category = "Mana")
	TArray<AManaPylon*> GetPylonsInRangeOf(const AManaPylon* Pylon) const;

	// Mana par seconde livre a la machine lors de la derniere evaluation (0 si coupee ou non raccordee)
	UFUNCTION(BlueprintCallable, Category = "Mana")
	float GetSupplyRate(AActor* Machine) const;

	// Remet en marche tout le reseau du pylone
	void ResetBreakersOf(AManaPylon* Pylon);

	// Coupe tout le reseau du pylone
	void TripNetworkOf(AManaPylon* Pylon);

	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override
	{
		RETURN_QUICK_DECLARE_CYCLE_STAT(UManaNetworkSubsystem, STATGROUP_Tickables);
	}

private:
	void RebuildTopology();
	void SetNetworkTripped(int32 ComponentIndex, bool bTripped);

	// Delai entre deux evaluations du reseau (s)
	static constexpr float EvaluationInterval = 0.2f;

	TArray<TWeakObjectPtr<AManaPylon>> Pylons;
	TArray<TWeakObjectPtr<AActor>> Machines;

	// Etat issu du dernier recalcul de topologie
	TArray<int32> ComponentOfPylon;               // aligne sur Pylons
	TMap<TWeakObjectPtr<AActor>, int32> PylonIndexOfMachine; // machine -> index dans Pylons
	TArray<FManaNetworkStats> ComponentStats;      // un par reseau
	TMap<TWeakObjectPtr<AActor>, float> LastSupply; // mana/s livre a chaque machine

	float Accumulator = 0.f;
	bool bDirty = true;
};

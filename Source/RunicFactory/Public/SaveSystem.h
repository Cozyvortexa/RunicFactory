// Sauvegarde et chargement de l'usine (ADR-091).

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "UObject/Interface.h"
#include "ItemBase.h"
#include "SaveSystem.generated.h"

class AActor;
class UInventoryComponent;

// Donnees sauvegardees d'un acteur (batiment pose)
USTRUCT(BlueprintType)
struct FSavedActorData
{
	GENERATED_BODY()

	// Identifiant stable dans la sauvegarde (ex. "S00012"), sert aux references entre acteurs (liens de pylones...)
	UPROPERTY(BlueprintReadWrite, Category = "Save")
	FName SaveId;

	// Chemin complet de la classe (ex. /Game/Blueprint/Factory/BP_Forge.BP_Forge_C)
	UPROPERTY(BlueprintReadWrite, Category = "Save")
	FString ClassPath;

	UPROPERTY(BlueprintReadWrite, Category = "Save")
	FTransform Transform;

	// Etat propre de l'acteur, rempli par GetSaveData
	UPROPERTY(BlueprintReadWrite, Category = "Save")
	TMap<FName, FString> Values;
};

// Un fichier de sauvegarde = un slot
UCLASS()
class RUNICFACTORY_API URunicSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	// Version du format ; voir URunicSaveSubsystem::CurrentSaveVersion
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Save")
	int32 SaveVersion = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Save")
	FDateTime Timestamp;

	// Batiments et acteurs sauvegardables
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Save")
	TArray<FSavedActorData> Actors;

	// Donnees du joueur et globales (inventaire, mana, position, tier...), cle -> valeur texte
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Save")
	TMap<FName, FString> GlobalValues;
};

// Interface a implementer en Blueprint (ou en C++) par tout acteur a sauvegarder.
// L'acteur est detruit puis recree a partir de sa classe au chargement.
UINTERFACE(MinimalAPI, Blueprintable)
class USaveableActor : public UInterface
{
	GENERATED_BODY()
};

class ISaveableActor
{
	GENERATED_BODY()

public:
	// Ecrit l'etat propre de l'acteur (recette, stocks, mana...) dans OutValues
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Save")
	void GetSaveData(TMap<FName, FString>& OutValues) const;

	// Reapplique l'etat. Appele apres le BeginPlay de l'acteur recree
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Save")
	void ApplySaveData(const TMap<FName, FString>& InValues);

	// Appele juste avant la capture (facultatif : figer un etat, vider un tampon)
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Save")
	void OnBeforeSave();

	// Appele une fois que TOUS les acteurs sont recrees et ont recu ApplySaveData
	// (resolution des references par FindActorBySaveId : liens de pylones interdits...)
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Save")
	void OnAfterLoad();
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FRunicOnBeforeSave);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FRunicOnSaveFinished, bool, bSuccess);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FRunicOnLoadFinished, bool, bSuccess);

// Sous-systeme de sauvegarde : parcourt les acteurs du monde qui implementent ISaveableActor.
UCLASS()
class RUNICFACTORY_API URunicSaveSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	// Version courante du format de sauvegarde
	static constexpr int32 CurrentSaveVersion = 1;

	UFUNCTION(BlueprintPure, Category = "Save", meta = (WorldContext = "WorldContextObject"))
	static URunicSaveSubsystem* GetSaveSubsystem(const UObject* WorldContextObject);

	UFUNCTION(BlueprintCallable, Category = "Save")
	bool SaveToSlot(const FString& SlotName);

	// Detruit les acteurs sauvegardables du monde et recree ceux du slot
	UFUNCTION(BlueprintCallable, Category = "Save")
	bool LoadFromSlot(const FString& SlotName);

	UFUNCTION(BlueprintCallable, Category = "Save")
	bool DoesSaveExist(const FString& SlotName) const;

	UFUNCTION(BlueprintCallable, Category = "Save")
	bool DeleteSlot(const FString& SlotName);

	// Date et version d'un slot (faux si absent)
	UFUNCTION(BlueprintCallable, Category = "Save")
	bool GetSlotInfo(const FString& SlotName, FDateTime& OutTimestamp, int32& OutVersion) const;

	// Sauvegarde automatique periodique dans Autosave_0 .. Autosave_(SlotCount-1), en rotation
	UFUNCTION(BlueprintCallable, Category = "Save")
	void StartAutosave(float IntervalSeconds, int32 SlotCount = 3);

	UFUNCTION(BlueprintCallable, Category = "Save")
	void StopAutosave();

	// Donnees du joueur / globales : a remplir depuis OnBeforeSave, a relire depuis OnLoadFinished
	UFUNCTION(BlueprintCallable, Category = "Save")
	void SetGlobalValue(FName Key, const FString& Value);

	UFUNCTION(BlueprintCallable, Category = "Save")
	FString GetGlobalValue(FName Key, const FString& DefaultValue) const;

	UFUNCTION(BlueprintCallable, Category = "Save")
	bool HasGlobalValue(FName Key) const;

	// Identifiant d'un acteur dans la sauvegarde en cours de capture ou de chargement (NAME_None sinon)
	UFUNCTION(BlueprintCallable, Category = "Save")
	FName GetSaveIdOf(AActor* Actor) const;

	// Acteur recree correspondant a un identifiant (nullptr si inconnu)
	UFUNCTION(BlueprintCallable, Category = "Save")
	AActor* FindActorBySaveId(FName SaveId) const;

	UFUNCTION(BlueprintPure, Category = "Save")
	bool IsLoading() const { return bIsLoading; }

	// Diffuse au debut de SaveToSlot : le joueur y ecrit ses donnees avec SetGlobalValue
	UPROPERTY(BlueprintAssignable, Category = "Save")
	FRunicOnBeforeSave OnBeforeSave;

	UPROPERTY(BlueprintAssignable, Category = "Save")
	FRunicOnSaveFinished OnSaveFinished;

	// Diffuse a la fin de LoadFromSlot : le joueur y relit ses donnees avec GetGlobalValue
	UPROPERTY(BlueprintAssignable, Category = "Save")
	FRunicOnLoadFinished OnLoadFinished;

	virtual void Deinitialize() override;

private:
	void RunAutosave();

	UPROPERTY()
	TMap<FName, FString> GlobalValues;

	TMap<TWeakObjectPtr<AActor>, FName> ActorToId;
	TMap<FName, TWeakObjectPtr<AActor>> IdToActor;

	FTimerHandle AutosaveTimer;
	int32 AutosaveSlotCount = 3;
	int32 AutosaveNext = 0;
	bool bIsLoading = false;
};

// Conversions valeur <-> texte pour remplir les TMap<FName, FString> depuis les Blueprints
UCLASS()
class RUNICFACTORY_API URunicSaveLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintPure, Category = "Save|Helpers")
	static FString SaveInt(int32 Value);

	UFUNCTION(BlueprintPure, Category = "Save|Helpers")
	static int32 LoadInt(const FString& Text, int32 DefaultValue);

	UFUNCTION(BlueprintPure, Category = "Save|Helpers")
	static FString SaveFloat(float Value);

	UFUNCTION(BlueprintPure, Category = "Save|Helpers")
	static float LoadFloat(const FString& Text, float DefaultValue);

	UFUNCTION(BlueprintPure, Category = "Save|Helpers")
	static FString SaveBool(bool bValue);

	UFUNCTION(BlueprintPure, Category = "Save|Helpers")
	static bool LoadBool(const FString& Text, bool bDefaultValue);

	UFUNCTION(BlueprintPure, Category = "Save|Helpers")
	static FString SaveVector(FVector Value);

	UFUNCTION(BlueprintPure, Category = "Save|Helpers")
	static FVector LoadVector(const FString& Text, FVector DefaultValue);

	// Pile d'objets : "NomItem:Quantite"
	UFUNCTION(BlueprintPure, Category = "Save|Helpers")
	static FString SaveItemStack(FName ItemName, int32 Count);

	UFUNCTION(BlueprintPure, Category = "Save|Helpers")
	static bool LoadItemStack(const FString& Text, FName& OutItemName, int32& OutCount);

	// Liste de textes separes par un point-virgule (a eviter dans les valeurs)
	UFUNCTION(BlueprintPure, Category = "Save|Helpers")
	static FString SaveStringList(const TArray<FString>& Values);

	UFUNCTION(BlueprintPure, Category = "Save|Helpers")
	static TArray<FString> LoadStringList(const FString& Text);

	// Lecture d'une cle dans la map d'un ApplySaveData (valeur par defaut si absente)
	UFUNCTION(BlueprintPure, Category = "Save|Helpers")
	static FString FindValue(const TMap<FName, FString>& Values, FName Key, const FString& DefaultValue);

	// Inventaire (coffre...) -> "Item:Qte;Item:Qte;..." : une entree par slot, dans l'ordre, vide si le slot est vide (ADR-095)
	UFUNCTION(BlueprintCallable, Category = "Save|Helpers")
	static FString SaveInventoryToText(const UInventoryComponent* Inventory);

	// Vide l'inventaire puis restaure chaque slot a son index depuis le texte de SaveInventoryToText
	UFUNCTION(BlueprintCallable, Category = "Save|Helpers")
	static void LoadInventoryFromText(UInventoryComponent* Inventory, const FString& Text);

	// Memes conversions sur un tableau de slots (sans composant)
	UFUNCTION(BlueprintCallable, Category = "Save|Helpers")
	static FString SaveSlotsToText(const TArray<FInventorySlot>& Slots);

	// Remplit Slots (taille conservee, agrandie si le texte est plus long) : slots vides si entree vide ou item inconnu
	UFUNCTION(BlueprintCallable, Category = "Save|Helpers")
	static void LoadSlotsFromText(const FString& Text, UPARAM(ref) TArray<FInventorySlot>& Slots);

	// Reconstruit un slot a partir d'un nom d'item (ligne de DT_Items). Faux si l'item est inconnu
	UFUNCTION(BlueprintCallable, Category = "Save|Helpers")
	static bool MakeSlotFromItemName(FName ItemName, int32 Count, FInventorySlot& OutSlot);
};

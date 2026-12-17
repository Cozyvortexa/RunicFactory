// Sauvegarde et chargement de l'usine (ADR-091).

#include "SaveSystem.h"

#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Engine/DataTable.h"
#include "GameFramework/Actor.h"
#include "Inventory.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/Crc.h"
#include "ManaNetwork.h"
#include "TimerManager.h"

DEFINE_LOG_CATEGORY_STATIC(LogRunicSave, Log, All);

namespace
{
	// En-tete des sauvegardes (ADR-147) : signature, CRC32 et taille des donnees, puis le SaveGame Unreal.
	// Unreal peut planter en deserialisant des octets invalides : on verifie le fichier AVANT de le lui donner.
	constexpr uint8 SaveMagic[4] = { 'R', 'F', 'S', '1' };
	constexpr int32 SaveHeaderSize = 12;

	bool WriteSaveFile(USaveGame* SaveObject, const FString& SlotName)
	{
		TArray<uint8> Payload;
		if (!UGameplayStatics::SaveGameToMemory(SaveObject, Payload) || Payload.Num() == 0)
		{
			return false;
		}
		const uint32 Crc = FCrc::MemCrc32(Payload.GetData(), Payload.Num());
		const int32 Size = Payload.Num();

		TArray<uint8> File;
		File.SetNumUninitialized(SaveHeaderSize + Size);
		FMemory::Memcpy(File.GetData(), SaveMagic, 4);
		FMemory::Memcpy(File.GetData() + 4, &Crc, 4);
		FMemory::Memcpy(File.GetData() + 8, &Size, 4);
		FMemory::Memcpy(File.GetData() + SaveHeaderSize, Payload.GetData(), Size);
		return UGameplayStatics::SaveDataToSlot(File, SlotName, 0);
	}

	// Ancien format (sans en-tete) : signature GVAS au debut, propriete finale "None" + 4 octets nuls a la fin
	bool LooksLikeLegacySave(const TArray<uint8>& File)
	{
		static const uint8 Start[4] = { 'G', 'V', 'A', 'S' };
		static const uint8 End[13] = { 5, 0, 0, 0, 'N', 'o', 'n', 'e', 0, 0, 0, 0, 0 };
		return File.Num() > 32
			&& FMemory::Memcmp(File.GetData(), Start, 4) == 0
			&& FMemory::Memcmp(File.GetData() + File.Num() - 13, End, 13) == 0;
	}

	// nullptr si le fichier est absent, tronque ou corrompu
	URunicSaveGame* ReadSaveFile(const FString& SlotName)
	{
		TArray<uint8> File;
		if (!UGameplayStatics::LoadDataFromSlot(File, SlotName, 0))
		{
			return nullptr;
		}

		if (File.Num() > SaveHeaderSize && FMemory::Memcmp(File.GetData(), SaveMagic, 4) == 0)
		{
			uint32 Crc = 0;
			int32 Size = 0;
			FMemory::Memcpy(&Crc, File.GetData() + 4, 4);
			FMemory::Memcpy(&Size, File.GetData() + 8, 4);
			if (Size != File.Num() - SaveHeaderSize || FCrc::MemCrc32(File.GetData() + SaveHeaderSize, Size) != Crc)
			{
				UE_LOG(LogRunicSave, Error, TEXT("Sauvegarde '%s' corrompue (taille ou somme de controle invalide)."), *SlotName);
				return nullptr;
			}
			File.RemoveAt(0, SaveHeaderSize);
		}
		else if (!LooksLikeLegacySave(File))
		{
			UE_LOG(LogRunicSave, Error, TEXT("Sauvegarde '%s' corrompue (format non reconnu)."), *SlotName);
			return nullptr;
		}

		return Cast<URunicSaveGame>(UGameplayStatics::LoadGameFromMemory(File));
	}

	// Acteurs du monde qui implementent ISaveableActor (hors acteurs enfants, detruits et marques NoSave)
	void CollectSaveableActors(UWorld* World, TArray<AActor*>& OutActors)
	{
		OutActors.Reset();
		if (!World)
		{
			return;
		}
		for (TActorIterator<AActor> It(World); It; ++It)
		{
			AActor* Actor = *It;
			if (!IsValid(Actor) || Actor->GetParentActor() != nullptr || Actor->ActorHasTag(TEXT("NoSave")))
			{
				continue;
			}
			if (Actor->GetClass()->ImplementsInterface(USaveableActor::StaticClass()))
			{
				OutActors.Add(Actor);
			}
		}
	}
}

// ---------------------------------------------------------------------------
// URunicSaveSubsystem

URunicSaveSubsystem* URunicSaveSubsystem::GetSaveSubsystem(const UObject* WorldContextObject)
{
	UGameInstance* GameInstance = UGameplayStatics::GetGameInstance(WorldContextObject);
	return GameInstance ? GameInstance->GetSubsystem<URunicSaveSubsystem>() : nullptr;
}

void URunicSaveSubsystem::Deinitialize()
{
	StopAutosave();
	Super::Deinitialize();
}

bool URunicSaveSubsystem::SaveToSlot(const FString& SlotName)
{
	UGameInstance* GameInstance = GetGameInstance();
	UWorld* World = GameInstance ? GameInstance->GetWorld() : nullptr;
	if (SlotName.IsEmpty() || !World || bIsLoading)
	{
		UE_LOG(LogRunicSave, Warning, TEXT("SaveToSlot('%s') impossible (slot vide, pas de monde ou chargement en cours)."), *SlotName);
		OnSaveFinished.Broadcast(false);
		return false;
	}

	// Le joueur ecrit ses donnees globales
	OnBeforeSave.Broadcast();

	TArray<AActor*> Actors;
	CollectSaveableActors(World, Actors);

	// Identifiants d'abord (pour que GetSaveData puisse referencer d'autres acteurs)
	ActorToId.Reset();
	IdToActor.Reset();
	int32 Counter = 0;
	for (AActor* Actor : Actors)
	{
		++Counter;
		const FName NewId(*FString::Printf(TEXT("S%05d"), Counter));
		ActorToId.Add(TWeakObjectPtr<AActor>(Actor), NewId);
		IdToActor.Add(NewId, TWeakObjectPtr<AActor>(Actor));
	}

	for (AActor* Actor : Actors)
	{
		ISaveableActor::Execute_OnBeforeSave(Actor);
	}

	URunicSaveGame* SaveObject = Cast<URunicSaveGame>(UGameplayStatics::CreateSaveGameObject(URunicSaveGame::StaticClass()));
	if (!SaveObject)
	{
		OnSaveFinished.Broadcast(false);
		return false;
	}

	SaveObject->SaveVersion = CurrentSaveVersion;
	SaveObject->Timestamp = FDateTime::UtcNow();
	SaveObject->GlobalValues = GlobalValues;

	for (AActor* Actor : Actors)
	{
		FSavedActorData Data;
		Data.SaveId = ActorToId.FindRef(TWeakObjectPtr<AActor>(Actor));
		Data.ClassPath = Actor->GetClass()->GetPathName();
		Data.Transform = Actor->GetActorTransform();
		ISaveableActor::Execute_GetSaveData(Actor, Data.Values);
		SaveObject->Actors.Add(Data);
	}

	const bool bSaved = WriteSaveFile(SaveObject, SlotName);
	UE_LOG(LogRunicSave, Log, TEXT("Sauvegarde '%s' : %d acteurs, %s."), *SlotName, SaveObject->Actors.Num(), bSaved ? TEXT("ok") : TEXT("ECHEC"));

	ActorToId.Reset();
	IdToActor.Reset();
	OnSaveFinished.Broadcast(bSaved);
	return bSaved;
}

bool URunicSaveSubsystem::LoadFromSlot(const FString& SlotName)
{
	UGameInstance* GameInstance = GetGameInstance();
	UWorld* World = GameInstance ? GameInstance->GetWorld() : nullptr;
	if (SlotName.IsEmpty() || !World || bIsLoading || !UGameplayStatics::DoesSaveGameExist(SlotName, 0))
	{
		UE_LOG(LogRunicSave, Warning, TEXT("LoadFromSlot('%s') impossible (slot absent, pas de monde ou chargement en cours)."), *SlotName);
		OnLoadFinished.Broadcast(false);
		return false;
	}

	URunicSaveGame* SaveObject = ReadSaveFile(SlotName);
	if (!SaveObject)
	{
		UE_LOG(LogRunicSave, Warning, TEXT("LoadFromSlot('%s') : fichier illisible."), *SlotName);
		OnLoadFinished.Broadcast(false);
		return false;
	}
	if (SaveObject->SaveVersion > CurrentSaveVersion)
	{
		UE_LOG(LogRunicSave, Warning, TEXT("LoadFromSlot('%s') : version %d plus recente que %d."), *SlotName, SaveObject->SaveVersion, CurrentSaveVersion);
		OnLoadFinished.Broadcast(false);
		return false;
	}
	// Migrations : les versions plus anciennes seront converties ici (aucune pour l'instant, version 1)

	bIsLoading = true;

	// 1. Detruire les acteurs sauvegardables actuels
	TArray<AActor*> OldActors;
	CollectSaveableActors(World, OldActors);
	for (AActor* OldActor : OldActors)
	{
		OldActor->Destroy();
	}
	ActorToId.Reset();
	IdToActor.Reset();

	GlobalValues = SaveObject->GlobalValues;

	// 2. Recreer les acteurs (BeginPlay execute), puis leur appliquer leur etat
	TArray<AActor*> Spawned;
	for (const FSavedActorData& Data : SaveObject->Actors)
	{
		UClass* ActorClass = StaticLoadClass(AActor::StaticClass(), nullptr, *Data.ClassPath);
		if (!ActorClass)
		{
			UE_LOG(LogRunicSave, Warning, TEXT("Classe introuvable : %s (acteur %s ignore)."), *Data.ClassPath, *Data.SaveId.ToString());
			continue;
		}

		FActorSpawnParameters SpawnParams;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		AActor* NewActor = World->SpawnActor(ActorClass, &Data.Transform, SpawnParams);
		if (!NewActor)
		{
			UE_LOG(LogRunicSave, Warning, TEXT("Echec du spawn de %s."), *Data.ClassPath);
			continue;
		}

		ActorToId.Add(TWeakObjectPtr<AActor>(NewActor), Data.SaveId);
		IdToActor.Add(Data.SaveId, TWeakObjectPtr<AActor>(NewActor));
		Spawned.Add(NewActor);

		if (NewActor->GetClass()->ImplementsInterface(USaveableActor::StaticClass()))
		{
			ISaveableActor::Execute_ApplySaveData(NewActor, Data.Values);
		}
	}

	// 3. Phase finale : references entre acteurs (liens de pylones interdits...)
	for (AActor* NewActor : Spawned)
	{
		if (IsValid(NewActor) && NewActor->GetClass()->ImplementsInterface(USaveableActor::StaticClass()))
		{
			ISaveableActor::Execute_OnAfterLoad(NewActor);
		}
	}

	// 4. Le reseau de mana est recalcule a partir des acteurs recrees
	if (UManaNetworkSubsystem* ManaNet = UManaNetworkSubsystem::GetManaNetwork(World))
	{
		ManaNet->MarkTopologyDirty();
	}

	UE_LOG(LogRunicSave, Log, TEXT("Chargement '%s' : %d acteurs recrees sur %d."), *SlotName, Spawned.Num(), SaveObject->Actors.Num());

	bIsLoading = false;
	OnLoadFinished.Broadcast(true);

	// Les identifiants ne servent que pendant le chargement
	ActorToId.Reset();
	IdToActor.Reset();
	return true;
}

bool URunicSaveSubsystem::DoesSaveExist(const FString& SlotName) const
{
	return !SlotName.IsEmpty() && UGameplayStatics::DoesSaveGameExist(SlotName, 0);
}

bool URunicSaveSubsystem::DeleteSlot(const FString& SlotName)
{
	if (!DoesSaveExist(SlotName))
	{
		return false;
	}
	return UGameplayStatics::DeleteGameInSlot(SlotName, 0);
}

bool URunicSaveSubsystem::GetSlotInfo(const FString& SlotName, FDateTime& OutTimestamp, int32& OutVersion) const
{
	if (!DoesSaveExist(SlotName))
	{
		return false;
	}
	const URunicSaveGame* SaveObject = ReadSaveFile(SlotName);
	if (!SaveObject)
	{
		return false;
	}
	OutTimestamp = SaveObject->Timestamp;
	OutVersion = SaveObject->SaveVersion;
	return true;
}

void URunicSaveSubsystem::StartAutosave(float IntervalSeconds, int32 SlotCount)
{
	StopAutosave();
	UGameInstance* GameInstance = GetGameInstance();
	if (!GameInstance || IntervalSeconds < 1.f)
	{
		return;
	}
	AutosaveSlotCount = FMath::Max(1, SlotCount);
	AutosaveNext = 0;
	GameInstance->GetTimerManager().SetTimer(AutosaveTimer, this, &URunicSaveSubsystem::RunAutosave, IntervalSeconds, true);
}

void URunicSaveSubsystem::StopAutosave()
{
	UGameInstance* GameInstance = GetGameInstance();
	if (GameInstance && AutosaveTimer.IsValid())
	{
		GameInstance->GetTimerManager().ClearTimer(AutosaveTimer);
	}
}

void URunicSaveSubsystem::RunAutosave()
{
	if (bIsLoading)
	{
		return;
	}
	const FString SlotName = FString::Printf(TEXT("Autosave_%d"), AutosaveNext);
	AutosaveNext = (AutosaveNext + 1) % AutosaveSlotCount;
	SaveToSlot(SlotName);
}

void URunicSaveSubsystem::SetGlobalValue(FName Key, const FString& Value)
{
	GlobalValues.Add(Key, Value);
}

FString URunicSaveSubsystem::GetGlobalValue(FName Key, const FString& DefaultValue) const
{
	const FString* Found = GlobalValues.Find(Key);
	return Found ? *Found : DefaultValue;
}

bool URunicSaveSubsystem::HasGlobalValue(FName Key) const
{
	return GlobalValues.Contains(Key);
}

FName URunicSaveSubsystem::GetSaveIdOf(AActor* Actor) const
{
	if (!Actor)
	{
		return NAME_None;
	}
	const FName* Found = ActorToId.Find(TWeakObjectPtr<AActor>(Actor));
	return Found ? *Found : NAME_None;
}

AActor* URunicSaveSubsystem::FindActorBySaveId(FName SaveId) const
{
	const TWeakObjectPtr<AActor>* Found = IdToActor.Find(SaveId);
	return Found ? Found->Get() : nullptr;
}

// ---------------------------------------------------------------------------
// URunicSaveLibrary

FString URunicSaveLibrary::SaveInt(int32 Value)
{
	return FString::FromInt(Value);
}

int32 URunicSaveLibrary::LoadInt(const FString& Text, int32 DefaultValue)
{
	return Text.IsNumeric() ? FCString::Atoi(*Text) : DefaultValue;
}

FString URunicSaveLibrary::SaveFloat(float Value)
{
	return FString::SanitizeFloat(Value);
}

float URunicSaveLibrary::LoadFloat(const FString& Text, float DefaultValue)
{
	return Text.IsNumeric() ? FCString::Atof(*Text) : DefaultValue;
}

FString URunicSaveLibrary::SaveBool(bool bValue)
{
	return bValue ? TEXT("1") : TEXT("0");
}

bool URunicSaveLibrary::LoadBool(const FString& Text, bool bDefaultValue)
{
	if (Text.IsEmpty())
	{
		return bDefaultValue;
	}
	return Text == TEXT("1") || Text.Equals(TEXT("true"), ESearchCase::IgnoreCase);
}

FString URunicSaveLibrary::SaveVector(FVector Value)
{
	return Value.ToString();
}

FVector URunicSaveLibrary::LoadVector(const FString& Text, FVector DefaultValue)
{
	FVector Result = DefaultValue;
	if (!Text.IsEmpty() && !Result.InitFromString(Text))
	{
		Result = DefaultValue;
	}
	return Result;
}

FString URunicSaveLibrary::SaveItemStack(FName ItemName, int32 Count)
{
	return FString::Printf(TEXT("%s:%d"), *ItemName.ToString(), Count);
}

bool URunicSaveLibrary::LoadItemStack(const FString& Text, FName& OutItemName, int32& OutCount)
{
	OutItemName = NAME_None;
	OutCount = 0;
	FString NamePart;
	FString CountPart;
	if (!Text.Split(TEXT(":"), &NamePart, &CountPart, ESearchCase::CaseSensitive, ESearchDir::FromEnd) || NamePart.IsEmpty())
	{
		return false;
	}
	OutItemName = FName(*NamePart);
	OutCount = FCString::Atoi(*CountPart);
	return true;
}

FString URunicSaveLibrary::SaveStringList(const TArray<FString>& Values)
{
	return FString::Join(Values, TEXT(";"));
}

TArray<FString> URunicSaveLibrary::LoadStringList(const FString& Text)
{
	TArray<FString> Result;
	Text.ParseIntoArray(Result, TEXT(";"), true);
	return Result;
}

FString URunicSaveLibrary::FindValue(const TMap<FName, FString>& Values, FName Key, const FString& DefaultValue)
{
	const FString* Found = Values.Find(Key);
	return Found ? *Found : DefaultValue;
}

FString URunicSaveLibrary::SaveSlotsToText(const TArray<FInventorySlot>& Slots)
{
	TArray<FString> Entries;
	Entries.Reserve(Slots.Num());
	for (const FInventorySlot& Slot : Slots)
	{
		if (Slot.isEmpty || Slot.number <= 0 || Slot.item.ItemName.IsNone())
		{
			Entries.Add(FString());
		}
		else
		{
			Entries.Add(SaveItemStack(Slot.item.ItemName, Slot.number));
		}
	}
	return FString::Join(Entries, TEXT(";"));
}

bool URunicSaveLibrary::MakeSlotFromItemName(FName ItemName, int32 Count, FInventorySlot& OutSlot)
{
	OutSlot = FInventorySlot();
	if (ItemName.IsNone() || Count <= 0)
	{
		return false;
	}

	static const TCHAR* ItemsTablePath = TEXT("/Game/Structure/Storage/DT_Items.DT_Items");
	const UDataTable* Table = LoadObject<UDataTable>(nullptr, ItemsTablePath);
	if (!Table)
	{
		UE_LOG(LogRunicSave, Warning, TEXT("DT_Items introuvable (%s)"), ItemsTablePath);
		return false;
	}

	// Nom de ligne = nom d'item le plus souvent ; sinon on cherche par champ ItemName
	const FItemBase* Row = Table->FindRow<FItemBase>(ItemName, TEXT("MakeSlotFromItemName"), false);
	if (!Row)
	{
		for (const TPair<FName, uint8*>& Pair : Table->GetRowMap())
		{
			const FItemBase* Candidate = reinterpret_cast<const FItemBase*>(Pair.Value);
			if (Candidate && Candidate->ItemName == ItemName)
			{
				Row = Candidate;
				break;
			}
		}
	}
	if (!Row)
	{
		UE_LOG(LogRunicSave, Warning, TEXT("Item %s absent de DT_Items"), *ItemName.ToString());
		return false;
	}

	OutSlot.item = *Row;
	if (OutSlot.item.ItemName.IsNone())
	{
		OutSlot.item.ItemName = ItemName;
	}
	OutSlot.number = FMath::Min(Count, FMath::Max(1, OutSlot.item.MaxStackSize));
	OutSlot.isEmpty = false;
	return true;
}

void URunicSaveLibrary::LoadSlotsFromText(const FString& Text, TArray<FInventorySlot>& Slots)
{
	for (FInventorySlot& Slot : Slots)
	{
		Slot = FInventorySlot();
	}

	TArray<FString> Entries;
	Text.ParseIntoArray(Entries, TEXT(";"), false);
	if (Entries.Num() > Slots.Num())
	{
		Slots.SetNum(Entries.Num());
	}
	for (int32 i = 0; i < Entries.Num(); ++i)
	{
		FName ItemName;
		int32 Count = 0;
		if (Entries[i].IsEmpty() || !LoadItemStack(Entries[i], ItemName, Count))
		{
			continue;
		}
		FInventorySlot Rebuilt;
		if (MakeSlotFromItemName(ItemName, Count, Rebuilt))
		{
			Slots[i] = Rebuilt;
		}
	}
}

FString URunicSaveLibrary::SaveInventoryToText(const UInventoryComponent* Inventory)
{
	if (!IsValid(Inventory))
	{
		return FString();
	}
	return SaveSlotsToText(Inventory->GetInventorySlots());
}

void URunicSaveLibrary::LoadInventoryFromText(UInventoryComponent* Inventory, const FString& Text)
{
	if (!IsValid(Inventory))
	{
		return;
	}

	// Vide chaque slot (copie : RemoveItemAt modifie le tableau interne)
	const int32 SlotCount = Inventory->GetInventorySlots().Num();
	for (int32 i = 0; i < SlotCount; ++i)
	{
		const FInventorySlot& Current = Inventory->GetInventorySlots()[i];
		if (!Current.isEmpty && Current.number > 0)
		{
			FInventorySlot Removed;
			Inventory->RemoveItemAt(i, Current.number, Removed);
		}
	}

	TArray<FString> Entries;
	Text.ParseIntoArray(Entries, TEXT(";"), false);
	for (int32 i = 0; i < Entries.Num() && i < SlotCount; ++i)
	{
		FName ItemName;
		int32 Count = 0;
		if (Entries[i].IsEmpty() || !LoadItemStack(Entries[i], ItemName, Count))
		{
			continue;
		}
		FInventorySlot Rebuilt;
		if (MakeSlotFromItemName(ItemName, Count, Rebuilt))
		{
			Inventory->AddItemToSlot(Rebuilt, i);
		}
	}
}

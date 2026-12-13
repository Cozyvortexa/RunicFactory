// Fill out your copyright notice in the Description page of Project Settings.


#include "ABeltConveyor.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"

// Sets default values
AABeltConveyor::AABeltConveyor()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

}

// Called when the game starts or when spawned
void AABeltConveyor::BeginPlay()
{
	Super::BeginPlay();

	itemManager = GetWorld()->GetSubsystem<UItemManager>();

	ApplyTierSpeed();
}

// Debit = vitesse / espacement : on fixe la vitesse a partir du debit du tier (ADR-086).
void AABeltConveyor::ApplyTierSpeed()
{
    if (TierThroughput.Num() == 0 || ItemSpacing <= 0.f)
        return;

    const int32 tierIndex = FMath::Clamp(BeltTier - 1, 0, TierThroughput.Num() - 1);
    speed = TierThroughput[tierIndex] * ItemSpacing;
}

void AABeltConveyor::SetBeltTier(int32 NewTier)
{
    BeltTier = FMath::Clamp(NewTier, 1, 3);
    ApplyTierSpeed();
}

#if WITH_EDITOR
void AABeltConveyor::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
    Super::PostEditChangeProperty(PropertyChangedEvent);

    const FName propertyName = PropertyChangedEvent.Property ? PropertyChangedEvent.Property->GetFName() : NAME_None;
    if (propertyName == GET_MEMBER_NAME_CHECKED(AABeltConveyor, BeltTier))
    {
        BeltTier = FMath::Clamp(BeltTier, 1, 3);
        ApplyTierSpeed();
    }
    else if (propertyName == GET_MEMBER_NAME_CHECKED(AABeltConveyor, TierThroughput)
        || propertyName == GET_MEMBER_NAME_CHECKED(AABeltConveyor, ItemSpacing))
    {
        ApplyTierSpeed();
    }
}
#endif

void AABeltConveyor::OnConstruction(const FTransform& Transform)
{
    Super::OnConstruction(Transform);

    // Les composants du Blueprint viennent d'etre recrees : BeltSpline pointait sur l'ancienne spline.
    if (BeltSpline && !IsValid(BeltSpline))
    {
        BeltSpline = nullptr;
    }
    EnsureSpline();
}

bool AABeltConveyor::EnsureSpline()
{
    if (!IsValid(BeltSpline))
    {
        BeltSpline = FindComponentByClass<USplineComponent>();
    }
    return IsValid(BeltSpline) && BeltSpline->GetNumberOfSplinePoints() >= 2;
}

float AABeltConveyor::GetThroughputPerSecond() const
{
    return ItemSpacing > 0.f ? speed / ItemSpacing : 0.f;
}

// Quand le belt disparait (demolition, destruction, fin de niveau), ses items
// sont des instances de l'ItemManager et non des composants du belt :
// il faut les retirer, sinon ils restent affiches dans le monde (ADR-045).
void AABeltConveyor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    // En fin de monde, l'ItemManager detruit lui-meme ses instances.
    const bool bWorldEnding = EndPlayReason == EEndPlayReason::EndPlayInEditor
        || EndPlayReason == EEndPlayReason::LevelTransition
        || EndPlayReason == EEndPlayReason::Quit;

    if (!bWorldEnding && IsValid(itemManager))
    {
        for (const FBeltItem& beltItem : itemsOnBelt)
        {
            itemManager->RemoveItem(beltItem.mesh, beltItem.itemID);
        }
    }

    itemsOnBelt.Empty();
    ItemIndexToItem.Empty();

    Super::EndPlay(EndPlayReason);
}

// Called every frame
void AABeltConveyor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

// La spline du belt est mise a l'echelle (Z = 0,25) pour les tuyaux : sa transform
// monde ecrasait les items, qui disparaissaient dans le tuyau (ADR-046).
FTransform AABeltConveyor::GetItemTransformAtDistance(float distance) const
{
    if (!IsValid(BeltSpline))
        return GetActorTransform();

    FTransform transform = BeltSpline->GetTransformAtDistanceAlongSpline(distance, ESplineCoordinateSpace::World);
    transform.SetScale3D(FVector(ItemScale));
    transform.AddToTranslation(transform.GetRotation().GetUpVector() * ItemHeightOffset);
    return transform;
}

bool AABeltConveyor::AddItemOnBelt(const FItemBase& item)
{
    if (itemsOnBelt.Num() >= MaxItemNbrOnBelt || !IsValid(itemManager) || !EnsureSpline())
        return false;


	int64 itemID = itemManager->AddItem(item.mesh, GetItemTransformAtDistance(0.f));
	FBeltItem currentItem(item.mesh, itemID, 0);
	itemsOnBelt.Add(currentItem);


    ItemIndexToItem.Add(itemID, item);
    return true;
}


void AABeltConveyor::RemoveItemFromBelt(int32 itemIndex) {
    if (itemIndex < 0 || itemIndex >= itemsOnBelt.Num() || !IsValid(itemManager))
        return;
    int64 itemID = itemsOnBelt[itemIndex].itemID;
    ItemIndexToItem.Remove(itemID);
    itemManager->RemoveItem(itemsOnBelt[itemIndex].mesh, itemsOnBelt[itemIndex].itemID);
    itemsOnBelt.RemoveAtSwap(itemIndex);
}


bool AABeltConveyor::GetItemFromBelt(int32 itemIndex, FItemBase& outItem) {
    if (itemIndex < 0 || itemIndex > itemsOnBelt.Num() - 1)
        return false;

    FItemBase* Found = ItemIndexToItem.Find(itemsOnBelt[itemIndex].itemID);
    if (!Found)
        return false;


    outItem = *Found;
    return true;
}


//bool AABeltConveyor::GetAndRemoveItemFromBelt(int32 itemIndex, FItemBase& outItem) {
//    if (!GetItemFromBelt(itemIndex, outItem))
//        return false;
//
//    RemoveItemFromBelt(itemIndex);
//
//    return true;
//}


void AABeltConveyor::MoveItemsOnBelt(float deltaTime)
{
	// Spline recreee par un rerun de la construction (changement de propriete en PIE) : on la reprend,
	// et sans spline valide on ne bouge rien plutot que de planter (ADR-086, Realisation 3).
	if (!IsValid(itemManager) || !EnsureSpline())
		return;

	float splineLength = BeltSpline->GetSplineLength();
	float distanceToAdd = deltaTime * speed;

    TArray<int32> SortedIndices;
    SortedIndices.Reserve(itemsOnBelt.Num());

    for (int32 i = 0; i < itemsOnBelt.Num(); ++i)
    {
        SortedIndices.Add(i);
    }

    SortedIndices.Sort([this](int32 A, int32 B) { return itemsOnBelt[A].distance < itemsOnBelt[B].distance; });

    for (int32 i = 0; i < itemsOnBelt.Num(); i++)
    {
        int32 currentIndex = SortedIndices[i];

        if (i + 1 < itemsOnBelt.Num())
        {
            int32 forwardIndex = SortedIndices[i + 1];
            float forwardItemDistance = itemsOnBelt[forwardIndex].distance;
            float distanceEstimation = itemsOnBelt[currentIndex].distance + distanceToAdd;

            // S'il y a un item devant lui
            if (distanceEstimation + ItemSpacing > forwardItemDistance)
            {
                itemsOnBelt[currentIndex].distance = FMath::Max(itemsOnBelt[currentIndex].distance, forwardItemDistance - ItemSpacing);

                FTransform transform = GetItemTransformAtDistance(itemsOnBelt[currentIndex].distance);
                itemManager->MoveItem(itemsOnBelt[currentIndex].mesh, itemsOnBelt[currentIndex].itemID, transform);
                continue;
            }
            itemsOnBelt[currentIndex].distance = distanceEstimation;
        }
        else if (itemsOnBelt[currentIndex].distance >= splineLength)
        {
            itemIndexToAchieveTheEnd = currentIndex;
            continue;
        }
        else
        {
            //Last item
            itemsOnBelt[currentIndex].distance += distanceToAdd;
        }

        FTransform transform = GetItemTransformAtDistance(itemsOnBelt[currentIndex].distance);
        itemManager->MoveItem(itemsOnBelt[currentIndex].mesh, itemsOnBelt[currentIndex].itemID, transform);
    }
}


//Transfert to a another Belt
bool AABeltConveyor::ReceiveItem(FBeltItem&& beltItem, FItemBase&& item) {
    if (itemsOnBelt.Num() >= MaxItemNbrOnBelt) //To many items, declined the item
        return false;

    // L'entree doit etre libre : aucun item a moins d'un espacement du debut
    for (const FBeltItem& other : itemsOnBelt)
    {
        if (other.distance < ItemSpacing)
            return false;
    }

    // L'item repart du debut de ce tapis (sa distance etait celle du tapis precedent)
    beltItem.distance = 0.f;
    const int64 receivedItemID = beltItem.itemID;
    itemsOnBelt.Add(MoveTemp(beltItem));
    ItemIndexToItem.Add(receivedItemID, MoveTemp(item));
    return true;
}

bool AABeltConveyor::TransferItem(AABeltConveyor* receiver, int32 itemIndex) {
    if (!receiver || itemIndex < 0 || itemIndex >= itemsOnBelt.Num())
        return false;

    int64 itemID = itemsOnBelt[itemIndex].itemID;
    bool result = receiver->ReceiveItem(MoveTemp(itemsOnBelt[itemIndex]), MoveTemp(ItemIndexToItem[itemID]));
    if (!result)
        return false;

    itemsOnBelt.RemoveAtSwap(itemIndex);
    ItemIndexToItem.Remove(itemID);

    return true;
}


// Variables du Blueprint BP_Belt (PathCenters, InputPos...) lues et ecrites par reflexion : le C++ ne les declare pas (ADR-092, Realisation 3)
namespace
{
    FProperty* FindBeltProperty(const UObject* Owner, const TCHAR* PropertyName)
    {
        return Owner->GetClass()->FindPropertyByName(FName(PropertyName));
    }

    FString BeltVectorToText(const FVector& Value)
    {
        return FString::Printf(TEXT("%.4f,%.4f,%.4f"), Value.X, Value.Y, Value.Z);
    }

    bool BeltTextToVector(const FString& Text, FVector& OutValue)
    {
        TArray<FString> xyz;
        Text.ParseIntoArray(xyz, TEXT(","), false);
        if (xyz.Num() != 3)
            return false;
        OutValue = FVector(FCString::Atod(*xyz[0]), FCString::Atod(*xyz[1]), FCString::Atod(*xyz[2]));
        return true;
    }

    bool ReadBeltVector(const UObject* Owner, const TCHAR* PropertyName, FVector& OutValue)
    {
        FStructProperty* prop = CastField<FStructProperty>(FindBeltProperty(Owner, PropertyName));
        if (!prop || prop->Struct != TBaseStructure<FVector>::Get())
            return false;
        OutValue = *prop->ContainerPtrToValuePtr<FVector>(const_cast<UObject*>(Owner));
        return true;
    }

    void WriteBeltVector(UObject* Owner, const TCHAR* PropertyName, const FVector& Value)
    {
        FStructProperty* prop = CastField<FStructProperty>(FindBeltProperty(Owner, PropertyName));
        if (prop && prop->Struct == TBaseStructure<FVector>::Get())
        {
            *prop->ContainerPtrToValuePtr<FVector>(Owner) = Value;
        }
    }

    bool ReadBeltInt(const UObject* Owner, const TCHAR* PropertyName, int32& OutValue)
    {
        FIntProperty* prop = CastField<FIntProperty>(FindBeltProperty(Owner, PropertyName));
        if (!prop)
            return false;
        OutValue = *prop->ContainerPtrToValuePtr<int32>(const_cast<UObject*>(Owner));
        return true;
    }

    void WriteBeltInt(UObject* Owner, const TCHAR* PropertyName, int32 Value)
    {
        if (FIntProperty* prop = CastField<FIntProperty>(FindBeltProperty(Owner, PropertyName)))
        {
            *prop->ContainerPtrToValuePtr<int32>(Owner) = Value;
        }
    }

    bool ReadBeltBool(const UObject* Owner, const TCHAR* PropertyName, bool& OutValue)
    {
        FBoolProperty* prop = CastField<FBoolProperty>(FindBeltProperty(Owner, PropertyName));
        if (!prop)
            return false;
        OutValue = prop->GetPropertyValue_InContainer(const_cast<UObject*>(Owner));
        return true;
    }

    void WriteBeltBool(UObject* Owner, const TCHAR* PropertyName, bool Value)
    {
        if (FBoolProperty* prop = CastField<FBoolProperty>(FindBeltProperty(Owner, PropertyName)))
        {
            prop->SetPropertyValue_InContainer(Owner, Value);
        }
    }

    void ReadBeltVectorArray(const UObject* Owner, const TCHAR* PropertyName, TArray<FVector>& OutValues)
    {
        OutValues.Reset();
        FArrayProperty* prop = CastField<FArrayProperty>(FindBeltProperty(Owner, PropertyName));
        FStructProperty* inner = prop ? CastField<FStructProperty>(prop->Inner) : nullptr;
        if (!inner || inner->Struct != TBaseStructure<FVector>::Get())
            return;
        FScriptArrayHelper helper(prop, prop->ContainerPtrToValuePtr<void>(const_cast<UObject*>(Owner)));
        for (int32 i = 0; i < helper.Num(); ++i)
        {
            OutValues.Add(*reinterpret_cast<const FVector*>(helper.GetRawPtr(i)));
        }
    }

    void WriteBeltVectorArray(UObject* Owner, const TCHAR* PropertyName, const TArray<FVector>& Values)
    {
        FArrayProperty* prop = CastField<FArrayProperty>(FindBeltProperty(Owner, PropertyName));
        FStructProperty* inner = prop ? CastField<FStructProperty>(prop->Inner) : nullptr;
        if (!inner || inner->Struct != TBaseStructure<FVector>::Get())
            return;
        FScriptArrayHelper helper(prop, prop->ContainerPtrToValuePtr<void>(Owner));
        helper.EmptyValues();
        if (Values.Num() > 0)
        {
            helper.AddValues(Values.Num());
        }
        for (int32 i = 0; i < Values.Num(); ++i)
        {
            *reinterpret_cast<FVector*>(helper.GetRawPtr(i)) = Values[i];
        }
    }
}

// Sauvegarde (ADR-092) : tier, nombre d'objets, puis un texte par objet :
// "distance|nomItem|cheminMesh|typeItem|tailleStack|cheminIcone"
void AABeltConveyor::GetSaveData_Implementation(TMap<FName, FString>& OutValues) const
{
    OutValues.Add(TEXT("Tier"), URunicSaveLibrary::SaveInt(BeltTier));
    OutValues.Add(TEXT("ItemCount"), URunicSaveLibrary::SaveInt(itemsOnBelt.Num()));
    // Plafond d'objets (regle par le Blueprint), sinon la reinsertion est refusee a la restauration (ADR-095)
    OutValues.Add(TEXT("MaxItems"), URunicSaveLibrary::SaveInt(MaxItemNbrOnBelt));

    // Donnees du chemin (variables Blueprint) : sans elles les tuyaux sont reconstruits au mauvais endroit (ADR-092, Realisation 3)
    {
        TArray<FVector> pathCenters;
        ReadBeltVectorArray(this, TEXT("PathCenters"), pathCenters);
        OutValues.Add(TEXT("PathCount"), URunicSaveLibrary::SaveInt(pathCenters.Num()));
        for (int32 c = 0; c < pathCenters.Num(); ++c)
        {
            OutValues.Add(FName(*FString::Printf(TEXT("Path.%d"), c)), BeltVectorToText(pathCenters[c]));
        }

        FVector vec;
        if (ReadBeltVector(this, TEXT("InputPos"), vec))
        {
            OutValues.Add(TEXT("InputPos"), BeltVectorToText(vec));
        }
        if (ReadBeltVector(this, TEXT("OutputPos"), vec))
        {
            OutValues.Add(TEXT("OutputPos"), BeltVectorToText(vec));
        }
        int32 dir = 0;
        if (ReadBeltInt(this, TEXT("StartPortDir"), dir))
        {
            OutValues.Add(TEXT("StartPortDir"), URunicSaveLibrary::SaveInt(dir));
        }
        if (ReadBeltInt(this, TEXT("EndPortDir"), dir))
        {
            OutValues.Add(TEXT("EndPortDir"), URunicSaveLibrary::SaveInt(dir));
        }
        bool flag = false;
        if (ReadBeltBool(this, TEXT("bSkipStartSupport"), flag))
        {
            OutValues.Add(TEXT("SkipStartSupport"), URunicSaveLibrary::SaveBool(flag));
        }
        if (ReadBeltBool(this, TEXT("ValidOutput"), flag))
        {
            OutValues.Add(TEXT("ValidOutput"), URunicSaveLibrary::SaveBool(flag));
        }
    }

    // Points de la spline (espace monde) : le chemin est construit par le Blueprint (CreateBeltFromPath), pas recalcule au BeginPlay
    if (IsValid(BeltSpline))
    {
        const int32 pointCount = BeltSpline->GetNumberOfSplinePoints();
        OutValues.Add(TEXT("SplineCount"), URunicSaveLibrary::SaveInt(pointCount));
        for (int32 p = 0; p < pointCount; ++p)
        {
            const FVector loc = BeltSpline->GetLocationAtSplinePoint(p, ESplineCoordinateSpace::World);
            const FVector arrive = BeltSpline->GetArriveTangentAtSplinePoint(p, ESplineCoordinateSpace::World);
            const FVector leave = BeltSpline->GetLeaveTangentAtSplinePoint(p, ESplineCoordinateSpace::World);
            const FString pointLine = FString::Printf(TEXT("%f,%f,%f|%f,%f,%f|%f,%f,%f|%d"),
                loc.X, loc.Y, loc.Z, arrive.X, arrive.Y, arrive.Z, leave.X, leave.Y, leave.Z,
                static_cast<int32>(BeltSpline->GetSplinePointType(p)));
            OutValues.Add(FName(*FString::Printf(TEXT("Spline.%d"), p)), pointLine);
        }
    }

    for (int32 i = 0; i < itemsOnBelt.Num(); ++i)
    {
        const FBeltItem& beltItem = itemsOnBelt[i];

        FItemBase item;
        if (const FItemBase* found = ItemIndexToItem.Find(beltItem.itemID))
        {
            item = *found;
        }
        if (!item.mesh)
        {
            item.mesh = beltItem.mesh;
        }

        const FString meshPath = item.mesh ? item.mesh->GetPathName() : FString();
        const FString iconPath = item.Icone ? item.Icone->GetPathName() : FString();

        const FString line = FString::Printf(TEXT("%s|%s|%s|%d|%d|%s"),
            *URunicSaveLibrary::SaveFloat(beltItem.distance),
            *item.ItemName.ToString(),
            *meshPath,
            static_cast<int32>(item.ItemType),
            item.MaxStackSize,
            *iconPath);

        OutValues.Add(FName(*FString::Printf(TEXT("Item.%d"), i)), line);
    }
}

// Appele apres le BeginPlay du tapis recree : vide les objets existants puis reinsere ceux de la sauvegarde.
// La liaison a la spline et le tapis suivant ne sont pas sauvegardes (recalcules par le Blueprint, voir ADR-092).
void AABeltConveyor::ApplySaveData_Implementation(const TMap<FName, FString>& InValues)
{
    if (!IsValid(itemManager) && GetWorld())
    {
        itemManager = GetWorld()->GetSubsystem<UItemManager>();
    }

    const int32 savedTier = URunicSaveLibrary::LoadInt(URunicSaveLibrary::FindValue(InValues, TEXT("Tier"), FString()), BeltTier);
    SetBeltTier(savedTier);

    // Variables Blueprint du chemin (PathCenters...) : restaurees telles quelles (cle absente = ancienne sauvegarde, RestorePathFromSpline les reconstruit)
    {
        const int32 pathCount = URunicSaveLibrary::LoadInt(URunicSaveLibrary::FindValue(InValues, TEXT("PathCount"), FString()), 0);
        if (pathCount > 0)
        {
            TArray<FVector> pathCenters;
            for (int32 c = 0; c < pathCount; ++c)
            {
                FVector center = FVector::ZeroVector;
                BeltTextToVector(URunicSaveLibrary::FindValue(InValues, FName(*FString::Printf(TEXT("Path.%d"), c)), FString()), center);
                pathCenters.Add(center);
            }
            WriteBeltVectorArray(this, TEXT("PathCenters"), pathCenters);
        }

        FVector vec;
        if (BeltTextToVector(URunicSaveLibrary::FindValue(InValues, TEXT("InputPos"), FString()), vec))
        {
            WriteBeltVector(this, TEXT("InputPos"), vec);
        }
        if (BeltTextToVector(URunicSaveLibrary::FindValue(InValues, TEXT("OutputPos"), FString()), vec))
        {
            WriteBeltVector(this, TEXT("OutputPos"), vec);
        }
        const FString startDir = URunicSaveLibrary::FindValue(InValues, TEXT("StartPortDir"), FString());
        if (!startDir.IsEmpty())
        {
            WriteBeltInt(this, TEXT("StartPortDir"), URunicSaveLibrary::LoadInt(startDir, -1));
        }
        const FString endDir = URunicSaveLibrary::FindValue(InValues, TEXT("EndPortDir"), FString());
        if (!endDir.IsEmpty())
        {
            WriteBeltInt(this, TEXT("EndPortDir"), URunicSaveLibrary::LoadInt(endDir, -1));
        }
        const FString skipSupport = URunicSaveLibrary::FindValue(InValues, TEXT("SkipStartSupport"), FString());
        if (!skipSupport.IsEmpty())
        {
            WriteBeltBool(this, TEXT("bSkipStartSupport"), URunicSaveLibrary::LoadBool(skipSupport, false));
        }
        const FString validOutput = URunicSaveLibrary::FindValue(InValues, TEXT("ValidOutput"), FString());
        if (!validOutput.IsEmpty())
        {
            WriteBeltBool(this, TEXT("ValidOutput"), URunicSaveLibrary::LoadBool(validOutput, false));
        }
    }

    // Vide proprement : RemoveItemFromBelt retire l'instance mesh dans l'ItemManager
    for (int32 i = itemsOnBelt.Num() - 1; i >= 0; --i)
    {
        RemoveItemFromBelt(i);
    }
    itemsOnBelt.Empty();
    ItemIndexToItem.Empty();

    // Reconstruit la spline sauvegardee (le Blueprint ne la recree qu'a la construction du chemin)
    const int32 splineCount = URunicSaveLibrary::LoadInt(URunicSaveLibrary::FindValue(InValues, TEXT("SplineCount"), FString()), 0);
    if (!IsValid(BeltSpline))
    {
        BeltSpline = FindComponentByClass<USplineComponent>();
    }
    if (splineCount >= 2 && IsValid(BeltSpline))
    {
        BeltSpline->ClearSplinePoints(false);
        for (int32 p = 0; p < splineCount; ++p)
        {
            const FString* pointLine = InValues.Find(FName(*FString::Printf(TEXT("Spline.%d"), p)));
            TArray<FString> fields;
            if (pointLine)
            {
                pointLine->ParseIntoArray(fields, TEXT("|"), false);
            }
            FVector vectors[3] = { FVector::ZeroVector, FVector::ZeroVector, FVector::ZeroVector };
            for (int32 v = 0; v < 3 && v < fields.Num(); ++v)
            {
                TArray<FString> xyz;
                fields[v].ParseIntoArray(xyz, TEXT(","), false);
                if (xyz.Num() == 3)
                {
                    vectors[v] = FVector(FCString::Atod(*xyz[0]), FCString::Atod(*xyz[1]), FCString::Atod(*xyz[2]));
                }
            }
            BeltSpline->AddSplinePoint(vectors[0], ESplineCoordinateSpace::World, false);
            BeltSpline->SetTangentsAtSplinePoint(p, vectors[1], vectors[2], ESplineCoordinateSpace::World, false);
            if (fields.Num() > 3)
            {
                BeltSpline->SetSplinePointType(p, static_cast<ESplinePointType::Type>(FMath::Clamp(FCString::Atoi(*fields[3]), 0, 4)), false);
            }
        }
        BeltSpline->UpdateSpline();
    }

    if (!IsValid(itemManager) || !EnsureSpline())
    {
        UE_LOG(LogTemp, Warning, TEXT("Belt %s : sauvegarde des objets ignoree (ItemManager ou spline invalide)"), *GetName());
        return;
    }

    const int32 count = URunicSaveLibrary::LoadInt(URunicSaveLibrary::FindValue(InValues, TEXT("ItemCount"), FString()), 0);
    const float splineLength = BeltSpline->GetSplineLength();

    // Plafond regle AVANT la reinsertion (ADR-095). Cle absente (ancienne sauvegarde) : au moins le nombre d'objets sauvegardes.
    // On ne baisse jamais le plafond courant.
    const int32 savedMax = URunicSaveLibrary::LoadInt(URunicSaveLibrary::FindValue(InValues, TEXT("MaxItems"), FString()), count);
    MaxItemNbrOnBelt = FMath::Max3(MaxItemNbrOnBelt, savedMax, count);

    for (int32 i = 0; i < count; ++i)
    {
        const FString* line = InValues.Find(FName(*FString::Printf(TEXT("Item.%d"), i)));
        if (!line)
            continue;

        TArray<FString> parts;
        line->ParseIntoArray(parts, TEXT("|"), false);
        if (parts.Num() < 3)
            continue;

        FItemBase item;
        item.ItemName = FName(*parts[1]);
        item.mesh = parts[2].IsEmpty() ? nullptr : LoadObject<UStaticMesh>(nullptr, *parts[2]);
        if (parts.Num() > 3)
        {
            item.ItemType = static_cast<E_Item_Type>(FMath::Clamp(FCString::Atoi(*parts[3]), 0, 3));
        }
        if (parts.Num() > 4)
        {
            item.MaxStackSize = FMath::Max(1, FCString::Atoi(*parts[4]));
        }
        if (parts.Num() > 5 && !parts[5].IsEmpty())
        {
            item.Icone = LoadObject<UTexture2D>(nullptr, *parts[5]);
        }

        if (!item.mesh)
        {
            UE_LOG(LogTemp, Warning, TEXT("Belt %s : objet %s sans mesh, ignore"), *GetName(), *item.ItemName.ToString());
            continue;
        }

        // Meme methode que le jeu normal : AddItemOnBelt (instance mesh + enregistrement), puis on place a la distance sauvegardee
        if (!AddItemOnBelt(item))
        {
            UE_LOG(LogTemp, Warning, TEXT("Belt %s : objet %s refuse (tapis plein)"), *GetName(), *item.ItemName.ToString());
            continue;
        }

        const float distance = FMath::Clamp(URunicSaveLibrary::LoadFloat(parts[0], 0.f), 0.f, splineLength);
        FBeltItem& added = itemsOnBelt.Last();
        added.distance = distance;
        FTransform transform = GetItemTransformAtDistance(distance);
        itemManager->MoveItem(added.mesh, added.itemID, transform);
    }
}

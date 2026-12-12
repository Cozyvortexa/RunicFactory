// Fill out your copyright notice in the Description page of Project Settings.


#include "ABeltConveyor.h"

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
    itemsOnBelt.Add(MoveTemp(beltItem));
    ItemIndexToItem.Add(beltItem.itemID, MoveTemp(item));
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

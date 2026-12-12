// Reseau de mana : pylones, generateurs, machines consommatrices (ADR-078).

#include "ManaNetwork.h"

#include "Algo/Sort.h"

#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

// ---------------------------------------------------------------------------
// AManaPylon
// ---------------------------------------------------------------------------

AManaPylon::AManaPylon()
{
	PrimaryActorTick.bCanEverTick = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	if (CylinderMesh.Succeeded())
	{
		LinkMesh = CylinderMesh.Object;
	}
}

void AManaPylon::BeginPlay()
{
	Super::BeginPlay();

	if (!bPreviewMode)
	{
		if (UManaNetworkSubsystem* Net = UManaNetworkSubsystem::GetManaNetwork(this))
		{
			Net->RegisterPylon(this);
		}
	}
}

void AManaPylon::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UManaNetworkSubsystem* Net = UManaNetworkSubsystem::GetManaNetwork(this))
	{
		Net->UnregisterPylon(this);
	}

	Super::EndPlay(EndPlayReason);
}

void AManaPylon::ResetBreaker()
{
	if (UManaNetworkSubsystem* Net = UManaNetworkSubsystem::GetManaNetwork(this))
	{
		Net->ResetBreakersOf(this);
	}
	else
	{
		SetTrippedInternal(false);
	}
}

void AManaPylon::TripBreaker()
{
	if (UManaNetworkSubsystem* Net = UManaNetworkSubsystem::GetManaNetwork(this))
	{
		Net->TripNetworkOf(this);
	}
	else
	{
		SetTrippedInternal(true);
	}
}

FManaNetworkStats AManaPylon::GetNetworkStats() const
{
	if (const UManaNetworkSubsystem* Net = UManaNetworkSubsystem::GetManaNetwork(this))
	{
		return Net->GetStatsForPylon(this);
	}
	return FManaNetworkStats();
}

TArray<AManaPylon*> AManaPylon::GetLinkedPylons() const
{
	TArray<AManaPylon*> Result;
	for (const TWeakObjectPtr<AManaPylon>& P : LinkedPylons)
	{
		if (P.IsValid())
		{
			Result.Add(P.Get());
		}
	}
	return Result;
}

TArray<AActor*> AManaPylon::GetConnectedMachines() const
{
	TArray<AActor*> Result;
	for (const TWeakObjectPtr<AActor>& M : ConnectedMachines)
	{
		if (M.IsValid())
		{
			Result.Add(M.Get());
		}
	}
	return Result;
}

void AManaPylon::SetPreviewMode(bool bPreview)
{
	bPreviewMode = bPreview;

	if (UManaNetworkSubsystem* Net = UManaNetworkSubsystem::GetManaNetwork(this))
	{
		if (bPreview)
		{
			Net->UnregisterPylon(this);
		}
		else if (HasActorBegunPlay())
		{
			Net->RegisterPylon(this);
		}
	}

	if (bPreview)
	{
		LinkedPylons.Reset();
		ConnectedMachines.Reset();
		RefreshLinkVisuals();
	}

	SetRangeVisible(bPreview);
}

TArray<AManaPylon*> AManaPylon::GetCandidatePylons() const
{
	if (const UManaNetworkSubsystem* Net = UManaNetworkSubsystem::GetManaNetwork(this))
	{
		return Net->GetPylonsInRangeOf(this);
	}
	return TArray<AManaPylon*>();
}

bool AManaPylon::IsLinkBlocked(const AManaPylon* Other) const
{
	if (!Other)
	{
		return false;
	}

	for (const TWeakObjectPtr<AManaPylon>& B : BlockedLinks)
	{
		if (B.Get() == Other)
		{
			return true;
		}
	}
	return false;
}

void AManaPylon::SetLinkBlocked(AManaPylon* Other, bool bBlocked)
{
	if (!IsValid(Other) || Other == this)
	{
		return;
	}

	if (bBlocked)
	{
		BlockedLinks.Add(Other);
		Other->BlockedLinks.Add(this);
	}
	else
	{
		BlockedLinks.Remove(Other);
		Other->BlockedLinks.Remove(this);
	}

	if (UManaNetworkSubsystem* Net = UManaNetworkSubsystem::GetManaNetwork(this))
	{
		Net->MarkTopologyDirty();
	}
}

bool AManaPylon::IsLinkedTo(const AManaPylon* Other) const
{
	for (const TWeakObjectPtr<AManaPylon>& P : LinkedPylons)
	{
		if (P.Get() == Other)
		{
			return true;
		}
	}
	return false;
}

void AManaPylon::SetRangeVisible(bool bVisible)
{
	bRangesVisible = bVisible;
	RefreshRangeDiscs();
}

void AManaPylon::RefreshRangeDiscs()
{
	auto Ensure = [this](TObjectPtr<UStaticMeshComponent>& Disc, UMaterialInterface* Mat, float Range)
	{
		if (!Disc)
		{
			if (!bRangesVisible || !LinkMesh)
			{
				return;
			}

			Disc = NewObject<UStaticMeshComponent>(this);
			Disc->SetStaticMesh(LinkMesh);
			Disc->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Disc->SetCastShadow(false);
			Disc->SetMobility(EComponentMobility::Movable);
			Disc->SetupAttachment(GetRootComponent());
			Disc->RegisterComponent();
		}

		Disc->SetVisibility(bRangesVisible);
		if (Mat)
		{
			Disc->SetMaterial(0, Mat);
		}

		// Cylindre de 100 uu de diametre et de haut : disque tres plat de diametre 2 x portee
		const float Diameter = FMath::Max(Range, 1.f) * 2.f / 100.f;
		Disc->SetWorldLocationAndRotation(GetActorLocation() + FVector(0.f, 0.f, 4.f), FRotator::ZeroRotator);
		Disc->SetWorldScale3D(FVector(Diameter, Diameter, 0.02f));
	};

	Ensure(LinkRangeDisc, LinkRangeMaterial, LinkRange);
	Ensure(MachineRangeDisc, MachineRangeMaterial, MachineRange);
}

void AManaPylon::ApplyTopology(const TArray<AManaPylon*>& NewLinks, const TArray<AActor*>& NewMachines)
{
	LinkedPylons.Reset();
	for (AManaPylon* P : NewLinks)
	{
		LinkedPylons.Add(P);
	}

	ConnectedMachines.Reset();
	for (AActor* M : NewMachines)
	{
		ConnectedMachines.Add(M);
	}

	RefreshLinkVisuals();
	OnLinksChanged();
}

void AManaPylon::SetTrippedInternal(bool bNewTripped)
{
	if (bTripped == bNewTripped)
	{
		return;
	}

	bTripped = bNewTripped;
	ApplyLinkMaterial();
	OnBreakerChanged(bTripped);
}

void AManaPylon::ApplyLinkMaterial()
{
	UMaterialInterface* Mat = (bTripped && LinkMaterialTripped) ? LinkMaterialTripped.Get() : LinkMaterial.Get();
	if (!Mat)
	{
		return;
	}

	for (UStaticMeshComponent* C : LinkMeshes)
	{
		if (C)
		{
			C->SetMaterial(0, Mat);
		}
	}
}

void AManaPylon::RefreshLinkVisuals()
{
	// Un arc par lien pylone-pylone (porte par le pylone d'adresse la plus basse, pour eviter les doublons)
	// et un arc par machine raccordee.
	const FVector From = GetActorLocation() + LinkAnchorOffset;

	TArray<FVector> Targets;
	for (const TWeakObjectPtr<AManaPylon>& P : LinkedPylons)
	{
		if (P.IsValid() && this < P.Get())
		{
			Targets.Add(P->GetActorLocation() + P->LinkAnchorOffset);
		}
	}
	for (const TWeakObjectPtr<AActor>& M : ConnectedMachines)
	{
		if (M.IsValid())
		{
			Targets.Add(M->GetActorLocation() + FVector(0.f, 0.f, 100.f));
		}
	}

	while (LinkMeshes.Num() > Targets.Num())
	{
		if (UStaticMeshComponent* Last = LinkMeshes.Pop())
		{
			Last->DestroyComponent();
		}
	}

	while (LinkMeshes.Num() < Targets.Num())
	{
		UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this);
		C->SetStaticMesh(LinkMesh);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCastShadow(false);
		C->SetMobility(EComponentMobility::Movable);
		C->SetupAttachment(GetRootComponent());
		C->RegisterComponent();
		LinkMeshes.Add(C);
	}

	for (int32 i = 0; i < Targets.Num(); ++i)
	{
		UStaticMeshComponent* C = LinkMeshes[i];
		if (!C)
		{
			continue;
		}

		const FVector Delta = Targets[i] - From;
		const float Length = Delta.Size();
		if (Length < KINDA_SMALL_NUMBER)
		{
			C->SetVisibility(false);
			continue;
		}

		C->SetVisibility(true);
		const FRotator Rot = FRotationMatrix::MakeFromZ(Delta / Length).Rotator();
		C->SetWorldLocationAndRotation(From + Delta * 0.5f, Rot);
		C->SetWorldScale3D(FVector(LinkThickness / 100.f, LinkThickness / 100.f, Length / 100.f));
	}

	ApplyLinkMaterial();
}

// ---------------------------------------------------------------------------
// AManaGenerator
// ---------------------------------------------------------------------------

AManaGenerator::AManaGenerator()
{
	PrimaryActorTick.bCanEverTick = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);
}

float AManaGenerator::GetCurrentOutput_Implementation()
{
	return bActive ? ManaPerSecond : 0.f;
}

void AManaGenerator::BeginPlay()
{
	Super::BeginPlay();

	if (!bPreviewMode)
	{
		if (UManaNetworkSubsystem* Net = UManaNetworkSubsystem::GetManaNetwork(this))
		{
			Net->RegisterMachine(this);
		}
	}
}

void AManaGenerator::SetPreviewMode(bool bPreview)
{
	bPreviewMode = bPreview;

	if (UManaNetworkSubsystem* Net = UManaNetworkSubsystem::GetManaNetwork(this))
	{
		if (bPreview)
		{
			Net->UnregisterMachine(this);
		}
		else if (HasActorBegunPlay())
		{
			Net->RegisterMachine(this);
		}
	}
}

void AManaGenerator::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UManaNetworkSubsystem* Net = UManaNetworkSubsystem::GetManaNetwork(this))
	{
		Net->UnregisterMachine(this);
	}

	Super::EndPlay(EndPlayReason);
}

// ---------------------------------------------------------------------------
// UManaNetworkSubsystem
// ---------------------------------------------------------------------------

UManaNetworkSubsystem* UManaNetworkSubsystem::GetManaNetwork(const UObject* WorldContextObject)
{
	if (!WorldContextObject)
	{
		return nullptr;
	}

	const UWorld* World = WorldContextObject->GetWorld();
	return World ? World->GetSubsystem<UManaNetworkSubsystem>() : nullptr;
}

void UManaNetworkSubsystem::RegisterPylon(AManaPylon* Pylon)
{
	if (IsValid(Pylon))
	{
		Pylons.AddUnique(Pylon);
		MarkTopologyDirty();
	}
}

void UManaNetworkSubsystem::UnregisterPylon(AManaPylon* Pylon)
{
	Pylons.RemoveAll([Pylon](const TWeakObjectPtr<AManaPylon>& P) { return !P.IsValid() || P.Get() == Pylon; });
	MarkTopologyDirty();
}

void UManaNetworkSubsystem::RegisterMachine(AActor* Machine)
{
	if (IsValid(Machine))
	{
		Machines.AddUnique(Machine);
		MarkTopologyDirty();
	}
}

void UManaNetworkSubsystem::UnregisterMachine(AActor* Machine)
{
	Machines.RemoveAll([Machine](const TWeakObjectPtr<AActor>& M) { return !M.IsValid() || M.Get() == Machine; });
	MarkTopologyDirty();
}

void UManaNetworkSubsystem::MarkTopologyDirty()
{
	bDirty = true;
}

AManaPylon* UManaNetworkSubsystem::GetPylonOf(AActor* Machine) const
{
	if (const int32* Index = PylonIndexOfMachine.Find(Machine))
	{
		if (Pylons.IsValidIndex(*Index) && Pylons[*Index].IsValid())
		{
			return Pylons[*Index].Get();
		}
	}
	return nullptr;
}

FManaNetworkStats UManaNetworkSubsystem::GetStatsForPylon(const AManaPylon* Pylon) const
{
	const int32 Index = Pylons.IndexOfByPredicate([Pylon](const TWeakObjectPtr<AManaPylon>& P) { return P.Get() == Pylon; });
	if (ComponentOfPylon.IsValidIndex(Index))
	{
		const int32 Comp = ComponentOfPylon[Index];
		if (ComponentStats.IsValidIndex(Comp))
		{
			return ComponentStats[Comp];
		}
	}
	return FManaNetworkStats();
}

TArray<AManaPylon*> UManaNetworkSubsystem::GetPylonsInRangeOf(const AManaPylon* Pylon) const
{
	TArray<AManaPylon*> Result;
	if (!Pylon)
	{
		return Result;
	}

	for (const TWeakObjectPtr<AManaPylon>& P : Pylons)
	{
		if (P.IsValid() && P.Get() != Pylon)
		{
			const float Dist = FVector::Dist(P->GetActorLocation(), Pylon->GetActorLocation());
			if (Dist <= FMath::Min(P->LinkRange, Pylon->LinkRange))
			{
				Result.Add(P.Get());
			}
		}
	}

	Algo::Sort(Result, [Pylon](const AManaPylon* L, const AManaPylon* R)
	{
		return FVector::DistSquared(L->GetActorLocation(), Pylon->GetActorLocation()) < FVector::DistSquared(R->GetActorLocation(), Pylon->GetActorLocation());
	});
	return Result;
}

float UManaNetworkSubsystem::GetSupplyRate(AActor* Machine) const
{
	return LastSupply.FindRef(Machine);
}

void UManaNetworkSubsystem::SetNetworkTripped(int32 ComponentIndex, bool bTripped)
{
	for (int32 i = 0; i < Pylons.Num(); ++i)
	{
		if (ComponentOfPylon.IsValidIndex(i) && ComponentOfPylon[i] == ComponentIndex && Pylons[i].IsValid())
		{
			Pylons[i]->SetTrippedInternal(bTripped);
		}
	}

	if (ComponentStats.IsValidIndex(ComponentIndex))
	{
		ComponentStats[ComponentIndex].bTripped = bTripped;
	}
}

void UManaNetworkSubsystem::ResetBreakersOf(AManaPylon* Pylon)
{
	if (bDirty)
	{
		RebuildTopology();
	}

	const int32 Index = Pylons.IndexOfByPredicate([Pylon](const TWeakObjectPtr<AManaPylon>& P) { return P.Get() == Pylon; });
	if (ComponentOfPylon.IsValidIndex(Index))
	{
		SetNetworkTripped(ComponentOfPylon[Index], false);
	}
	else if (Pylon)
	{
		Pylon->SetTrippedInternal(false);
	}
}

void UManaNetworkSubsystem::TripNetworkOf(AManaPylon* Pylon)
{
	if (bDirty)
	{
		RebuildTopology();
	}

	const int32 Index = Pylons.IndexOfByPredicate([Pylon](const TWeakObjectPtr<AManaPylon>& P) { return P.Get() == Pylon; });
	if (ComponentOfPylon.IsValidIndex(Index))
	{
		SetNetworkTripped(ComponentOfPylon[Index], true);
	}
	else if (Pylon)
	{
		Pylon->SetTrippedInternal(true);
	}
}

void UManaNetworkSubsystem::RebuildTopology()
{
	bDirty = false;

	Pylons.RemoveAll([](const TWeakObjectPtr<AManaPylon>& P) { return !P.IsValid(); });
	Machines.RemoveAll([](const TWeakObjectPtr<AActor>& M) { return !M.IsValid(); });

	const int32 N = Pylons.Num();

	TArray<TArray<AManaPylon*>> Links;
	Links.SetNum(N);
	TArray<TArray<AActor*>> Attached;
	Attached.SetNum(N);

	// 1) Liens pylone-pylone : paires triees par distance, ajoutees tant qu'il reste des connexions libres
	struct FPair
	{
		int32 A;
		int32 B;
		float Dist;
	};
	TArray<FPair> Pairs;
	for (int32 i = 0; i < N; ++i)
	{
		for (int32 j = i + 1; j < N; ++j)
		{
			const float Dist = FVector::Dist(Pylons[i]->GetActorLocation(), Pylons[j]->GetActorLocation());
			const float Range = FMath::Min(Pylons[i]->LinkRange, Pylons[j]->LinkRange);
			if (Dist <= Range && !Pylons[i]->IsLinkBlocked(Pylons[j].Get()))
			{
				Pairs.Add({ i, j, Dist });
			}
		}
	}
	Pairs.Sort([](const FPair& L, const FPair& R) { return L.Dist < R.Dist; });
	for (const FPair& Pair : Pairs)
	{
		if (Links[Pair.A].Num() < Pylons[Pair.A]->MaxPylonLinks && Links[Pair.B].Num() < Pylons[Pair.B]->MaxPylonLinks)
		{
			Links[Pair.A].Add(Pylons[Pair.B].Get());
			Links[Pair.B].Add(Pylons[Pair.A].Get());
		}
	}

	// 2) Raccordement des machines et generateurs au pylone le plus proche ayant de la place
	PylonIndexOfMachine.Reset();
	for (const TWeakObjectPtr<AActor>& MachinePtr : Machines)
	{
		AActor* Machine = MachinePtr.Get();
		if (!Machine)
		{
			continue;
		}

		int32 Best = INDEX_NONE;
		float BestDist = TNumericLimits<float>::Max();
		for (int32 i = 0; i < N; ++i)
		{
			const float Dist = FVector::Dist(Pylons[i]->GetActorLocation(), Machine->GetActorLocation());
			if (Dist <= Pylons[i]->MachineRange && Attached[i].Num() < Pylons[i]->MaxMachines && Dist < BestDist)
			{
				Best = i;
				BestDist = Dist;
			}
		}

		if (Best != INDEX_NONE)
		{
			Attached[Best].Add(Machine);
			PylonIndexOfMachine.Add(Machine, Best);
		}
	}

	// 3) Reseaux : composantes connexes du graphe de pylones
	TMap<AManaPylon*, int32> IndexOf;
	for (int32 i = 0; i < N; ++i)
	{
		IndexOf.Add(Pylons[i].Get(), i);
	}

	ComponentOfPylon.Init(INDEX_NONE, N);
	int32 ComponentCount = 0;
	for (int32 Start = 0; Start < N; ++Start)
	{
		if (ComponentOfPylon[Start] != INDEX_NONE)
		{
			continue;
		}

		TArray<int32> Stack;
		Stack.Add(Start);
		ComponentOfPylon[Start] = ComponentCount;
		while (Stack.Num() > 0)
		{
			const int32 Cur = Stack.Pop();
			for (AManaPylon* Other : Links[Cur])
			{
				const int32 OtherIndex = IndexOf.FindRef(Other);
				if (ComponentOfPylon[OtherIndex] == INDEX_NONE)
				{
					ComponentOfPylon[OtherIndex] = ComponentCount;
					Stack.Add(OtherIndex);
				}
			}
		}
		++ComponentCount;
	}

	// Un reseau dont un pylone est coupe est entierement coupe (apres fusion de deux reseaux, par exemple)
	TArray<bool> TrippedComp;
	TrippedComp.Init(false, ComponentCount);
	for (int32 i = 0; i < N; ++i)
	{
		if (Pylons[i]->IsTripped())
		{
			TrippedComp[ComponentOfPylon[i]] = true;
		}
	}

	ComponentStats.Reset();
	ComponentStats.SetNum(ComponentCount);
	for (int32 i = 0; i < N; ++i)
	{
		ComponentStats[ComponentOfPylon[i]].PylonCount++;
	}
	for (int32 c = 0; c < ComponentCount; ++c)
	{
		ComponentStats[c].bTripped = TrippedComp[c];
	}

	// 4) Application aux pylones (liens, arcs visibles, etat du disjoncteur)
	for (int32 i = 0; i < N; ++i)
	{
		Pylons[i]->ApplyTopology(Links[i], Attached[i]);
		Pylons[i]->SetTrippedInternal(TrippedComp[ComponentOfPylon[i]]);
	}
}

void UManaNetworkSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	Accumulator += DeltaTime;
	if (Accumulator < EvaluationInterval)
	{
		return;
	}

	const float Dt = Accumulator;
	Accumulator = 0.f;

	if (bDirty)
	{
		RebuildTopology();
	}

	const int32 ComponentCount = ComponentStats.Num();
	if (ComponentCount == 0)
	{
		return;
	}

	for (FManaNetworkStats& S : ComponentStats)
	{
		S.Production = 0.f;
		S.Demand = 0.f;
		S.MachineCount = 0;
		S.GeneratorCount = 0;
	}

	struct FConsumerEntry
	{
		AActor* Actor;
		int32 Comp;
		float Demand;
	};
	TArray<FConsumerEntry> Consumers;

	for (const TPair<TWeakObjectPtr<AActor>, int32>& Pair : PylonIndexOfMachine)
	{
		AActor* Machine = Pair.Key.Get();
		if (!Machine || !ComponentOfPylon.IsValidIndex(Pair.Value))
		{
			continue;
		}

		const int32 Comp = ComponentOfPylon[Pair.Value];

		if (AManaGenerator* Gen = Cast<AManaGenerator>(Machine))
		{
			ComponentStats[Comp].Production += FMath::Max(0.f, Gen->GetCurrentOutput());
			ComponentStats[Comp].GeneratorCount++;
		}
		else if (Machine->GetClass()->ImplementsInterface(UManaConsumer::StaticClass()))
		{
			const float Demand = FMath::Max(0.f, IManaConsumer::Execute_GetManaDemandPerSecond(Machine));
			ComponentStats[Comp].Demand += Demand;
			ComponentStats[Comp].MachineCount++;
			Consumers.Add({ Machine, Comp, Demand });
		}
	}

	// Surcharge : toute la zone saute (comme dans Satisfactory)
	for (int32 c = 0; c < ComponentCount; ++c)
	{
		FManaNetworkStats& S = ComponentStats[c];
		if (!S.bTripped && S.Demand > 0.f && S.Demand > S.Production + 0.01f)
		{
			SetNetworkTripped(c, true);
		}
	}

	// Distribution : chaque machine recoit exactement ce qu'elle demande
	LastSupply.Reset();
	for (const FConsumerEntry& E : Consumers)
	{
		if (E.Demand > 0.f && IsValid(E.Actor) && !ComponentStats[E.Comp].bTripped)
		{
			IManaConsumer::Execute_SupplyMana(E.Actor, E.Demand * Dt);
			LastSupply.Add(E.Actor, E.Demand);
		}
	}
}

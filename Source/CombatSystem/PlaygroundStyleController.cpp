#include "PlaygroundStyleController.h"

#include "Components/ExponentialHeightFogComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/StaticMeshActor.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "Landscape.h"

void APlaygroundStyleController::BeginPlay()
{
	Super::BeginPlay();
	for (const FPlaygroundStyle& Style : Styles)
	{
		if (Style.Plate && Hill && Fog && Style.Colors.Contains(TEXT("Landscape")))
		{
			Style.Plate->OnActorBeginOverlap.AddDynamic(this, &APlaygroundStyleController::OnPlateEntered);
		}
	}
}

void APlaygroundStyleController::OnPlateEntered(AActor* Plate, AActor* Other)
{
	const APawn* Pawn = Cast<APawn>(Other);
	if (!Pawn || !Pawn->IsPlayerControlled())
	{
		return;
	}

	const FPlaygroundStyle& Style = *Styles.FindByPredicate([Plate](const FPlaygroundStyle& Entry) { return Entry.Plate == Plate; });
	Fog->GetComponent()->SetFogInscatteringColor(Style.FogColor);
	Fog->GetComponent()->SetFogDensity(Style.FogDensity);

	const FPlaygroundGridColors& Land = Style.Colors.FindChecked(TEXT("Landscape"));
	Hill->SetLandscapeMaterialVectorParameterValue(TEXT("Surface Color"), Land.Surface);
	Hill->SetLandscapeMaterialVectorParameterValue(TEXT("Grid Color"), Land.Grid);
	Hill->SetLandscapeMaterialScalarParameterValue(TEXT("Base Specular"), Land.Specular);

	for (TActorIterator<AStaticMeshActor> It(GetWorld()); It; ++It)
	{
		for (FName Tag : It->Tags)
		{
			if (const FPlaygroundGridColors* Colors = Style.Colors.Find(Tag))
			{
				UStaticMeshComponent* Mesh = It->GetStaticMeshComponent();
				Mesh->SetVectorParameterValueOnMaterials(TEXT("Surface Color"), FVector(Colors->Surface));
				Mesh->SetVectorParameterValueOnMaterials(TEXT("Grid Color"), FVector(Colors->Grid));
				Mesh->SetScalarParameterValueOnMaterials(TEXT("Base Specular"), Colors->Specular);
				break;
			}
		}
	}
}

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PlaygroundStyleController.generated.h"

class ALandscape;
class AExponentialHeightFog;

USTRUCT()
struct FPlaygroundGridColors
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Grid")
	FLinearColor Surface = FLinearColor::Black;

	UPROPERTY(EditAnywhere, Category = "Grid")
	FLinearColor Grid = FLinearColor::White;

	UPROPERTY(EditAnywhere, Category = "Grid")
	float Specular = 0.05f;
};

USTRUCT()
struct FPlaygroundStyle
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Style")
	TObjectPtr<AActor> Plate;

	UPROPERTY(EditAnywhere, Category = "Style")
	FLinearColor FogColor = FLinearColor::White;

	UPROPERTY(EditAnywhere, Category = "Style")
	float FogDensity = 0.2f;

	UPROPERTY(EditAnywhere, Category = "Style")
	TMap<FName, FPlaygroundGridColors> Colors;
};

UCLASS()
class APlaygroundStyleController : public AActor
{
	GENERATED_BODY()

public:
	virtual void BeginPlay() override;

private:
	UPROPERTY(EditInstanceOnly, Category = "Playground")
	TArray<FPlaygroundStyle> Styles;

	UPROPERTY(EditInstanceOnly, Category = "Playground")
	TObjectPtr<ALandscape> Hill;

	UPROPERTY(EditInstanceOnly, Category = "Playground")
	TObjectPtr<AExponentialHeightFog> Fog;

	UFUNCTION()
	void OnPlateEntered(AActor* Plate, AActor* Other);
};

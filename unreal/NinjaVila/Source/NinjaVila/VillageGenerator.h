#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "VillageGenerator.generated.h"

class UStaticMesh;
class UStaticMeshComponent;
class UMaterialInterface;
class UMaterialInstanceDynamic;
class UDirectionalLightComponent;
class USkyLightComponent;
class USkyAtmosphereComponent;
class UExponentialHeightFogComponent;

enum class EVillageShape : uint8
{
	Cube,
	Cylinder,
	Sphere,
	Cone
};

struct FVillageRoad
{
	FVector2D A;
	FVector2D B;
	float Width = 0.f;
};

/**
 * Vila ninja escondida (original), montada com formas básicas.
 * Muralha com portão ao sul, rua principal, praça com árvore sagrada, pagode ao norte
 * encostado num paredão de pedra, casas com telhados para correr por cima,
 * campo de treino com lago e bonecos, floresta e colinas em volta.
 *
 * É um "blockout": serve de base jogável. Arraste para qualquer nível para ver no editor;
 * se o nível não tiver um, o NinjaGameMode cria um sozinho ao dar Play.
 * Eixo X = norte. O jogador começa do lado de fora do portão, olhando para o norte.
 */
UCLASS()
class NINJAVILA_API AVillageGenerator : public AActor
{
	GENERATED_BODY()

public:
	AVillageGenerator();

	virtual void OnConstruction(const FTransform& Transform) override;

	/** Muda a semente para gerar outra disposição de casas e árvores. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vila")
	int32 Seed = 1337;

	/** Gera a vila também no editor (sem dar Play). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vila")
	bool bBuildInEditor = true;

	/** Sol, céu, luz do céu e neblina. Desligue se o nível já tiver iluminação. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vila")
	bool bAddSkyAndLight = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vila")
	bool bSpawnTrainingDummies = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vila", meta = (ClampMin = "0", ClampMax = "600"))
	int32 ForestTrees = 180;

	/** Onde o jogador nasce (fora do portão sul, olhando para o norte). */
	FTransform GetPlayerSpawnTransform() const;

protected:
	virtual void BeginPlay() override;

private:
	UPROPERTY(VisibleAnywhere, Category = "Vila")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, Category = "Vila|Luz")
	TObjectPtr<UDirectionalLightComponent> Sun;

	UPROPERTY(VisibleAnywhere, Category = "Vila|Luz")
	TObjectPtr<USkyLightComponent> SkyLight;

	UPROPERTY(VisibleAnywhere, Category = "Vila|Luz")
	TObjectPtr<USkyAtmosphereComponent> Atmosphere;

	UPROPERTY(VisibleAnywhere, Category = "Vila|Luz")
	TObjectPtr<UExponentialHeightFogComponent> Fog;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMesh>> ShapeMeshes;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInterface> ShapeMaterial;

	UPROPERTY(Transient)
	TMap<FColor, TObjectPtr<UMaterialInstanceDynamic>> MaterialCache;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> GeneratedParts;

	FRandomStream Rng;
	TArray<FVector> Occupied; // X, Y = centro; Z = raio
	TArray<FVillageRoad> Roads;

	void ApplyLightingToggle();
	void ClearGenerated();
	void LoadAssets();
	void Build();

	UMaterialInterface* MaterialFor(const FLinearColor& Color);
	UStaticMeshComponent* AddPart(EVillageShape Shape, const FLinearColor& Color, const FVector& Center,
		const FVector& Size, const FRotator& Rotation = FRotator::ZeroRotator,
		const FTransform& Parent = FTransform::Identity, bool bCollide = true);

	void Occupy(const FVector2D& Point, float Radius);
	bool IsOccupied(const FVector2D& Point, float Radius) const;
	bool IsNearRoad(const FVector2D& Point, float Clearance) const;
	static bool IsInTrainingGround(const FVector2D& Point, float Margin);

	void AddRoad(const FVector2D& A, const FVector2D& B, float Width);
	void BuildGround();
	void BuildRoads();
	void BuildPlaza();
	void BuildPagoda();
	void BuildWallAndGate();
	void BuildCliff();
	void BuildTrainingGround();
	void BuildHouses();
	void BuildHouse(const FVector2D& Position, float YawDegrees);
	void BuildLanterns();
	void BuildLantern(const FVector& Base);
	void BuildTree(const FVector& Base, float Scale);
	void BuildForest();
	void BuildHills();
};

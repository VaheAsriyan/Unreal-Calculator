#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Calculator.generated.h"

class UStaticMeshComponent;
class UTextRenderComponent;
class USoundBase;

UCLASS()
class UNREALCALCULATOR_API ACalculator : public AActor
{
	GENERATED_BODY()

public:
	ACalculator();

protected:
	virtual void BeginPlay() override;

public:
	// Screen and sound
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Calculator|Components")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Calculator|Components")
	TObjectPtr<UTextRenderComponent> ResultText;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Calculator|Audio")
	TObjectPtr<USoundBase> ButtonClickedSound;

	// Number buttons 0-9
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Calculator|Buttons|Digits")
	TObjectPtr<UStaticMeshComponent> OneButton;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Calculator|Buttons|Digits")
	TObjectPtr<UStaticMeshComponent> TwoButton;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Calculator|Buttons|Digits")
	TObjectPtr<UStaticMeshComponent> ThreeButton;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Calculator|Buttons|Digits")
	TObjectPtr<UStaticMeshComponent> FourButton;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Calculator|Buttons|Digits")
	TObjectPtr<UStaticMeshComponent> FiveButton;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Calculator|Buttons|Digits")
	TObjectPtr<UStaticMeshComponent> SixButton;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Calculator|Buttons|Digits")
	TObjectPtr<UStaticMeshComponent> SevenButton;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Calculator|Buttons|Digits")
	TObjectPtr<UStaticMeshComponent> EightButton;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Calculator|Buttons|Digits")
	TObjectPtr<UStaticMeshComponent> NineButton;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Calculator|Buttons|Digits")
	TObjectPtr<UStaticMeshComponent> ZeroButton;

	// Operator buttons and result button
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Calculator|Buttons|Operators")
	TObjectPtr<UStaticMeshComponent> PlusButton;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Calculator|Buttons|Operators")
	TObjectPtr<UStaticMeshComponent> MinusButton;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Calculator|Buttons|Operators")
	TObjectPtr<UStaticMeshComponent> MultiplyButton;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Calculator|Buttons|Operators")
	TObjectPtr<UStaticMeshComponent> DivideButton;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Calculator|Buttons|Operators")
	TObjectPtr<UStaticMeshComponent> PointButton;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Calculator|Buttons|Operators")
	TObjectPtr<UStaticMeshComponent> GetResultButton;

	// Screen limit
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Calculator|Limits")
	int32 MaxCharsPerLine = 29;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Calculator|Limits")
	int32 MaxLines = 5;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Calculator|Limits")
	FString OverflowMessage = TEXT("!!! SCREEN IS FULL !!!");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Calculator|Animation")
	float PressedRelativeY = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Calculator|Animation")
	float ReleasedRelativeY = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Calculator|Animation")
	float PressDuration = 0.1f;

	// Screen text
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Calculator|State")
	FString ScreenFullText;

	// Public methodes
	UFUNCTION(BlueprintCallable, Category = "Calculator")
	void InputSymbol(const FString& Symbol, UStaticMeshComponent* ButtonMesh);

	UFUNCTION(BlueprintCallable, Category = "Calculator")
	void CalculateResult(UStaticMeshComponent* ButtonMesh);

	UFUNCTION(BlueprintCallable, Category = "Calculator")
	void ClearScreen(UStaticMeshComponent* ButtonMesh = nullptr);

	UFUNCTION(BlueprintCallable, Category = "Calculator")
	void PlayButtonPress(UStaticMeshComponent* ButtonMesh);

	UFUNCTION(BlueprintCallable, Category = "Calculator")
	static FString EvaluateExpression(const FString& Expression);

private:
	void UpdateScreenDisplay(const FString& TextToShow);
	void BindButtonClick(UStaticMeshComponent* ButtonMesh, const FString& Symbol);
	void BindResultClick(UStaticMeshComponent* ButtonMesh);

	UFUNCTION()
	void HandleDigitOrOpClicked(UPrimitiveComponent* TouchedComponent, FKey ButtonPressed);

	UFUNCTION()
	void HandleResultClicked(UPrimitiveComponent* TouchedComponent, FKey ButtonPressed);

	TMap<TObjectPtr<UPrimitiveComponent>, FString> ButtonSymbolMap;
	TMap<TObjectPtr<UStaticMeshComponent>, FTimerHandle> ButtonTimers;
};
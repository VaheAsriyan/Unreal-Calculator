#include "Calculator.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

namespace CalcInternal
{
	bool IsOperator(TCHAR Ch)
	{
		return Ch == TEXT('+') || Ch == TEXT('-') || Ch == TEXT('*') || Ch == TEXT('/');
	}

	FString FormatNumber(double Value)
	{
		if (FMath::IsNaN(Value) || !FMath::IsFinite(Value))
		{
			return TEXT("Error");
		}

		if (FMath::Abs(Value) < 1e-9)
		{
			Value = 0.0;
		}

		const double Rounded = FMath::RoundToDouble(Value);
		if (FMath::Abs(Value - Rounded) < 1e-7)
		{
			return FString::FromInt(static_cast<int64>(Rounded));
		}

		return FString::SanitizeFloat(Value);
	}
}

ACalculator::ACalculator()
{
	PrimaryActorTick.bCanEverTick = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	ResultText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("ResultText"));
	ResultText->SetupAttachment(Root);

	// Create numbers buttons
	OneButton = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("OneButton"));
	OneButton->SetupAttachment(Root);

	TwoButton = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TwoButton"));
	TwoButton->SetupAttachment(Root);

	ThreeButton = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ThreeButton"));
	ThreeButton->SetupAttachment(Root);

	FourButton = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FourButton"));
	FourButton->SetupAttachment(Root);

	FiveButton = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FiveButton"));
	FiveButton->SetupAttachment(Root);

	SixButton = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SixButton"));
	SixButton->SetupAttachment(Root);

	SevenButton = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SevenButton"));
	SevenButton->SetupAttachment(Root);

	EightButton = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("EightButton"));
	EightButton->SetupAttachment(Root);

	NineButton = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("NineButton"));
	NineButton->SetupAttachment(Root);

	ZeroButton = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ZeroButton"));
	ZeroButton->SetupAttachment(Root);

	// Create operator buttons and result button
	PlusButton = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PlusButton"));
	PlusButton->SetupAttachment(Root);

	MinusButton = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MinusButton"));
	MinusButton->SetupAttachment(Root);

	MultiplyButton = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MultiplyButton"));
	MultiplyButton->SetupAttachment(Root);

	DivideButton = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("DivideButton"));
	DivideButton->SetupAttachment(Root);

	PointButton = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PointButton"));
	PointButton->SetupAttachment(Root);

	GetResultButton = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("GetResultButton"));
	GetResultButton->SetupAttachment(Root);
}

void ACalculator::BeginPlay()
{
	Super::BeginPlay();

	BindButtonClick(OneButton, TEXT("1"));
	BindButtonClick(TwoButton, TEXT("2"));
	BindButtonClick(ThreeButton, TEXT("3"));
	BindButtonClick(FourButton, TEXT("4"));
	BindButtonClick(FiveButton, TEXT("5"));
	BindButtonClick(SixButton, TEXT("6"));
	BindButtonClick(SevenButton, TEXT("7"));
	BindButtonClick(EightButton, TEXT("8"));
	BindButtonClick(NineButton, TEXT("9"));
	BindButtonClick(ZeroButton, TEXT("0"));

	BindButtonClick(PlusButton, TEXT("+"));
	BindButtonClick(MinusButton, TEXT("-"));
	BindButtonClick(MultiplyButton, TEXT("*"));
	BindButtonClick(DivideButton, TEXT("/"));
	BindButtonClick(PointButton, TEXT("."));

	BindResultClick(GetResultButton);

	UpdateScreenDisplay(ScreenFullText);
}

void ACalculator::BindButtonClick(UStaticMeshComponent* ButtonMesh, const FString& Symbol)
{
	if (!ButtonMesh)
	{
		return;
	}

	ButtonSymbolMap.Add(ButtonMesh, Symbol);
	ButtonMesh->OnClicked.AddDynamic(this, &ACalculator::HandleDigitOrOpClicked);
}

void ACalculator::BindResultClick(UStaticMeshComponent* ButtonMesh)
{
	if (!ButtonMesh)
	{
		return;
	}

	ButtonMesh->OnClicked.AddDynamic(this, &ACalculator::HandleResultClicked);
}

void ACalculator::HandleDigitOrOpClicked(UPrimitiveComponent* TouchedComponent, FKey ButtonPressed)
{
	if (const FString* FoundSymbol = ButtonSymbolMap.Find(TouchedComponent))
	{
		UStaticMeshComponent* MeshComp = Cast<UStaticMeshComponent>(TouchedComponent);
		InputSymbol(*FoundSymbol, MeshComp);
	}
}

void ACalculator::HandleResultClicked(UPrimitiveComponent* TouchedComponent, FKey ButtonPressed)
{
	UStaticMeshComponent* MeshComp = Cast<UStaticMeshComponent>(TouchedComponent);
	CalculateResult(MeshComp);
}

void ACalculator::PlayButtonPress(UStaticMeshComponent* ButtonMesh)
{
	if (ButtonClickedSound)
	{
		UGameplayStatics::PlaySound2D(this, ButtonClickedSound);
	}

	if (!ButtonMesh)
	{
		return;
	}

	FVector RelLoc = ButtonMesh->GetRelativeLocation();
	RelLoc.Y = PressedRelativeY;
	ButtonMesh->SetRelativeLocation(RelLoc);

	FTimerHandle& TimerHandle = ButtonTimers.FindOrAdd(ButtonMesh);
	GetWorldTimerManager().ClearTimer(TimerHandle);

	TWeakObjectPtr<UStaticMeshComponent> WeakMesh = ButtonMesh;
	const float TargetY = ReleasedRelativeY;

	GetWorldTimerManager().SetTimer(
		TimerHandle,
		[WeakMesh, TargetY]()
		{
			if (WeakMesh.IsValid())
			{
				FVector CurrentLoc = WeakMesh->GetRelativeLocation();
				CurrentLoc.Y = TargetY;
				WeakMesh->SetRelativeLocation(CurrentLoc);
			}
		},
		PressDuration,
		false
	);
}

void ACalculator::InputSymbol(const FString& Symbol, UStaticMeshComponent* ButtonMesh)
{
	PlayButtonPress(ButtonMesh);

	if (Symbol.IsEmpty())
	{
		return;
	}

	// Don't allow printing 2 or more operators
	const TCHAR NewChar = Symbol[0];
	if (CalcInternal::IsOperator(NewChar) && !ScreenFullText.IsEmpty())
	{
		const TCHAR LastChar = ScreenFullText[ScreenFullText.Len() - 1];
		if (CalcInternal::IsOperator(LastChar))
		{
			ScreenFullText[ScreenFullText.Len() - 1] = NewChar;
			UpdateScreenDisplay(ScreenFullText);
			return;
		}
	}

	// Break the text into lines to check the height (max. 5 lines) and the length of the current line (max. 29)
	TArray<FString> Lines;
	ScreenFullText.ParseIntoArray(Lines, TEXT("\n"), false);
	if (Lines.Num() == 0)
	{
		Lines.Add(TEXT(""));
	}

	const int32 CurrentLineCount = Lines.Num();
	const int32 CurrentLineLen = Lines.Last().Len();

	// If there are already 5 lines and the current line is filled up to 29 characters, display an overflow message
	if (CurrentLineCount >= MaxLines && CurrentLineLen >= MaxCharsPerLine)
	{
		UpdateScreenDisplay(OverflowMessage);
		return;
	}

	// If the current line already has 29 characters, move to a new line (if there are fewer than 5 lines)
	if (CurrentLineLen >= MaxCharsPerLine)
	{
		if (CurrentLineCount < MaxLines)
		{
			ScreenFullText += TEXT("\n");
		}
		else
		{
			UpdateScreenDisplay(OverflowMessage);
			return;
		}
	}

	ScreenFullText += Symbol;
	UpdateScreenDisplay(ScreenFullText);
}

void ACalculator::CalculateResult(UStaticMeshComponent* ButtonMesh)
{
	PlayButtonPress(ButtonMesh);

	const FString Result = EvaluateExpression(ScreenFullText);
	ScreenFullText = Result;
	UpdateScreenDisplay(ScreenFullText);
}

void ACalculator::ClearScreen(UStaticMeshComponent* ButtonMesh)
{
	PlayButtonPress(ButtonMesh);

	ScreenFullText.Empty();
	UpdateScreenDisplay(TEXT(""));
}

void ACalculator::UpdateScreenDisplay(const FString& TextToShow)
{
	if (ResultText)
	{
		ResultText->SetText(FText::FromString(TextToShow));
	}
}

FString ACalculator::EvaluateExpression(const FString& Expression)
{
	// Remove spaces and line breaks (\n) to leave a clean mathematical expression
	FString CleanExpr = Expression
		.Replace(TEXT(" "), TEXT(""))
		.Replace(TEXT("\r"), TEXT(""))
		.Replace(TEXT("\n"), TEXT(""));

	if (CleanExpr.IsEmpty())
	{
		return TEXT("");
	}

	TArray<double> Numbers;
	TArray<TCHAR> Operators;
	FString Token;

	for (int32 i = 0; i < CleanExpr.Len(); ++i)
	{
		const TCHAR Ch = CleanExpr[i];
		const bool bUnaryMinus = (Ch == TEXT('-')) && Token.IsEmpty() && (Numbers.Num() == Operators.Num());

		if (FChar::IsDigit(Ch) || Ch == TEXT('.') || bUnaryMinus)
		{
			Token.AppendChar(Ch);
		}
		else if (CalcInternal::IsOperator(Ch))
		{
			if (Token.IsEmpty())
			{
				return TEXT("Error");
			}

			Numbers.Add(FCString::Atod(*Token));
			Token.Empty();
			Operators.Add(Ch);
		}
		else
		{
			return TEXT("Error");
		}
	}

	if (Token.IsEmpty())
	{
		return TEXT("Error");
	}

	Numbers.Add(FCString::Atod(*Token));

	if (Numbers.Num() != Operators.Num() + 1)
	{
		return TEXT("Error");
	}

	// Multiplication (*) and division (/) first
	int32 Idx = 0;
	while (Idx < Operators.Num())
	{
		const TCHAR Op = Operators[Idx];
		if (Op == TEXT('*') || Op == TEXT('/'))
		{
			const double A = Numbers[Idx];
			const double B = Numbers[Idx + 1];
			double Res = 0.0;

			if (Op == TEXT('*'))
			{
				Res = A * B;
			}
			else
			{
				if (FMath::IsNearlyZero(B))
				{
					return TEXT("Div by 0");
				}
				Res = A / B;
			}

			Numbers[Idx] = Res;
			Numbers.RemoveAt(Idx + 1);
			Operators.RemoveAt(Idx);
		}
		else
		{
			++Idx;
		}
	}

	// Next, addition (+) and subtraction (-)
	double Total = Numbers[0];
	for (int32 i = 0; i < Operators.Num(); ++i)
	{
		const TCHAR Op = Operators[i];
		const double NextNum = Numbers[i + 1];

		if (Op == TEXT('+'))
		{
			Total += NextNum;
		}
		else if (Op == TEXT('-'))
		{
			Total -= NextNum;
		}
	}

	return CalcInternal::FormatNumber(Total);
}
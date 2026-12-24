#pragma once

#include "CoreMinimal.h"
#include "UI/TSWidgetBase.h"
#include "TSActivatableWidget.generated.h"

/**
 * refer to common ui
 */
UCLASS(meta = (DisableNativeTick))
class TONGSIMGAMEPLAY_API UTSActivatableWidget : public UTSWidgetBase
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable)
	bool IsActivated() const { return bIsActive; }

	UFUNCTION(BlueprintCallable)
	void ActivateWidget();

	UFUNCTION(BlueprintCallable)
	void DeactivateWidget();

	FSimpleMulticastDelegate& OnActivated() const { return OnActivatedEvent; }
	FSimpleMulticastDelegate& OnDeactivated() const { return OnDeactivatedEvent; }

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	virtual void NativeOnActivated();
	virtual void NativeOnDeactivated();

	UPROPERTY(EditAnywhere)
	bool bAutoActivate = false;

	UPROPERTY(EditAnywhere,meta = (InlineEditConditionToggle = "ActivatedVisibility"))
	bool bSetVisibilityOnActivated = false;

	UPROPERTY(EditAnywhere, meta = (EditCondition = "bSetVisibilityOnActivated"))
	ESlateVisibility ActivatedVisibility = ESlateVisibility::SelfHitTestInvisible;

	UPROPERTY(EditAnywhere, meta = (InlineEditConditionToggle = "DeactivatedVisibility"))
	bool bSetVisibilityOnDeactivated = false;

	UPROPERTY(EditAnywhere, meta = (EditCondition = "bSetVisibilityOnDeactivated"))
	ESlateVisibility DeactivatedVisibility = ESlateVisibility::Collapsed;

private:
	UPROPERTY(BlueprintReadOnly, meta = (AllowPrivateAccess = true))
	bool bIsActive = false;

	mutable FSimpleMulticastDelegate OnActivatedEvent;
	mutable FSimpleMulticastDelegate OnDeactivatedEvent;
};

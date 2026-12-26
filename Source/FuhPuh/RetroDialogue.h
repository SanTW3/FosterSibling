#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "RetroDialogue.generated.h"

class USoundBase;
class URetroDialogueComponent;

USTRUCT(BlueprintType)
struct FUHPUH_API FRetroDialogueChoice
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dialogue")
    FText Label;

    // Index in URetroDialogueComponent::Nodes. INDEX_NONE (-1) ends the dialogue.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dialogue")
    int32 NextNodeIndex = INDEX_NONE;

    // Optional tag broadcast through OnDialogueEvent when this choice is picked.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dialogue")
    FName EventTag = NAME_None;
};

USTRUCT(BlueprintType)
struct FUHPUH_API FRetroDialogueNode
{
    GENERATED_BODY()

    // Optional per-line speaker override. Falls back to URetroDialogueComponent::SpeakerName.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dialogue")
    FText Speaker;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dialogue", meta=(MultiLine="true"))
    FText Line;

    // Voiceover clip (USoundWave / USoundCue / MetaSound). Stopped automatically on advance/close.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Audio")
    TObjectPtr<USoundBase> VoiceClip;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Audio", meta=(ClampMin="0.0", ClampMax="4.0"))
    float VoiceVolume = 1.f;

    // Next node when Choices is empty and player presses E. INDEX_NONE (-1) ends the dialogue.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dialogue")
    int32 NextNodeIndex = INDEX_NONE;

    // Optional tag broadcast through OnDialogueEvent when entering this node.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dialogue")
    FName EventTag = NAME_None;

    // Up to 3 player response choices selectable via keys 1, 2, 3.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dialogue")
    TArray<FRetroDialogueChoice> Choices;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FRetroDialogueEventSig, FName, EventTag);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FRetroDialogueStateSig, URetroDialogueComponent*, Dialogue);

// Attach to any Actor or Blueprint NPC to make it talkable with voiceover and 1/2/3 choices.
UCLASS(ClassGroup=(Retro), meta=(BlueprintSpawnableComponent))
class FUHPUH_API URetroDialogueComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dialogue")
    FText SpeakerName = FText::FromString(TEXT("Stranger"));

    // Custom HUD prompt when aiming at this NPC. Leave empty for "[E] Talk to <SpeakerName>".
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dialogue")
    FText InteractionPrompt;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dialogue")
    TArray<FRetroDialogueNode> Nodes;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dialogue", meta=(ClampMin="0"))
    int32 StartNodeIndex = 0;

    // If >= 0, StartNodeIndex switches to this node after the first completed conversation.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dialogue")
    int32 RepeatNodeIndex = INDEX_NONE;

    // If true, plays VoiceClip spatialized at the NPC's world location; otherwise plays cleanly in 2D.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Audio")
    bool bPlayVoiceAtActorLocation = false;

    UPROPERTY(BlueprintAssignable, Category="Dialogue")
    FRetroDialogueEventSig OnDialogueEvent;

    UPROPERTY(BlueprintAssignable, Category="Dialogue")
    FRetroDialogueStateSig OnDialogueStarted;

    UPROPERTY(BlueprintAssignable, Category="Dialogue")
    FRetroDialogueStateSig OnDialogueEnded;

    UFUNCTION(BlueprintCallable, Category="Dialogue")
    FString GetPromptString() const;

    const FRetroDialogueNode* GetNode(int32 Index) const;
};

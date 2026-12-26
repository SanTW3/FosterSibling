#include "RetroDialogue.h"

FString URetroDialogueComponent::GetPromptString() const
{
    if (!InteractionPrompt.IsEmpty())
    {
        return InteractionPrompt.ToString();
    }
    const FString Name = SpeakerName.IsEmpty() ? TEXT("Незнакомец") : SpeakerName.ToString();
    return FString::Printf(TEXT("[E] Поговорить — %s"), *Name);
}

const FRetroDialogueNode* URetroDialogueComponent::GetNode(int32 Index) const
{
    return Nodes.IsValidIndex(Index) ? &Nodes[Index] : nullptr;
}

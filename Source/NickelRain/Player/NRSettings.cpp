#include "Player/NRSettings.h"

const TArray<FNRKey>& UNRSettings::AllKeys()
{
	static const TArray<FNRKey> All = {
		{"Forward", TEXT("Forward"), EKeys::W, EKeys::Invalid}, {"Back", TEXT("Back"), EKeys::S, EKeys::Invalid},
		{"Left", TEXT("Left"), EKeys::A, EKeys::Invalid}, {"Right", TEXT("Right"), EKeys::D, EKeys::Invalid},
		{"Run", TEXT("Run"), EKeys::LeftShift, EKeys::Gamepad_LeftThumbstick}, {"Sneak", TEXT("Sneak"), EKeys::C, EKeys::Gamepad_FaceButton_Right},
		{"Use", TEXT("Use"), EKeys::E, EKeys::Gamepad_FaceButton_Bottom}, {"Gadget", TEXT("Throw or set"), EKeys::G, EKeys::Gamepad_FaceButton_Left},
		{"Next", TEXT("Next gadget"), EKeys::Q, EKeys::Gamepad_RightShoulder}, {"Hit", TEXT("Hit or fire"), EKeys::LeftMouseButton, EKeys::Gamepad_RightTrigger},
		{"Block", TEXT("Block"), EKeys::RightMouseButton, EKeys::Gamepad_LeftTrigger}, {"Shove", TEXT("Shove"), EKeys::F, EKeys::Gamepad_FaceButton_Top},
		{"Gun", TEXT("Draw revolver"), EKeys::R, EKeys::Gamepad_DPad_Up}, {"Jump", TEXT("Jump"), EKeys::SpaceBar, EKeys::Gamepad_DPad_Down}};
	return All;
}

FKey UNRSettings::KeyFor(FName Name) const
{
	if (const FName* Mine = Keys.Find(Name)) if (const FKey Key(*Mine); Key.IsValid()) return Key;
	for (const FNRKey& K : AllKeys()) if (K.Name == Name) return K.Board;
	return EKeys::Invalid;
}

void UNRSettings::Rebind(FName Name, FKey Key)
{
	const FKey Old = KeyFor(Name);
	for (const FNRKey& K : AllKeys()) if (K.Name != Name && KeyFor(K.Name) == Key) Keys.Add(K.Name, Old.GetFName());
	Keys.Add(Name, Key.GetFName());
}

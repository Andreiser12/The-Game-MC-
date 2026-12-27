module;
#include <functional>
#include <string>

#include <SFML/Audio.hpp>
#include <TGUI/TGUI.hpp>
#include <TGUI/Backend/SFML-Graphics.hpp>

export module Utils;

import SettingsState;
import UserProfile;
import ApiClient;

export namespace Utils
{
	inline const tgui::Color kLightText{ 255, 240, 208 };
	inline const tgui::Color kMutedText{ 236, 203, 156 };
	inline const tgui::Color kInk{ 51, 34, 15 };
	inline const tgui::Color kMutedInk{ 107, 77, 40 };
	inline const tgui::Color kRedInk{ 146, 36, 28 };
	inline const tgui::String kBodyFont{ "assets/fonts/Sanchez-Regular.ttf" };

	struct UsernameForm
	{
		tgui::EditBox::Ptr username;
		tgui::Label::Ptr errorLabel;
	};

	tgui::String TruncateText(const tgui::String& text, uint8_t maxChars);
	tgui::Label::Ptr CreateLabel(tgui::Vector2f center, unsigned textSize, tgui::Color color,
		const tgui::String& text = "");
	tgui::Label::Ptr CreateBodyLabel(tgui::Vector2f center, unsigned textSize, tgui::Color color,
		const tgui::String& text = "");
	tgui::Picture::Ptr CreateAvatar(ApiClient& apiClient, unsigned playerId, float size);
	UsernameForm CreateUsernameForm(tgui::Gui& gui);

	tgui::Panel::Ptr CreateSettingsPanel(SettingsState& state, sf::Sound& btnSound,
		std::function<void()> onApply);

	tgui::Panel::Ptr CreateProfilePanel(ApiClient& apiClient, const UserProfile& profile,
		sf::Sound& btnSound, std::function<void()> onDeleteAccount, std::function<void()> onChangeAvatar);

	tgui::Panel::Ptr CreateConfirmPanel(const tgui::String& message, const tgui::String& confirmText,
		sf::Sound& btnSound, std::function<void()> onConfirm);

	tgui::Panel::Ptr CreateErrorPopupPanel(const tgui::String& message, sf::Sound& btnSound);

	tgui::Panel::Ptr CreatePlayPanel(ApiClient& apiClient, sf::Sound& btnSound,
		std::function<void()> onLobbyEntered);

	void StylePlankButton(const tgui::Button::Ptr& button, unsigned textSize);
	void StylePaperButton(const tgui::Button::Ptr& button);
	void StylePaperField(const tgui::EditBox::Ptr& editBox, unsigned textSize);
}

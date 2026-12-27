module;
#include <array>
#include <cstdint>
#include <filesystem>
#include <format>
#include <functional>
#include <memory>
#include <string>

#include <SFML/Audio.hpp>
#include <SFML/Graphics.hpp>
#include <TGUI/TGUI.hpp>
#include <TGUI/Backend/SFML-Graphics.hpp>

module Utils;

import Artwork;

namespace
{
	const tgui::String kSmallPaper{ "assets/images/match/resultPaper.png" };
	const tgui::String kLargePaper{ "assets/images/menu/sheet.png" };

	struct TutorialPage
	{
		const char* image;
		const char* text;
	};

	constexpr std::array<TutorialPage, 5> kTutorial{ {
		{ "assets/images/tutorial/piles.jpg",
			"Everyone plays on the same four piles.\nThe left two go up from 1, the right two go down from 100." },
		{ "assets/images/tutorial/move.jpg",
			"Drag a card onto a pile.\nA gold frame means the card fits, a dark pile refuses it." },
		{ "assets/images/tutorial/trick.jpg",
			"A blue frame marks the 10 back trick: play exactly 10 lower\non a rising pile, or exactly 10 higher on a falling one." },
		{ "assets/images/tutorial/turn.jpg",
			"Play at least 2 cards, then end your turn.\nOnce the draw pile is empty, 1 card is enough." },
		{ "assets/images/tutorial/sky.jpg",
			"Every card played lights a star: light all 98 to win.\nThe moon is your timer, 60 seconds for each turn." }
	} };

	struct Dialog
	{
		tgui::Panel::Ptr overlay;
		tgui::Group::Ptr paper;
	};

	Dialog CreateDialog(const tgui::String& texture, tgui::Vector2f size)
	{
		auto overlay = tgui::Panel::create({ "100%", "100%" });
		overlay->getRenderer()->setBackgroundColor(tgui::Color(5, 8, 30, 170));

		auto paper = tgui::Group::create({ size.x, size.y });
		paper->setPosition("50%", "50%");
		paper->setOrigin(0.5f, 0.5f);
		overlay->add(paper);

		auto picture = tgui::Picture::create(texture);
		picture->setSize({ "100%", "100%" });
		paper->add(picture);
		return { overlay, paper };
	}

	tgui::Button::Ptr AddPlank(const tgui::Group::Ptr& paper, const tgui::String& text,
		tgui::Vector2f center, tgui::Vector2f size, sf::Sound& btnSound, std::function<void()> onPress)
	{
		auto button = tgui::Button::create(text);
		button->setSize(size.x, size.y);
		button->setPosition(center);
		button->setOrigin(0.5f, 0.5f);
		Utils::StylePlankButton(button, static_cast<unsigned>(size.y * 0.36f));
		button->onPress([&btnSound, onPress]()
			{
				btnSound.play();
				onPress();
			});
		paper->add(button);
		return button;
	}

	tgui::Button::Ptr AddPaperButton(const tgui::Group::Ptr& paper, const tgui::String& text,
		tgui::Vector2f center, tgui::Vector2f size, sf::Sound& btnSound, std::function<void()> onPress)
	{
		auto button = tgui::Button::create(text);
		button->setSize(size.x, size.y);
		button->setPosition(center);
		button->setOrigin(0.5f, 0.5f);
		Utils::StylePaperButton(button);
		button->getRenderer()->setFont(Utils::kBodyFont);
		button->getRenderer()->setTextSize(24);
		button->onPress([&btnSound, onPress]()
			{
				btnSound.play();
				onPress();
			});
		paper->add(button);
		return button;
	}

	std::function<void()> CloseDialog(const tgui::Panel::Ptr& overlay)
	{
		return [dialog = overlay.get()]() { dialog->setVisible(false); };
	}

	void AddRowName(const tgui::Group::Ptr& page, float y, const tgui::String& name)
	{
		auto label = Utils::CreateBodyLabel({ 150.0f, y }, 28, Utils::kInk, name);
		label->setOrigin(0.0f, 0.5f);
		page->add(label);
	}

	void AddArrow(const tgui::Group::Ptr& page, const tgui::String& arrow, tgui::Vector2f center,
		sf::Sound& btnSound, std::function<void()> onPress)
	{
		auto button = AddPaperButton(page, arrow, center, { 64.0f, 64.0f }, btnSound, onPress);
		button->getRenderer()->setTextSize(44);
	}

	void AddStepper(const tgui::Group::Ptr& page, float y, const tgui::String& name,
		sf::Sound& btnSound, std::function<tgui::String(int)> changeValue)
	{
		AddRowName(page, y, name);
		auto value = Utils::CreateBodyLabel({ 760.0f, y }, 28, Utils::kInk, changeValue(0));
		page->add(value);

		AddArrow(page, "<", { 600.0f, y }, btnSound,
			[value, changeValue]() { value->setText(changeValue(-1)); });
		AddArrow(page, ">", { 920.0f, y }, btnSound,
			[value, changeValue]() { value->setText(changeValue(1)); });
	}

	void AddVolume(const tgui::Group::Ptr& page, float y, const tgui::String& name,
		const std::shared_ptr<SettingsState>& draft, float SettingsState::* volume)
	{
		const auto toText = [](float value) { return std::to_string(static_cast<int>(value)) + "%"; };

		AddRowName(page, y, name);
		auto valueLabel = Utils::CreateBodyLabel({ 920.0f, y }, 26, Utils::kInk, toText((*draft).*volume));
		page->add(valueLabel);

		auto slider = tgui::Slider::create(0.0f, 100.0f);
		slider->setSize(400, 18);
		slider->setPosition(450, y - 9.0f);
		slider->setValue((*draft).*volume);
		slider->getRenderer()->setTrackColor(tgui::Color(139, 107, 63, 130));
		slider->getRenderer()->setTrackColorHover(tgui::Color(139, 107, 63, 170));
		slider->getRenderer()->setThumbColor(tgui::Color(122, 66, 26));
		slider->getRenderer()->setThumbColorHover(tgui::Color(160, 90, 38));
		slider->getRenderer()->setBorders(0);
		slider->onValueChange([draft, volume, valueLabel, toText](float value)
			{
				(*draft).*volume = value;
				valueLabel->setText(toText(value));
			});
		page->add(slider);
	}

	void AddFullscreenRow(const tgui::Group::Ptr& page, float y,
		const std::shared_ptr<SettingsState>& draft, sf::Sound& btnSound)
	{
		AddRowName(page, y, "Fullscreen");
		auto checkBox = tgui::CheckBox::create();
		checkBox->setSize(40, 40);
		checkBox->setPosition(760, y);
		checkBox->setOrigin(0.5f, 0.5f);
		checkBox->setChecked(draft->fullscreen);
		checkBox->getRenderer()->setBackgroundColor(tgui::Color::Transparent);
		checkBox->getRenderer()->setBackgroundColorHover(tgui::Color(139, 107, 63, 60));
		checkBox->getRenderer()->setBorders(3);
		checkBox->getRenderer()->setBorderColor(Utils::kMutedInk);
		checkBox->getRenderer()->setBorderColorFocused(Utils::kMutedInk);
		checkBox->getRenderer()->setCheckColor(Utils::kInk);
		checkBox->getRenderer()->setCheckColorHover(Utils::kInk);
		checkBox->onChange([draft, &btnSound](bool isChecked)
			{
				btnSound.play();
				draft->fullscreen = isChecked;
			});
		page->add(checkBox);
	}

	void AddTutorial(const tgui::Group::Ptr& page, sf::Sound& btnSound)
	{
		auto picture = tgui::Picture::create();
		picture->setSize(560, 315);
		picture->setPosition(550, 344);
		picture->setOrigin(0.5f, 0.5f);
		page->add(picture);

		auto textLabel = Utils::CreateBodyLabel({ 550.0f, 540.0f }, 22, Utils::kInk);
		textLabel->setHorizontalAlignment(tgui::HorizontalAlignment::Center);
		page->add(textLabel);

		auto numberLabel = Utils::CreateBodyLabel({ 550.0f, 626.0f }, 24, Utils::kMutedInk);
		page->add(numberLabel);

		const auto showPage = [picture, textLabel, numberLabel, index = std::make_shared<size_t>(0u)](size_t step)
			{
				*index = (*index + step) % kTutorial.size();
				picture->getRenderer()->setTexture(kTutorial[*index].image);
				textLabel->setText(kTutorial[*index].text);
				numberLabel->setText(std::format("{} of {}", *index + 1u, kTutorial.size()));
			};
		showPage(0u);

		AddArrow(page, "<", { 190.0f, 344.0f }, btnSound,
			[showPage]() { showPage(kTutorial.size() - 1u); });
		AddArrow(page, ">", { 910.0f, 344.0f }, btnSound,
			[showPage]() { showPage(1u); });
	}

	tgui::String GetJoinError(JoinLobbyResult result)
	{
		switch (result)
		{
		case JoinLobbyResult::LobbyNotFound: return "Lobby not found. Check the code and try again.";
		case JoinLobbyResult::LobbyFull: return "This lobby is full.";
		case JoinLobbyResult::GameAlreadyStarted: return "This match has already started.";
		default: return "Network error. Please try again.";
		}
	}
}

namespace Utils
{
	tgui::String TruncateText(const tgui::String& text, uint8_t maxChars)
	{
		if (text.length() < maxChars) return text;

		return text.substr(0, maxChars - 1) + "...";
	}

	tgui::Label::Ptr CreateLabel(tgui::Vector2f center, unsigned textSize, tgui::Color color,
		const tgui::String& text)
	{
		auto label = tgui::Label::create(text);
		label->setPosition(center);
		label->setOrigin(0.5f, 0.5f);
		label->setIgnoreMouseEvents(true);
		label->getRenderer()->setTextSize(textSize);
		label->getRenderer()->setTextColor(color);
		return label;
	}

	tgui::Label::Ptr CreateBodyLabel(tgui::Vector2f center, unsigned textSize, tgui::Color color,
		const tgui::String& text)
	{
		auto label = CreateLabel(center, textSize, color, text);
		label->getRenderer()->setFont(kBodyFont);
		return label;
	}

	tgui::Picture::Ptr CreateAvatar(ApiClient& apiClient, unsigned playerId, float size)
	{
		const std::string avatarPath{ "assets/avatars/" + std::to_string(playerId) + ".png" };
		const std::string defaultAvatar{ "assets/images/playerDefaultAvatar.jpg" };
		apiClient.DownloadAvatar(playerId, avatarPath);

		auto avatar = tgui::Picture::create(
			Artwork::RoundAvatar(std::filesystem::exists(avatarPath) ? avatarPath : defaultAvatar));
		avatar->setSize(size, size);
		avatar->setOrigin(0.5f, 0.5f);
		return avatar;
	}

	UsernameForm CreateUsernameForm(tgui::Gui& gui)
	{
		auto background = tgui::Picture::create("assets/images/menu/loginBackground.jpg");
		background->setSize({ "100%", "100%" });
		gui.add(background);

		auto paper = tgui::Picture::create(kSmallPaper);
		paper->setSize(500, 176);
		paper->setPosition(320, 242);
		paper->setOrigin(0.5f, 0.5f);
		gui.add(paper);

		auto username = tgui::EditBox::create();
		username->setSize(400, 56);
		username->setPosition(320, 222);
		username->setOrigin(0.5f, 0.5f);
		username->setDefaultText("Username");
		StylePaperField(username, 30);
		username->getRenderer()->setBorders({ 0, 0, 0, 2 });
		gui.add(username);

		auto errorLabel = CreateBodyLabel({ 320.0f, 276.0f }, 17, kRedInk);
		errorLabel->setMaximumTextWidth(410);
		errorLabel->setHorizontalAlignment(tgui::HorizontalAlignment::Center);
		gui.add(errorLabel);
		return { username, errorLabel };
	}

	tgui::Panel::Ptr CreateSettingsPanel(SettingsState& state, sf::Sound& btnSound,
		std::function<void()> onApply)
	{
		auto [overlay, paper] = CreateDialog(kLargePaper, { 1100.0f, 720.0f });
		paper->add(CreateLabel({ 550.0f, 76.0f }, 44, kInk, "Settings"));

		auto draft = std::make_shared<SettingsState>(state);

		auto videoPage = tgui::Group::create({ "100%", "100%" });
		AddStepper(videoPage, 270.0f, "Resolution", btnSound, [draft](int step)
			{
				constexpr int count{ static_cast<int>(SettingsState::Resolutions.size()) };
				draft->resolutionIndex = static_cast<uint8_t>((draft->resolutionIndex + count + step) % count);
				const auto& resolution = SettingsState::Resolutions[draft->resolutionIndex];
				return std::format("{} x {}", resolution.x, resolution.y);
			});
		AddStepper(videoPage, 360.0f, "Framerate", btnSound, [draft](int step)
			{
				constexpr int count{ static_cast<int>(SettingsState::Framerates.size()) };
				draft->framerateIndex = static_cast<uint8_t>((draft->framerateIndex + count + step) % count);
				return std::to_string(SettingsState::Framerates[draft->framerateIndex]);
			});
		AddFullscreenRow(videoPage, 450.0f, draft, btnSound);

		auto audioPage = tgui::Group::create({ "100%", "100%" });
		AddVolume(audioPage, 270.0f, "Master", draft, &SettingsState::masterVolume);
		AddVolume(audioPage, 360.0f, "Buttons", draft, &SettingsState::buttonsVolume);
		AddVolume(audioPage, 450.0f, "Music", draft, &SettingsState::backgroundVolume);

		auto tutorialPage = tgui::Group::create({ "100%", "100%" });
		AddTutorial(tutorialPage, btnSound);

		const std::array<tgui::Group::Ptr, 3> pages{ videoPage, audioPage, tutorialPage };
		for (const auto& page : pages) paper->add(page);

		AddPlank(paper, "Close", { 270.0f, 626.0f }, { 240.0f, 76.0f }, btnSound, CloseDialog(overlay));
		auto applyButton = AddPlank(paper, "Apply", { 830.0f, 626.0f }, { 240.0f, 76.0f }, btnSound,
			[&state, draft, onApply]()
			{
				state = *draft;
				onApply();
			});

		auto tabs = std::make_shared<std::array<tgui::Button*, 3>>();
		const auto selectTab = [pages, tabs, applyButton](size_t selected)
			{
				for (size_t i = 0; i < pages.size(); ++i)
				{
					pages[i]->setVisible(i == selected);
					(*tabs)[i]->getRenderer()->setBorders({ 0, 0, 0, i == selected ? 4.0f : 0.0f });
				}
				applyButton->setVisible(selected != 2u);
			};

		constexpr std::array<const char*, 3> tabNames{ "Video", "Audio", "How to play" };
		for (size_t i = 0; i < tabNames.size(); ++i)
		{
			auto tab = AddPaperButton(paper, tabNames[i], { 330.0f + i * 220.0f, 146.0f }, { 200.0f, 50.0f },
				btnSound, [selectTab, i]() { selectTab(i); });
			tab->getRenderer()->setBorderColor(kRedInk);
			tab->getRenderer()->setBorderColorHover(kRedInk);
			tab->getRenderer()->setBorderColorDown(kRedInk);
			tab->getRenderer()->setBorderColorFocused(kRedInk);
			(*tabs)[i] = tab.get();
		}
		selectTab(0u);
		return overlay;
	}

	tgui::Panel::Ptr CreateProfilePanel(ApiClient& apiClient, const UserProfile& profile,
		sf::Sound& btnSound, std::function<void()> onDeleteAccount, std::function<void()> onChangeAvatar)
	{
		auto [overlay, paper] = CreateDialog(kLargePaper, { 960.0f, 628.0f });

		auto avatar = CreateAvatar(apiClient, apiClient.GetPlayerId(), 200.0f);
		avatar->setPosition(240, 220);
		paper->add(avatar);
		AddPaperButton(paper, "Change picture", { 240.0f, 356.0f }, { 220.0f, 46.0f }, btnSound, onChangeAvatar);

		auto nameLabel = CreateLabel({ 440.0f, 120.0f }, 36, kInk, profile.username);
		nameLabel->setOrigin(0.0f, 0.5f);
		paper->add(nameLabel);

		const double performance{ profile.gamesPlayed == 0u ? 1.0
			: 1.0 + 4.0 * profile.gamesWon / profile.gamesPlayed };
		const std::array<std::pair<const char*, std::string>, 4> rows{ {
			{ "Games played", std::to_string(profile.gamesPlayed) },
			{ "Games won", std::to_string(profile.gamesWon) },
			{ "Hours played", std::format("{:.1f}", profile.hoursPlayed) },
			{ "Performance score", std::format("{:.1f}", performance) }
		} };
		float y{ 206.0f };
		for (const auto& [name, value] : rows)
		{
			auto rowName = CreateBodyLabel({ 440.0f, y }, 26, kMutedInk, name);
			rowName->setOrigin(0.0f, 0.5f);
			paper->add(rowName);

			auto rowValue = CreateBodyLabel({ 850.0f, y }, 30, kInk, value);
			rowValue->setOrigin(1.0f, 0.5f);
			paper->add(rowValue);
			y += 58.0f;
		}

		AddPaperButton(paper, "Delete account", { 240.0f, 530.0f }, { 220.0f, 46.0f }, btnSound, onDeleteAccount);
		AddPlank(paper, "Close", { 730.0f, 530.0f }, { 240.0f, 76.0f }, btnSound, CloseDialog(overlay));
		return overlay;
	}

	tgui::Panel::Ptr CreateConfirmPanel(const tgui::String& message, const tgui::String& confirmText,
		sf::Sound& btnSound, std::function<void()> onConfirm)
	{
		auto [overlay, paper] = CreateDialog(kSmallPaper, { 740.0f, 416.0f });

		auto messageLabel = CreateBodyLabel({ 370.0f, 146.0f }, 28, kInk, message);
		messageLabel->setHorizontalAlignment(tgui::HorizontalAlignment::Center);
		paper->add(messageLabel);

		AddPlank(paper, "Cancel", { 230.0f, 296.0f }, { 230.0f, 76.0f }, btnSound, CloseDialog(overlay));
		AddPlank(paper, confirmText, { 510.0f, 296.0f }, { 230.0f, 76.0f }, btnSound, onConfirm);
		return overlay;
	}

	tgui::Panel::Ptr CreateErrorPopupPanel(const tgui::String& message, sf::Sound& btnSound)
	{
		auto [overlay, paper] = CreateDialog(kSmallPaper, { 640.0f, 360.0f });
		paper->add(CreateBodyLabel({ 320.0f, 130.0f }, 28, kInk, message));
		AddPlank(paper, "OK", { 320.0f, 250.0f }, { 200.0f, 76.0f }, btnSound, CloseDialog(overlay));
		return overlay;
	}

	tgui::Panel::Ptr CreatePlayPanel(ApiClient& apiClient, sf::Sound& btnSound,
		std::function<void()> onLobbyEntered)
	{
		auto [overlay, paper] = CreateDialog(kLargePaper, { 860.0f, 563.0f });
		paper->add(CreateLabel({ 430.0f, 78.0f }, 44, kInk, "Play"));

		auto errorLabel = CreateBodyLabel({ 430.0f, 472.0f }, 22, kRedInk);
		paper->add(errorLabel);

		const auto closeDialog = CloseDialog(overlay);
		AddPaperButton(paper, "Close", { 750.0f, 70.0f }, { 110.0f, 46.0f }, btnSound, closeDialog);

		AddPlank(paper, "Host a lobby", { 430.0f, 190.0f }, { 400.0f, 100.0f }, btnSound,
			[&apiClient, errorLabel, closeDialog, onLobbyEntered]()
			{
				const auto lobbyId = apiClient.CreateLobby(apiClient.GetUsername());
				if (!lobbyId)
				{
					errorLabel->setText("Could not create the lobby.");
					return;
				}
				apiClient.SetLobbyId(lobbyId.value());
				closeDialog();
				onLobbyEntered();
			});

		paper->add(CreateBodyLabel({ 430.0f, 304.0f }, 24, kMutedInk, "or join your friends with a code"));

		auto codeField = tgui::EditBox::create();
		codeField->setSize(270, 64);
		codeField->setPosition(300, 386);
		codeField->setOrigin(0.5f, 0.5f);
		codeField->setMaximumCharacters(6);
		codeField->setDefaultText("Lobby code");
		StylePaperField(codeField, 34);
		codeField->getRenderer()->setBorders({ 0, 0, 0, 2 });
		paper->add(codeField);

		const auto joinLobby = [&apiClient, field = codeField.get(), errorLabel, closeDialog, onLobbyEntered]()
			{
				const std::string code{ field->getText().trim().toUpper().toStdString() };
				if (code.size() != 6u)
				{
					errorLabel->setText("The lobby code has 6 characters.");
					return;
				}

				const auto result = apiClient.JoinLobbyValidated(code, apiClient.GetUsername());
				if (result != JoinLobbyResult::Success)
				{
					errorLabel->setText(GetJoinError(result));
					return;
				}
				closeDialog();
				onLobbyEntered();
			};
		codeField->onReturnKeyPress(joinLobby);
		AddPlank(paper, "Join", { 580.0f, 386.0f }, { 200.0f, 76.0f }, btnSound, joinLobby);
		return overlay;
	}

	void StylePlankButton(const tgui::Button::Ptr& button, unsigned textSize)
	{
		const tgui::String planks{ "assets/images/match/planks.png" };
		auto renderer = button->getRenderer();
		renderer->setTexture({ planks, { 0, 0, 580, 176 } });
		renderer->setTextureHover({ planks, { 0, 176, 580, 176 } });
		renderer->setTextureDown({ planks, { 0, 0, 580, 176 } });
		renderer->setTextureDisabled({ planks, { 0, 352, 580, 176 } });
		renderer->setBorders(0);
		renderer->setTextColor(tgui::Color(255, 240, 208));
		renderer->setTextColorDisabled(tgui::Color(176, 164, 144));
		renderer->setTextSize(textSize);
	}

	void StylePaperButton(const tgui::Button::Ptr& button)
	{
		auto renderer = button->getRenderer();
		renderer->setBackgroundColor(tgui::Color::Transparent);
		renderer->setBackgroundColorHover(tgui::Color(139, 107, 63, 60));
		renderer->setBackgroundColorDown(tgui::Color(139, 107, 63, 100));
		renderer->setBorders(0);
		renderer->setTextColor(tgui::Color(122, 42, 32));
		renderer->setTextSize(20);
	}

	void StylePaperField(const tgui::EditBox::Ptr& editBox, unsigned textSize)
	{
		auto renderer = editBox->getRenderer();
		renderer->setFont(kBodyFont);
		renderer->setBackgroundColor(tgui::Color::Transparent);
		renderer->setBackgroundColorHover(tgui::Color::Transparent);
		renderer->setBorderColor(tgui::Color(139, 107, 63));
		renderer->setTextColor(kInk);
		renderer->setCaretColor(kInk);
		renderer->setDefaultTextColor(kMutedInk);
		renderer->setSelectedTextBackgroundColor(kMutedInk);
		editBox->setTextSize(textSize);
	}
}

module;
#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <TGUI/TGUI.hpp>
#include <TGUI/Backend/SFML-Graphics.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <filesystem>
#include <vector>

module MainMenuWindow;

import Artwork;
import Utils;

static const std::vector<Constellation> kMenuStars{
	{ { 62.f, 74.f }, { 104.f, 42.f }, { 148.f, 66.f }, { 176.f, 112.f }, { 232.f, 98.f } },
	{ { 292.f, 59.f }, { 329.f, 75.f }, { 359.f, 49.f }, { 405.f, 33.f }, { 448.f, 58.f }, { 482.f, 44.f } },
	{ { 82.f, 215.f }, { 122.f, 194.f }, { 171.f, 228.f }, { 214.f, 206.f } },
	{ { 298.f, 205.f }, { 321.f, 157.f }, { 367.f, 178.f }, { 410.f, 142.f }, { 462.f, 168.f }, { 498.f, 218.f } },
	{ { 1418.f, 52.f }, { 1440.f, 98.f }, { 1482.f, 82.f }, { 1512.f, 126.f } },
	{ { 1400.f, 216.f }, { 1446.f, 178.f }, { 1494.f, 206.f }, { 1552.f, 224.f } },
	{ { 1784.f, 44.f }, { 1822.f, 78.f }, { 1866.f, 62.f }, { 1846.f, 118.f }, { 1884.f, 158.f } }
};

MainMenuWindow::MainMenuWindow(sf::RenderWindow& window, ApiClient& api) :
	m_window{ window },
	m_mainMenu{ window },
	m_apiClient{ api },
	m_clickSound{ m_clickBuffer }
{
	UpdateView();
	m_mainMenu.setFont("assets/fonts/Cinzel-Regular.ttf");
	LoadWidgets();

	if (m_bgMusic.openFromFile("assets/sounds/main_menu_sound.ogg"))
	{
		m_bgMusic.setLooping(true);
		m_bgMusic.setVolume(m_settings.backgroundVolume);
		m_bgMusic.play();
	}

	if (m_clickBuffer.loadFromFile("assets/sounds/press_button_sound.wav"))
	{
		m_clickSound.setVolume(m_settings.effectsVolume);
	}
}

void MainMenuWindow::LoadWidgets()
{
	auto background = tgui::Picture::create("assets/images/menu/background.jpg");
	background->setSize({ "100%", "100%" });
	m_mainMenu.add(background);

	m_sky = std::make_unique<SkyWidget>(kMenuStars, 1.0f);
	m_sky->SetLitStars(kMenuStars.size() * 7u);
	m_sky->Twinkle();
	m_mainMenu.add(m_sky->GetCanvas());

	auto gameTitle = tgui::Picture::create(
		tgui::Texture{ "assets/images/gameTitle.png", { 174, 48, 2184, 580 } });
	gameTitle->setSize(772, 205);
	gameTitle->setPosition(960, 154);
	gameTitle->setOrigin(0.5f, 0.5f);
	m_mainMenu.add(gameTitle);

	AddDecorations();

	AddMenuButton("Play", 456.0f, { 440.0f, 124.0f }, [this]()
		{
			m_mainMenu.add(Utils::CreatePlayPanel(m_apiClient, m_clickSound, [this]() { OpenLobby(); }));
		});
	AddMenuButton("Profile", 600.0f, { 340.0f, 96.0f }, [this]() { OpenProfilePanel(); });
	AddMenuButton("Settings", 714.0f, { 340.0f, 96.0f }, [this]() { OpenSettingsPanel(); });
	AddMenuButton("Exit", 828.0f, { 340.0f, 96.0f }, [this]() { OpenExitPanel(); });
}

void MainMenuWindow::AddDecorations()
{
	constexpr float cardWidth{ 190.0f };

	for (int i = -2; i <= 2; ++i)
	{
		constexpr float pivotDistance{ 330.0f };
		const sf::Angle angle{ sf::degrees(i * 13.0f + 4.0f) };
		auto card = Artwork::CreateCard(Artwork::CardBack(), cardWidth);
		card->setPosition(1480.0f + pivotDistance * std::sin(angle.asRadians()),
			960.0f - pivotDistance * std::cos(angle.asRadians()));
		card->setRotation(angle.asDegrees());
		m_mainMenu.add(card);
	}

	struct FaceUpCard
	{
		uint8_t id;
		tgui::Vector2f position;
		float rotation;
	};
	const std::array<FaceUpCard, 3> faceUpCards{ {
		{ 38u, { 336.0f, 602.0f }, -17.0f },
		{ 48u, { 520.0f, 668.0f }, 9.0f },
		{ 98u, { 366.0f, 766.0f }, -4.0f }
	} };
	for (const auto& [id, position, rotation] : faceUpCards)
	{
		auto card = Artwork::CreateCard(Artwork::CardFace(id), cardWidth);
		card->setPosition(position);
		card->setRotation(rotation);
		m_mainMenu.add(card);
	}
}

void MainMenuWindow::AddMenuButton(const tgui::String& text, float y, tgui::Vector2f size,
	std::function<void()> onPress)
{
	auto button = tgui::Button::create(text);
	button->setSize(size.x, size.y);
	button->setPosition(960, y);
	button->setOrigin(0.5f, 0.5f);
	Utils::StylePlankButton(button, static_cast<unsigned>(size.y * 0.36f));
	button->onPress([this, onPress]()
		{
			m_clickSound.play();
			onPress();
		});
	m_mainMenu.add(button);
}

void MainMenuWindow::OpenLobby()
{
	m_hostPanel = std::make_unique<HostPanel>(m_mainMenu, m_apiClient, m_clickSound);
}

void MainMenuWindow::ShutdownLobby()
{
	m_hostPanel.reset();
	m_apiClient.StopNetworkLoop();
	m_apiClient.SetLobbyId("");
	m_apiClient.ResetMatchState();
	m_apiClient.StartNetworkLoop();
}

void MainMenuWindow::RemoveClosedDialogs()
{
	const auto widgets = m_mainMenu.getWidgets();
	for (const auto& widget : widgets)
	{
		if (!widget->isVisible()) m_mainMenu.remove(widget);
	}
}

void MainMenuWindow::GoBackToMenu()
{
	m_returnToMenu = false;
	m_apiClient.StopNetworkLoop();

	if (!m_apiClient.GetLobbyId().empty() && m_apiClient.GetPlayerId() != 0u)
		m_apiClient.LeaveLobby(m_apiClient.GetLobbyId(), m_apiClient.GetPlayerId());

	if (m_mainMenu.get("GameRoot")) m_mainMenu.remove(m_mainMenu.get("GameRoot"));
	if (m_gamePanel) m_gamePanel.reset();
	ShutdownLobby();

	if (m_bgMusic.getStatus() != sf::SoundSource::Status::Playing) m_bgMusic.play();
}

void MainMenuWindow::ApplySettings()
{
	const float masterMult{ m_settings.masterVolume / 100.f };

	if (m_bgMusic.getStatus() != sf::SoundSource::Status::Stopped)
	{
		m_bgMusic.setVolume(m_settings.backgroundVolume * masterMult);
	}

	m_clickSound.setVolume(m_settings.effectsVolume * masterMult);

	const auto& resolution = SettingsState::Resolutions[m_settings.resolutionIndex];
	m_window.create(
		sf::VideoMode({ resolution.x, resolution.y }),
		"The Game 1.0.0",
		m_settings.fullscreen ? sf::State::Fullscreen : sf::State::Windowed
	);
	m_window.setFramerateLimit(SettingsState::Framerates[m_settings.framerateIndex]);
	m_mainMenu.setTarget(m_window);
	UpdateView();
}

void MainMenuWindow::UpdateView()
{
	const sf::Vector2f windowSize{ m_window.getSize() };
	const float scale{ std::min(windowSize.x / kViewWidth, windowSize.y / kViewHeight) };
	const float width{ kViewWidth * scale };
	const float height{ kViewHeight * scale };

	m_mainMenu.setAbsoluteViewport({ (windowSize.x - width) / 2.0f, (windowSize.y - height) / 2.0f, width, height });
	m_mainMenu.setAbsoluteView({ 0.0f, 0.0f, kViewWidth, kViewHeight });
}

void MainMenuWindow::TransitionToGame()
{
	m_bgMusic.stop();
	m_hostPanel.reset();

	m_apiClient.SetGameActive(true);
	m_gamePanel = std::make_shared<GamePanel>(m_mainMenu, m_apiClient, m_bgMusic.getVolume(), m_clickSound.getVolume(),
		[this]() { m_returnToMenu = true; },
		[this]() {
			m_clickSound.play();
			m_apiClient.SetLobbyId("");
			m_returnToMenu = true;
		});

	m_gamePanel->OnGameStarted();
}

void MainMenuWindow::Draw()
{
	m_window.clear();
	m_mainMenu.draw();
}

void MainMenuWindow::Update()
{
	if (m_returnToMenu) GoBackToMenu();

	if (m_gamePanel) m_gamePanel->UpdateGame();
	else if (m_hostPanel) UpdateLobby();
	else m_sky->Render();

	RemoveClosedDialogs();
}

void MainMenuWindow::UpdateLobby()
{
	switch (m_hostPanel->Update())
	{
	case LobbyAction::Leave:
		m_apiClient.StopNetworkLoop();
		m_apiClient.LeaveLobby(m_apiClient.GetLobbyId(), m_apiClient.GetPlayerId());
		ShutdownLobby();
		return;

	case LobbyAction::Start:
		if (m_apiClient.StartMatch(m_apiClient.GetLobbyId(), m_apiClient.GetPlayerId())) TransitionToGame();
		else m_mainMenu.add(Utils::CreateErrorPopupPanel("Could not start the match.", m_clickSound));
		return;

	default:
		break;
	}

	switch (m_apiClient.GetEvent())
	{
	case ClientEvent::LobbyClosed:
		ShutdownLobby();
		m_mainMenu.add(Utils::CreateErrorPopupPanel("The host closed the lobby.", m_clickSound));
		break;

	case ClientEvent::MatchStarted:
		TransitionToGame();
		break;

	default:
		break;
	}
}

void MainMenuWindow::OpenExitPanel()
{
	m_mainMenu.add(Utils::CreateConfirmPanel("Leave the game?", "Exit", m_clickSound,
		[this]()
		{
			m_apiClient.Logout();
			m_window.close();
		}));
}

void MainMenuWindow::OpenSettingsPanel()
{
	m_mainMenu.add(Utils::CreateSettingsPanel(m_settings, m_clickSound, [this]() { ApplySettings(); }));
}

void MainMenuWindow::OpenProfilePanel()
{
	const auto profile = m_apiClient.GetUserProfile(m_apiClient.GetPlayerId());
	if (!profile)
	{
		m_mainMenu.add(Utils::CreateErrorPopupPanel("Could not load your profile.", m_clickSound));
		return;
	}

	if (auto oldPanel = m_mainMenu.get("ProfilePanel")) m_mainMenu.remove(oldPanel);
	m_mainMenu.add(Utils::CreateProfilePanel(m_apiClient, profile.value(), m_clickSound,
		[this]() { OpenDeleteAccountPanel(); },
		[this]() { OpenAvatarFileDialog(); }), "ProfilePanel");
}

void MainMenuWindow::OpenDeleteAccountPanel()
{
	m_mainMenu.add(Utils::CreateConfirmPanel("Delete your account?\nThis can't be undone.", "Delete", m_clickSound,
		[this]()
		{
			m_apiClient.DeleteAccount();
			m_window.close();
		}));
}

void MainMenuWindow::OpenAvatarFileDialog()
{
	auto fileDialog = tgui::FileDialog::create("Select avatar", "Open");
	fileDialog->setSize(960, 600);
	fileDialog->setPosition(960, 540);
	fileDialog->setOrigin(0.5f, 0.5f);
	fileDialog->setTextSize(15);
	fileDialog->setTitleTextSize(24);
	fileDialog->setTitleButtons(tgui::ChildWindow::TitleButton::None);
	fileDialog->getRenderer()->setFont(Utils::kBodyFont);
	fileDialog->getRenderer()->setTitleBarHeight(48);
	fileDialog->getRenderer()->setTitleBarColor(tgui::Color(122, 66, 26));
	fileDialog->getRenderer()->setTitleColor(Utils::kLightText);
	fileDialog->getRenderer()->setBackgroundColor(tgui::Color(238, 230, 205));
	fileDialog->setFileMustExist(true);
	fileDialog->setSelectingDirectory(false);
	fileDialog->setMultiSelect(false);
	fileDialog->setFileTypeFilters({ {"PNG Images", {"*.png"}} });
	fileDialog->setPath("assets/avatars");
	fileDialog->onFileSelect(
		[this](const std::vector<tgui::Filesystem::Path>& paths)
		{
			if (paths.empty()) return;
			const std::filesystem::path filePath(paths[0].asNativeString());
			if (!m_apiClient.UpdateAvatar(filePath.string()))
			{
				m_mainMenu.add(Utils::CreateErrorPopupPanel("Could not change the picture.", m_clickSound));
				return;
			}
			OpenProfilePanel();
		}
	);
	m_mainMenu.add(fileDialog);
}

void MainMenuWindow::HandleEvent(sf::Event event)
{
	m_mainMenu.handleEvent(event);
	if (event.is<sf::Event::Resized>()) UpdateView();
	if (m_gamePanel)
	{
		if (event.is<sf::Event::FocusLost>())
		{
			m_gamePanel->ResetAllDrags();
		}
		else
		{
			m_gamePanel->HandleMouseEvent(event);
		}
	}
}

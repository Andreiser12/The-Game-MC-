module;
#include <functional>
#include <memory>

#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <TGUI/TGUI.hpp>
#include <TGUI/Backend/SFML-Graphics.hpp>

export module MainMenuWindow;

import IWindow;
import ApiClient;
import GamePanel;
import HostPanel;
import SettingsState;
import SkyWidget;

export class MainMenuWindow : public IWindow
{
public:
	explicit MainMenuWindow(sf::RenderWindow& window, ApiClient& api);

	MainMenuWindow(const MainMenuWindow&) = delete;
	MainMenuWindow& operator= (const MainMenuWindow&) = delete;
	MainMenuWindow(MainMenuWindow&&) = default;
	MainMenuWindow& operator= (MainMenuWindow&&) = default;

	void HandleEvent(sf::Event event) override;
	void Draw() override;
	void Update();

private:
	void LoadWidgets() override;
	void AddDecorations();
	void AddMenuButton(const tgui::String& text, float y, tgui::Vector2f size, std::function<void()> onPress);
	void OpenSettingsPanel();
	void OpenProfilePanel();
	void OpenDeleteAccountPanel();
	void OpenAvatarFileDialog();
	void OpenExitPanel();
	void OpenLobby();
	void UpdateLobby();
	void ShutdownLobby();
	void RemoveClosedDialogs();
	void GoBackToMenu();
	void ApplySettings();
	void UpdateView();
	void TransitionToGame();

private:
	sf::RenderWindow& m_window;
	tgui::Gui m_mainMenu;
	std::unique_ptr<SkyWidget> m_sky;
	std::unique_ptr<HostPanel> m_hostPanel;
	std::shared_ptr<GamePanel> m_gamePanel;
	bool m_returnToMenu{ false };
	SettingsState m_settings;

	inline static constexpr float kViewWidth{ 1920.0f };
	inline static constexpr float kViewHeight{ 1080.0f };

	ApiClient& m_apiClient;
	sf::Music m_bgMusic;
	sf::SoundBuffer m_clickBuffer;
	sf::Sound m_clickSound;
};


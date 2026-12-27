module;
#include <array>
#include <memory>
#include <string>
#include <vector>

#include <SFML/Audio.hpp>
#include <SFML/System.hpp>
#include <TGUI/TGUI.hpp>
#include <TGUI/Backend/SFML-Graphics.hpp>

export module HostPanel;

import ApiClient;
import SkyWidget;

export enum class LobbyAction
{
	None,
	Leave,
	Start
};

export class HostPanel
{
public:
	explicit HostPanel(tgui::Gui& gui, ApiClient& api, sf::Sound& clickSound);
	~HostPanel();

	HostPanel(const HostPanel&) = delete;
	HostPanel& operator=(const HostPanel&) = delete;
	HostPanel(HostPanel&&) = delete;
	HostPanel& operator=(HostPanel&&) = delete;

	LobbyAction Update();

private:
	struct Seat
	{
		unsigned playerId{ 0u };
		tgui::Panel::Ptr emptyPlace;
		tgui::Picture::Ptr avatar;
		tgui::Label::Ptr nameLabel;
		tgui::Label::Ptr roleLabel;
	};

	void CreateTable();
	void CreateSeats();
	void CreateCodePaper();
	void CreateControls();
	void RefreshPlayers(const std::vector<LobbyPlayer>& players);
	void FillSeat(Seat& seat, const LobbyPlayer& player);
	void ClearSeat(Seat& seat);

private:
	tgui::Gui& m_gui;
	ApiClient& m_apiClient;
	sf::Sound& m_clickSound;
	unsigned m_hostId{ 0u };
	LobbyAction m_action{ LobbyAction::None };

	tgui::Group::Ptr m_root;
	std::unique_ptr<SkyWidget> m_sky;
	std::array<Seat, 4> m_seats;
	std::vector<LobbyPlayer> m_players;

	tgui::Label::Ptr m_countLabel;
	tgui::Label::Ptr m_statusLabel;
	tgui::Button::Ptr m_startButton;
	tgui::Button::Ptr m_copyButton;
	sf::Clock m_copyClock;
};
